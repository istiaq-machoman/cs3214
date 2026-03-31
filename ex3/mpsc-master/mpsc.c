#include "mpsc.h"
#include <pthread.h>
#include <stdlib.h>

/*
 * The sender struct holds ALL shared channel state.
 * Both the sender and receiver point at the same mpsc_sender object,
 * so they share the buffer, the counts, and the synchronization tools.
 *
 * Monitor pattern:
 *   - mutex:     one lock protects every field below it
 *   - has_space: senders sleep here when the buffer is full
 *   - has_item:  the receiver sleeps here when the buffer is empty
 */
struct mpsc_sender {
    uintptr_t *buf;       /* circular buffer for queued items */
    size_t cap;           /* max items the buffer can hold */
    size_t count;         /* items currently in the buffer */
    size_t head;          /* index of next item to read */
    size_t tail;          /* index of next empty slot to write */
    int nsenders;         /* how many senders are still alive */
    int rx_gone;          /* 1 once the receiver has been dropped */
    pthread_mutex_t mutex;
    pthread_cond_t has_space; /* senders wait here when buf is full */
    pthread_cond_t has_item;  /* receiver waits here when buf is empty */
};

/* The receiver is just a pointer back to the shared sender object. */
struct mpsc_receiver {
    struct mpsc_sender *tx;
};

int
mpsc_sync_channel(size_t bound, struct mpsc_channel *channel)
{
    struct mpsc_sender *tx = malloc(sizeof *tx);
    if (!tx)
        return -1;

    tx->buf = malloc(bound * sizeof(uintptr_t));
    if (!tx->buf) {
        free(tx);
        return -1;
    }

    tx->cap      = bound;
    tx->count    = 0;
    tx->head     = 0;
    tx->tail     = 0;
    tx->nsenders = 1;
    tx->rx_gone  = 0;
    pthread_mutex_init(&tx->mutex, NULL);
    pthread_cond_init(&tx->has_space, NULL);
    pthread_cond_init(&tx->has_item, NULL);

    struct mpsc_receiver *rx = malloc(sizeof *rx);
    if (!rx) {
        free(tx->buf);
        free(tx);
        return -1;
    }
    rx->tx = tx;

    channel->sender   = tx;
    channel->receiver = rx;
    return 0;
}

void
mpsc_drop_sync_channel(struct mpsc_channel *channel)
{
    struct mpsc_sender *tx = channel->sender;
    pthread_mutex_destroy(&tx->mutex);
    pthread_cond_destroy(&tx->has_space);
    pthread_cond_destroy(&tx->has_item);
    free(tx->buf);
    free(tx);
    free(channel->receiver);
}

mpsc_send_result
mpsc_send(struct mpsc_sender *tx, uintptr_t item)
{
    pthread_mutex_lock(&tx->mutex);

    /* Wait if full — but give up immediately if the receiver is gone. */
    while (tx->count == tx->cap && !tx->rx_gone)
        pthread_cond_wait(&tx->has_space, &tx->mutex);

    if (tx->rx_gone) {
        pthread_mutex_unlock(&tx->mutex);
        return SEND_ERROR;
    }

    /* Write the item into the next empty slot. */
    tx->buf[tx->tail] = item;
    tx->tail = (tx->tail + 1) % tx->cap;
    tx->count++;

    pthread_cond_signal(&tx->has_item); /* wake the receiver if it was sleeping */
    pthread_mutex_unlock(&tx->mutex);
    return SEND_SUCCESS;
}

mpsc_recv_result
mpsc_recv(struct mpsc_receiver *rx, uintptr_t *item)
{
    struct mpsc_sender *tx = rx->tx;
    pthread_mutex_lock(&tx->mutex);

    /* Wait if empty — but give up if every sender has been dropped. */
    while (tx->count == 0 && tx->nsenders > 0)
        pthread_cond_wait(&tx->has_item, &tx->mutex);

    if (tx->count == 0) { /* empty AND no senders left */
        pthread_mutex_unlock(&tx->mutex);
        return RECV_ERROR;
    }

    /* Read the oldest item from the buffer. */
    *item = tx->buf[tx->head];
    tx->head = (tx->head + 1) % tx->cap;
    tx->count--;

    pthread_cond_signal(&tx->has_space); /* wake a blocked sender if any */
    pthread_mutex_unlock(&tx->mutex);
    return RECV_SUCCESS;
}

void
mpsc_clone_sender(struct mpsc_sender *tx)
{
    pthread_mutex_lock(&tx->mutex);
    tx->nsenders++;
    pthread_mutex_unlock(&tx->mutex);
}

void
mpsc_drop_sender(struct mpsc_sender *tx)
{
    pthread_mutex_lock(&tx->mutex);
    tx->nsenders--;
    if (tx->nsenders == 0)
        pthread_cond_broadcast(&tx->has_item); /* wake receiver: no more senders */
    pthread_mutex_unlock(&tx->mutex);
}

void
mpsc_drop_receiver(struct mpsc_receiver *rx)
{
    struct mpsc_sender *tx = rx->tx;
    pthread_mutex_lock(&tx->mutex);
    tx->rx_gone = 1;
    pthread_cond_broadcast(&tx->has_space); /* wake all blocked senders */
    pthread_mutex_unlock(&tx->mutex);
}
