/* 
 * Test 9.
 * Single receiver, single sender.
 * Sender send 4 messages in channel of size 4, which should be
 * buffered.  Sender should block when sending 5th message.
 * Receiver delays 1 second, then verifies that sender was
 * able to send 4 messages but not the fifth before dropping
 * the channel.
 */
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdbool.h>

#include "mpsc.h"

#define NUM_MESSAGES   4
#define NUM_SENDERS    1
#define CHANNEL_SIZE   4
#define EXIT_VALUE     42
#define TEST_NUMBER    "Test 9"
static sem_t timeout;
static atomic_bool could_send4;
static atomic_bool could_send5;

static void *
producer(void *_sender)
{
    struct mpsc_sender *sender = _sender;
    for (int i = 0; i < NUM_MESSAGES; i++) {
        mpsc_send_result rc = mpsc_send(sender, 42);
        if (rc != SEND_SUCCESS)
            abort();
    }
    could_send4 = true;
    mpsc_send_result rc = mpsc_send(sender, 42);
    could_send5 = true;
    if (rc != SEND_ERROR) {
        abort();
    }

    return (void *)EXIT_VALUE;
}

static void *
consumer(void *_receiver)
{
    struct mpsc_receiver *receiver = _receiver;
    struct timespec spec;
    if (clock_gettime(CLOCK_REALTIME, &spec) == -1)
        abort();
    spec.tv_sec += 1;

    sem_timedwait(&timeout, &spec);
    if (!could_send4)
        abort();

    if (could_send5)
        abort();

    mpsc_drop_receiver(receiver);
    return (void *)EXIT_VALUE;
}

int
main()
{
    pthread_t t[NUM_SENDERS + 1];
    struct mpsc_channel channel;
    sem_init(&timeout, 0, 0);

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
