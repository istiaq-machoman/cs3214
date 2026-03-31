#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

// weak global scope
int weakbssglobal0;
int weakbssglobal1;
int weakbssglobal2;
int weakbssglobal3;

// strong global scope
int strongglobal0 = 1;
int strongglobal1 = 2;
int strongglobal2 = 3;
int strongglobal3 = 4;

// local scope (uninitialized)
static int bsslocal0;
static int bsslocal1;
static int bsslocal2;
static int bsslocal3;

// local scope (initialized)
static int local0 = 1;
static int local1 = 2;
static int local2 = 3;
static int local3 = 4;

// global scope
const char * mutable_char_ptr = "CS3214";
const char * const immutable_char_ptr = "CS3214";

int
main(int ac, char *av[])
{
    int automaticlocal;
    printf("%p stack &automaticlocal in main\n", &automaticlocal);
    printf("%p stack (main &ac)\n", &ac);

    printf("%p weakbssglobal0\n", &weakbssglobal0);
    printf("%p weakbssglobal1\n", &weakbssglobal1);
    printf("%p weakbssglobal2\n", &weakbssglobal2);
    printf("%p weakbssglobal3\n", &weakbssglobal3);

    printf("%p strongglobal0\n", &strongglobal0);
    printf("%p strongglobal1\n", &strongglobal1);
    printf("%p strongglobal2\n", &strongglobal2);
    printf("%p strongglobal3\n", &strongglobal3);

    printf("%p bsslocal0\n", &bsslocal0);
    printf("%p bsslocal1\n", &bsslocal1);
    printf("%p bsslocal2\n", &bsslocal2);
    printf("%p bsslocal3\n", &bsslocal3);

    printf("%p local0\n", &local0);
    printf("%p local1\n", &local1);
    printf("%p local2\n", &local2);
    printf("%p local3\n", &local3);

    printf("%p mutable char pointer\n", &mutable_char_ptr);
    printf("%p char const pointer\n", &immutable_char_ptr);
    printf("%p string literal %s\n", immutable_char_ptr, immutable_char_ptr);

    printf("%p global func (main)\n", main);
    void * heap = malloc(1);
    printf("%p heap (small malloc)\n", heap);
    heap = malloc(1048576);
    printf("%p heap (large malloc)\n", heap);
}
