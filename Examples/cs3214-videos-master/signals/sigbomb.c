#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include "signal_support.h"

static volatile int should_exit;

void 
ctrl_pressed(int sig, siginfo_t *info, void *_context)
{
    // ----------------------------------------
    printf("So, you think you can stop the bomb?\n");
    sleep(1);
    printf("Do you?\n");
    sleep(1);
    printf("Ok.\n");
    should_exit = 1;
}

int
main()
{
    signal_set_handler(SIGINT, ctrl_pressed);

    printf("main program running...\n");
    while (!should_exit) {
        for (int i = 0; i < 30000; i++) {
            volatile int sqi = i * i;
        }
    }
    printf("main program done...\n");
}
