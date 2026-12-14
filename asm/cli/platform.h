#ifndef SP9_PLATFORM_H
#define SP9_PLATFORM_H
#include <stddef.h>
#include <stdint.h>
long linux_call(long nr, long a, long b, long c, long d, long e, long f);
void *platform_alloc(size_t bytes);
void platform_free(void *memory, size_t bytes);
int platform_write(int fd, const char *text, size_t count);
int platform_seed(uint64_t *seed);
int lab_cli(int argc, char **argv);
#endif
