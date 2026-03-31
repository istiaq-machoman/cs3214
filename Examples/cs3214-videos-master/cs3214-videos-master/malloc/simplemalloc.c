#include <stdlib.h>
#include <stdio.h>

int
main(int ac, char *av[])
{
    size_t size = atol(av[1]);
    char *p = malloc(size);
    if (p != NULL) {
        printf("malloced %ld bytes at %p\n", size, p);
    } else {
        perror("malloc");
    }
}
