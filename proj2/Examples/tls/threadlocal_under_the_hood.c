#include <pthread.h>
#include <stdio.h>

_Thread_local int counter;

void *increment(void *_ignore)
{
    counter++;
    /* On current Linux/x86_64, this compiles to
     *
        movl    %fs:counter@tpoff, %eax
        addl    $1, %eax
        movl    %eax, %fs:counter@tpoff

        %fs is a segment register, which points to a
        segment - a continuous region of addresses from
        [base, base + size)

        The kernel maintains the segment as part of the
        per-thread state on a context switch, making these
        accesses as fast as accessing regular global
        variables.

        The main thread performs an
            arch_prctl(ARCH_SET_FS, base) 
        system call to have the kernel set its segment.
        Each subsequent thread (started with the clone()
        system call) will pass their segment using the tls=
        argument and the CLONE_SETTLS option.
     */
    printf("my counter is at %p\n", &counter);
    return NULL;
}

int
main()
{
    pthread_t t;
    increment(NULL);
    pthread_create(&t, NULL, increment, NULL);
    pthread_join(t, NULL);
}
