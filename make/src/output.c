#include "io.h"

#include <inttypes.h>

static void row(const char *name, const uint32_t *array, size_t n, int signed_mode) {
    printf("%s:", name);
    for (size_t i = 0; i < n; ++i) {
        if (signed_mode)
            printf(" %" PRId32, (int32_t)array[i]);
        else
            printf(" %" PRIu32, array[i]);
    }
    putchar('\n');
}

int print_arrays(const LabInput *in) {
    row("a", in->a, in->n, in->is_signed);
    row("b", in->b, in->n, in->is_signed);
    row("max", in->out, in->n, in->is_signed);
    return fflush(stdout) == 0 && !ferror(stdout);
}
