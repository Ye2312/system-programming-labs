#include <stddef.h>
#include <stdint.h>

uint32_t indexed(const uint32_t *a, size_t i) { return a[i]; }
uint32_t int_next(const uint32_t *a, int i) { return a[i + 1]; }
uint32_t unsigned_next(const uint32_t *a, unsigned i) { return a[i + 1]; }
uint32_t size_next(const uint32_t *a, size_t i) { return a[i + 1]; }

void int_loop(const int32_t *a, const int32_t *b, int32_t *out, int n) {
    for (int i = 0; i < n; ++i)
        out[i] = a[i] > b[i] ? a[i] : b[i];
}
void size_loop(const int32_t *a, const int32_t *b, int32_t *out, size_t n) {
    for (size_t i = 0; i < n; ++i)
        out[i] = a[i] > b[i] ? a[i] : b[i];
}
int32_t signed_max(int32_t a, int32_t b) { return a > b ? a : b; }
uint32_t unsigned_max(uint32_t a, uint32_t b) { return a > b ? a : b; }
uint64_t divide7(uint64_t x) { return x / 7u; }
uint64_t fingerprint(void) { return UINT64_C(0x123456789abcdef0); }

void batch(uint32_t *restrict out, const uint32_t *restrict a,
           const uint32_t *restrict b, size_t n) {
    for (size_t i = 0; i < n; ++i)
        out[i] = a[i] > b[i] ? a[i] : b[i];
}
