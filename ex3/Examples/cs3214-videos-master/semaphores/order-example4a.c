/*
 * Attempt 4a. Using semaphores + sleep
 */
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <semaphore.h>

int coin_flip;
sem_t coin_flip_done;

static void *
thread1(void *_)
{
    sleep(2);
    coin_flip = rand() % 2;
    sem_post(&coin_flip_done);
    printf("Thread 1: flipped coin %d\n", coin_flip);
    return NULL;
}

static void *
thread2(void *_)
{
    sem_wait(&coin_flip_done);
    printf("Thread 2: flipped coin %d\n", coin_flip);
    return NULL;
}

int
main()
{
    int N = 2;
    pthread_t t[N];
    srand(getpid());
    sem_init(&coin_flip_done, 0, /* initialvalue = */ 0);

    pthread_create(&t[1], NULL, thread2, NULL);
    pthread_create(&t[0], NULL, thread1, NULL);

    for (int i = 0; i < N; i++)
        pthread_join(t[i], NULL);
    return 0;
}
