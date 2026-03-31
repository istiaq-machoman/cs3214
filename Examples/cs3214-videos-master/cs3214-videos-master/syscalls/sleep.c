#include <unistd.h>
#include <stdio.h>

int
main()
{
    printf("sleeping for 4s\n");
    sleep(4);
    printf("done sleeping\n");
}
