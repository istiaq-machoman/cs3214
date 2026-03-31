#include <stdio.h>
#include "shlib.h"
#include "main.h"

int mainglobal;

int
main()
{
    printf("shlibglobal = %d\n", shlibgetglobal());
    shlibglobal = 42;
    mainglobal = 55;
    printf("main &shlibglobal = %p\n", &shlibglobal);
    printf("shlibglobal = %d\n", shlibgetglobal());
    accessmainglobal();
}
