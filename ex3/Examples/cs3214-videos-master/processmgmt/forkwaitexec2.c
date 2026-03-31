#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/wait.h>

int
main(int ac, char *av[])
{
    printf("before fork my pid %d\n", getpid());
    pid_t childpid = fork();
    if (childpid == -1)
        perror("fork"), exit(0);

    if (childpid == 0) {
        // this happens in the child process
        printf("in the child process, my pid %d my parent's pid is %d\n", getpid(), getppid());

        // this example is intended to show clearly how what you pass here is received
        // by the new program.
        char *args[] = { "./printmyargs", "1", "2", "3", "fourth arg has a space in it",  NULL };
        int rc = execvp("./printmyargs", args);

        printf("exec returned %d\n", rc);
        perror("exec");
        return 42;
    } else {
        int status;
        printf("in the parent process, my pid %d my child's pid is %d\n", getpid(), childpid);
        pid_t childexited = wait(&status);
        if (childexited == -1) {
            perror("wait");
            return 0;
        }
        if (WIFEXITED(status))
            printf("child exited wait returned pid %d my child's exit status was %d\n", childexited, WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
            printf("child crashed or was killed, wait returned pid %d my child's died because of signal %d\n", childexited, WTERMSIG(status));
        else
            printf("something else\n");
    }
}
