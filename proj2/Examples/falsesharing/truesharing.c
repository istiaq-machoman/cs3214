#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#define MAX_THREADS 32
// note that OPERATIONS is 100x smaller here than in the false sharing example
#define OPERATIONS 10000000

struct worker {
    _Atomic long counter;   // 8 byte long
} workers[MAX_THREADS];

static void *
thread_function(void *_arg)
{
    volatile struct worker *me = _arg;
    for (int i = 0; i < OPERATIONS; i++) {
        me->counter++;
    }
    return (void *) NULL;
}

int
main(int ac, char *av[])
{
    int nthreads = ac > 1 ? atoi(av[1]) : MAX_THREADS;

    printf("running with %d threads\n", nthreads);
    pthread_t t[nthreads];
    for (int i = 0; i < nthreads; i++) {
        pthread_create(&t[i], NULL, thread_function, &workers[0]);
    }   

    for (int i = 0; i < nthreads; i++) {
        pthread_join(t[i], NULL);
    }

    assert (workers[0].counter == OPERATIONS * nthreads);
    return 0;
}
