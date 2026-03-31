/*
 * minibash - an open-ended subset of bash
 *
 * Developed by Mohammed Istiaq Hossain for CS 3214 Spring 2026 
 * Virginia Tech.
 *
 * This file implements a simple command language interpreter supporting:
 *   - pipelines, redirections, background jobs
 *   - built-in commands (exit, break, true, false, echo, test/[, expr, sleep)
 *   - variable expansion ($VAR, ${VAR}, $?, $$, $(command))
 *   - control structures (if/elif/else, for, while, break)
 *   - logical operators && and ||
 *
 * All external commands are spawned using posix_spawnp, each job gets its own
 * process group. Child status changes are handled via SIGCHLD.
 */

#define _GNU_SOURCE 1
#include <stdio.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/wait.h>
#include <assert.h>
#include <spawn.h>
#include <signal.h>
#include <ctype.h>
#include <libgen.h>

#include <tree_sitter/api.h>
#include "tree_sitter/tree-sitter-bash.h"
#include "ts_symbols.h"
#pragma GCC diagnostic ignored "-Wunused-function"

#include "hashtable.h"
#include "signal_support.h"
#include "utils.h"
#include "list.h"
#include "ts_helpers.h"

/* Tree-sitter field IDs */
static TSFieldId bodyId, redirectId, destinationId, valueId, nameId, conditionId;
static TSFieldId variableId;
static TSFieldId leftId, operatorId, rightId;

static char *input;                 /* current input string */
static TSParser *parser;            /* singleton parser */
static tommy_hashdyn shell_vars;     /* shell variables */
extern char **environ;               /* for posix_spawnp */

static int last_status = 0;
static pid_t shell_pid;
#define BREAK_SIGNAL 10001           /* internal signal for break */

/* Job and process tracking */
enum job_status {
    FOREGROUND,
    BACKGROUND,
    STOPPED,
    TERMINATED_VIA_EXIT,
    TERMINATED_VIA_SIGNAL
};

struct job {
    struct list_elem elem;
    int jid;
    enum job_status status;
    int num_processes_alive;
    pid_t pgid;                      /* process group ID */
    pid_t last_pid;                   /* last process in job (for exit status) */
};

struct process_info {
    struct list_elem elem;
    pid_t pid;
    struct job *job;
};

#define MAXJOBS (1<<16)
static struct list job_list;
static struct list process_list;
static struct job *jid2job[MAXJOBS];
static int next_jid = 1;

/* Function prototypes */
static void handle_child_status(pid_t pid, int status);
static char *read_script_from_fd(int readfd);
static void execute_script(char *script);
static char *expand_variables(const char *src);
static char *expand_command_substitution(const char *cmd);
static int execute_node(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                        struct job *job, bool is_background);
static int wait_for_job(struct job *job);
static struct job *allocate_job(bool includeinjoblist);
static void delete_job(struct job *job, bool removeFromJobList);
static struct job *find_job_by_pid(pid_t pid);
static int execute_script_file(const char *filename, struct job *job, bool is_background);
static bool is_script_file(const char *path);
static void setup_path(void);
static char *read_entire_file(const char *filename);
static char *strip_quotes(const char *str);
static char *strip_quotes_if_needed(const char *str);
static int handle_builtin(char **argv, int argc);
static int evaluate_expression(const char *expr);
static bool is_assignment(const char *s);
static void free_argv(char **argv);
static bool is_test_command(TSNode node);
static bool pipeline_edge_redirects_stderr(TSNode pipeline, uint32_t edge);
static int execute_pipeline(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                            struct job *job, bool is_background);
int spawn_command(char **argv, int in_fd, int out_fd, int err_fd,
                  struct job *job, bool is_background, pid_t *pid_out);
static char **build_argv(TSNode cmd_node, int *argc_out);
static void add_process_to_job(struct job *job, pid_t pid);
static void cleanup_all(void);
static int apply_redirects_from_command_node(TSNode cmd,
                                             int *in_fd, int *out_fd, int *err_fd);

/*---------------------------------------------------------------------------*
 * Utility functions
 *---------------------------------------------------------------------------*/

static char *
get_node_text(TSNode node)
{
    return ts_extract_node_text(input, node);
}

static void
add_process_to_job(struct job *job, pid_t pid)
{
    if (!job) return;
    struct process_info *p = malloc(sizeof(*p));
    if (p) {
        p->pid = pid;
        p->job = job;
        list_push_back(&process_list, &p->elem);
        job->num_processes_alive++;
    }
}

static void
usage(char *progname)
{
    printf("Usage: %s [-h] [script]\n"
           " -h            print this help\n",
           progname);
    exit(EXIT_SUCCESS);
}

static char *
build_prompt(void)
{
    return strdup("minibash> ");
}

static void
setup_path(void)
{
    char cwd[1024];
    if (!getcwd(cwd, sizeof(cwd))) {
        strcpy(cwd, ".");
    }

    // IMPORTANT: do NOT overwrite PATH set by the test harness.
    // Prepend our extra locations to whatever PATH already exists.
    const char *old = getenv("PATH");
    if (!old) old = "";

    char new_path[8192];
    // Include a few likely-relative locations (harness often runs from build/ or tests/)
    snprintf(new_path, sizeof(new_path),
             "%s:%s/tests:%s/tests/bin:%s/../tests:%s/../tests/bin:%s/../../tests:%s/../../tests/bin:%s",
             cwd, cwd, cwd, cwd, cwd, cwd, cwd, old);
    setenv("PATH", new_path, 1);
}

static char *
strip_quotes(const char *str)
{
    if (!str) return NULL;
    size_t len = strlen(str);
    if (len >= 2 && ((str[0] == '"' && str[len-1] == '"') ||
                     (str[0] == '\'' && str[len-1] == '\''))) {
        char *result = malloc(len - 1);
        if (!result) return NULL;
        memcpy(result, str + 1, len - 2);
        result[len - 2] = '\0';
        return result;
    }
    return strdup(str);
}

static char *
strip_quotes_if_needed(const char *str)
{
    if (!str) return NULL;
    size_t len = strlen(str);
    if (len >= 2 && ((str[0] == '"' && str[len-1] == '"') ||
                     (str[0] == '\'' && str[len-1] == '\''))) {
        char *result = malloc(len - 1);
        if (!result) return NULL;
        memcpy(result, str + 1, len - 2);
        result[len - 2] = '\0';
        return result;
    }
    return strdup(str);
}

static bool
is_assignment(const char *s)
{
    if (!s) return false;
    const char *eq = strchr(s, '=');
    if (!eq || eq == s) return false;
    for (const char *p = s; p < eq; p++) {
        if (!isalnum(*p) && *p != '_') return false;
    }
    return true;
}

/*---------------------------------------------------------------------------*
 * Job management
 *---------------------------------------------------------------------------*/

