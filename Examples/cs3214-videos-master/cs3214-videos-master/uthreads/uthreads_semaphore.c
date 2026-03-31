#include "uthreads.h"

void 
uthreads_sem_init(uthreads_sem_t s, int initial)
{
    s->count = initial;
    list_init(&s->waiters);
}

void 
uthreads_sem_post(uthreads_sem_t s)
{
    if (s->count++ == 0 && !list_empty(&s->waiters))
        uthreads_unblock(list_entry(list_pop_front(&s->waiters), struct thread_control_block, elem));
}

void 
uthreads_sem_wait(uthreads_sem_t s)
{
    if (s->count == 0) {
        list_push_back(&s->waiters, &uthreads_current()->elem);
        uthreads_block();
    }
    s->count--;
}
