#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "mpsc.h"

static void *
producer(void *_sender)
{
    struct mpsc_sender *sender = _sender;
    uintptr_t sum = 0;
    for (int i = 0; i < NUM_MESSAGES; i++) {
        mpsc_send_result rc = mpsc_send(sender, i+1);
        if (rc != SEND_SUCCESS)
            abort();
        sum += i + 1;
    }
    return (void *)sum;
}

static void *
consumer(void *_receiver)
{
    struct mpsc_receiver *receiver = _receiver;
    uintptr_t data;
    uintptr_t sum = 0;
    for (int i = 0; i < NUM_MESSAGES * NUM_SENDERS; i++) {
        mpsc_recv_result rc = mpsc_recv(receiver, &data);
        if (rc != RECV_SUCCESS)
            abort();
        sum += data;
    }

    if (sum % NUM_SENDERS != 0)
        abort();

    sum /= NUM_SENDERS;
    return (void *)sum;
}

int
main()
{
    pthread_t t[NUM_SENDERS + 1];
    struct mpsc_channel channel;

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
        if (result != NUM_MESSAGES * (NUM_MESSAGES+1)/2)
            abort();
    }

    mpsc_drop_sync_channel(&channel);
    printf(TEST_NUMBER " success.\n");
}
