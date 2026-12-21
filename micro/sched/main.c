/* MIC-47 (R3000A scheduling model): loops where the order of loads, ALU work
 * and multiplies decides the cycle count. A scheduler that knows the load
 * delay and the multiplier's latency (6, 9 or 13 cycles by the size of rs)
 * can overlap them; one that does not leaves stalls and NOPs. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define N 256
#define TAPS 8
#define ROUNDS 8

static int16_t samples[N + TAPS];
static int32_t filtered[N];
static uint8_t bytes[N];
static volatile uint32_t seed = 0x2545f491;
static const int16_t coef[TAPS] = {-3, 12, -37, 156, 156, -37, 12, -3};

static uint32_t next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

/* Two loads and a multiply per tap, accumulated in a dependency chain. */
static NOINLINE uint32_t fir(void) {
    uint32_t check = 0;
    for (int i = 0; i < N; i++) {
        int32_t acc = 0;
        for (int k = 0; k < TAPS; k++) acc += samples[i + k] * coef[k];
        filtered[i] = acc >> 8;
        check = (check << 1 | check >> 31) ^ (uint32_t)filtered[i];
    }
    return check;
}

/* Independent loads and ALU work with no multiplies: four sums at once. */
static NOINLINE uint32_t sums(void) {
    uint32_t a = 0, b = 0, c = 0, d = 0;
    for (int i = 0; i < N; i += 4) {
        a += bytes[i];
        b ^= bytes[i + 1] << 3;
        c += bytes[i + 2] * 5u;
        d = (d << 2) - bytes[i + 3];
    }
    return a ^ b ^ c ^ d;
}

/* A multiply whose result is needed late, with loads to hide it behind. */
static NOINLINE uint32_t blend(const int32_t *x, int n, int32_t w) {
    uint32_t check = 0;
    for (int i = 0; i + 1 < n; i++) {
        int32_t p = x[i] * w;
        int32_t q = x[i + 1] - x[i];
        check += (uint32_t)(p >> 4) ^ (uint32_t)q;
    }
    return check;
}

int main(void) {
    uint32_t s = seed;
    for (int i = 0; i < N + TAPS; i++) samples[i] = (int16_t)(next(&s) >> 16);
    for (int i = 0; i < N; i++) bytes[i] = (uint8_t)(next(&s) >> 24);

    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += fir();
        check ^= sums();
        check += blend(filtered, N, 7 + r);
        bytes[r] ^= (uint8_t)check;
    }
    ramsyscall_printf("sched %08x\n", check);
    bench_exit(0);
}
