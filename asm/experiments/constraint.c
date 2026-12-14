#include <stdio.h>

__attribute__((noinline)) static int add_twice(int a, int b) {
    int r;
#ifdef BROKEN
    __asm__("lea %0, [%1+%1]\n\tadd %0, %2" : "=a"(r) : "r"(a), "a"(b) : "cc");
#else
    __asm__("lea %0, [%1+%1]\n\tadd %0, %2" : "=&r"(r) : "r"(a), "a"(b) : "cc");
#endif
    return r;
}

int main(int argc, char **argv) {
    (void)argv;
    int a = argc % 100 + 2, b = argc % 100 + 4;
    int got = add_twice(a, b);
    int expected = a + a + b;
    printf("got=%d expected=%d\n", got, expected);
    return got != expected;
}
