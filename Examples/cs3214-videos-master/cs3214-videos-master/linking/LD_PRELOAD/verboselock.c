/*
 * Intercept pthread_mutex_lock/pthread_mutex_unlock and display
 * a message and a backtrace for each call.
 *
 * Written for CS 3204 Virginia Tech, Summer 2020.
 *
 * Godmar Back <godmar@gmail.com>
 */
#include <execinfo.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#define __USE_GNU 1     /* for RTLD_NEXT */
#include <dlfcn.h>

static int (*real_pthread_mutex_lock)(pthread_mutex_t *);
static int (*real_pthread_mutex_unlock)(pthread_mutex_t *);

/* 
 * Find symbol values for pthread_mutex_lock and pthread_mutex_unlock
 * from the next library in the link chain.
 */
static void
init()
{
    static int inited;

    if (inited++ > 0) {
        return;
    }

    real_pthread_mutex_lock = dlsym(RTLD_NEXT, "pthread_mutex_lock");
    if (!real_pthread_mutex_lock) {
        printf("error in dlsym pthread_mutex_lock %s\n", dlerror());
        exit(-1);
    }

    real_pthread_mutex_unlock = dlsym(RTLD_NEXT, "pthread_mutex_unlock");
    if (!real_pthread_mutex_unlock) {
        printf("error in dlsym pthread_mutex_unlock %s\n", dlerror());
        exit(-1);
    }
}

// https://www.gnu.org/software/libc/manual/html_node/Backtraces.html
/* Obtain a backtrace and print it to stdout. */
void
print_trace (void)
{
  void *array[10];
  size_t size;
  char **strings;
  size_t i;

  size = backtrace (array, 10);
  strings = backtrace_symbols (array, size);

  printf ("Obtained %zd stack frames.\n", size);

  for (i = 0; i < size; i++) {
     printf ("%s\n", strings[i]);
  }

  free (strings);
}

int 
pthread_mutex_lock(pthread_mutex_t *mutex)
{
    init();
    printf("pthread_mutex_lock: Locking mutex located at %p, called from\n", mutex);
    print_trace();
    return real_pthread_mutex_lock(mutex);
}

int 
pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    init();
    printf("pthread_mutex_unlock: Unlocking mutex located at %p, called from\n", mutex);
    print_trace();
    return real_pthread_mutex_unlock(mutex);
}
