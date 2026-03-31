#include <pthread.h>
#include <stdio.h>

int thread1_counter;
int thread2_counter;

static void *
thread1(void * _tn)
{
    for (int i = 0; i < 1000000; i++)
        thread1_counter++;
    return NULL;
}

static void *
thread2(void * _tn)
{
    for (int i = 0; i < 1000000; i++)
        thread2_counter++;
    return NULL;
}

int
main()
{
    int i, N = 2;
    pthread_t t[N];
    pthread_create(t + 0, NULL, thread1, NULL);
    pthread_create(t + 1, NULL, thread2, NULL);

    for (i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    int total = thread1_counter + thread2_counter;
    printf("global_shared = %d\n", total);
    return 0;
}
