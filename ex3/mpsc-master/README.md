
Rust Channels
-------------

Rust provides an abstraction for multi-threaded programming called channels.
Chapter 16.2 of the [Rust Book](https://doc.rust-lang.org/book/ch16-02-message-passing.html)
describes it as:

    You can imagine a channel in programming as being like a directional
    channel of water, such as a stream or a river. If you put something
    like a rubber duck into a river, it will travel downstream to the end
    of the waterway.

    A channel has two halves: a transmitter and a receiver. The transmitter
    half is the upstream location where you put rubber ducks into the river,
    and the receiver half is where the rubber duck ends up downstream. One
    part of your code calls methods on the transmitter with the data you want
    to send, and another part checks the receiving end for arriving messages.

Channels avoid directly sharing data - threads communicate by passing messages
instead, which avoids the need for these threads to communicate by using shared
memory (and all the potential pitfalls this entails, such as data races
or ordering violations where threads fail to communicate correctly about
the state of the data they share.)

Your task in this exercise is to implement a subset of the functionality of
Rust's mpsc (multi-producer, single-consumer) channels, and specifically the
bounded `sync_channel` variant.

You should implement (and submit) the file `mpsc.c` which you will write.
We provide `mpsc.h` (which you may not change) and a number of tests.
Run `./testall.sh` to run the tests.

A basic implementation of a channel should use the monitor pattern, which
consists of three parts:

- Data structures that represent the state of the channel, such as
  its capacity, the current number of items queued, including the
  actual space for storing the items; the number of senders, and
  whether the send and/or receiver have already been
  dropped.

- A mutex to protect access to this state whenever it is being
  accessed.

- One or more condition variables that represent queues for threads
  being blocked while waiting for a change in the state of the channel.

Your design should be fine-grained and not require the use of
any global variables.

