#include <stdlib.h>
#include <stdio.h>

int
main(int ac, char *av[])
{
    size_t size = atol(av[1]);
    size_t i, howmany = atol(av[2]);
    for (i = 0; i < howmany; i++) {
        char *p = malloc(size);
        printf("malloced %ld bytes at %p, now touching 1 byte on each 4KB page\n", size, p);

        char *q = p;
        while (q < p + size)
            *q = 0, q += 4096;
    }
    printf("busy waiting...\n");
    for(;;) 
        continue;
}
