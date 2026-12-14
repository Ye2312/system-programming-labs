#ifndef SP_LAB_H
#define SP_LAB_H
#include <stddef.h>
#include <stdint.h>

#define LAB_TAG 9u
#define LAB_BLOCK 4096u
enum { LAB_OK, LAB_EEMPTY, LAB_EOVERFLOW, LAB_EBADARG };

typedef struct {
    uint32_t tag;
    uint32_t is_signed;
    size_t n;
    const uint32_t *a;
    const uint32_t *b;
    uint32_t *out;
} LabInput;

typedef struct { uint32_t status; } LabResult;
typedef void (*LabProgress)(size_t done, void *ctx);
typedef LabResult (*LabSolver)(const LabInput *, LabProgress, void *);

#ifdef __cplusplus
extern "C" {
#endif
LabResult lab_asm(const LabInput *input, LabProgress progress, void *ctx);
LabResult lab_inline(const LabInput *input, LabProgress progress, void *ctx);
LabResult lab_ref(const LabInput *input, LabProgress progress, void *ctx);
#ifdef __cplusplus
}
#endif
#endif
