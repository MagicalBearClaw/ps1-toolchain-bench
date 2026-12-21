/* MIC-50 (scheduling across mult/div latency): mult and div run beside the
 * pipeline. mult takes 6, 9 or 13 cycles by the size of rs, div always 36,
 * and mfhi/mflo stalls until the result is ready (psx-spx, "Multiply/divide").
 * Each loop has independent work that a scheduler can put between the mult
 * or div and the read of its result. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define N 128
#define ROUNDS 6

static uint32_t values[N];
static int32_t signed_values[N];
static volatile uint32_t seed = 0x6c078965;
static volatile uint32_t divisors[4] = {3, 10, 1000, 65537};

/* FNV-1a: a multiply per byte, on a dependency chain. */
static NOINLINE uint32_t fnv1a(const uint32_t *p, int n) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) {
        uint32_t v = p[i];
        for (int k = 0; k < 4; k++, v >>= 8) h = (h ^ (v & 0xff)) * 16777619u;
    }
    return h;
}

/* A quotient and remainder per element, with an independent sum beside them. */
static NOINLINE uint32_t divide(const uint32_t *p, int n, uint32_t d) {
    uint32_t q = 0, r = 0, s = 0;
    for (int i = 0; i < n; i++) {
        q += p[i] / d;
        r ^= p[i] % d;
        s += p[i] >> 3 ^ (uint32_t)i;
    }
    return q ^ r << 7 ^ s;
}

/* Signed division, which C rounds toward zero. Sums are unsigned so they wrap. */
static NOINLINE uint32_t sdivide(const int32_t *p, int n, int32_t d) {
    uint32_t q = 0, r = 0;
    for (int i = 0; i < n; i++) {
        q += (uint32_t)(p[i] / d);
        r += (uint32_t)(p[i] % d);
    }
    return q ^ r;
}

/* 16.16 fixed point: a 64-bit product per element, with small and large rs. */
static NOINLINE uint32_t fixed(const int32_t *p, int n, int32_t scale) {
    uint32_t acc = 0;
    for (int i = 0; i < n; i++) {
        acc += (uint32_t)(((int64_t)p[i] * scale) >> 16);
        acc ^= (uint32_t)p[i] * 3u;
    }
    return acc;
}

int main(void) {
    uint32_t s = seed;
    for (int i = 0; i < N; i++) {
        s ^= s << 13, s ^= s >> 17, s ^= s << 5;
        values[i] = s;
        /* Mix magnitudes, so mult sees all three timings. */
        signed_values[i] = (int32_t)s >> (i % 3 * 10);
    }

    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += fnv1a(values, N);
        check ^= divide(values, N, divisors[r & 3]);
        check += sdivide(signed_values, N, -(int32_t)divisors[(r + 1) & 3]);
        check ^= fixed(signed_values, N, 0x18000 - r * 0x1000);
        values[r] += check;
    }
    ramsyscall_printf("mult-div %08x\n", check);
    bench_exit(0);
}
