#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <errno.h>

pthread_mutex_t lock = PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP;

static void *
thread1(void * _tn)
{
    int rc = pthread_mutex_lock(&lock);
    if (rc) {
        errno = rc;
        perror("pthread_mutex_lock");
    } else
        printf("obtained mutex\n");
}

static void *
thread2(void * _tn)
{
    printf("unlocking mutex I'm not holding\n");
    int rc = pthread_mutex_unlock(&lock);
    if (rc) {
        errno = rc;
        perror("pthread_mutex_unlock");
    }
}

int
main()
{
    int N = 2;
    pthread_t t[N];
    pthread_mutex_lock(&lock);
    printf ("main thread has mutex\n");

    pthread_create(t + 0, NULL, thread1, NULL);
    pthread_create(t + 1, NULL, thread2, NULL);

    for (int i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    return 0;
}
