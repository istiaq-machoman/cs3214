#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>

int
main(int ac, char *av[])
{
    size_t i, size = atol(av[1]);
    size_t howmany = ac > 2 ? atol(av[2]) : 1;

    bool ok = true;
    for (i = 0; i < howmany; i++) {
        char *p = malloc(size);
        if (p == NULL) {
            perror("malloc");
            printf("malloc %ld bytes failed after successfully mallocing %ld x %ld\n", 
                    size, i, size);
            ok = false;
            break;
        }
    }

    if (ok) {
        printf("success mallocing %ld x %ld bytes!\n", howmany, size);
        size_t total = howmany * size;
        printf("%ld bytes\n", total);
        total /= 1024;
        if (total > 0)
            printf("%ld kilobytes \n", total);
        total /= 1024;
        if (total > 0)
            printf("%ld megabytes \n", total);
        total /= 1024;
        if (total > 0)
            printf("%ld gigabytes \n", total);
        total /= 1024;
        if (total > 0)
            printf("%ld terabytes \n", total);
    }
    printf("busy waiting...\n");
    for(;;) 
        continue;
}
