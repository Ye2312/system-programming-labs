#ifndef SP_LAYOUT_H
#define SP_LAYOUT_H

#define IN_TAG 0
#define IN_SIGNED 4
#define IN_N 8
#define IN_A 16
#define IN_B 24
#define IN_OUT 32
#define ASM_TAG 9
#define ASM_BLOCK 4096
#define ASM_OK 0
#define ASM_OVERFLOW 2
#define ASM_BADARG 3
#ifndef __ASSEMBLER__
#include "lab.h"
_Static_assert(offsetof(LabInput, tag) == IN_TAG, "tag offset");
_Static_assert(offsetof(LabInput, is_signed) == IN_SIGNED, "mode offset");
_Static_assert(offsetof(LabInput, n) == IN_N, "length offset");
_Static_assert(offsetof(LabInput, a) == IN_A, "first array offset");
_Static_assert(offsetof(LabInput, b) == IN_B, "second array offset");
_Static_assert(offsetof(LabInput, out) == IN_OUT, "result array offset");
_Static_assert(sizeof(LabInput) == 40 && sizeof(LabResult) == 4, "LP64/LLP64 ABI");
_Static_assert(LAB_TAG == ASM_TAG && LAB_BLOCK == ASM_BLOCK, "assembly constants");
_Static_assert(LAB_OK == ASM_OK && LAB_EOVERFLOW == ASM_OVERFLOW && LAB_EBADARG == ASM_BADARG, "status codes");
#endif
#endif
