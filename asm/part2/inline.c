#include "common.h"

#if defined(__x86_64__)
#define MAX_BLOCK(CONDITION)                                                \
    __asm__ volatile (                                                      \
        "xor %[i], %[i]\n\t"                                               \
        ".Lmax%=: mov eax, DWORD PTR [%[a] + 4*%[i]]\n\t"                        \
        "mov edx, DWORD PTR [%[b] + 4*%[i]]\n\t"                           \
        "cmp eax, edx\n\t" CONDITION " eax, edx\n\t"                        \
        "mov DWORD PTR [%[out] + 4*%[i]], eax\n\t"                          \
        "inc %[i]\n\tcmp %[i], %[count]\n\tjb .Lmax%="                           \
        : [i] "=&r"(index)                                                  \
        : [a] "r"(a), [b] "r"(b), [out] "r"(out), [count] "r"(count)        \
        : "eax", "edx", "cc", "memory")
#elif defined(__riscv) && __riscv_xlen == 64
#define MAX_BLOCK(CONDITION)                                                \
    __asm__ volatile (                                                      \
        "li %[i], 0\n\t"                                                    \
        "1: slli t0, %[i], 2\n\t"                                          \
        "add t1, %[a], t0\n\tlw t1, 0(t1)\n\t"                             \
        "add t2, %[b], t0\n\tlw t2, 0(t2)\n\t"                             \
        CONDITION " t3, t1, t2\n\tneg t3, t3\n\t"                           \
        "xor t2, t2, t1\n\tand t2, t2, t3\n\txor t1, t1, t2\n\t"           \
        "add t0, %[out], t0\n\tsw t1, 0(t0)\n\t"                           \
        "addi %[i], %[i], 1\n\tbltu %[i], %[count], 1b"                     \
        : [i] "=&r"(index)                                                  \
        : [a] "r"(a), [b] "r"(b), [out] "r"(out), [count] "r"(count)        \
        : "t0", "t1", "t2", "t3", "memory")
#else
#error Unsupported architecture
#endif

LabResult lab_inline(const LabInput *in, LabProgress progress, void *ctx) {
    LabResult result = { validate(in) };
    if (result.status != LAB_OK)
        return result;
    size_t done = 0;
    do {
        size_t count = block_length(in->n - done);
        if (count) {
            size_t index;
            const uint32_t *a = in->a + done, *b = in->b + done;
            uint32_t *out = in->out + done;
#if defined(__x86_64__)
            if (in->is_signed) { MAX_BLOCK("cmovl"); }
            else { MAX_BLOCK("cmovb"); }
#else
            if (in->is_signed) { MAX_BLOCK("slt"); }
            else { MAX_BLOCK("sltu"); }
#endif
        }
        done += count;
        if (progress)
            progress(done, ctx);
    } while (done < in->n);
    return result;
}
