global loader

MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
KERNEL_STACK_SIZE equ 4096

extern sum_of_three
extern multiply_two
extern max_of_two
extern kmain

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    push dword 3
    push dword 2
    push dword 1
    call sum_of_three
    add esp, 12
    mov esi, eax

    push dword 5
    push dword 4
    call multiply_two
    add esp, 8
    mov edi, eax

    push dword 9
    push dword 7
    call max_of_two
    add esp, 8

    call kmain

.loop:
    jmp .loop