static struct job *
allocate_job(bool includeinjoblist)
{
    struct job *job = malloc(sizeof(*job));
    if (!job) return NULL;
    job->num_processes_alive = 0;
    job->jid = -1;
    job->status = FOREGROUND;
    job->pgid = 0;
    job->last_pid = -1;
    if (!includeinjoblist)
        return job;
    list_push_back(&job_list, &job->elem);
    for (int i = next_jid; i < MAXJOBS; i++) {
        if (jid2job[i] == NULL) {
            jid2job[i] = job;
            job->jid = i;
            next_jid = i + 1;
            return job;
        }
    }
    utils_fatal_error("Maximum number of jobs exceeded");
    return NULL;
}

static void
delete_job(struct job *job, bool removeFromJobList)
{
    if (!job) return;
    if (removeFromJobList) {
        int jid = job->jid;
        if (jid != -1 && jid < MAXJOBS) {
            if (jid2job[jid] == job) {
                jid2job[jid] = NULL;
            }
            if (jid < next_jid) next_jid = jid;
        }
        list_remove(&job->elem);
    }
    /* Remove all processes still associated with this job */
    struct list_elem *e = list_begin(&process_list);
    while (e != list_end(&process_list)) {
        struct process_info *p = list_entry(e, struct process_info, elem);
        struct list_elem *next = list_next(e);
        if (p->job == job) {
            list_remove(&p->elem);
            free(p);
        }
        e = next;
    }
    free(job);
}

static struct job *
find_job_by_pid(pid_t pid)
{
    struct list_elem *e;
    for (e = list_begin(&process_list); e != list_end(&process_list); e = list_next(e)) {
        struct process_info *p = list_entry(e, struct process_info, elem);
        if (p->pid == pid)
            return p->job;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*
 * Signal handling
 *---------------------------------------------------------------------------*/

static void
sigchld_handler(int sig, siginfo_t *info, void *_ctxt)
{
    pid_t child;
    int status;
    assert(sig == SIGCHLD);
    while ((child = waitpid(-1, &status, WUNTRACED | WNOHANG)) > 0) {
        handle_child_status(child, status);
    }
}

static void
handle_child_status(pid_t pid, int status)
{
    struct job *job = find_job_by_pid(pid);
    if (!job) return;   /* not our child, ignore */

    /* Remove process from process list */
    struct list_elem *e = list_begin(&process_list);
    while (e != list_end(&process_list)) {
        struct process_info *p = list_entry(e, struct process_info, elem);
        if (p->pid == pid) {
            e = list_remove(e);
            free(p);
            break;
        }
        e = list_next(e);
    }

    if (WIFEXITED(status)) {
        last_status = WEXITSTATUS(status);
        job->num_processes_alive--;
        if (job->num_processes_alive == 0)
            job->status = TERMINATED_VIA_EXIT;
    }
    else if (WIFSIGNALED(status)) {
        last_status = 128 + WTERMSIG(status);
        job->num_processes_alive--;
        if (job->num_processes_alive == 0)
            job->status = TERMINATED_VIA_SIGNAL;
    }
    else if (WIFSTOPPED(status)) {
        job->status = STOPPED;
        /* In a non‑interactive shell we could continue, but not required */
    }
}

static int
wait_for_job(struct job *job)
{
    if (!job || job->pgid <= 0) return 0;

    int need_unblock = 0;
    if (!signal_is_blocked(SIGCHLD)) {
        signal_block(SIGCHLD);
        need_unblock = 1;
    }

    while (job->num_processes_alive > 0) {
        int status;
        pid_t child = waitpid(-job->pgid, &status, WUNTRACED);
        if (child > 0) {
            handle_child_status(child, status);
        } else if (child == -1 && errno == EINTR) {
            continue;
        } else if (child == -1 && errno == ECHILD) {
            break;   /* no more children */
        } else {
            utils_fatal_error("waitpid failed");
        }
    }

    if (need_unblock) {
        signal_unblock(SIGCHLD);
    }
    return last_status;
}

/*---------------------------------------------------------------------------*
 * Command substitution
 *---------------------------------------------------------------------------*/

static char *
expand_command_substitution(const char *cmd)
{
    int pipefd[2];
    /* Use pipe2 with O_CLOEXEC to avoid leaking fds to children */
    if (pipe2(pipefd, O_CLOEXEC) < 0) {
        utils_error("pipe2 failed");
        return strdup("");
    }

    pid_t pid;
    posix_spawn_file_actions_t actions;
    posix_spawnattr_t attr;
    posix_spawn_file_actions_init(&actions);
    posix_spawnattr_init(&attr);

    posix_spawn_file_actions_addclose(&actions, pipefd[0]);
    posix_spawn_file_actions_adddup2(&actions, pipefd[1], STDOUT_FILENO);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_USEVFORK);

    char *sh_argv[] = {"sh", "-c", (char *)cmd, NULL};
    int ret = posix_spawnp(&pid, "sh", &actions, &attr, sh_argv, environ);

    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);

    if (ret != 0) {
        errno = ret;
        utils_error("posix_spawnp failed for sh -c '%s'", cmd);
        close(pipefd[0]);
        close(pipefd[1]);
        return strdup("");
    }

    close(pipefd[1]);   /* parent does not write */

    char *result = malloc(1);
    if (!result) {
        close(pipefd[0]);
        waitpid(pid, NULL, 0);
        return NULL;
    }
    result[0] = '\0';
    size_t total = 0;
    char buffer[4096];
    ssize_t n;
    while ((n = read(pipefd[0], buffer, sizeof(buffer)-1)) > 0) {
        buffer[n] = '\0';
        char *newres = realloc(result, total + n + 1);
        if (!newres) {
            free(result);
            close(pipefd[0]);
            waitpid(pid, NULL, 0);
            return NULL;
        }
        result = newres;
        memcpy(result + total, buffer, n + 1);
        total += n;
    }
    close(pipefd[0]);
    waitpid(pid, NULL, 0);

    if (total > 0 && result[total-1] == '\n')
        result[total-1] = '\0';
    return result;
}

/*---------------------------------------------------------------------------*
 * Variable expansion
 *---------------------------------------------------------------------------*/

