/* 
 * mmap() example 2/3.
 */
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <assert.h>
#include <semaphore.h>

int
main(int ac, char *av[])
{
    size_t sz = getpagesize();
    void *addr = mmap(NULL, sz, 
                      PROT_READ | PROT_WRITE, 
                      MAP_ANONYMOUS | MAP_SHARED, -1, 0);   // try MAP_PRIVATE
    assert (addr != MAP_FAILED);
    printf("Memory mapped at %p\n", addr);
    
    int i, *ia = addr;  // treat mapped area as int []
    if (fork() == 0) {
        for (i = 0; i < 10; i++)        // child
            ia[i] = i;
    } else {
        wait(NULL);
        for (i = 0; i < 10; i++)        // parent
            printf("%d ", ia[i]);
        printf("\n");
    }

    return 0;
}
