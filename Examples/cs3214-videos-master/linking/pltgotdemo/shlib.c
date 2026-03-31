#include <stdio.h>
#include "shlib.h"
#include "main.h"

int shlibglobal;

int shlibgetglobal()
{
    printf("shlibgetglobal called, &shlibglobal = %p\n", 
        &shlibglobal);
    return shlibglobal;
}

void accessmainglobal()
{
    printf("accessmainglobal called, &mainglobal = %p, value = %d\n", 
        &mainglobal, mainglobal);
}
