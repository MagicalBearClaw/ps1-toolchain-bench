/* Integer runtime functions. Inputs are volatile so nothing is folded. */
#include <stdint.h>

#include "bench.h"

static volatile uint64_t v[] = {
    1, 2, 3, 10, 0xffffffffull, 0x100000000ull, 0x123456789abcdefull,
    0x7fffffffffffffffull, 0x8000000000000000ull, 0x8000000000000001ull,
    0xffffffffffffffffull, 0xfffffffffffffff6ull,
};
#define N (sizeof v / sizeof v[0])

static volatile uint32_t w[] = {1, 2, 0x80, 0xffff, 0x10000, 0x12345678, 0x80000000, 0xffffffff};
#define NW (sizeof w / sizeof w[0])

static void hex64(uint64_t x) {
    ramsyscall_printf(" %08x%08x", (uint32_t)(x >> 32), (uint32_t)x);
}

int main(void) {
    for (unsigned i = 0; i < N; i++) {
        for (unsigned j = 0; j < N; j++) {
            uint64_t a = v[i], b = v[j];
            ramsyscall_printf("%2d %2d:", i, j);
            hex64(a * b);
            hex64(a / b);
            hex64(a % b);
            /* INT64_MIN / -1 overflows, which is undefined in C. */
            if (!(a == 0x8000000000000000ull && b == 0xffffffffffffffffull)) {
                hex64((uint64_t)((int64_t)a / (int64_t)b));
                hex64((uint64_t)((int64_t)a % (int64_t)b));
            }
            ramsyscall_printf("\n");
        }
    }
    for (unsigned i = 0; i < N; i++) {
        for (unsigned s = 0; s < 64; s += 9) {
            volatile unsigned n = s;
            ramsyscall_printf("shift %2d %2d:", i, s);
            hex64(v[i] << n);
            hex64(v[i] >> n);
            hex64((uint64_t)((int64_t)v[i] >> n));
            ramsyscall_printf("\n");
        }
    }
    for (unsigned i = 0; i < NW; i++) {
        uint32_t a = w[i];
        ramsyscall_printf("bits %d: %d %d %d %d %d %08x\n", i, __builtin_clz(a), __builtin_ctz(a),
                          __builtin_ffs(a), __builtin_popcount(a), __builtin_parity(a),
                          __builtin_bswap32(a));
    }
    for (unsigned i = 0; i < N; i++) {
        uint64_t a = v[i];
        ramsyscall_printf("bits64 %2d: %d %d %d %d %d", i, __builtin_clzll(a), __builtin_ctzll(a),
                          __builtin_ffsll(a), __builtin_popcountll(a), __builtin_parityll(a));
        hex64(__builtin_bswap64(a));
        ramsyscall_printf("\n");
    }
    ramsyscall_printf("done\n");
    bench_exit(0);
}
