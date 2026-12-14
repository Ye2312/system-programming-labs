#include "platform.h"
extern long linux_call(long nr, long a, long b, long c, long d, long e, long f);
enum { SYS_WRITE = 1, SYS_MMAP = 9, SYS_MUNMAP = 11, SYS_CLOCK_GETTIME = 228 };
void *platform_alloc(size_t bytes) {
    long addr = linux_call(SYS_MMAP, 0, (long)bytes, 3, 0x22, -1, 0);
    return (unsigned long)addr >= (unsigned long)-4095 ? NULL : (void *)addr;
}
void platform_free(void *memory, size_t bytes) {
    linux_call(SYS_MUNMAP, (long)memory, (long)bytes, 0, 0, 0, 0);
}
int platform_write(int fd, const char *text, size_t count) {
    while (count) {
        long n = linux_call(SYS_WRITE, fd, (long)text, (long)count, 0, 0, 0);
        if (n == -4) continue;
        if (n <= 0) return 0;
        text += n;
        count -= (size_t)n;
    }
    return 1;
}
int platform_seed(uint64_t *seed) {
    long now[2];
    if (linux_call(SYS_CLOCK_GETTIME, 0, (long)now, 0, 0, 0, 0)) return 0;
    *seed = (uint64_t)now[0] * 1000000000 + (uint64_t)now[1];
    return 1;
}
