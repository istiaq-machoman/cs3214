#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#define MAX_THREADS 32
#define OPERATIONS 1000000000

//  original layout, takes 5.5s
// | counter | counter | counter | counter | ....
//    thr 0     thr 1     thr 2      .....
// 0 .....   8 .......16 ....... 24
// 
//  changed layout, takes 1.9s
// | counter | pad[0]  | pad[1]  |  ..... | pad[6] |  counter | pad[0]  | pad[1]  |  ..... | pad[6] |  
//    thr 0     .................................. |   thr 1
// 0 .....   8 .......16 ....... 24  .....         64 ......                                        128
//
struct worker {
    long counter;   // 8 byte long
#ifdef USE_PADDING
    long pad[7];     // padding
#endif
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
        pthread_create(&t[i], NULL, thread_function, workers + i);
    }   

    for (int i = 0; i < nthreads; i++) {
        pthread_join(t[i], NULL);
        assert (workers[i].counter == OPERATIONS);
    }

    return 0;
}
