.intel_syntax noprefix
.text
.globl max_block
#ifndef _WIN32
.type max_block,@function
#endif

max_block:
#ifdef _WIN32
    mov r10, rcx
    mov r11, rdx
    mov rcx, r8
    mov rdx, r9
    mov eax, dword ptr [rsp + 40]
#else
    mov r10, rdi
    mov r11, rsi
    xchg rcx, rdx
    mov eax, r8d
#endif
    test rdx, rdx
    jz .Lend
    test eax, eax
    jnz .Lsigned

.macro select_loop name, condition
.L\name:
    mov eax, dword ptr [r10]
    mov r8d, dword ptr [r11]
    cmp eax, r8d
    cmov\condition eax, r8d
    mov dword ptr [rcx], eax
    add r10, 4
    add r11, 4
    add rcx, 4
    dec rdx
    jnz .L\name
    ret
.endm
    select_loop unsigned, b
    select_loop signed, l
.Lend:
    ret
#ifndef _WIN32
.size max_block, .-max_block
.section .note.GNU-stack,"",@progbits
#endif
