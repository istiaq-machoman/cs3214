/* 
 * Test 12.
 * Single receiver, 10 senders.
 * Senders fill the channel, but are eventually blocked trying to send.
 * When the receiver drops, all senders must bail and receive errors.
 */
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>

#include "mpsc.h"

#define NUM_SENDERS    10
#define CHANNEL_SIZE   9
#define EXIT_VALUE     42
#define TEST_NUMBER    "Test 12"
static sem_t timeout;
static atomic_int sent_successfully, errors;

static void *
producer(void *_sender)
{
    struct mpsc_sender *sender = _sender;
    for (int i = 0;; i++) {
        mpsc_send_result rc = mpsc_send(sender, i+1);
        if (rc == SEND_SUCCESS)
            sent_successfully++;

        if (rc == SEND_ERROR) {
            errors++;
            break;
        }
    }

    mpsc_drop_sender(sender);
    return (void *)EXIT_VALUE;
}

static void *
consumer(void *_receiver)
{
    struct mpsc_receiver *receiver = _receiver;

    // wait 1 second
    struct timespec spec;
    if (clock_gettime(CLOCK_REALTIME, &spec) == -1)
        abort();
    spec.tv_sec += 1;

    sem_timedwait(&timeout, &spec);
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
    if (sent_successfully != CHANNEL_SIZE) {
        fprintf(stderr, "Expected to send %d, got only %d\n",
            CHANNEL_SIZE, sent_successfully);
        abort();
    }
    if (errors != NUM_SENDERS) {
        fprintf(stderr, "Expected to see %d errors, got only %d\n",
            NUM_SENDERS, errors);
        abort();
    }
    printf(TEST_NUMBER " success.\n");
}
