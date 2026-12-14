#include "lab.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { size_t calls, last, limit; } Trace;
static void report(size_t done, void *p) {
    Trace *trace = p;
    if (done < trace->last || done > trace->limit || done - trace->last > LAB_BLOCK) abort();
    trace->last = done;
    ++trace->calls;
}
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2) return 0;

    uint32_t a[4100], b[4100], actual[4100], expected[4100];
    size_t n = data[0] & 1 ? LAB_BLOCK - 1 + data[1] % 6 : data[1] % 65;
    uint32_t x = 0, y = 0;
    for (size_t i = 0; i < n; ++i) {
        size_t j = i % size;
        x = (x << 8) | data[j];
        y = (y >> 8) | ((uint32_t)data[size - 1 - j] << 24);
        a[i] = x; b[i] = y;
        actual[i] = expected[i] = 0xa55aa55au;
    }
    LabInput in = { LAB_TAG, (data[0] >> 1) & 1, n, a, b, actual };
    switch ((data[0] >> 2) & 7) {
    case 1: in.tag = 0; break;
    case 2: in.is_signed = 2; break;
    case 3: in.a = NULL; break;
    case 4: in.n = SIZE_MAX; break;
    default: break;
    }
    Trace asm_trace = {0,0,n}, ref_trace = {0,0,n};
    LabProgress cb = data[0] & 128 ? report : NULL;
    LabResult result = lab_asm(&in, cb, &asm_trace);
    in.out = expected;
    LabResult ref = lab_ref(&in, cb, &ref_trace);
    if (result.status != ref.status || memcmp(actual, expected, n * sizeof(*actual))) abort();
    if (cb && result.status == LAB_OK &&
        (!asm_trace.calls || !ref_trace.calls || asm_trace.last != n || ref_trace.last != n)) abort();
    if (result.status != LAB_OK && (asm_trace.calls || ref_trace.calls)) abort();
    return 0;
}
