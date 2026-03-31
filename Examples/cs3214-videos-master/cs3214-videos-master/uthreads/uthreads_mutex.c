#include "uthreads.h"
#include "list.h"

void uthreads_mutex_init(uthreads_mutex_t m)
{
    m->holder = NULL;
    list_init(&m->waiters);
}

void uthreads_mutex_lock(uthreads_mutex_t m)
{
    uthreads_t current = uthreads_current();
    if (m->holder) {
        list_push_back(&m->waiters, &current->elem);
        uthreads_block(current);
    }
    m->holder = current;
}

void uthreads_mutex_unlock(uthreads_mutex_t m)
{
    m->holder = NULL;
    if (!list_empty(&m->waiters)) {
        uthreads_t u = list_entry(list_pop_front(&m->waiters), struct thread_control_block, elem);
        uthreads_unblock(u);
    }
}
