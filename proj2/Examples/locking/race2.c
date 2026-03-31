#include <pthread.h>
#include <stdio.h>

static void *
thread1(void * _tn)
{
    int * shared = (int *) _tn;
    for (int i = 0; i < 1000000; i++)
        (*shared)++;
    return NULL;
}

static void *
thread2(void * _tn)
{
    int * shared = (int *) _tn;
    for (int i = 0; i < 1000000; i++)
        (*shared)++;
    return NULL;
}

int
main()
{
    int N = 2;
    int shared;
    pthread_t t[N];
    pthread_create(t + 0, NULL, thread1, &shared);
    pthread_create(t + 1, NULL, thread2, &shared);

    for (int i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    printf("shared = %d\n", shared);
    return 0;
}
