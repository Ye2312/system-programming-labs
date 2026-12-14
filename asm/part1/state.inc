#ifndef SEED
#define SEED 1
#endif
#if SEED < 1 || SEED > 0xffffffff
#error "SEED must be between 1 and 4294967295"
#endif

.macro object name, directive, value
    .global \name
    .type \name, @object
\name:
    \directive \value
    .size \name, .-\name
.endm

.section .data
.balign 8
object mismatches, .quad, 0
object seed, .long, SEED
object input, .short, 0x39c6
object res_base, .byte, 0
object res_mod, .byte, 0
object ok, .byte, 0
