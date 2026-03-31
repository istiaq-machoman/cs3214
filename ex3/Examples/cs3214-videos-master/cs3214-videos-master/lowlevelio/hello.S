/*
 * A short assembly program that makes 2 system calls to output
 * "Hello, World\n" to its standard output stream
 *
 * Build with
 *  gcc -c hello.S
 *  ld hello.o -o hello
 *
 * Written by G. Back for CS 3214 Summer 2020
 */
#include <asm/unistd.h>

    .section .rodata
hello:
    .string  "Hello, World\n"
    hello_len = . - hello

    .text
    .globl _start
_start:
    // call write(1, hello, sizeof hello);
    mov $__NR_write, %rax
    mov $1, %rdi 
    lea hello(%rip), %rsi 
    mov $hello_len, %rdx
    syscall

    // call exit(0)
    mov $__NR_exit_group, %rax
    mov $0, %rdi 
    syscall

