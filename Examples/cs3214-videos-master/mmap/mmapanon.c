/* 
 * Obtain anonymous memory via mmap()
 *
 * G. Back CS 3214 Spring 2020
 */
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <assert.h>

int
main(int ac, char *av[])
{
    void *addr = mmap(NULL, 256 * 1024, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap"); 
        exit(-1);
    }

    printf("obtained memory at %p\n", addr);

    addr = mmap((void*)0x7777777777, 256 * 1024, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap"); 
        exit(-1);
    }

    printf("obtained memory at %p\n", addr);
    return 0;
}
