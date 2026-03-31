// Use fputc - this program uses printf, which is 20% slower
#include <stdio.h>

int
main()
{
    int ch;

    while ((ch = fgetc(stdin)) != EOF)
        printf("%c", ch);
}