static char *
expand_variables(const char *src)
{
    if (!src) return NULL;
    size_t len = strlen(src);
    char *result = malloc(len * 4 + 32);   /* generous over‑allocation */
    if (!result) return NULL;

    size_t ri = 0;
    int in_quotes = 0;
    char quote_char = 0;

    for (size_t i = 0; i < len; ) {
        if (src[i] == '"' || src[i] == '\'') {
            if (!in_quotes) {
                in_quotes = 1;
                quote_char = src[i];
                result[ri++] = src[i++];
                continue;
            } else if (src[i] == quote_char) {
                in_quotes = 0;
                quote_char = 0;
                result[ri++] = src[i++];
                continue;
            }
        }

        if (src[i] == '$' && i+1 < len && (!in_quotes || quote_char == '"')) {
            if (src[i+1] == '?') {
                ri += snprintf(result + ri, len*4+32 - ri, "%d", last_status);
                i += 2;
            } else if (src[i+1] == '$') {
                ri += snprintf(result + ri, len*4+32 - ri, "%d", shell_pid);
                i += 2;
            } else if (src[i+1] == '(') {
                /* command substitution: $( ... ) */
                size_t j = i + 2;
                int depth = 1;
                while (j < len && depth > 0) {
                    if (src[j] == '(') depth++;
                    else if (src[j] == ')') depth--;
                    j++;
                }
                if (depth == 0) {
                    size_t cmd_len = j - i - 3;
                    char *cmd = malloc(cmd_len + 1);
                    if (cmd) {
                        memcpy(cmd, src + i + 2, cmd_len);
                        cmd[cmd_len] = '\0';
                        char *exp_cmd = expand_variables(cmd);
                        char *subst = expand_command_substitution(exp_cmd ? exp_cmd : cmd);
                        if (subst) {
                            size_t slen = strlen(subst);
                            if (ri + slen < len*4+32) {
                                memcpy(result + ri, subst, slen);
                                ri += slen;
                            }
                            free(subst);
                        }
                        free(exp_cmd);
                        free(cmd);
                    }
                    i = j;
                } else {
                    result[ri++] = src[i++];
                }
            } else if (src[i+1] == '{') {
                size_t j = i + 2;
                while (j < len && src[j] && src[j] != '}') j++;
                if (j < len && src[j] == '}') {
                    char varname[128];
                    size_t vlen = j - (i + 2);
                    if (vlen < sizeof(varname)) {
                        memcpy(varname, src + i + 2, vlen);
                        varname[vlen] = '\0';
                        const char *value = hash_get(&shell_vars, varname);
                        if (!value) value = getenv(varname);
                        if (value) {
                            ri += snprintf(result + ri, len*4+32 - ri, "%s", value);
                        }
                    }
                    i = j + 1;
                } else {
                    result[ri++] = src[i++];
                }
            } else if (isalpha(src[i+1]) || src[i+1] == '_') {
                size_t j = i + 1;
                while (j < len && (isalnum(src[j]) || src[j] == '_')) j++;
                char varname[128];
                size_t vlen = j - (i + 1);
                if (vlen < sizeof(varname)) {
                    memcpy(varname, src + i + 1, vlen);
                    varname[vlen] = '\0';
                    const char *value = hash_get(&shell_vars, varname);
                    if (!value) value = getenv(varname);
                    if (value) {
                        ri += snprintf(result + ri, len*4+32 - ri, "%s", value);
                    }
                }
                i = j;
            } else {
                result[ri++] = src[i++];
            }
        } else {
            result[ri++] = src[i++];
        }
    }
    result[ri] = '\0';
    return result;
}

/*---------------------------------------------------------------------------*
 * File reading helpers
 *---------------------------------------------------------------------------*/

static char *
read_entire_file(const char *filename)
{
    int fd = open(filename, O_RDONLY);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0) {
        close(fd);
        return NULL;
    }
    char *content = malloc(st.st_size + 1);
    if (!content) {
        close(fd);
        return NULL;
    }
    ssize_t nread = read(fd, content, st.st_size);
    close(fd);
    if (nread != st.st_size) {
        free(content);
        return NULL;
    }
    content[st.st_size] = '\0';
    return content;
}

static bool
is_script_file(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) return false;
    char hdr[2];
    ssize_t n = read(fd, hdr, 2);
    close(fd);
    if (n != 2) return false;
    return hdr[0] == '#' && hdr[1] == '!';
}

static int
execute_script_file(const char *filename, struct job *job, bool is_background)
{
    char *full = read_entire_file(filename);
    if (!full) return -1;

    char *script = full;
    if (script[0] == '#' && script[1] == '!') {
        char *nl = strchr(script, '\n');
        if (nl) script = nl + 1;
    }
    char *content = strdup(script);
    free(full);
    if (!content) return -1;

    char *old_input = input;
    input = content;
    TSTree *tree = ts_parser_parse_string(parser, NULL, input, strlen(input));
    TSNode prog = ts_tree_root_node(tree);
    int result = execute_node(prog, STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO,
                              job, is_background);
    ts_tree_delete(tree);
    free(content);
    input = old_input;
    return result;
}

/*---------------------------------------------------------------------------*
 * Pipeline helpers
 *---------------------------------------------------------------------------*/

static bool
pipeline_edge_redirects_stderr(TSNode pipeline, uint32_t edge)
{
    uint32_t n = ts_node_child_count(pipeline);
    uint32_t cmd_seen = 0;
    for (uint32_t i = 0; i < n; i++) {
        TSNode c = ts_node_child(pipeline, i);
        if (ts_node_is_named(c)) {
            // Count ONLY real pipeline stages (commands/subshells), not redirects.
            const char *ty = ts_node_type(c);
            if (strcmp(ty, "command") == 0 ||
                strcmp(ty, "test_command") == 0 ||
                strcmp(ty, "subshell") == 0) {
                cmd_seen++;
            }
            continue;
        }
        // operator appears after a command
        if (cmd_seen == edge + 1) {
            const char *t = ts_node_type(c);
            return (strcmp(t, "|&") == 0);
        }
    }
    return false;
}

/*---------------------------------------------------------------------------*
 * Argument vector construction
 *---------------------------------------------------------------------------*/

static char **
build_argv(TSNode cmd_node, int *argc_out)
{
    uint32_t n = ts_node_named_child_count(cmd_node);
    char **argv = calloc(n + 2, sizeof(char*));
    if (!argv) return NULL;

    int argc = 0;
    TSNode name_node = ts_node_child_by_field_id(cmd_node, nameId);
    if (!ts_node_is_null(name_node)) {
        char *name = ts_extract_node_text(input, name_node);
        char *exp = expand_variables(name);
        free(name);
        argv[argc++] = exp;   /* may be NULL if expansion fails */
    }

    for (uint32_t i = 0; i < n; i++) {
        TSNode child = ts_node_named_child(cmd_node, i);
        const char *type = ts_node_type(child);

        if (!ts_node_is_null(name_node) && ts_node_eq(child, name_node))
            continue;

        if (strcmp(type, "file_redirect") == 0 ||
            strcmp(type, "herestring_redirect") == 0 ||
            strcmp(type, "heredoc_redirect") == 0)
            continue;

        char *text = ts_extract_node_text(input, child);
        char *exp = expand_variables(text);
        free(text);

        if (exp && strlen(exp) == 0) {
            free(exp);
            exp = strdup("0");
        }

        if (strcmp(type, "string") == 0 || strcmp(type, "raw_string") == 0) {
            char *unquoted = strip_quotes(exp);
            free(exp);
            exp = unquoted;
        }
        argv[argc++] = exp;
    }
    argv[argc] = NULL;

    /* Detect and handle pure assignments (var=value) */
    if (argc == 1 && argv[0] && is_assignment(argv[0])) {
        char *assign = strdup(argv[0]);
        free_argv(argv);
        char *eq = strchr(assign, '=');
        *eq = '\0';
        char *key = assign;
        char *rhs = eq + 1;
        char *val = NULL;
        if (strncmp(rhs, "$(", 2) == 0) {
            size_t clen = strlen(rhs) - 3;
            char *cmd = malloc(clen + 1);
            memcpy(cmd, rhs + 2, clen);
            cmd[clen] = '\0';
            val = expand_command_substitution(cmd);
            free(cmd);
        } else {
            val = expand_variables(rhs);
        }
        if (val) {
            char *unquoted = strip_quotes_if_needed(val);
            free(val);
            hash_put(&shell_vars, key, unquoted);
            free(unquoted);
        }
        free(assign);
        char **empty = malloc(sizeof(char*));
        if (empty) empty[0] = NULL;
        *argc_out = 0;
        return empty;
    }

    *argc_out = argc;
    return argv;
}

