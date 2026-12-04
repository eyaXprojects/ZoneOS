MAGIC equ 0x1BADB002
FLAGS equ 0x7
CHECK equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd MAGIC, FLAGS, CHECK
    dd 0, 0, 0, 0, 0
    dd 0, 1024, 768, 32

section .bss
align 16
stack_bottom: resb 16384
stack_top:

section .text
global _start
extern kmain
_start:
    cli
    mov esp, stack_top
    push ebx
    push eax
    call kmain
.hang:
    cli
    hlt
    jmp .hang
