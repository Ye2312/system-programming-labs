.intel_syntax noprefix
.section .text
.globl _start
.type _start,@function
_start:
    xor ebp, ebp
    mov rdi, [rsp]
    lea rsi, [rsp + 8]
    and rsp, -16
    call lab_cli
    mov edi, eax
    mov eax, 60
    syscall
.size _start,.-_start

.globl linux_call
.type linux_call,@function
linux_call:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov r10, r8
    mov r8, r9
    mov r9, [rsp + 8]
    syscall
    ret
.size linux_call,.-linux_call
.section .note.GNU-stack,"",@progbits
