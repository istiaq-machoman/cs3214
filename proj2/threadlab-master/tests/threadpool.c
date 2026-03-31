#define _GNU_SOURCE
#include <semaphore.h>
#include "list.h"
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <time.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include "threadpool.h"

#ifdef __APPLE__
#include <dispatch/dispatch.h>
typedef struct {
    dispatch_semaphore_t sem;
} semaphore_t;
#else
typedef sem_t semaphore_t;
#endif

typedef enum {
    FUTURE_NOT_STARTED,
    FUTURE_STARTED,
    FUTURE_COMPLETED
} future_state_t;

typedef struct future
{
    struct list_elem elem;
    fork_join_task_t func;
    void* data;
    void* ret;
    semaphore_t sem;
    atomic_int state;
    atomic_bool in_queue;
    struct thread_pool* pool;
    int owner_id;
} future;

typedef struct thread_pool
{
    struct list* worker_queues;
    struct list global_queue;
    pthread_mutex_t lock;
    pthread_cond_t thresh;
    pthread_t* tids;
    int numThreads;
    atomic_bool isShuttingDown;
} thread_pool;

static __thread int is_worker = 0;
static __thread struct thread_pool* current_pool = NULL;
static __thread int worker_id = -1;

struct worker_arg {
    struct thread_pool* pool;
    int id;
};

static int semaphore_init(semaphore_t* sem, int pshared, unsigned int value) {
#ifdef __APPLE__
    sem->sem = dispatch_semaphore_create(value);
    return (sem->sem != NULL) ? 0 : -1;
#else
    return sem_init(sem, pshared, value);
#endif
}

static void semaphore_wait(semaphore_t* sem) {
#ifdef __APPLE__
    dispatch_semaphore_wait(sem->sem, DISPATCH_TIME_FOREVER);
#else
    sem_wait(sem);
#endif
}

static void semaphore_post(semaphore_t* sem) {
#ifdef __APPLE__
    dispatch_semaphore_signal(sem->sem);
#else
    sem_post(sem);
#endif
}

static void semaphore_destroy(semaphore_t* sem) {
#ifdef __APPLE__
    (void)sem;
#else
    sem_destroy(sem);
#endif
}

static int has_work_anywhere(struct thread_pool* pool) {
    if (!list_empty(&pool->global_queue)) return 1;
    for (int i = 0; i < pool->numThreads; i++) {
        if (!list_empty(&pool->worker_queues[i])) return 1;
    }
    return 0;
}

static void add_to_worker_queue(struct thread_pool* pool, int wid, struct future* fut) {
    list_push_back(&pool->worker_queues[wid], &fut->elem);
    fut->owner_id = wid;
    atomic_store(&fut->in_queue, true);
}

static void add_to_global_queue(struct thread_pool* pool, struct future* fut) {
    list_push_back(&pool->global_queue, &fut->elem);
    fut->owner_id = -1;
    atomic_store(&fut->in_queue, true);
}

static struct list_elem* get_from_own_queue(struct thread_pool* pool, int wid) {
    if (list_empty(&pool->worker_queues[wid])) return NULL;
    struct list_elem* e = list_pop_back(&pool->worker_queues[wid]);
    if (e) {
        future* f = list_entry(e, future, elem);
        atomic_store(&f->in_queue, false);
        f->owner_id = -2;
    }
    return e;
}

static struct list_elem* get_from_global_queue(struct thread_pool* pool) {
    if (list_empty(&pool->global_queue)) return NULL;
    struct list_elem* e = list_pop_front(&pool->global_queue);
    if (e) {
        future* f = list_entry(e, future, elem);
        atomic_store(&f->in_queue, false);
        f->owner_id = -2;
    }
    return e;
}

static struct list_elem* steal_from_worker(struct thread_pool* pool, int victim_id) {
    if (list_empty(&pool->worker_queues[victim_id])) return NULL;
    struct list_elem* e = list_pop_front(&pool->worker_queues[victim_id]);
    if (e) {
        future* f = list_entry(e, future, elem);
        atomic_store(&f->in_queue, false);
        f->owner_id = -2;
    }
    return e;
}

