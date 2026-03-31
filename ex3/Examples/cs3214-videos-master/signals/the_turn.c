#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include "signal_support.h"

void catch_sigsegv(int sig, siginfo_t *info, void *_context)
{
    printf("This program just received a SIGSEGV signal..\n");
    printf("I guess we won't find the answer to what's stored at the NULL pointer...\n");
    exit(EXIT_FAILURE);
}

int
main()
{
    int * the_null_ptr = NULL;

    signal_set_handler(SIGSEGV, catch_sigsegv);
    int whats_at_null = * the_null_ptr;

    printf("The answer to what is stored at the NULL pointer is %d\n", whats_at_null);
}
