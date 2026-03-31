//
// it is not enough to make a segfault disappear....
// you also have to bring the program back.
//
#define _GNU_SOURCE 1
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <ucontext.h>

#include "signal_support.h"

void catch_sigsegv(int sig, siginfo_t *info, void *_context)
{
    // in main, gcc 11.4.1 with -O1
    //     401215:       8b 34 25 00 00 00 00    mov    0x0,%esi

    ucontext_t * uctxt = _context;
    uctxt->uc_mcontext.gregs[REG_RIP] += 7;
    uctxt->uc_mcontext.gregs[REG_RSI] = 42;
}

int
main()
{
    int * the_null_ptr = NULL;

    signal_set_handler(SIGSEGV, catch_sigsegv);
    int whats_at_null = * the_null_ptr;

    printf("The answer to what is stored at the NULL pointer is %d\n", whats_at_null);
}
