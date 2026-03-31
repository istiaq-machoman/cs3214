#include "inline.h"

// using C99 extern line
extern inline int add(int a, int b);

int
main(int ac, char *av[])
{
    return add(ac, 1);
}