static bool remove_future_from_queue(struct thread_pool* pool, struct future* fut) {
    if (fut->owner_id == -1) {
        struct list_elem* e;
        for (e = list_begin(&pool->global_queue); e != list_end(&pool->global_queue); e = list_next(e)) {
            future* f = list_entry(e, future, elem);
            if (f == fut) {
                list_remove(e);
                atomic_store(&fut->in_queue, false);
                fut->owner_id = -2;
                return true;
            }
        }
    }
    else if (fut->owner_id >= 0 && fut->owner_id < pool->numThreads) {
        struct list* queue = &pool->worker_queues[fut->owner_id];
        struct list_elem* e;
        for (e = list_begin(queue); e != list_end(queue); e = list_next(e)) {
            future* f = list_entry(e, future, elem);
            if (f == fut) {
                list_remove(e);
                atomic_store(&fut->in_queue, false);
                fut->owner_id = -2;
                return true;
            }
        }
    }
    return false;
}

static void* worker_thread(void* vargp)
{
    struct worker_arg* arg = (struct worker_arg*)vargp;
    thread_pool* pool = arg->pool;
    int id = arg->id;

    is_worker = 1;
    current_pool = pool;
    worker_id = id;
    free(arg);

    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)(uintptr_t)pthread_self();

    while (1)
    {
        struct list_elem* e = NULL;
        future* curr = NULL;

        pthread_mutex_lock(&pool->lock);

        e = get_from_own_queue(pool, id);
        if (!e) e = get_from_global_queue(pool);
        if (!e) {
            int start = rand_r(&seed) % pool->numThreads;
            for (int i = 0; i < pool->numThreads && !e; i++) {
                int victim = (start + i) % pool->numThreads;
                if (victim != id) {
                    e = steal_from_worker(pool, victim);
                }
            }
        }

        if (e) {
            curr = list_entry(e, future, elem);
            atomic_store(&curr->state, FUTURE_STARTED);
            pthread_mutex_unlock(&pool->lock);

            curr->ret = curr->func(curr->pool, curr->data);

            pthread_mutex_lock(&pool->lock);
            atomic_store(&curr->state, FUTURE_COMPLETED);
            semaphore_post(&curr->sem);
            pthread_mutex_unlock(&pool->lock);
        }
        else {
            if (atomic_load(&pool->isShuttingDown) && !has_work_anywhere(pool)) {
                pthread_mutex_unlock(&pool->lock);
                break;
            }

            while (!atomic_load(&pool->isShuttingDown) && !has_work_anywhere(pool)) {
                pthread_cond_wait(&pool->thresh, &pool->lock);
            }
            pthread_mutex_unlock(&pool->lock);
        }
    }

    return NULL;
}

struct thread_pool* thread_pool_new(int nthreads)
{
    if (nthreads <= 0) return NULL;

    thread_pool* pool = malloc(sizeof(thread_pool));
    if (!pool) return NULL;

    pool->worker_queues = malloc(sizeof(struct list) * nthreads);
    if (!pool->worker_queues) {
        free(pool);
        return NULL;
    }

    for (int i = 0; i < nthreads; i++) {
        list_init(&pool->worker_queues[i]);
    }

    list_init(&pool->global_queue);
    pthread_mutex_init(&pool->lock, NULL);
    pthread_cond_init(&pool->thresh, NULL);

    pool->tids = malloc(sizeof(pthread_t) * nthreads);
    if (!pool->tids) {
        free(pool->worker_queues);
        pthread_mutex_destroy(&pool->lock);
        pthread_cond_destroy(&pool->thresh);
        free(pool);
        return NULL;
    }

    atomic_store(&pool->isShuttingDown, false);
    pool->numThreads = nthreads;

