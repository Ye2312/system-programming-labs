#define _POSIX_C_SOURCE 200809L
#include "platform.h"
#include <errno.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
void *platform_alloc(size_t bytes) { return malloc(bytes); }
void platform_free(void *memory, size_t bytes) { (void)bytes; free(memory); }
int platform_write(int fd, const char *text, size_t count) {
    while (count) {
        ssize_t n = write(fd, text, count);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        text += n;
        count -= (size_t)n;
    }
    return 1;
}
int platform_seed(uint64_t *seed) {
    struct timespec now;
    if (clock_gettime(CLOCK_REALTIME, &now)) return 0;
    *seed = (uint64_t)now.tv_sec * 1000000000 + (uint64_t)now.tv_nsec;
    return 1;
}
int main(int argc, char **argv) { return lab_cli(argc, argv); }
