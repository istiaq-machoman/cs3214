#include <stdio.h>

/*
 * This loops copies character by character from stdin to stdout.
 * But since stdin and stdout are buffered, this does not result
 * in as many read/write system calls as there are characters.
 */
int
main()
{
    int ch;

    while ((ch = fgetc(stdin)) != EOF)
        fputc(ch, stdout);
}
