.intel_syntax noprefix
#include "state.inc"

.section .text
.global solve_base
.type solve_base, @function
solve_base:
    xor eax, eax
    mov ecx, 15
.Lbase_pair:
    mov edx, edi
    and edx, 1
    shr edi, 1
    mov esi, edi
    and esi, 1
    cmp edx, esi
    je .Lbase_same
    inc eax
.Lbase_same:
    dec ecx
    jnz .Lbase_pair
    ret
.size solve_base, .-solve_base

.global solve_base8
.type solve_base8, @function
solve_base8:
    xor eax, eax
    mov ecx, 7
.Lbyte_pair:
    mov edx, edi
    and edx, 3
    cmp edx, 1
    je .Lbyte_diff
    cmp edx, 2
    jne .Lbyte_next
.Lbyte_diff:
    inc eax
.Lbyte_next:
    shr edi, 1
    dec ecx
    jnz .Lbyte_pair
    ret
.size solve_base8, .-solve_base8

.macro transitions name, width
.if (\width != 8) && (\width != 16) && (\width != 32) && (\width != 64)
    .error "width must be 8, 16, 32 or 64"
.endif
    .global \name
    .type \name, @function
\name:
    mov rdx, rdi
    shr rdx, 1
    xor rdi, rdx
    shl rdi, (65-\width)
    shr rdi, (65-\width)
    xor eax, eax
    test rdi, rdi
    jz .Lfinished\@
.Lclear\@:
    inc eax
    lea rdx, [rdi-1]
    and rdi, rdx
    jnz .Lclear\@
.Lfinished\@:
    ret
    .size \name, .-\name
.endm

transitions solve_mod, 16
transitions solve_mod8, 8

#ifdef SELFTEST

.type next_random, @function
next_random:
    mov eax, DWORD PTR seed[rip]
    mov ecx, eax
    shl ecx, 13
    xor eax, ecx
    mov ecx, eax
    shr ecx, 17
    xor eax, ecx
    mov ecx, eax
    shl ecx, 5
    xor eax, ecx
    mov DWORD PTR seed[rip], eax
    ret
.size next_random, .-next_random
#endif

#ifdef PRINT_RESULT
.type print_result, @function
print_result:
    sub rsp, 8
    lea rsi, [rsp+6]
    mov BYTE PTR [rsi+1], 10
    mov edx, 2
    cmp eax, 10
    jb .Lunits
    sub eax, 10
    mov BYTE PTR [rsi-1], '1'
    inc edx
.Lunits:
    add al, '0'
    mov BYTE PTR [rsi], al
    cmp edx, 2
    je .Lwrite
    dec rsi
.Lwrite:
    mov eax, 1
    mov edi, 1
    syscall
    cmp rax, -4
    je .Lwrite
    test rax, rax
    jle .Lwrite_done
    add rsi, rax
    sub rdx, rax
    jnz .Lwrite
.Lwrite_done:
    add rsp, 8
    ret
.size print_result, .-print_result
#endif

.global _start
.type _start, @function
_start:
#ifdef SELFTEST
    call next_random
    mov r13d, eax
    xor r12d, r12d
.Lword_tests:
    mov eax, r12d
    xor eax, r13d
    mov WORD PTR input[rip], ax
#endif
    movzx edi, WORD PTR input[rip]
    call solve_base
    mov BYTE PTR res_base[rip], al
    movzx edi, WORD PTR input[rip]
    call solve_mod
    mov BYTE PTR res_mod[rip], al
    cmp al, BYTE PTR res_base[rip]
    sete BYTE PTR ok[rip]
#ifdef SELFTEST
    je .Lnext_word
    inc QWORD PTR mismatches[rip]
.Lnext_word:
    inc r12d
    cmp r12d, 65536
    jne .Lword_tests
    xor r12d, r12d
.Lbyte_tests:
    mov edi, r12d
    call solve_base8
    mov r14d, eax
    mov edi, r12d
    call solve_mod8
    cmp eax, r14d
    je .Lnext_byte
    inc QWORD PTR mismatches[rip]
.Lnext_byte:
    inc r12d
    cmp r12d, 256
    jne .Lbyte_tests
    xor edi, edi
    cmp QWORD PTR mismatches[rip], 0
    setne dil
#else
#ifdef PRINT_RESULT
    movzx eax, BYTE PTR res_base[rip]
    call print_result
#endif
    movzx edi, BYTE PTR ok[rip]
    xor edi, 1
#endif
    mov eax, 60
.global done
done:
    syscall
.size _start, .-_start

.section .note.GNU-stack,"",@progbits
