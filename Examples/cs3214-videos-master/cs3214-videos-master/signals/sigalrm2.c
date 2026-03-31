#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include "signal_support.h"

static volatile bool alarm_has_gone_off = false;

void 
alarm_went_off(int sig, siginfo_t *info, void *_context)
{
    // ----------------------------------------
    printf("Alarm went off\n");
    alarm_has_gone_off = true;
}

int
main()
{
    signal_set_handler(SIGALRM, alarm_went_off);

    alarm(3);   // set the alarm for 3 seconds

    printf("main program running...\n");
    while (!alarm_has_gone_off)
        ;

    printf("main program done...\n");
}
