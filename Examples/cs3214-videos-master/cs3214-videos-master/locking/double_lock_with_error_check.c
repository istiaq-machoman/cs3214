#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <errno.h>

pthread_mutex_t lock = PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP;

static void *
thread1(void * _tn)
{
    for (int i = 0; i < 2; i++) {
        int rc = pthread_mutex_lock(&lock);
        if (rc) {
            errno = rc;
            perror("pthread_mutex_lock");
        } else
            printf("obtained mutex\n");
    }
}

int
main()
{
    int N = 1;
    pthread_t t[N];
    pthread_create(t + 0, NULL, thread1, NULL);

    for (int i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    return 0;
}
