#include <stddef.h>
#include <stdint.h>

#define NEIGHBOR(type, name) int32_t name(const int32_t *p, type i) {return p[i+1];}
NEIGHBOR(int, at_int)
NEIGHBOR(unsigned, at_unsigned)
NEIGHBOR(size_t, at_size)
#define SUM(type, name) long long name(const int *p, type n) {long long s=0; for(type i=0; i<n; ++i) s+=p[i]; return s;}
SUM(int, sum_int)
SUM(unsigned, sum_unsigned)
SUM(size_t, sum_size)
int32_t max_i(int32_t a, int32_t b) { return a>b ? a:b; }
uint32_t max_u(uint32_t a, uint32_t b) { return a>b ? a:b; }

int read_selected(int a, int b, const volatile int *p, const volatile int *q) {
    if (a>b) return *p;
    return *q;
}
extern int greater(int a);
int choose_call(int a, int b) { return a>b ? greater(a):b; }
