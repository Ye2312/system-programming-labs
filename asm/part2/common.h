#ifndef SP_LAB_COMMON_H
#define SP_LAB_COMMON_H
#include "layout.h"

static inline uint32_t validate(const LabInput *in) {
    if (!in || in->tag != LAB_TAG || in->is_signed > 1)
        return LAB_EBADARG;
    if (in->n > SIZE_MAX / sizeof(*in->out))
        return LAB_EOVERFLOW;
    if (in->n && (!in->a || !in->b || !in->out))
        return LAB_EBADARG;
    return LAB_OK;
}

static inline size_t block_length(size_t remaining) {
    return remaining < LAB_BLOCK ? remaining : LAB_BLOCK;
}
#endif
