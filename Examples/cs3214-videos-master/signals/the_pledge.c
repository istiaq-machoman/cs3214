#include <stdio.h>
#include <unistd.h>

int
main()
{
    int *the_null_ptr = NULL;

    int whats_at_null = *the_null_ptr;

    printf("The answer to what is stored at the NULL pointer is %d\n", whats_at_null);
}
