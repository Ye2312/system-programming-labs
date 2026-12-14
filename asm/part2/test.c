#define _GNU_SOURCE
#include "lab.h"
#include "rng.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

uint64_t abi_invoke(LabSolver, const LabInput *, LabProgress, void *);
void hostile_callback(size_t, void *);

static const LabSolver implementations[] = { lab_asm, lab_inline, lab_ref };
static const char *const names[] = { "asm", "inline", "C" };

#define REQUIRE(condition) do {                                                \
    if (!(condition)) {                                                        \
        fprintf(stderr, "FAIL %s:%d (%s)\n", __FILE__, __LINE__, #condition); \
        exit(1);                                                                \
    }                                                                          \
} while (0)

typedef struct {
    const LabInput *input;
    size_t seen, calls;
    unsigned bad;
} Trace;

static uint32_t expected(const LabInput *in, size_t i) {
    uint32_t a = in->a[i], b = in->b[i];
    uint32_t sign = in->is_signed ? UINT32_C(0x80000000) : 0;
    return (a ^ sign) > (b ^ sign) ? a : b;
}

void record_progress(size_t done, void *ctx, unsigned abi_error) {
    Trace *trace = ctx;
    REQUIRE(trace != NULL);
    trace->bad |= abi_error;
    REQUIRE(done >= trace->seen && done <= trace->input->n);
    REQUIRE(done - trace->seen <= LAB_BLOCK);
    for (size_t i = trace->seen; i < done; ++i)
        REQUIRE(trace->input->out[i] == expected(trace->input, i));
    trace->seen = done;
    ++trace->calls;
}

static void test_abi(void) {
    static uint32_t a[2*LAB_BLOCK + 3], b[2*LAB_BLOCK + 3], out[2*LAB_BLOCK + 3];
    uint64_t state = 37;
    for (size_t i = 0; i < sizeof(a)/sizeof(*a); ++i) {
        a[i] = (uint32_t)lab_next(&state);
        b[i] = (uint32_t)lab_next(&state);
    }
    const size_t sizes[] = { 0, 1, LAB_BLOCK-1, LAB_BLOCK, LAB_BLOCK+1, 2*LAB_BLOCK+3 };
    for (size_t f = 0; f < 3; ++f) {
        for (uint32_t mode = 0; mode < 2; ++mode) {
            for (size_t i = 0; i < sizeof(sizes)/sizeof(*sizes); ++i) {
                LabInput in = { LAB_TAG, mode, sizes[i], a, b, out };
                Trace trace = { &in, 0, 0, 0 };
                memset(out, 0xa5, sizeof(out));
                uint64_t packed = abi_invoke(implementations[f], &in, hostile_callback, &trace);
                REQUIRE(packed == LAB_OK);
                REQUIRE(trace.calls > 0 && !trace.bad && trace.seen == in.n);
            }
        }
        printf("PASS ABI, progress and block boundaries (%s)\n", names[f]);
    }
}

static void test_edges(void) {
    const uint32_t a[] = { 0, 1, 0, UINT32_MAX, 0x80000000, 0x7fffffff, 5 };
    const uint32_t b[] = { 0, 0, UINT32_MAX, 1, 0x7fffffff, 0x80000000, 5 };
    const uint32_t answers[][7] = {
        { 0, 1, UINT32_MAX, UINT32_MAX, 0x80000000, 0x80000000, 5 },
        { 0, 1, 0, 1, 0x7fffffff, 0x7fffffff, 5 }
    };
    for (size_t f = 0; f < 3; ++f) {
        for (uint32_t mode = 0; mode < 2; ++mode) {
            uint32_t out[7] = {0};
            LabInput in = { LAB_TAG, mode, 7, a, b, out };
            REQUIRE(implementations[f](&in, NULL, NULL).status == LAB_OK);
            REQUIRE(memcmp(out, answers[mode], sizeof(out)) == 0);
            in = (LabInput){ LAB_TAG, mode, 0, NULL, NULL, NULL };
            REQUIRE(implementations[f](&in, NULL, NULL).status == LAB_OK);
        }
        printf("PASS signed/unsigned extremes, ties and empty arrays (%s)\n", names[f]);
    }
}

static void unexpected_progress(size_t done, void *ctx) {
    (void)done;
    (void)ctx;
    REQUIRE(0 && "callback on invalid input");
}

