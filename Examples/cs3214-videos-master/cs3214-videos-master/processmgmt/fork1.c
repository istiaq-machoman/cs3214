#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

/* How do I remember which value fork() returns?
 * A process has exactly 1 parent, it can get its pid via getppid()
 * But a process can have more than 1 child, thus a getchildpid() call
 * would not work (or would need to somehow report a list of child pids,
 * making it impossible to tell for the parent which is which).
 *
 * So.... the parent must be told the child's pid right when it creates (forks)
 * it.  Therefore, fork() returns the child pid to the parent.  fork(), when
 * it returns in the parent, returns non-zero - valid (child) pids are nonzero.
 *
 * Conversely, fork() returns 0 in the child; the child can get the parent's
 * pid using getppid() without any ambiguity.
 */
int
main()
{
    printf("before fork my pid %d\n", getpid());
    pid_t childpid = fork();
    if (childpid == -1)
        perror("fork"), exit(0);

    if (childpid == 0) {
        printf("in the child process, my pid %d my parent's pid is %d\n", getpid(), getppid());
    } else {
        printf("in the parent process, my pid %d\n", getpid());
    }
}
