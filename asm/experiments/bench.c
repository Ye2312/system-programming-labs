#define _POSIX_C_SOURCE 200809L
#include "lab.h"
#include "rng.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
static double seconds(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) abort();
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}
static int by_time(const void *va, const void *vb) {
    double a = *(const double *)va, b = *(const double *)vb;
    return (a > b) - (a < b);
}
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    size_t n = (size_t)strtoull(argv[1], NULL, 10);
    if (!n || n > SIZE_MAX / 12) return 2;
    LabSolver solve;
    if (!strcmp(argv[2],"ref")) solve = lab_ref;
    else if (!strcmp(argv[2],"asm")) solve = lab_asm;
    else if (!strcmp(argv[2],"inline")) solve = lab_inline;
    else return 2;
    uint32_t *v = malloc(12 * n);
    if (!v) return 1;
    uint64_t state = 9;
    for (size_t i = 0; i < 2*n; ++i) v[i] = (uint32_t)lab_next(&state);
    LabInput in = { 9, 1, n, v, v+n, v+2*n };
    double times[7];
    size_t repeat = n < 32768 ? 32768 / n : 1;
    for (int r = -1; r < 7; ++r) {
        double start = seconds();
        for (size_t j = 0; j < repeat; ++j)
            if (solve(&in,NULL,NULL).status) return 1;
        double t = (seconds() - start) * 1e9 / ((double)n * repeat);
        if (r >= 0) times[r] = t;
    }
    uint64_t checksum = 0;
    for (size_t i = 0; i < n; ++i) checksum += in.out[i];
    qsort(times, 7, sizeof *times, by_time);
    printf("%s,%zu,%.3f,%.3f,%.3f,%llu\n", argv[2], n, times[0], times[3], times[6],
           (unsigned long long)checksum);
    free(v);
    return 0;
}
