.intel_syntax noprefix
.globl _start
.type _start,@function
.text
_start:
    call verify
    mov edi, eax
    mov eax, 60
    syscall
.size _start, .-_start
.section .note.GNU-stack,"",@progbits
