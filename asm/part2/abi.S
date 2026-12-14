#include "asm_platform.h"
#if defined(__x86_64__)
#include "abi_x86.inc"
#elif defined(__riscv) && __riscv_xlen == 64
#include "abi_rv.inc"
#else
#error Unsupported ABI
#endif
#ifndef __APPLE__
.section .note.GNU-stack,"",@progbits
#endif
