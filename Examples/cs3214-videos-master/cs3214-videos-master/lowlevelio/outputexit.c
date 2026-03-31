#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int
main()
{
    printf("Beginning of main!!!");     // no newline, buffered, not output
    fprintf(stderr, "Beginning of (stderr) main!!!\n"); // this outputs first since stderr is unbuffered
    // returning from main exits(), flush stdout buffer
}
