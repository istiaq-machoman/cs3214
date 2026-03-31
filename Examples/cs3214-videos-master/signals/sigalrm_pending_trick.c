/* The "pending" signal trick.
 * Instead of outright blocking the signal during the invocation
 * of a signal-unsafe function that's also invoked during the signal
 * handler, just have a flag that says whether it's safe to run
 * signal handlers.
 * 
 * If a signal arrives while it's not unsafe, don't run the signal
 * handler, but mark it as pending and postpone to such time when
 * signals are "unblocked" again.
 *
 * This achieves the same semantics as the actual sigblock/sigunblock
 * system calls, but avoids the overhead of making such calls.
 */
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include "signal_support.h"

volatile sig_atomic_t should_exit;
volatile static sig_atomic_t alarm_blocked;
volatile static sig_atomic_t alarm_pending;

void 
alarm_went_off(int sig, siginfo_t *info, void *_context)
{
    if (alarm_blocked) {
        alarm_pending = 1;
        return;
    }
    alarm_pending = 0;

    printf("Alarm went off\n");
    should_exit = 1;
}

static void fast_block_alarm()
{
    alarm_blocked++;
}

static void fast_unblock_alarm()
{
    if (--alarm_blocked == 0 && alarm_pending)
        alarm_went_off(SIGALRM, NULL, NULL);
}

int
main()
{
    signal_set_handler(SIGALRM, alarm_went_off);
    alarm(3);
    while (!should_exit) {
        for (int i = 0; i < 300000000; i++) {
            volatile int j = i * i;
        }
        fast_block_alarm();
        printf("main program running...\n");
        fast_unblock_alarm();
    }
}