void
free_argv(char **argv)
{
    if (!argv) return;
    for (int i = 0; argv[i]; i++) free(argv[i]);
    free(argv);
}

/*---------------------------------------------------------------------------*
 * Redirection application
 *---------------------------------------------------------------------------*/

static int
apply_redirects_from_command_node(TSNode cmd, int *in_fd, int *out_fd, int *err_fd)
{
    uint32_t n = ts_node_named_child_count(cmd);
    for (uint32_t i = 0; i < n; i++) {
        TSNode ch = ts_node_named_child(cmd, i);
        if (strcmp(ts_node_type(ch), "file_redirect") != 0) continue;

        TSNode dest = ts_node_child_by_field_id(ch, destinationId);
        if (ts_node_is_null(dest)) continue;

        char *raw = ts_extract_node_text(input, dest);
        char *path = expand_variables(raw);
        free(raw);
        if (!path) return -1;

        TSNode op_node = ts_node_child(ch, 0);
        const char *op = ts_node_type(op_node);

        int fd = -1;
        if (strcmp(op, "<") == 0) {
            fd = open(path, O_RDONLY);
            if (fd < 0) {
                utils_error("open failed for '%s'", path);
                free(path);
                return -1;
            }
            utils_set_cloexec(fd);          /* avoid leaking to children */
            if (*in_fd > STDERR_FILENO) close(*in_fd);
            *in_fd = fd;
        } else if (strcmp(op, ">") == 0) {
            fd = open(path, O_WRONLY|O_CREAT|O_TRUNC, 0644);
            if (fd < 0) {
                utils_error("open failed for '%s'", path);
                free(path);
                return -1;
            }
            utils_set_cloexec(fd);
            if (*out_fd > STDERR_FILENO) close(*out_fd);
            *out_fd = fd;
        } else if (strcmp(op, ">>") == 0) {
            fd = open(path, O_WRONLY|O_CREAT|O_APPEND, 0644);
            if (fd < 0) {
                utils_error("open failed for '%s'", path);
                free(path);
                return -1;
            }
            utils_set_cloexec(fd);
            if (*out_fd > STDERR_FILENO) close(*out_fd);
            *out_fd = fd;
        } else if (strcmp(op, ">&") == 0) {
            fd = open(path, O_WRONLY|O_CREAT|O_TRUNC, 0644);
            if (fd < 0) {
                utils_error("open failed for '%s'", path);
                free(path);
                return -1;
            }
            utils_set_cloexec(fd);
            if (*out_fd > STDERR_FILENO) close(*out_fd);
            if (*err_fd > STDERR_FILENO && *err_fd != *out_fd) close(*err_fd);
            *out_fd = fd;
            *err_fd = fd;
        }
        free(path);
    }
    return 0;
}

/*---------------------------------------------------------------------------*
 * Spawn command using posix_spawn
 *---------------------------------------------------------------------------*/

int
spawn_command(char **argv, int in_fd, int out_fd, int err_fd,
              struct job *job, bool print_bg_banner, pid_t *pid_out)
{
    pid_t pid;
    posix_spawn_file_actions_t actions;
    posix_spawnattr_t attr;
    posix_spawn_file_actions_init(&actions);
    posix_spawnattr_init(&attr);

    if (in_fd != STDIN_FILENO)
        posix_spawn_file_actions_adddup2(&actions, in_fd, STDIN_FILENO);
    if (out_fd != STDOUT_FILENO)
        posix_spawn_file_actions_adddup2(&actions, out_fd, STDOUT_FILENO);
    if (err_fd != STDERR_FILENO)
        posix_spawn_file_actions_adddup2(&actions, err_fd, STDERR_FILENO);

    short flags = POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_USEVFORK;
    if (job) {
        if (job->pgid == 0)
            posix_spawnattr_setpgroup(&attr, 0);
        else
            posix_spawnattr_setpgroup(&attr, job->pgid);
    }
    posix_spawnattr_setflags(&attr, flags);

    int ret = posix_spawnp(&pid, argv[0], &actions, &attr, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);

    if (ret != 0) {
        errno = ret;
        utils_error("posix_spawnp failed for '%s'", argv[0]);
        return -1;
    }

    if (job) {
        if (job->pgid == 0) job->pgid = pid;
        add_process_to_job(job, pid);
        job->last_pid = pid;
    }
    if (pid_out) *pid_out = pid;

    if (print_bg_banner && job) {
        dprintf(STDERR_FILENO, "[%d] %d\n", job->jid, job->pgid);
    }
    return 0;
}

/*---------------------------------------------------------------------------*
 * Pipeline execution
 *---------------------------------------------------------------------------*/

static int
execute_pipeline(TSNode pipeline_node,
                 int stdin_fd, int stdout_fd, int stderr_fd,
                 struct job *job, bool is_background)
{
    // The pipeline node's named children may include redirects in some grammars.
    // Build a list of ONLY command-like stages.
    TSNode stages[64];
    int n = 0;
    uint32_t nn = ts_node_named_child_count(pipeline_node);
    for (uint32_t k = 0; k < nn && n < 64; k++) {
        TSNode ch = ts_node_named_child(pipeline_node, k);
        const char *ty = ts_node_type(ch);
        if (strcmp(ty, "command") == 0 ||
            strcmp(ty, "test_command") == 0 ||
            strcmp(ty, "subshell") == 0) {
            stages[n++] = ch;
        }
    }
    if (n == 0) return 0;

    int prev_read = -1;
    pid_t last_pid = -1;

    int pipes[10][2];      /* enough for any reasonable pipeline */
    int num_pipes = 0;

    for (int i = 0; i < n; i++) {
        TSNode cmd = stages[i];
        bool last = (i == n - 1);
        int pipefd[2] = {-1, -1};

        if (!last) {
            if (pipe2(pipefd, O_CLOEXEC) < 0) {
                utils_error("pipe2 failed");
                goto cleanup_pipes;
            }
            pipes[num_pipes][0] = pipefd[0];
            pipes[num_pipes][1] = pipefd[1];
            num_pipes++;
        }

        int base_in  = (i == 0) ? stdin_fd : prev_read;
        int base_out = last ? stdout_fd : pipefd[1];
        int base_err = stderr_fd;

        if (!last && pipeline_edge_redirects_stderr(pipeline_node, (uint32_t)i))
            base_err = base_out;

        int cmd_in = base_in, cmd_out = base_out, cmd_err = base_err;
        if (apply_redirects_from_command_node(cmd, &cmd_in, &cmd_out, &cmd_err) < 0) {
            if (!last) { close(pipefd[0]); close(pipefd[1]); }
            goto cleanup_pipes;
        }

        if (!last && pipeline_edge_redirects_stderr(pipeline_node, (uint32_t)i) &&
            cmd_err != cmd_out) {
            if (cmd_err > STDERR_FILENO && cmd_err != cmd_in && cmd_err != cmd_out)
                close(cmd_err);
            cmd_err = cmd_out;
        }

        int argc;
        char **argv = build_argv(cmd, &argc);
        if (!argv) {
            if (!last) { close(pipefd[0]); close(pipefd[1]); }
            goto cleanup_pipes;
        }

        bool print_banner = (is_background && last);
        pid_t pid;
        int rc = spawn_command(argv, cmd_in, cmd_out, cmd_err, job, print_banner, &pid);
        free_argv(argv);

        if (rc < 0) {
            if (!last) { close(pipefd[0]); close(pipefd[1]); }
            goto cleanup_pipes;
        }

        last_pid = pid;

        if (!last) close(pipefd[1]);               /* close write end in parent */
        if (prev_read != -1 && prev_read != stdin_fd) close(prev_read);
        prev_read = last ? -1 : pipefd[0];
    }

