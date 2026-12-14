#include "layout.h"
#include "asm_platform.h"
.text
#if defined(__x86_64__)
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

FUNC(lab_asm)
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
END(lab_asm)
#elif defined(__riscv) && __riscv_xlen == 64
.macro SELECT_LOOP comparison
1:  lw t4, 0(t0)
    lw t5, 0(t1)
    \comparison t6, t4, t5
    neg t6, t6
    xor t5, t5, t4
    and t5, t5, t6
    xor t4, t4, t5
    sw t4, 0(t2)
    addi t0, t0, 4
    addi t1, t1, 4
    addi t2, t2, 4
    addi s3, s3, 1
    bltu s3, s4, 1b
.endm

FUNC(lab_asm)
    beqz a0, .Lbad
    lw t0, IN_TAG(a0)
    li t1, ASM_TAG
    bne t0, t1, .Lbad
    lwu t0, IN_SIGNED(a0)
    li t1, 1
    bgtu t0, t1, .Lbad
    ld t0, IN_N(a0)
    srli t1, t0, 62
    bnez t1, .Loverflow
    beqz t0, .Lenter
    ld t1, IN_A(a0)
    beqz t1, .Lbad
    ld t1, IN_B(a0)
    beqz t1, .Lbad
    ld t1, IN_OUT(a0)
    beqz t1, .Lbad
.Lenter:
    addi sp, sp, -48
    sd ra, 40(sp)
    sd s0, 32(sp)
    sd s1, 24(sp)
    sd s2, 16(sp)
    sd s3, 8(sp)
    sd s4, 0(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    li s3, 0
    beqz t0, .Lnotify
.Lblock:
    li t0, ASM_BLOCK
    add s4, s3, t0
    ld t1, IN_N(s0)
    bleu s4, t1, .Lsize_ready
    mv s4, t1
.Lsize_ready:
    slli t3, s3, 2
    ld t0, IN_A(s0)
    ld t1, IN_B(s0)
    ld t2, IN_OUT(s0)
    add t0, t0, t3
    add t1, t1, t3
    add t2, t2, t3
    lw t3, IN_SIGNED(s0)
    beqz t3, .Lunsigned
    SELECT_LOOP slt
    j .Lnotify
.Lunsigned:
    SELECT_LOOP sltu
.Lnotify:
    beqz s1, .Lmore
    mv a0, s3
    mv a1, s2
    jalr s1
.Lmore:
    ld t0, IN_N(s0)
    bltu s3, t0, .Lblock
    ld s4, 0(sp)
    ld s3, 8(sp)
    ld s2, 16(sp)
    ld s1, 24(sp)
    ld s0, 32(sp)
    ld ra, 40(sp)
    addi sp, sp, 48
    li a0, ASM_OK
    ret
.Lbad:
    li a0, ASM_BADARG
    ret
.Loverflow:
    li a0, ASM_OVERFLOW
    ret
END(lab_asm)
#else
#error Unsupported architecture
#endif
#ifndef __APPLE__
.section .note.GNU-stack,"",@progbits
#endif
