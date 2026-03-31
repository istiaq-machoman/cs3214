/* 
 * Testing multiple channels.
 * Create a long chain of channels and send data through it.
 * The last recipient prints the message.
 */
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#include "mpsc.h"

#define NUM_MESSAGES   4
#define NUM_CHANNELS   26
#define CHANNEL_SIZE   5
#define EXIT_VALUE     42
#define TEST_NUMBER    "Test multi"

struct channel_pair {
    struct mpsc_receiver *left;
    struct mpsc_sender *right;
};

static void *
chain_link(void *_channel_pair)
{
    struct channel_pair *pair = _channel_pair;

    const char *expected_output = TEST_NUMBER " success.\n";
    for (const char *p = expected_output; *p; p++) {
        uintptr_t m;
        if (pair->left != NULL) {
            mpsc_recv_result rc = mpsc_recv(pair->left, &m);
            if (rc != RECV_SUCCESS)
                abort();
            if (m != *p)
                abort();
        }

        if (pair->right != NULL) {
            mpsc_send_result rc = mpsc_send(pair->right, *p);
            if (rc != SEND_SUCCESS)
                abort();
        } else {
            printf("%c", (char) m);
        }
    }

    free (pair);
    return (void *)EXIT_VALUE;
}

static void
fisher_yates(int *a, int n)
{
    for (int i = n - 1; i > 0; i--) {
        int j = random() % (i+1);
        int _t = a[j]; a[j] = a[i]; a[i] = _t;
    }
}

int
main()
{
    struct mpsc_channel channel[NUM_CHANNELS];

    for (int i = 0; i < NUM_CHANNELS; i++) {
        int rc = mpsc_sync_channel(CHANNEL_SIZE, channel+i);
        if (rc == -1)
            abort();
    }

    pthread_t t[NUM_CHANNELS+1];

    /* Shuffle starting order of threads. */
    int order[NUM_CHANNELS+1];
    for (int i = 0; i < NUM_CHANNELS+1; i++)
        order[i] = i;

    char *seed = getenv("SEED");
    srandom(seed != NULL ? atoi(seed) : 42);
    fisher_yates(order, NUM_CHANNELS+1);

    for (int j = 0; j < NUM_CHANNELS+1; j++) {
        int i = order[j];
        struct channel_pair *cp = malloc(sizeof *cp);
        cp->left = i == 0 ? NULL : channel[i-1].receiver;
        cp->right = i == NUM_CHANNELS ? NULL : channel[i].sender;
        if (pthread_create(t+i, NULL, chain_link, cp) != 0)
            abort();
    }

    for (int i = 0; i < NUM_CHANNELS+1; i++) {
        uintptr_t result;
        pthread_join(t[i], (void **)&result);
        if (result != EXIT_VALUE)
            abort();
    }

    for (int i = 0; i < NUM_CHANNELS; i++)
        mpsc_drop_sync_channel(channel+i);
}
