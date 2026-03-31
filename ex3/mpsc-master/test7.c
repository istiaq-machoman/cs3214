/* 
 * Test 7.
 * Single receiver, single sender.
 * Receiver drops channel before sender sends.
 */
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#include "mpsc.h"

#define NUM_MESSAGES   4
#define NUM_SENDERS    1
#define CHANNEL_SIZE   10
#define EXIT_VALUE     42
#define TEST_NUMBER    "Test 7"
static sem_t receiver_dropped;

static void *
producer(void *_sender)
{
    struct mpsc_sender *sender = _sender;
    sem_wait(&receiver_dropped);
    mpsc_send_result rc = mpsc_send(sender, 42);
    if (rc != SEND_ERROR)
        abort();

    return (void *)EXIT_VALUE;
}

static void *
consumer(void *_receiver)
{
    struct mpsc_receiver *receiver = _receiver;
    mpsc_drop_receiver(receiver);
    sem_post(&receiver_dropped);
    return (void *)EXIT_VALUE;
}

int
main()
{
    pthread_t t[NUM_SENDERS + 1];
    struct mpsc_channel channel;
    sem_init(&receiver_dropped, 0, 0);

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
