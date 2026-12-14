.option norvc
.option norelax
#include "state.inc"

.text
.globl solve_base
.type solve_base, @function
solve_base:
    li t0, 15
    li t1, 0
.Lpair:
    andi t2, a0, 1
    srli a0, a0, 1
    andi t3, a0, 1
    beq t2, t3, .Lsame
    addi t1, t1, 1
.Lsame:
    addi t0, t0, -1
    bnez t0, .Lpair
    mv a0, t1
    ret
.size solve_base, .-solve_base

.globl solve_base8
.type solve_base8, @function
solve_base8:
    li t0, 7
    li t1, 0
    li t3, 1
    li t4, 2
.Lbytepair:
    andi t2, a0, 3
    beq t2, t3, .Ladd
    bne t2, t4, .Lskip
.Ladd:
    addi t1, t1, 1
.Lskip:
    srli a0, a0, 1
    addi t0, t0, -1
    bnez t0, .Lbytepair
    mv a0, t1
    ret
.size solve_base8, .-solve_base8

.macro transitions name, width
.if (\width != 8) && (\width != 16) && (\width != 32) && (\width != 64)
    .error "width must be 8, 16, 32 or 64"
.endif
    .globl \name
    .type \name, @function
\name:
    srli t0, a0, 1
    xor t0, a0, t0
    slli t0, t0, (65-\width)
    srli t0, t0, (65-\width)
    li a0, 0
    beqz t0, .Lrvdone\@
.Lclear\@:
    addi a0, a0, 1
    addi t1, t0, -1
    and t0, t0, t1
    bnez t0, .Lclear\@
.Lrvdone\@:
    ret
    .size \name, .-\name
.endm
transitions solve_mod, 16
transitions solve_mod8, 8

#ifdef SELFTEST
.type next_random, @function
next_random:
    lla t1, seed
    lw a0, 0(t1)
    slliw t0, a0, 13
    xor a0, a0, t0
    srliw t0, a0, 17
    xor a0, a0, t0
    slliw t0, a0, 5
    xor a0, a0, t0
    sw a0, 0(t1)
    ret
.size next_random, .-next_random
#endif

.globl _start
.type _start, @function
_start:
    lla s0, input
    lla s1, res_base
    lla s2, res_mod
    lla s3, ok
#ifdef SELFTEST
    call next_random
    mv s4, a0
    li s5, 0
    li s6, 65536
    li s7, 0
.Lword_tests:
    xor t0, s4, s5
    sh t0, 0(s0)
#endif
    lhu a0, 0(s0)
    call solve_base
    sb a0, 0(s1)
    lhu a0, 0(s0)
    call solve_mod
    sb a0, 0(s2)
    lbu t0, 0(s1)
    xor t0, t0, a0
    seqz t0, t0
    sb t0, 0(s3)
#ifdef SELFTEST
    xori t0, t0, 1
    add s7, s7, t0
    addi s5, s5, 1
    bne s5, s6, .Lword_tests
    li s5, 0
    li s6, 256
.Lbyte_tests:
    mv a0, s5
    call solve_base8
    mv s4, a0
    mv a0, s5
    call solve_mod8
    xor t0, a0, s4
    snez t0, t0
    add s7, s7, t0
    addi s5, s5, 1
    bne s5, s6, .Lbyte_tests
    lla t1, mismatches
    sd s7, 0(t1)
    snez a0, s7
#else
    xori a0, t0, 1
#endif
    li a7, 93
.globl done
done:
    ecall
.size _start, .-_start
.section .note.GNU-stack,"",@progbits
