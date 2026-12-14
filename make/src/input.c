#include "io.h"
#include "rng.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>

static int allocate(LabInput *in, size_t n) {
    if (n > SIZE_MAX / (3 * sizeof(uint32_t)))
        return 0;
    in->n = n;
    if (n == 0)
        return 1;
    in->out = malloc(3 * n * sizeof(uint32_t));
    if (!in->out)
        return 0;
    in->a = in->out + n;
    in->b = in->out + 2 * n;
    return 1;
}

static int natural(const char *text, uint64_t *value) {
    if (!isdigit((unsigned char)text[0]))
        return 0;
    char *end;
    errno = 0;
    uintmax_t x = strtoumax(text, &end, 10);
    if (errno || *end || x > UINT64_MAX)
        return 0;
    *value = x;
    return 1;
}

static int token(FILE *file, char *text, size_t capacity) {
    int c;
    do {
        c = fgetc(file);
    } while (c != EOF && isspace(c));
    size_t i = 0;
    while (c != EOF && !isspace(c)) {
        if (i + 1 == capacity || c == 0)
            return 0;
        text[i++] = (char)c;
        c = fgetc(file);
    }
    text[i] = '\0';
    return i > 0 && !ferror(file);
}

int read_arrays(LabInput *in, FILE *file) {
    char text[64];
    uint64_t n;
    if (!token(file, text, sizeof text) || !natural(text, &n) ||
        n > SIZE_MAX || !allocate(in, (size_t)n))
        return 0;
    for (size_t i = n; i < 3 * n; ++i) {
        if (!token(file, text, sizeof text))
            return 0;
        char *end;
        errno = 0;
        intmax_t x = strtoimax(text, &end, 10);
        if (errno || *end || end == text)
            return 0;
        if (in->is_signed ? (x < INT32_MIN || x > INT32_MAX) : (x < 0 || x > UINT32_MAX))
            return 0;
        in->out[i] = (uint32_t)x;
    }
    return 1;
}

int generate_arrays(LabInput *in, int argc, char **argv) {
    uint64_t n = 4;
    uint64_t state = 9;
    if (argc > 3 || (argc > 1 && !natural(argv[1], &n)) ||
        (argc > 2 && !natural(argv[2], &state)) ||
        n > SIZE_MAX || !allocate(in, (size_t)n))
        return 0;
    uint32_t offset = in->is_signed ? 5 : 0;
    for (size_t i = 0; i < n; ++i) {
        in->out[n + i] = lab_between(&state, 0, 10) - offset;
        in->out[2 * n + i] = lab_between(&state, 0, 10) - offset;
    }
    return 1;
}
