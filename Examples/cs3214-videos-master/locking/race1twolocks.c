#include <pthread.h>
#include <stdio.h>

int global_shared;
pthread_mutex_t thread1_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t thread2_lock = PTHREAD_MUTEX_INITIALIZER;

static void *
thread1(void * _tn)
{
    for (int i = 0; i < 1000000; i++) {
        pthread_mutex_lock(&thread1_lock);
        global_shared++;
        pthread_mutex_unlock(&thread1_lock);
    }
    return NULL;
}

static void *
thread2(void * _tn)
{
    for (int i = 0; i < 1000000; i++) {
        pthread_mutex_lock(&thread2_lock);
        global_shared++;
        pthread_mutex_unlock(&thread2_lock);
    }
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

    printf("global_shared = %d\n", global_shared);
    return 0;
}
