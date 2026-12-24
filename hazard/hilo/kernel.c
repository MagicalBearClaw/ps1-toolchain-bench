/* H4 in compiled code: mflo/mfhi results that feed the next mult or div at
 * once, in loops, across blocks and around calls. The compiler must keep two
 * instructions between a HI/LO read and the next HI/LO write. No PS1
 * dependencies, so the expected values come from a native build. */
#include <stdint.h>

#include "kernel.h"

#define NOINLINE __attribute__((noinline))

/* Each step's product is the next step's operand. */
static NOINLINE uint32_t chain_mul(uint32_t x, int n) {
    for (int i = 0; i < n; i++)
        x = x * 2654435761u + (uint32_t)i;
    return x;
}

/* Quotient feeds the next divide, remainder the next multiply. */
static NOINLINE int32_t chain_div(int32_t a, int32_t b, int n) {
    uint32_t acc = 0;
    for (int i = 0; i < n; i++) {
        int32_t q = a / b;
        int32_t r = a % b;
        acc = acc * 7 + (uint32_t)q * (uint32_t)r;
        a = (int32_t)(((uint32_t)q * 13 + (uint32_t)r + 1000003) & 0x7fffffff) - 0x20000000;
        b = (r & 63) + 3;
    }
    return (int32_t)acc;
}

/* 64-bit products: mfhi and mflo back to back, then the next mult. */
static NOINLINE uint32_t chain_wide(uint32_t x, uint32_t y, int n) {
    uint64_t acc = 1;
    for (int i = 0; i < n; i++) {
        uint64_t p = (uint64_t)x * y;
        acc ^= p;
        x = (uint32_t)(p >> 32) + 0x9e3779b9u;
        y = (uint32_t)p | 1;
    }
    return (uint32_t)acc ^ (uint32_t)(acc >> 32);
}

static NOINLINE int32_t muldiv_call(int32_t v) { return v / 3 * 5; }

/* A product used as a call argument and a call result multiplied at once. */
static NOINLINE int32_t around_calls(int32_t x, int n) {
    uint32_t s = 0;
    for (int i = 0; i < n; i++) {
        s += (uint32_t)muldiv_call(x * (i + 1)) * (uint32_t)(x | 1);
        x = x % 1009 - 500 + i;
    }
    return (int32_t)s;
}

void hz_kernel_run(uint32_t seed, int32_t out[HZ_KERNEL_RESULTS]) {
    out[0] = (int32_t)chain_mul(seed, 100);
    out[1] = chain_div((int32_t)(seed >> 1), 7, 50);
    out[2] = (int32_t)chain_wide(seed, seed ^ 0x5bd1e995u, 40);
    out[3] = around_calls((int32_t)(seed & 0xffff), 30);
}
