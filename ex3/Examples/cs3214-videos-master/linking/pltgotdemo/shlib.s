	.file	"shlib.c"
	.text
	.section	.rodata.str1.8,"aMS",@progbits,1
	.align 8
.LC0:
	.string	"shlibgetglobal called, &shlibglobal = %p\n"
	.text
	.p2align 4,,15
	.globl	shlibgetglobal
	.type	shlibgetglobal, @function
shlibgetglobal:
.LFB23:
	.cfi_startproc
	pushq	%rbx
	.cfi_def_cfa_offset 16
	.cfi_offset 3, -16
	movq	shlibglobal@GOTPCREL(%rip), %rbx
	leaq	.LC0(%rip), %rsi
	movl	$1, %edi
	xorl	%eax, %eax
	movq	%rbx, %rdx
	call	__printf_chk@PLT
	movl	(%rbx), %eax
	popq	%rbx
	.cfi_def_cfa_offset 8
	ret
	.cfi_endproc
.LFE23:
	.size	shlibgetglobal, .-shlibgetglobal
	.section	.rodata.str1.8
	.align 8
.LC1:
	.string	"accessmainglobal called, &mainglobal = %p, value = %d\n"
	.text
	.p2align 4,,15
	.globl	accessmainglobal
	.type	accessmainglobal, @function
accessmainglobal:
.LFB24:
	.cfi_startproc
	movq	mainglobal@GOTPCREL(%rip), %rdx
	leaq	.LC1(%rip), %rsi
	movl	$1, %edi
	xorl	%eax, %eax
	movl	(%rdx), %ecx
	jmp	__printf_chk@PLT
	.cfi_endproc
.LFE24:
	.size	accessmainglobal, .-accessmainglobal
	.comm	shlibglobal,4,4
	.ident	"GCC: (Ubuntu 7.5.0-3ubuntu1~18.04) 7.5.0"
	.section	.note.GNU-stack,"",@progbits
