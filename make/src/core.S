#include "layout.h"
.text
.intel_syntax noprefix

.macro SELECT_LOOP condition
1:  mov eax, DWORD PTR [rdi + r15*4]
    mov edx, DWORD PTR [rsi + r15*4]
    cmp eax, edx
    \condition eax, edx
    mov DWORD PTR [rcx + r15*4], eax
    inc r15
    cmp r15, rbx
    jb 1b
.endm

.globl lab_asm
.type lab_asm,@function
lab_asm:
    test rdi, rdi
    jz .Lbad
    cmp DWORD PTR [rdi + IN_TAG], ASM_TAG
    jne .Lbad
    cmp DWORD PTR [rdi + IN_SIGNED], 1
    ja .Lbad
    mov rax, QWORD PTR [rdi + IN_N]
    mov rcx, rax
    shr rcx, 62
    jnz .Loverflow
    test rax, rax
    jz .Lenter
    cmp QWORD PTR [rdi + IN_A], 0
    je .Lbad
    cmp QWORD PTR [rdi + IN_B], 0
    je .Lbad
    cmp QWORD PTR [rdi + IN_OUT], 0
    je .Lbad
.Lenter:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r12, rdi
    mov r13, rsi
    mov r14, rdx
    xor r15d, r15d
    test rax, rax
    jz .Lnotify
.Lblock:
    lea rbx, [r15 + ASM_BLOCK]
    cmp rbx, QWORD PTR [r12 + IN_N]
    cmova rbx, QWORD PTR [r12 + IN_N]
    mov rdi, QWORD PTR [r12 + IN_A]
    mov rsi, QWORD PTR [r12 + IN_B]
    mov rcx, QWORD PTR [r12 + IN_OUT]
    cmp DWORD PTR [r12 + IN_SIGNED], 0
    je .Lunsigned
    SELECT_LOOP cmovl
    jmp .Lnotify
.Lunsigned:
    SELECT_LOOP cmovb
.Lnotify:
    test r13, r13
    jz .Lmore
    mov rdi, r15
    mov rsi, r14
    call r13
.Lmore:
    cmp r15, QWORD PTR [r12 + IN_N]
    jb .Lblock
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    xor eax, eax
    ret
.Lbad:
    mov eax, ASM_BADARG
    ret
.Loverflow:
    mov eax, ASM_OVERFLOW
    ret
.size lab_asm, .-lab_asm
.section .note.GNU-stack,"",@progbits
