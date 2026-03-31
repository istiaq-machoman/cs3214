#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/wait.h>

int
main()
{
    for (int i = 0; i < 10; i++) {
        if (fork() == 0) {
            // i-th child
            exit(i);
        }
    }

    for (int i = 0; i < 10; i++) {
        int status;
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
    return 0;
}
