#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

const int READ_END = 0;
const int WRITE_END = 1;

int
main()
{
    int pipe_ends[2];
    if (pipe(pipe_ends) == -1)
        perror("pipe"), exit(1);
    
    int child = fork();
    if (child == -1)
        perror("fork"), exit(1);

    if (child == 0) {
        // child
        char msg[] = { "Hi\n" };

        sleep(2);
        fprintf(stderr, "child now writing to pipe\n");
        close(pipe_ends[READ_END]);
        if (write(pipe_ends[WRITE_END], msg, sizeof msg - 1) == -1)
            perror("write");
        // child is done, return
    } else {
        // parent
        char bread, pipe_buf[128];

        fprintf(stderr, "parent now reading from pipe\n");
        close(pipe_ends[WRITE_END]);
        while ((bread = read(pipe_ends[READ_END], pipe_buf, sizeof pipe_buf)) > 0)
            if (write(STDOUT_FILENO, pipe_buf, bread) == -1)
                perror("write");
    }
}
