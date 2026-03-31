/* Print command line arguments.
 * This is what /bin/echo does, except for the first one.
 */
#include <stdio.h>

int
main(int ac, char *av[])
{
    for (int i = 0; i < ac; i++) {
        printf("av[%d] = %s\n", i, av[i]);
    }
}
