#include "common.h"

LabResult lab_ref(const LabInput *in, LabProgress progress, void *ctx) {
    LabResult result = { validate(in) };
    if (result.status != LAB_OK)
        return result;
    size_t done = 0;
    do {
        size_t end = done + block_length(in->n - done);
        if (in->is_signed) {
            for (; done < end; ++done) {
                int32_t a = (int32_t)in->a[done], b = (int32_t)in->b[done];
                in->out[done] = (uint32_t)(a > b ? a : b);
            }
        } else {
            for (; done < end; ++done) {
                uint32_t a = in->a[done], b = in->b[done];
                in->out[done] = a > b ? a : b;
            }
        }
        if (progress)
            progress(done, ctx);
    } while (done < in->n);
    return result;
}