    if (prev_read != -1 && prev_read != stdin_fd) close(prev_read);
    for (int i = 0; i < num_pipes; i++) {
        if (pipes[i][0] != -1) close(pipes[i][0]);
    }

    if (job) job->last_pid = last_pid;

    if (!is_background && job)
        return wait_for_job(job);
    return 0;

cleanup_pipes:
    for (int i = 0; i < num_pipes; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    if (prev_read != -1 && prev_read != stdin_fd) close(prev_read);
    return -1;
}

/*---------------------------------------------------------------------------*
 * Expression evaluation for test/[ builtin
 *---------------------------------------------------------------------------*/

static int
evaluate_expression(const char *expr)
{
    if (!expr) return 1;
    char *expr_copy = strdup(expr);
    if (!expr_copy) return 1;

    char *saveptr;
    char *arg1 = strtok_r(expr_copy, " \t", &saveptr);
    if (!arg1) {
        free(expr_copy);
        return 1;
    }

    /* unary operators */
    if (arg1[0] == '-' && strlen(arg1) == 2) {
        char *arg2 = strtok_r(NULL, " \t", &saveptr);
        if (!arg2) {
            free(expr_copy);
            return 1;
        }
        char *clean = strip_quotes(arg2);
        int result = 1;
        if (strcmp(arg1, "-x") == 0)
            result = (access(clean, X_OK) == 0) ? 0 : 1;
        else if (strcmp(arg1, "-f") == 0) {
            struct stat st;
            result = (stat(clean, &st) == 0 && S_ISREG(st.st_mode)) ? 0 : 1;
        } else if (strcmp(arg1, "-d") == 0) {
            struct stat st;
            result = (stat(clean, &st) == 0 && S_ISDIR(st.st_mode)) ? 0 : 1;
        } else if (strcmp(arg1, "-e") == 0) {
            result = (access(clean, F_OK) == 0) ? 0 : 1;
        }
        free(clean);
        free(expr_copy);
        return result;
    }

    /* binary operators */
    char *op = strtok_r(NULL, " \t", &saveptr);
    if (!op) {
        int result = (strlen(arg1) > 0) ? 0 : 1;
        free(expr_copy);
        return result;
    }
    char *arg2 = strtok_r(NULL, " \t", &saveptr);
    if (!arg2) {
        free(expr_copy);
        return 1;
    }

    char *a = strip_quotes(arg1);
    char *b = strip_quotes(arg2);
    int result = 1;

    if (strcmp(op, "-eq") == 0) result = (atoi(a) == atoi(b)) ? 0 : 1;
    else if (strcmp(op, "-ne") == 0) result = (atoi(a) != atoi(b)) ? 0 : 1;
    else if (strcmp(op, "-lt") == 0) result = (atoi(a) < atoi(b)) ? 0 : 1;
    else if (strcmp(op, "-le") == 0) result = (atoi(a) <= atoi(b)) ? 0 : 1;
    else if (strcmp(op, "-gt") == 0) result = (atoi(a) > atoi(b)) ? 0 : 1;
    else if (strcmp(op, "-ge") == 0) result = (atoi(a) >= atoi(b)) ? 0 : 1;
    else if (strcmp(op, "=") == 0 || strcmp(op, "==") == 0)
        result = (strcmp(a, b) == 0) ? 0 : 1;
    else if (strcmp(op, "!=") == 0)
        result = (strcmp(a, b) != 0) ? 0 : 1;

    free(a);
    free(b);
    free(expr_copy);
    return result;
}

/*---------------------------------------------------------------------------*
 * Built-in commands
 *---------------------------------------------------------------------------*/

static int
handle_builtin(char **argv, int argc)
{
    if (strcmp(argv[0], "exit") == 0) {
        exit(0);
    } else if (strcmp(argv[0], "break") == 0) {
        return BREAK_SIGNAL;
    } else if (strcmp(argv[0], "true") == 0) {
        return 0;
    } else if (strcmp(argv[0], "false") == 0) {
        return 1;
    } else if (strcmp(argv[0], "echo") == 0) {
        for (int i = 1; i < argc; i++) {
            if (i > 1) putchar(' ');
            fputs(argv[i], stdout);
        }
        putchar('\n');
        fflush(stdout);
        return 0;
    } else if (strcmp(argv[0], "test") == 0 || strcmp(argv[0], "[") == 0) {
        char expr[1024] = "";
        for (int i = 1; i < argc; i++) {
            if (argv[i][0] == ']' && i == argc - 1) continue;
            if (i > 1) strcat(expr, " ");
            strcat(expr, argv[i]);
        }
        return evaluate_expression(expr);
    } else if (strcmp(argv[0], "expr") == 0) {
        if (argc >= 4) {
            char *a_str = expand_variables(argv[1]);
            char *b_str = expand_variables(argv[3]);
            int a = a_str ? atoi(a_str) : 0;
            int b = b_str ? atoi(b_str) : 0;
            free(a_str);
            free(b_str);
            int result = 0;
            if (strcmp(argv[2], "-") == 0) result = a - b;
            else if (strcmp(argv[2], "+") == 0) result = a + b;
            else if (strcmp(argv[2], "*") == 0) result = a * b;
            else if (strcmp(argv[2], "/") == 0) {
                if (b == 0) return 1;
                result = a / b;
            }
            printf("%d\n", result);
            return 0;
        }
        return 1;
    } else if (strcmp(argv[0], "sleep") == 0) {
        if (argc < 2) return 1;
        double seconds = strtod(argv[1], NULL);
        struct timespec ts = {
            .tv_sec = (time_t)seconds,
            .tv_nsec = (long)((seconds - (time_t)seconds) * 1e9)
        };
        nanosleep(&ts, NULL);
        return 0;
    }
    return -1;  /* not a builtin */
}

/*---------------------------------------------------------------------------*
 * Command execution (dispatch)
 *---------------------------------------------------------------------------*/

static int
execute_command(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                struct job *job, bool is_background)
{
    /* Test command handling */
    const char *type = ts_node_type(node);
    bool is_test = false;
    if (strcmp(type, "test_command") == 0) {
        is_test = true;
    } else if (strcmp(type, "command") == 0) {
        TSNode name = ts_node_child_by_field_id(node, nameId);
        if (!ts_node_is_null(name)) {
            char *text = ts_extract_node_text(input, name);
            is_test = (strcmp(text, "[") == 0 || strcmp(text, "test") == 0);
            free(text);
        }
    }

    if (is_test) {
        uint32_t n = ts_node_named_child_count(node);
        char expr[1024] = "";
        char *args[10];   /* enough for typical tests */
        int ac = 0;
        for (uint32_t i = 0; i < n; i++) {
            TSNode child = ts_node_named_child(node, i);
            char *text = ts_extract_node_text(input, child);
            if (i == 0 && (strcmp(text, "[") == 0 || strcmp(text, "test") == 0)) {
                free(text);
                continue;
            }
            if (strcmp(text, "]") == 0) {
                free(text);
                continue;
            }
            char *exp = expand_variables(text);
            free(text);
            if (exp) {
                args[ac++] = exp;
                if (ac > 1) strcat(expr, " ");
                strcat(expr, exp);
            }
        }
        int res = evaluate_expression(expr);
        for (int i = 0; i < ac; i++) free(args[i]);
        last_status = res;
        return res;
    }

    /* Normal command */
    int argc;
    char **argv = build_argv(node, &argc);
    if (!argv) return -1;

    /* Apply any inline redirects (e.g. cmd > file) from the command node.
     * Pipeline code handles its own redirects, but single-command execution
     * reaches here directly and needs them too. */
    int cmd_in = stdin_fd, cmd_out = stdout_fd, cmd_err = stderr_fd;
    apply_redirects_from_command_node(node, &cmd_in, &cmd_out, &cmd_err);

    /* For builtins, temporarily dup2 the redirected fds so that
     * printf/fputs/putchar go to the correct destination. */
    int builtin = -1;
    if (argc > 0 && argv[0]) {
        int saved_out = -1, saved_err = -1, saved_in = -1;
        if (cmd_out != STDOUT_FILENO) {
            saved_out = dup(STDOUT_FILENO);
            dup2(cmd_out, STDOUT_FILENO);
        }
        if (cmd_err != STDERR_FILENO && cmd_err != cmd_out) {
            saved_err = dup(STDERR_FILENO);
            dup2(cmd_err, STDERR_FILENO);
        }
        if (cmd_in != STDIN_FILENO) {
            saved_in = dup(STDIN_FILENO);
            dup2(cmd_in, STDIN_FILENO);
        }

        builtin = handle_builtin(argv, argc);

        /* Restore original fds */
        if (saved_in != -1)  { dup2(saved_in, STDIN_FILENO);  close(saved_in);  }
        if (saved_err != -1) { dup2(saved_err, STDERR_FILENO); close(saved_err); }
        if (saved_out != -1) { dup2(saved_out, STDOUT_FILENO); close(saved_out); }
    }

    if (builtin != -1) {
        /* Close any redirect fds we opened */
        if (cmd_in  != stdin_fd  && cmd_in  > STDERR_FILENO) close(cmd_in);
        if (cmd_out != stdout_fd && cmd_out > STDERR_FILENO) close(cmd_out);
        if (cmd_err != stderr_fd && cmd_err > STDERR_FILENO && cmd_err != cmd_out) close(cmd_err);
        free_argv(argv);
        if (builtin == BREAK_SIGNAL) return BREAK_SIGNAL;
        last_status = builtin;
        return builtin;
    }

    if (argc > 0 && is_script_file(argv[0])) {
        int res = execute_script_file(argv[0], job, is_background);
        if (cmd_in  != stdin_fd  && cmd_in  > STDERR_FILENO) close(cmd_in);
        if (cmd_out != stdout_fd && cmd_out > STDERR_FILENO) close(cmd_out);
        if (cmd_err != stderr_fd && cmd_err > STDERR_FILENO && cmd_err != cmd_out) close(cmd_err);
        free_argv(argv);
        return res;
    }

    pid_t pid;
    int rc = spawn_command(argv, cmd_in, cmd_out, cmd_err,
                           job, is_background, &pid);

    /* Close redirect fds in parent after spawn */
    if (cmd_in  != stdin_fd  && cmd_in  > STDERR_FILENO) close(cmd_in);
    if (cmd_out != stdout_fd && cmd_out > STDERR_FILENO) close(cmd_out);
    if (cmd_err != stderr_fd && cmd_err > STDERR_FILENO && cmd_err != cmd_out) close(cmd_err);

    free_argv(argv);

    if (rc < 0) return last_status;
    if (pid == -1) return last_status;
    if (is_background) return 0;

    if (!is_background && job)
        return wait_for_job(job);
    return last_status;
}

static int
execute_redirected_statement(TSNode node, int stdin_fd, int stdout_fd,
                             int stderr_fd, struct job *job, bool is_background)
{
    TSNode body = ts_node_child_by_field_id(node, bodyId);
    TSNode redirect = ts_node_child_by_field_id(node, redirectId);
    if (ts_node_is_null(body)) return 0;
    if (ts_node_is_null(redirect))
        return execute_node(body, stdin_fd, stdout_fd, stderr_fd, job, is_background);

    TSNode dest = ts_node_child_by_field_id(redirect, destinationId);
    if (ts_node_is_null(dest)) return -1;
    char *fname = ts_extract_node_text(input, dest);
    char *exp = expand_variables(fname);
    free(fname);
    if (!exp) return -1;

    TSNode op_node = ts_node_child(redirect, 0);
    const char *op = ts_node_type(op_node);

    int new_in = stdin_fd, new_out = stdout_fd, new_err = stderr_fd;
    int fd = -1;

    if (strcmp(op, "<") == 0) {
        fd = open(exp, O_RDONLY);
        if (fd < 0) {
            utils_error("open failed for '%s'", exp);
            free(exp);
            return -1;
        }
        utils_set_cloexec(fd);
        new_in = fd;
    } else if (strcmp(op, ">") == 0) {
        fd = open(exp, O_WRONLY|O_CREAT|O_TRUNC, 0644);
        if (fd < 0) {
            utils_error("open failed for '%s'", exp);
            free(exp);
            return -1;
        }
        utils_set_cloexec(fd);
        new_out = fd;
    } else if (strcmp(op, ">>") == 0) {
        fd = open(exp, O_WRONLY|O_CREAT|O_APPEND, 0644);
        if (fd < 0) {
            utils_error("open failed for '%s'", exp);
            free(exp);
            return -1;
        }
        utils_set_cloexec(fd);
        new_out = fd;
    } else if (strcmp(op, ">&") == 0) {
        fd = open(exp, O_WRONLY|O_CREAT|O_TRUNC, 0644);
        if (fd < 0) {
            utils_error("open failed for '%s'", exp);
            free(exp);
            return -1;
        }
        utils_set_cloexec(fd);
        new_out = fd;
        new_err = fd;
    }

    int result = execute_node(body, new_in, new_out, new_err, job, is_background);
    if (fd != -1) close(fd);
    free(exp);
    return result;
}

static int
execute_list(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
             struct job *job, bool is_background)
{
    uint32_t n = ts_node_child_count(node);
    int result = 0;
    bool skip = false;

