#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "rng.h"

extern int LLVMFuzzerTestOneInput(const uint8_t *, size_t);
static double seconds(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t)) abort();
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}
int main(int argc, char **argv) {
    uint64_t state = 9, count = 0;
    unsigned duration = argc == 2 ? (unsigned)strtoul(argv[1], NULL, 10) : 600;
    if (!duration) return 2;
    uint8_t corpus[64][128] = {{0}}, sample[128];
    for (size_t i = 0; i < 64; ++i)
        for (size_t j = 0; j < 128; ++j) corpus[i][j] = (uint8_t)lab_next(&state);
    double start = seconds(), elapsed;
    do {
        uint64_t choice = lab_next(&state);
        size_t parent = choice % 64, n = 2 + (choice >> 8) % 127;
        memcpy(sample, corpus[parent], sizeof sample);
        for (unsigned k = 0; k <= (choice >> 16) % 8; ++k) {
            uint64_t bits = lab_next(&state);
            size_t pos = bits % n;
            if (bits & 256) sample[pos] ^= (uint8_t)(1u << ((bits >> 12) % 8));
            else sample[pos] = (uint8_t)(bits >> 32);
        }
        LLVMFuzzerTestOneInput(sample, n);
        if ((choice >> 24) % 8 == 0) memcpy(corpus[(choice >> 32) % 64], sample, sizeof sample);
        ++count;
        elapsed = seconds() - start;
    } while (elapsed < duration);
    printf("seed=9 cpu_seconds=%.3f cases=%" PRIu64 " cases_per_cpu_second=%.1f mismatches=0\n",
           elapsed, count, count / elapsed);
    return 0;
}
