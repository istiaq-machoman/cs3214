#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int
main()
{
    printf("Beginning of main!!!"); // just buffered, not written
    fprintf(stderr, "Beginning of (stderr) main!!!");   // unbuffered, will be written
    abort();    // abort does not flush stdout buffer
}