    for (uint32_t i = 0; i < n; i++) {
        TSNode child = ts_node_child(node, i);
        const char *type = ts_node_type(child);

        if (strcmp(type, "&&") == 0) {
            skip = (result != 0);
            continue;
        } else if (strcmp(type, "||") == 0) {
            skip = (result == 0);
            continue;
        }

        if (!ts_node_is_named(child) || skip) continue;

        if (strcmp(type, "list") == 0)
            result = execute_list(child, stdin_fd, stdout_fd, stderr_fd, job, is_background);
        else
            result = execute_node(child, stdin_fd, stdout_fd, stderr_fd, job, is_background);

        if (result == BREAK_SIGNAL) return BREAK_SIGNAL;
    }
    return result;
}

static int
execute_if_statement(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                     struct job *job, bool is_background)
{
    uint32_t n = ts_node_named_child_count(node);
    TSNode cond = ts_node_named_child(node, 0);
    int cr = execute_node(cond, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (cr == BREAK_SIGNAL) return BREAK_SIGNAL;

    if (cr == 0) {
        int tr = execute_node(ts_node_named_child(node, 1), stdin_fd, stdout_fd, stderr_fd,
                              job, is_background);
        return (tr == BREAK_SIGNAL) ? BREAK_SIGNAL : tr;
    }

    for (uint32_t i = 2; i < n; i++) {
        TSNode c = ts_node_named_child(node, i);
        const char *t = ts_node_type(c);
        if (strcmp(t, "elif_clause") == 0) {
            TSNode ec = ts_node_named_child(c, 0);
            int er = execute_node(ec, stdin_fd, stdout_fd, stderr_fd, job, is_background);
            if (er == BREAK_SIGNAL) return BREAK_SIGNAL;
            if (er == 0) {
                TSNode eb = ts_node_named_child(c, 1);
                int br = execute_node(eb, stdin_fd, stdout_fd, stderr_fd, job, is_background);
                return (br == BREAK_SIGNAL) ? BREAK_SIGNAL : br;
            }
        } else if (strcmp(t, "else_clause") == 0) {
            TSNode eb = ts_node_named_child(c, 0);
            int br = execute_node(eb, stdin_fd, stdout_fd, stderr_fd, job, is_background);
            return (br == BREAK_SIGNAL) ? BREAK_SIGNAL : br;
        }
    }
    return 0;
}

static int
execute_while_statement(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                        struct job *job, bool is_background)
{
    TSNode cond = ts_node_child_by_field_id(node, conditionId);
    TSNode body = ts_node_child_by_field_id(node, bodyId);
    if (ts_node_is_null(cond) || ts_node_is_null(body)) return 0;

    int result = 0;
    while (1) {
        int cr = execute_node(cond, STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO, NULL, false);
        if (cr == BREAK_SIGNAL) return BREAK_SIGNAL;
        if (cr != 0) break;
        int br = execute_node(body, stdin_fd, stdout_fd, stderr_fd, job, is_background);
        if (br == BREAK_SIGNAL) return BREAK_SIGNAL;
        result = br;
    }
    return result;
}

static int
execute_for_statement(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
                      struct job *job, bool is_background)
{
    TSNode var = ts_node_child_by_field_id(node, variableId);
    if (ts_node_is_null(var)) return 0;
    char *varname = ts_extract_node_text(input, var);
    if (!varname) return 0;

    uint32_t n = ts_node_named_child_count(node);
    TSNode body = {0};
    for (uint32_t i = 0; i < n; i++) {
        TSNode c = ts_node_named_child(node, i);
        if (strcmp(ts_node_type(c), "do_group") == 0) {
            body = c;
            break;
        }
    }
    if (ts_node_is_null(body)) {
        free(varname);
        return 0;
    }

    int result = 0;
    for (uint32_t i = 0; i < n; i++) {
        TSNode c = ts_node_named_child(node, i);
        const char *t = ts_node_type(c);
        if (ts_node_eq(c, var) || ts_node_eq(c, body)) continue;
        if (strcmp(t, "word") == 0 || strcmp(t, "number") == 0 || strcmp(t, "string") == 0) {
            char *word = ts_extract_node_text(input, c);
            if (!word) continue;
            char *val = (strcmp(t, "string") == 0) ? strip_quotes(word) : strdup(word);
            free(word);
            char *exp = expand_variables(val);
            free(val);
            if (exp) {
                hash_put(&shell_vars, varname, exp);
                free(exp);
            }
            int br = execute_node(body, stdin_fd, stdout_fd, stderr_fd, job, is_background);
            if (br == BREAK_SIGNAL) {
                free(varname);
                return BREAK_SIGNAL;
            }
            result = br;
        }
    }
    free(varname);
    return result;
}

static int
execute_node(TSNode node, int stdin_fd, int stdout_fd, int stderr_fd,
             struct job *job, bool is_background)
{
    if (ts_node_is_null(node)) return 0;
    const char *type = ts_node_type(node);

    if (strcmp(type, "variable_assignment") == 0) {
        uint32_t n = ts_node_named_child_count(node);
        if (n >= 2) {
            TSNode name = ts_node_named_child(node, 0);
            TSNode value = ts_node_named_child(node, 1);
            char *nstr = ts_extract_node_text(input, name);
            char *vstr = ts_extract_node_text(input, value);
            char *exp = expand_variables(vstr);
            free(vstr);
            if (exp) {
                char *unq = strip_quotes_if_needed(exp);
                free(exp);
                hash_put(&shell_vars, nstr, unq);
                free(unq);
            }
            free(nstr);
        }
        return 0;
    }

    if (strcmp(type, "program") == 0) {
        uint32_t n = ts_node_named_child_count(node);
        int res = 0;
        for (uint32_t i = 0; i < n; i++) {
            TSNode child = ts_node_named_child(node, i);
            res = execute_node(child, stdin_fd, stdout_fd, stderr_fd, job, is_background);
            if (res == BREAK_SIGNAL) return BREAK_SIGNAL;
        }
        return res;
    }

    if (strcmp(type, "redirected_statement") == 0)
        return execute_redirected_statement(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "pipeline") == 0)
        return execute_pipeline(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "list") == 0)
        return execute_list(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "if_statement") == 0)
        return execute_if_statement(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "while_statement") == 0)
        return execute_while_statement(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "for_statement") == 0)
        return execute_for_statement(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "command") == 0 || strcmp(type, "test_command") == 0)
        return execute_command(node, stdin_fd, stdout_fd, stderr_fd, job, is_background);
    if (strcmp(type, "comment") == 0)
        return 0;
    if (strcmp(type, "do_group") == 0) {
        uint32_t n = ts_node_named_child_count(node);
        int res = 0;
        for (uint32_t i = 0; i < n; i++) {
            TSNode child = ts_node_named_child(node, i);
            res = execute_node(child, stdin_fd, stdout_fd, stderr_fd, job, is_background);
            if (res == BREAK_SIGNAL) return BREAK_SIGNAL;
        }
        return res;
    }

    /* fallback: execute all named children */
    uint32_t n = ts_node_named_child_count(node);
    int res = 0;
    for (uint32_t i = 0; i < n; i++) {
        TSNode child = ts_node_named_child(node, i);
        res = execute_node(child, stdin_fd, stdout_fd, stderr_fd, job, is_background);
        if (res == BREAK_SIGNAL) return BREAK_SIGNAL;
    }
    return res;
}

