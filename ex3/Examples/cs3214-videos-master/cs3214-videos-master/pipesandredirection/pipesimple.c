#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

const int READ_END = 0;
const int WRITE_END = 1;

int
main()
{
    int pipe_ends[2];
    if (pipe(/* OUT */pipe_ends) == -1)
        perror("pipe"), exit(1);
    
    char msg [] = { "Hi\n" };

    if (write(pipe_ends[WRITE_END], msg, sizeof msg - 1) == -1)
        perror("write");

    close(pipe_ends[WRITE_END]);

    char pipe_buf[128];
    size_t bread;
    while ((bread = read(pipe_ends[READ_END], pipe_buf, sizeof pipe_buf)) > 0)
        if (write(STDOUT_FILENO, pipe_buf, bread) != bread)
            perror("write");
}
