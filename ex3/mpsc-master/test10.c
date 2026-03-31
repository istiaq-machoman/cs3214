/* 
 * Test 10.
 * Single receiver, 10 senders.
 * Receivers tries to receive after all senders dropped, must fail.
 */
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#include "mpsc.h"

#define NUM_MESSAGES   4
#define NUM_SENDERS    10
#define CHANNEL_SIZE   10
#define EXIT_VALUE     42
#define TEST_NUMBER    "Test 10"
static sem_t sender_dropped;

static void *
producer(void *_sender)
{
    struct mpsc_sender *sender = _sender;
    mpsc_drop_sender(sender);
    sem_post(&sender_dropped);

    return (void *)EXIT_VALUE;
}

static void *
consumer(void *_receiver)
{
    struct mpsc_receiver *receiver = _receiver;
    for (int i = 0; i < NUM_SENDERS; i++)
        sem_wait(&sender_dropped);

    uintptr_t item;
    mpsc_recv_result rc = mpsc_recv(receiver, &item);
    if (rc != RECV_ERROR)
        abort();

    return (void *)EXIT_VALUE;
}

int
main()
{
    pthread_t t[NUM_SENDERS + 1];
    struct mpsc_channel channel;
    sem_init(&sender_dropped, 0, 0);

    int rc = mpsc_sync_channel(CHANNEL_SIZE, &channel);
    if (rc == -1)
        abort();

    pthread_create(&t[0], NULL, consumer, channel.receiver);
    for (int i = 0; i < NUM_SENDERS; i++) {
        if (i > 0)
            mpsc_clone_sender(channel.sender);
        pthread_create(&t[i+1], NULL, producer, channel.sender);
    }

    for (int i = 0; i < NUM_SENDERS + 1; i++) {
        uintptr_t result;
        pthread_join(t[i], (void **)&result);
        if (result != EXIT_VALUE)
            abort();
    }

    mpsc_drop_sync_channel(&channel);
    printf(TEST_NUMBER " success.\n");
}
