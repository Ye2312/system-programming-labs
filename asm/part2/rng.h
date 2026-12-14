#ifndef SP_LAB_RNG_H
#define SP_LAB_RNG_H
#include <stdint.h>

static inline uint64_t lab_next(uint64_t *state) {
    uint64_t z = (*state += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

static inline uint32_t lab_between(uint64_t *state, uint32_t low, uint32_t high) {
    const uint64_t width = (uint64_t)high - low + 1;
    const uint64_t threshold = (UINT64_C(0) - width) % width;
    uint64_t bits;
    do {
        bits = lab_next(state);
    } while (bits < threshold);
    return low + (uint32_t)(bits % width);
}
#endif
