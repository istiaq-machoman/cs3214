#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

int
main()
{
#if 0
    signal(SIGCHLD, SIG_IGN);       // turn on "auto reaping" to prevent children from becoming zombies
#endif
    if (fork() != 0)
        sleep(10);  // parent process sleep for 10s
                    // during that time, you can see the child being a zombie
                    // if auto reaping is turned off.
    else
        /* child does nothing and */;
    // returns from main, and thus exit()s
}