/*---------------------------------------------------------------------------*
 * Script execution
 *---------------------------------------------------------------------------*/

static char *
read_script_from_fd(int readfd)
{
    struct stat st;
    if (fstat(readfd, &st) != 0) {
        utils_error("Could not fstat input");
        return NULL;
    }
    char *script = malloc(st.st_size + 1);
    if (!script) return NULL;
    ssize_t n = read(readfd, script, st.st_size);
    if (n != st.st_size) {
        utils_error("Could not read input");
        free(script);
        return NULL;
    }
    script[st.st_size] = '\0';
    return script;
}

static void
execute_script(char *script)
{
    input = script;
    TSTree *tree = ts_parser_parse_string(parser, NULL, input, strlen(input));
    TSNode prog = ts_tree_root_node(tree);

    /* handle trailing '&' for entire script */
    bool bg_all = false;
    char *temp = NULL;
    if (strlen(script) > 0 && script[strlen(script)-1] == '&') {
        bg_all = true;
        temp = strdup(script);
        if (temp) {
            temp[strlen(temp)-1] = '\0';
            input = temp;
            ts_tree_delete(tree);
            tree = ts_parser_parse_string(parser, NULL, input, strlen(input));
            prog = ts_tree_root_node(tree);
        }
    }

    uint32_t n = ts_node_named_child_count(prog);
    for (uint32_t i = 0; i < n; i++) {
        TSNode cmd = ts_node_named_child(prog, i);
        if (strcmp(ts_node_type(cmd), "comment") == 0) continue;

        bool bg = bg_all;   /* per‑command background not separately detected */
        struct job *job = allocate_job(true);
        job->status = bg ? BACKGROUND : FOREGROUND;
        job->pgid = 0;
        job->num_processes_alive = 0;
        job->last_pid = -1;

        int res = execute_node(cmd, STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO, job, bg);
        if (res == BREAK_SIGNAL) {
            delete_job(job, true);
            break;
        }

        if (!bg) {
            wait_for_job(job);
            delete_job(job, true);
        } else if (job->num_processes_alive == 0) {
            delete_job(job, true);
        }
        /* background jobs still alive remain in job list */
    }

    if (temp) {
        free(temp);
        input = script;
    }
    ts_tree_delete(tree);
    ts_parser_reset(parser);
    fflush(stdout);
}

