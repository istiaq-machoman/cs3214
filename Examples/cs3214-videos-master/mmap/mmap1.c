/* 
 * mmap() example 1.
 * Output to a file via mmap()
 *
 * G. Back CS 3214 Fall 2009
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
    int fd = open(av[1], O_RDONLY);
    assert (fd != -1);

    off_t filesize = lseek(fd, 0, SEEK_END);
    assert (filesize != (off_t) -1);

    size_t pgsize = getpagesize();
    size_t mapsize = (filesize + pgsize - 1) & ~(pgsize-1);

    void *addr = mmap(NULL, mapsize, PROT_READ, MAP_PRIVATE, fd, 0);
    if (addr == MAP_FAILED) {
        perror("mmap"); exit(-1);
    }
    assert (close(fd) == 0);

    // access file data like memory
    char *start = addr, *end = addr + filesize;
    while (start < end)
        fputc(*start++, stdout);
    return 0;
}
