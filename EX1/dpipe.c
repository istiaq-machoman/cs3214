#define _GNU_SOURCE
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <fcntl.h>
#include <stdio.h>

#include <stdlib.h>

void check_pipe(int fd) {
    if (fcntl(fd, F_GETFD) == -1) {
        perror("Pipe is closed");
    }
    else {
        fprintf(stderr, "Pipe %d is open\n", fd);
    }
}

int main(int argc, char* argv[]) {
    int p1[2], p2[2];
    pipe(p1);
    //p1[0] = 3
    //p1[1] = 4
    //p2[0] = 5
    //p2[1] = 6
    pipe(p2);
    //fprintf(stderr, "[Parent] Pipes created: p1[0]=%d, p1[1]=%d, p2[0]=%d, p2[1]=%d\n", p1[0], p1[1], p2[0], p2[1]);
    int pid1 = fork();
    if (pid1 == 0) {
        //wc
        fprintf(stderr, "Starting: wc\n");
        dup2(6, 1); //stdout reads from first child's output
        //dup2's first argument is the old folder
        //second argument is the new folder
        //the second argument, the new folder points to the same resource
        //as the first one, the old folder. 
        dup2(3, 0); //stdin reads from second child's input

        close(4);
        close(5);
        //fprintf(stderr, "[Child1] PID %d: Redirecting stdin to %d, stdout to %d\n", getpid(), p1[0], p2[1]);

        //fprintf(stderr, "[Child1] PID %d: Waiting for input...\n", getpid());
        char buffer[1024];
        ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
        //fprintf(stderr, "[Child1] PID %d: Received %zd bytes\n", getpid(), bytes_read);
        check_pipe(6);
        check_pipe(3);
        execlp("stdbuf", "stdbuf", "-oL", "wc", NULL);
        //execlp(argv[1], argv[1], NULL); //creates wc process because it is the first argument
        perror("execlp wc failed\n");
        exit(1);

    }
    else {
        int pid2 = fork();
        if (pid2 == 0) {
            //gnetcat6

            fprintf(stderr, "Starting: gnetcat6\n");
            dup2(4, 1); //stdout reads from second child's output
            dup2(5, 0); //stdin reads from first child's input
            close(6);
            close(3);
            //fprintf(stderr, "[Child2] PID %d: Redirecting stdin to %d, stdout to %d\n", getpid(), p2[0], p1[1]);
            check_pipe(4);
            check_pipe(5);
            execvp("/home/courses/cs3214/bin/gnetcat6", (char* []) { "/home/courses/cs3214/bin/gnetcat6", "-l", "12068", NULL });
            //execvp(argv[2], &argv[2]); //creates gnetcat6 process because it is the second argument
            perror("execvp gnetcat6 failed");
            exit(1);
        }

        else {

            //wait function causes parent to not terminate
            //before child process does its thing
            close(p1[0]);
            close(p1[1]);
            close(p2[0]);
            close(p2[1]);
            wait(NULL); //waiting for first child
            wait(NULL); //waiting for second child
        }


    }

    return 0;
}


//./dpipe wc gnetcat6 -l 12068