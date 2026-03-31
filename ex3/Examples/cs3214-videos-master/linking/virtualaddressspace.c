#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int global;

int
main(int ac, char *av[])
{
    global = 42;
    printf("global is located at %p\n", &global);
    if (fork() == 0) {
        printf("child global   is at %p\n", &global);
    } else {
        printf("parent global  is at %p\n", &global);
    }
    sleep(40);
}
