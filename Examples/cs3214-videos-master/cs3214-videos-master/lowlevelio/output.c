/* various scenarios as to what you'd see if you ignored the fact
 * that stdout flush on \n when connected to a terminal.
 *
 * Try running with 
 *      ./output > log &
 *      tail -f log
 */
#include <stdio.h>
#include <unistd.h>

int
main()
{
    for (int i = 0; i < 10; i++) {
        printf("Countdown %d\n", 10-i);
        sleep(1);
    }
}
