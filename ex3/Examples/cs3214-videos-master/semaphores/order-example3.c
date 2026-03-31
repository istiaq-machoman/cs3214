/*
 * Attempt 3: trying to make the busy-waiting approach
 * work with volatile.
 */
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>

int coin_flip;
volatile bool coin_flip_done;

static void *
thread1(void *_)
{
    coin_flip = rand() % 2;
    coin_flip_done = true;
    printf("Thread 1: flipped coin %d\n", coin_flip);
    return NULL;
}

static void *
thread2(void *_)
{
    while (!coin_flip_done)
        continue;

    printf("Thread 2: flipped coin %d\n", coin_flip);
    return NULL;
}

int
main()
{
    int N = 2;
    pthread_t t[N];
    srand(getpid());
    pthread_create(&t[1], NULL, thread2, NULL);
    pthread_create(&t[0], NULL, thread1, NULL);

    for (int i = 0; i < N; i++)
        pthread_join(t[i], NULL);
    return 0;
}
