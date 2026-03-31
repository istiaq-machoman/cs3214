#include <unistd.h>
#include <stdio.h>

int
main()
{
    char buf[8192]; // change this to 1, 2, ...
    int bytesread;

    while ((bytesread = read(STDIN_FILENO, buf, sizeof buf)) > 0)
        if (write(STDOUT_FILENO, buf, bytesread) != bytesread)
            perror("write");
}
