/* 
 * mmap() example 2.
 * Create an anonymous area & inherit by child
 *
 * G. Back CS 3214 Fall 2009
 */
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <assert.h>

int
main(int ac, char *av[])
{
    size_t sz = getpagesize();
    int sharedflag = ac < 2 || strcmp(av[1], "-private") 
                        ?  MAP_SHARED : MAP_PRIVATE;
    void *addr = mmap(NULL, sz, 
                      PROT_READ|PROT_WRITE, 
                      MAP_ANONYMOUS | sharedflag, -1, 0);
    assert (addr != MAP_FAILED);
    printf("Memory mapped at %p\n", addr);
    
    int i, *ia = addr;
    if (fork() == 0) {
        for (i = 0; i < 10; i++)        // child
            ia[i] = i;
    } else {
        wait(NULL);     // wait if you don't wait?
        for (i = 0; i < 10; i++)        // parent
            printf("%d ", ia[i]);
        printf("\n");
    }

    return 0;
}
