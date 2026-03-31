/* Example of using thread-local variables to maintain
 * per-thread data.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

// some piece of per-thread data
struct worker {
    uintptr_t id;
};

// C11 _Thread_local requires gcc 4.9 or later
// else use __thread
//
static _Thread_local struct worker * current_worker;

static void identify(void)
{
    if (current_worker != NULL) {
        printf("identify called from worker thread, "
               "current_worker->id = %lu\n", current_worker->id);
    } else {
        printf("identify called from external thread, "
                "current_worker is NULL\n");
    }
}

// ---------------------------------------------------------

static void *
worker_thread_fun(void * _tn)
{
    current_worker = malloc(sizeof *current_worker);
    current_worker->id = (uintptr_t) _tn;
    identify();
    free(current_worker);
    return NULL;
}

static void *
external_thread_func(void * _tn)
{
    identify();
    return NULL;
}

int
main()
{
    uintptr_t i, N = 3;
    pthread_t t[N];
    for (i = 0; i < N; i++)
        pthread_create(t+i, NULL, external_thread_func, NULL);

    for (i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    for (i = 0; i < N; i++)
        pthread_create(t+i, NULL, worker_thread_fun, (void *)i);

    for (i = 0; i < N; i++)
        pthread_join(t[i], NULL);

    printf("main thread: ");
    identify();
    return 0;
}
