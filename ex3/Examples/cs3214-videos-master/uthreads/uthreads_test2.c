#include <stdio.h>
#include "uthreads.h"

static void
thread_func_1(void *arg)
{
    for (int i = 0; i < 10; i++) {
        printf("thread 1 %d\n", 3*i);
        uthreads_yield();
    }
}

static void
thread_func_2(void *arg)
{
    for (int i = 0; i < 6; i++) {
        printf("thread 2 %d\n", 5*i);
        uthreads_yield();
    }
}

int
main()
{
    uthreads_init();

    uthreads_t thread1 = uthreads_create_thread(thread_func_1, 0);
    uthreads_t thread2 = uthreads_create_thread(thread_func_2, 0);

    uthreads_join(thread1);
    uthreads_join(thread2);

    return 0;
}
