/**
 * Demonstration that shows that a child process inherits a copy of all
 * state from its parent, but that such state is, in fact, separate and
 * that updates to the state by the child do not affect the parent's copy.
 */
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

int global = 1337;

int
main()
{
    int local = 42;

    printf("before fork my pid %d local %d global %d\n", getpid(), local, global);
    pid_t childpid = fork();
    if (childpid == -1)
        perror("fork"), exit(0);

    if (childpid == 0) {
        printf("child process: my pid %d my parent's pid is %d\n", getpid(), getppid());
        printf("child process: my pid %d local %d global %d\n", getpid(), local, global);
        local++;
        global++;
        printf("child process: my pid %d local %d global %d\n", getpid(), local, global);
    } else {
        sleep(2);   // give child a head start to complete its updates
        printf("parent process: my pid %d\n", getpid());
        printf("parent process: my pid %d local %d global %d\n", getpid(), local, global);
        local--;
        global--;
        printf("parent process: my pid %d local %d global %d\n", getpid(), local, global);
    }
}
