/* 
 * mpsc.h
 *
 * Implement a prototype of a Rust std::sync::mpsc::sync_channel in C.
 *
 * See https://doc.rust-lang.org/std/sync/mpsc/fn.sync_channel.html for a 
 * description of basic workings of a sync channel.
 * Since C doesn't support templates, this version of channel can
 * transport only items of type uintptr_t.
 *
 * Note: channels of buffer size 0 do not need to be supported.
 *
 * Created by gback@vt.edu for CS3214, Fall 2024.
 */
#ifndef MPSC_H
#define MPSC_H

#include <stdint.h>
#include <stdlib.h>

/* Forward declarations.  You define these in mpsc.c along
 * with any additional data structures you may need. */
struct mpsc_sender;
struct mpsc_receiver;

/* A channel is a (sender, receiver) pair. 
 * This is the only public type. 
 */
struct mpsc_channel {
    struct mpsc_sender *sender;
    struct mpsc_receiver *receiver;
};

/*
 * Initialize a channel with a given bound/capacity.
 *
 * The caller provides storage for the `struct mpsc_channel`
 * Returns 0 on success, -1 on failure if the channel could not be
 * allocated or initialized.
 */
int mpsc_sync_channel(size_t bound, struct mpsc_channel *channel);

/*
 * Drop (=free) a previously initialized channel.
 *
 * Any memory allocated in `mpsc_sync_channel` must be
 * deallocated here, but not the `mpsc_channel` object itself
 * as its memory was provided by the caller.
 *
 * If a channel is dropped while still in use, the behavior
 * is undefined.
 */
void mpsc_drop_sync_channel(struct mpsc_channel *pair);

/*
 * Send an item through the channel.
 * If the receiver has been dropped, return SEND_ERROR
 * Else place the item in the buffer and return SEND_SUCCESS
 * If the buffer is full, enter the BLOCKED state until
 * there's space or the receiver was dropped.
 */  
typedef enum { SEND_ERROR, SEND_SUCCESS } mpsc_send_result;
mpsc_send_result mpsc_send(struct mpsc_sender *s, uintptr_t item);

/* 
 * Receive an item from the channel.
 * If an item can be removed, do so and return RECV_SUCCESS.
 * If all senders are dropped, return RECV_ERROR.
 * If no items are available, enter the BLOCKED state until
 * an item is produced or all senders have been dropped.
 */
typedef enum { RECV_ERROR, RECV_SUCCESS } mpsc_recv_result;
mpsc_recv_result mpsc_recv(struct mpsc_receiver *s, uintptr_t *item);

/*
 * Clone a sender.
 * Do not make an actual clone; simply note that there is now
 * one additional sender.  All senders use a pointer to the same 
 * mpsc_sender object.
 */
void mpsc_clone_sender(struct mpsc_sender *s);

/*
 * Drop one sender.
 *
 * If this was the last active sender, any threads waiting 
 * to receive should now receive RECV_ERROR.
 */
void mpsc_drop_sender(struct mpsc_sender *s);

/*
 * Drop the receiver.
 *
 * Any threads blocked waiting to send, or any threads trying
 * to send in the future, should obtain a SEND_ERROR result.
 */
void mpsc_drop_receiver(struct mpsc_receiver *r);

#endif /* MPSC_H */
