#include "platform.h"
#include "lab.h"
#include "rng.h"

typedef LabResult (*Implementation)(const LabInput *, LabProgress, void *);
typedef struct {
    size_t n;
    uint32_t signed_mode, low, high;
    uint64_t seed;
    int quiet, seeded;
    Implementation solve;
} Options;

static int equal(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
static int number(const char *s, uint64_t limit, uint64_t *value) {
    uint64_t v = 0;
    if (!*s) return 0;
    for (; *s; ++s) {
        unsigned d = (unsigned)(*s - '0');
        if (d > 9 || v > (limit - d) / 10) return 0;
        v = v * 10 + d;
    }
    *value = v;
    return 1;
}

static int rank_of(const char *text, uint32_t signed_mode, uint32_t *rank) {
    uint64_t magnitude;
    int negative = *text == '-';
    if (negative && !signed_mode) return 0;
    uint64_t limit = !signed_mode ? UINT32_MAX : negative ? UINT64_C(2147483648) : INT32_MAX;
    if (!number(text + negative, limit, &magnitude)) return 0;
    uint32_t bits = negative ? 0u - (uint32_t)magnitude : (uint32_t)magnitude;
    *rank = bits ^ (signed_mode << 31);
    return 1;
}
static int parse(int argc, char **argv, Options *opt) {
    if (argc < 5) return 0;
    opt->signed_mode = equal(argv[1], "signed");
    if (!opt->signed_mode && !equal(argv[1], "unsigned")) return 0;
    uint64_t n;
    if (!number(argv[2], SIZE_MAX, &n) ||
        !rank_of(argv[3], opt->signed_mode, &opt->low) ||
        !rank_of(argv[4], opt->signed_mode, &opt->high) || opt->low > opt->high) return 0;
    opt->n = (size_t)n;
    opt->solve = lab_asm;
    for (int i = 5; i < argc; ++i) {
        if (equal(argv[i], "--quiet")) opt->quiet = 1;
        else if (equal(argv[i], "--seed") && i + 1 < argc) {
            if (!number(argv[++i], UINT64_MAX, &opt->seed)) return 0;
            opt->seeded = 1;
        } else if (equal(argv[i], "--impl") && i + 1 < argc) {
            const char *name = argv[++i];
            if (equal(name,"asm")) opt->solve = lab_asm;
            else if (equal(name,"inline")) opt->solve = lab_inline;
            else if (equal(name,"ref")) opt->solve = lab_ref;
            else return 0;
        } else return 0;
    }
    return 1;
}
typedef struct { char data[1024]; size_t used; int failed; } Buffer;
static void flush(Buffer *b) {
    if (b->used && !platform_write(1, b->data, b->used)) b->failed = 1;
    b->used = 0;
}
static void put(Buffer *b, char c) {
    if (b->used == sizeof b->data) flush(b);
    b->data[b->used++] = c;
}
static void label(Buffer *b, const char *s) { while (*s) put(b, *s++); }
static void decimal(Buffer *b, uint64_t v) {
    char digits[20];
    size_t n = 0;
    do { digits[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) put(b, digits[--n]);
}
static void row(Buffer *b, const char *name, const uint32_t *v, const Options *o) {
    label(b, name);
    for (size_t i = 0; i < o->n; ++i) {
        uint32_t x = v[i];
        put(b, ' ');
        if (o->signed_mode && x > INT32_MAX) { put(b,'-'); x = 0u - x; }
        decimal(b, x);
    }
    put(b, '\n');
}
static int fail(const char *s) {
    size_t n = 0;
    while (s[n]) ++n;
    platform_write(2, s, n);
    return 1;
}
int lab_cli(int argc, char **argv) {
    Options opt;
    opt.quiet = 0;
    opt.seeded = 0;
    if (!parse(argc, argv, &opt))
        return fail("usage: lab9 signed|unsigned N MIN MAX [--seed U64] [--impl asm|inline|ref] [--quiet]\n");
    if (opt.n > SIZE_MAX / (3 * sizeof(uint32_t))) return fail("array allocation size overflows\n");
    if (!opt.seeded && !platform_seed(&opt.seed)) return fail("clock failed\n");
    size_t bytes = opt.n * (3 * sizeof(uint32_t));
    uint32_t *a = bytes ? platform_alloc(bytes) : NULL;
    if (bytes && !a) return fail("allocation failed\n");
    uint32_t *b = a ? a + opt.n : NULL;
    uint32_t *out = b ? b + opt.n : NULL;
    uint64_t state = opt.seed;
    for (size_t i = 0; i < opt.n; ++i) {
        a[i] = lab_between(&state, opt.low, opt.high) ^ (opt.signed_mode << 31);
        b[i] = lab_between(&state, opt.low, opt.high) ^ (opt.signed_mode << 31);
    }
    LabInput in = {LAB_TAG, opt.signed_mode, opt.n, a, b, out};
    LabResult result = opt.solve(&in, NULL, NULL);
    if (result.status) {
        if (a) platform_free(a, bytes);
        return fail("calculation failed\n");
    }
    Buffer output;
    output.used = 0;
    output.failed = 0;
    label(&output, "seed="); decimal(&output, opt.seed); put(&output, '\n');
    if (!opt.quiet) {
        row(&output,"a:",a,&opt); row(&output,"b:",b,&opt); row(&output,"max:",out,&opt);
    }
    flush(&output);
    if (a) platform_free(a, bytes);
    return output.failed;
}
