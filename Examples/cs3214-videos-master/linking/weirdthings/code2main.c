#include <stdio.h>
double x;

extern void do_code1();

int
main()
{
    printf("main x = %f\n", x);
    do_code1();
    printf("main x = %f\n", x);
    x = 1e18;
    printf("main x = %f\n", x);
    do_code1();
    printf("main x = %f\n", x);
}