    for (int i = 0; i < nthreads; i++) {
        struct worker_arg* arg = malloc(sizeof(struct worker_arg));
        if (!arg) {
            atomic_store(&pool->isShuttingDown, true);
            pthread_cond_broadcast(&pool->thresh);
            for (int j = 0; j < i; j++) pthread_join(pool->tids[j], NULL);
            pthread_mutex_destroy(&pool->lock);
            pthread_cond_destroy(&pool->thresh);
            free(pool->tids);
            free(pool->worker_queues);
            free(pool);
            return NULL;
        }

        arg->pool = pool;
        arg->id = i;

        if (pthread_create(&pool->tids[i], NULL, worker_thread, arg) != 0) {
            free(arg);
            atomic_store(&pool->isShuttingDown, true);
            pthread_cond_broadcast(&pool->thresh);
            for (int j = 0; j < i; j++) pthread_join(pool->tids[j], NULL);
            pthread_mutex_destroy(&pool->lock);
            pthread_cond_destroy(&pool->thresh);
            free(pool->tids);
            free(pool->worker_queues);
            free(pool);
            return NULL;
        }
    }

    return pool;
}

void thread_pool_shutdown_and_destroy(struct thread_pool* pool)
{
    if (!pool) return;

    atomic_store(&pool->isShuttingDown, true);

    pthread_mutex_lock(&pool->lock);
    pthread_cond_broadcast(&pool->thresh);
    pthread_mutex_unlock(&pool->lock);

    for (int i = 0; i < pool->numThreads; i++) {
        pthread_join(pool->tids[i], NULL);
    }

    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->thresh);
    free(pool->tids);
    free(pool->worker_queues);
    free(pool);
}

struct future* thread_pool_submit(
    struct thread_pool* pool,
    fork_join_task_t task,
    void* data)
{
    if (!pool || !task) return NULL;

    future* newFut = malloc(sizeof(future));
    if (!newFut) return NULL;

    newFut->func = task;
    newFut->data = data;
    newFut->ret = NULL;
    atomic_store(&newFut->state, FUTURE_NOT_STARTED);
    atomic_store(&newFut->in_queue, false);
    newFut->pool = pool;
    newFut->owner_id = -1;

    if (semaphore_init(&newFut->sem, 0, 0) != 0) {
        free(newFut);
        return NULL;
    }

    pthread_mutex_lock(&pool->lock);

    if (is_worker) {
        add_to_worker_queue(pool, worker_id, newFut);
    }
    else {
        add_to_global_queue(pool, newFut);
    }

    pthread_cond_signal(&pool->thresh);
    pthread_mutex_unlock(&pool->lock);

    return newFut;
}

void* future_get(struct future* theFuture)
{
    if (!theFuture) return NULL;

    if (!is_worker) {
        semaphore_wait(&theFuture->sem);
        return theFuture->ret;
    }

    struct thread_pool* pool = theFuture->pool;

    while (1) {
        int state = atomic_load(&theFuture->state);

        if (state == FUTURE_COMPLETED) {
            return theFuture->ret;
        }

        if (state == FUTURE_NOT_STARTED && atomic_load(&theFuture->in_queue)) {
            pthread_mutex_lock(&pool->lock);

            if (atomic_load(&theFuture->state) == FUTURE_NOT_STARTED &&
                atomic_load(&theFuture->in_queue)) {

                if (remove_future_from_queue(pool, theFuture)) {
                    atomic_store(&theFuture->state, FUTURE_STARTED);
                    pthread_mutex_unlock(&pool->lock);

                    theFuture->ret = theFuture->func(theFuture->pool, theFuture->data);

                    pthread_mutex_lock(&pool->lock);
                    atomic_store(&theFuture->state, FUTURE_COMPLETED);
                    semaphore_post(&theFuture->sem);
                    pthread_mutex_unlock(&pool->lock);

                    return theFuture->ret;
                }
            }
            pthread_mutex_unlock(&pool->lock);
        }

        semaphore_wait(&theFuture->sem);
    }
}

void future_free(struct future* theFuture)
{
    if (!theFuture) return;
    semaphore_destroy(&theFuture->sem);
    free(theFuture);
}