static void test_errors(void) {
    long page = sysconf(_SC_PAGESIZE);
    REQUIRE(page > 0);
    uint32_t *unreadable = mmap(NULL, (size_t)page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    REQUIRE(unreadable != MAP_FAILED);
    uint32_t out[] = { 3, 5, 7 };
    const uint32_t original[] = { 3, 5, 7 };
    const LabInput bad[] = {
        { LAB_TAG+1, 0, 3, unreadable, unreadable, out },
        { LAB_TAG, UINT32_MAX, 3, unreadable, unreadable, out },
        { LAB_TAG, 1, 3, NULL, unreadable, out },
        { LAB_TAG, 1, 3, unreadable, NULL, out },
        { LAB_TAG, 1, 3, unreadable, unreadable, NULL }
    };
    const LabInput overflow = { LAB_TAG, 0, SIZE_MAX/4 + 1, unreadable, unreadable, out };
    for (size_t f = 0; f < 3; ++f) {
        REQUIRE(abi_invoke(implementations[f], NULL, unexpected_progress, NULL) == LAB_EBADARG);
        for (size_t i = 0; i < sizeof(bad)/sizeof(*bad); ++i) {
            REQUIRE(abi_invoke(implementations[f], &bad[i], unexpected_progress, NULL) == LAB_EBADARG);
            REQUIRE(memcmp(out, original, sizeof(out)) == 0);
        }
        REQUIRE(abi_invoke(implementations[f], &overflow, unexpected_progress, NULL) == LAB_EOVERFLOW);
        REQUIRE(memcmp(out, original, sizeof(out)) == 0);
        printf("PASS parameter errors and allocation overflow (%s)\n", names[f]);
    }
    REQUIRE(munmap(unreadable, (size_t)page) == 0);
}

static void test_guards(void) {
    long page_long = sysconf(_SC_PAGESIZE);
    REQUIRE(page_long >= 1024);
    size_t page = (size_t)page_long;
    unsigned char *mapping[3];
    for (size_t j = 0; j < 3; ++j) {
        mapping[j] = mmap(NULL, 3 * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        REQUIRE(mapping[j] != MAP_FAILED);
    }
    const size_t sizes[] = { 1, 17, page / sizeof(uint32_t) };
    for (size_t side = 0; side < 2; ++side) {
        for (size_t s = 0; s < sizeof(sizes)/sizeof(*sizes); ++s) {
            size_t n = sizes[s];
            uint32_t *buf[3];
            for (size_t j = 0; j < 3; ++j) {
                unsigned char *middle = mapping[j] + page;
                REQUIRE(mprotect(middle, page, PROT_READ | PROT_WRITE) == 0);
                buf[j] = (uint32_t *)(middle + (side ? page - n*sizeof(uint32_t) : 0));
            }
            for (size_t i = 0; i < n; ++i) {
                buf[0][i] = (uint32_t)i + UINT32_C(0x80000000);
                buf[1][i] = (uint32_t)(n-i);
            }
            for (size_t j = 0; j < 2; ++j)
                REQUIRE(mprotect(mapping[j] + page, page, PROT_READ) == 0);
            for (uint32_t mode = 0; mode < 2; ++mode) {
                LabInput in = { LAB_TAG, mode, n, buf[0], buf[1], buf[2] };
                for (size_t f = 0; f < 3; ++f) {
                    for (size_t i = 0; i < n; ++i)
                        buf[2][i] = UINT32_C(0xbadcafe);
                    REQUIRE(implementations[f](&in, NULL, NULL).status == LAB_OK);
                    for (size_t i = 0; i < n; ++i)
                        REQUIRE(buf[2][i] == expected(&in, i));
                }
            }
        }
        printf("PASS guard pages on %s\n", side ? "right" : "left");
    }
    for (size_t j = 0; j < 3; ++j)
        REQUIRE(munmap(mapping[j], 3 * page) == 0);
}

static void test_random(uint64_t seed) {
    uint32_t a[97], b[97], results[3][97];
    uint64_t state = seed;
    for (size_t trial = 0; trial < 100000; ++trial) {
        size_t n = lab_between(&state, 0, 97);
        uint32_t mode = lab_between(&state, 0, 1);
        for (size_t i = 0; i < n; ++i) {
            a[i] = (uint32_t)lab_next(&state);
            b[i] = (uint32_t)lab_next(&state);
        }
        LabInput in = { LAB_TAG, mode, n, a, b, NULL };
        for (size_t f = 0; f < 3; ++f) {
            in.out = results[f];
            memset(in.out, (int)(50*f), n * sizeof(uint32_t));
            REQUIRE(implementations[f](&in, NULL, NULL).status == LAB_OK);
        }
        if (memcmp(results[0], results[2], n*sizeof(uint32_t)) ||
            memcmp(results[1], results[2], n*sizeof(uint32_t))) {
            fprintf(stderr, "FAIL trial=%zu n=%zu signed=%u seed=%" PRIu64 "\n", trial, n, mode, seed);
            exit(1);
        }
    }
    puts("PASS 100000 differential comparisons");
}

int main(int argc, char **argv) {
    uint64_t seed = 9;
    if (argc > 2) return 2;
    if (argc == 2) {
        char *end;
        errno = 0;
        seed = strtoull(argv[1], &end, 0);
        if (errno || !argv[1][0] || argv[1][0] == '-' || *end) return 2;
    }
    printf("seed=%" PRIu64 "\n", seed);
    fflush(stdout);
    test_edges();
    test_errors();
    test_abi();
    test_guards();
    test_random(seed);
    return 0;
}
