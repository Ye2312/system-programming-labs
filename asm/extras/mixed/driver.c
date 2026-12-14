#include <stddef.h>
#include <stdint.h>

extern void max_block(const uint32_t *a, const uint32_t *b, uint32_t *out,
                      size_t n, unsigned is_signed);

int verify(void) {
    static const uint32_t a[] = { UINT32_MAX, 0x80000000u, 3, 7 };
    static const uint32_t b[] = { 1, 0x7fffffffu, 9, 7 };
    static const uint32_t expected[2][4] = {
        { UINT32_MAX, 0x80000000u, 9, 7 },
        { 1, 0x7fffffffu, 9, 7 }
    };
    for (unsigned mode = 0; mode < 2; ++mode) {
        uint32_t out[4];
        max_block(a, b, out, 4, mode);
        for (size_t i = 0; i < 4; ++i)
            if (out[i] != expected[mode][i])
                return 1;
    }
    max_block(0, 0, 0, 0, 1);
    return 0;
}

#ifdef _WIN32
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned status);
void entry_windows(void) {
    ExitProcess((unsigned)verify());
}
#endif