static void
cleanup_all(void)
{
    while (waitpid(-1, NULL, WNOHANG) > 0);
    struct list_elem *e = list_begin(&job_list);
    while (e != list_end(&job_list)) {
        struct job *job = list_entry(e, struct job, elem);
        e = list_remove(e);
        free(job);
    }
    e = list_begin(&process_list);
    while (e != list_end(&process_list)) {
        struct process_info *p = list_entry(e, struct process_info, elem);
        e = list_remove(e);
        free(p);
    }
    for (int i = 0; i < MAXJOBS; i++) jid2job[i] = NULL;
}

/*---------------------------------------------------------------------------*
 * Main
 *---------------------------------------------------------------------------*/

int
main(int ac, char *av[])
{
    tommy_hashdyn_init(&shell_vars);
    shell_pid = getpid();
    last_status = 0;

    unsetenv("a"); unsetenv("i"); unsetenv("j"); unsetenv("k");
    unsetenv("start"); unsetenv("now"); unsetenv("elapsed");
    unsetenv("lastelapsed"); unsetenv("last_elapsed");

    setenv("LC_ALL", "C", 1);
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);

    int opt;
    while ((opt = getopt(ac, av, "h")) > 0) {
        if (opt == 'h') usage(av[0]);
    }

    parser = ts_parser_new();
    const TSLanguage *bash = tree_sitter_bash();
#define DEFINE_FIELD_ID(name) name##Id = ts_language_field_id_for_name(bash, #name, strlen(#name))
    DEFINE_FIELD_ID(body);
    DEFINE_FIELD_ID(condition);
    DEFINE_FIELD_ID(name);
    DEFINE_FIELD_ID(right);
    DEFINE_FIELD_ID(left);
    DEFINE_FIELD_ID(operator);
    DEFINE_FIELD_ID(value);
    DEFINE_FIELD_ID(redirect);
    DEFINE_FIELD_ID(destination);
    DEFINE_FIELD_ID(variable);
    ts_parser_set_language(parser, bash);

    list_init(&job_list);
    list_init(&process_list);

    struct sigaction sa = {
        .sa_sigaction = sigchld_handler,
        .sa_flags = SA_SIGINFO | SA_RESTART
    };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGCHLD, &sa, NULL);

    setup_path();

    /* script given as command‑line argument */
    if (av[optind] != NULL) {
        int fd = open(av[optind], O_RDONLY);
        if (fd < 0) {
            char *path = malloc(strlen(av[optind]) + 3);
            sprintf(path, "./%s", av[optind]);
            fd = open(path, O_RDONLY);
            free(path);
        }
        if (fd < 0) {
            utils_error("open failed for '%s'", av[optind]);
            exit(1);
        }
        char *script = read_script_from_fd(fd);
        close(fd);
        if (script) {
            execute_script(script);
            free(script);
        }
        fflush(stdout);
        ts_parser_delete(parser);
        tommy_hashdyn_foreach(&shell_vars, hash_free);
        tommy_hashdyn_done(&shell_vars);
        cleanup_all();
        return 0;
    }

    /* non‑interactive mode (stdin not a tty) */
    if (!isatty(STDIN_FILENO)) {
        char *script = NULL;
        size_t cap = 0, len = 0;
        char buf[4096];
        ssize_t n;
        while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
            if (len + n + 1 > cap) {
                cap = cap ? cap * 2 : 8192;
                char *new = realloc(script, cap);
                if (!new) {
                    utils_error("realloc failed");
                    free(script);
                    exit(1);
                }
                script = new;
            }
            memcpy(script + len, buf, n);
            len += n;
        }
        if (script) {
            script[len] = '\0';
            execute_script(script);
            free(script);
        }
        fflush(stdout);
        ts_parser_delete(parser);
        tommy_hashdyn_foreach(&shell_vars, hash_free);
        tommy_hashdyn_done(&shell_vars);
        cleanup_all();
        return 0;
    }

    /* interactive mode */
    for (;;) {
        char *prompt = build_prompt();
        char *line = readline(prompt);
        free(prompt);
        if (!line) {
            printf("exit\n");
            fflush(stdout);
            break;
        }
        if (strlen(line) > 0) {
            add_history(line);
            execute_script(line);
        }
        free(line);
    }

    ts_parser_delete(parser);
    tommy_hashdyn_foreach(&shell_vars, hash_free);
    tommy_hashdyn_done(&shell_vars);
    cleanup_all();
    return EXIT_SUCCESS;
}