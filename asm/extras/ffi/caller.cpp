#include "lab.h"

static void progress(size_t done, void *ctx) {
    *static_cast<size_t *>(ctx) = done;
}

int main() {
    uint32_t a[] = {UINT32_MAX, 3}, b[] = {1, 7}, out[] = {0, 0};
    size_t last = 0;
    LabInput input{LAB_TAG, 1, 2, a, b, out};
    LabResult r = lab_asm(&input, progress, &last);
    if (r.status != LAB_OK || last != 2 || out[0] != 1 || out[1] != 7)
        return 1;
    input.is_signed = 0;
    r = lab_asm(&input, nullptr, nullptr);
    return r.status != LAB_OK || out[0] != UINT32_MAX || out[1] != 7;
}
