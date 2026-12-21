/* MIC-53 and MIC-54 (soft-float speed): loops of float and double add,
 * multiply, divide, compare and conversions. The R3000A has no FPU, so each
 * operation is a call into the runtime library: libgcc for gcc, compiler-rt
 * for gcc-rt and clang, Zig's compiler_rt for gcc-zig. The report's runtime
 * table compares their cycles; results must match bit for bit.
 * Inputs are finite with moderate exponents: no NaN, whose payload is not
 * the same in every library, and no out-of-range conversion. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define N 48
#define ROUNDS 3

static float fs[N];
static double ds[N];
static int32_t is[N];
static volatile uint32_t seed = 0x3c6ef372;

static uint32_t next(uint32_t *s) {
    *s ^= *s << 13, *s ^= *s >> 17, *s ^= *s << 5;
    return *s;
}

static uint32_t float_bits(float f) {
    union { float f; uint32_t u; } v = {.f = f};
    return v.u;
}

static uint32_t double_bits(double d) {
    union { double d; uint64_t u; } v = {.d = d};
    return (uint32_t)v.u ^ (uint32_t)(v.u >> 32) * 3u;
}

static NOINLINE uint32_t float_arith(void) {
    uint32_t check = 0;
    for (int i = 0; i + 1 < N; i++) {
        float a = fs[i], b = fs[i + 1];
        check = check * 7 + float_bits(a + b);
        check ^= float_bits(a - b);
        check += float_bits(a * b);
        check ^= float_bits(a / b);
    }
    return check;
}

static NOINLINE uint32_t double_arith(void) {
    uint32_t check = 0;
    for (int i = 0; i + 1 < N; i++) {
        double a = ds[i], b = ds[i + 1];
        check = check * 7 + double_bits(a + b);
        check ^= double_bits(a - b);
        check += double_bits(a * b);
        check ^= double_bits(a / b);
    }
    return check;
}

static NOINLINE uint32_t compares(void) {
    uint32_t check = 0;
    for (int i = 0; i + 1 < N; i++) {
        check = check << 1 | check >> 31;
        check ^= (fs[i] < fs[i + 1]) | (fs[i] == fs[i + 1]) << 1 | (fs[i] >= fs[i + 1]) << 2
                 | (ds[i] <= ds[i + 1]) << 3 | (ds[i] > ds[i + 1]) << 4 | (ds[i] != ds[i + 1]) << 5;
    }
    return check;
}

static NOINLINE uint32_t conversions(void) {
    uint32_t check = 0;
    for (int i = 0; i < N; i++) {
        float f = (float)is[i];
        double d = (double)is[i] / 3.0;
        check = check * 5 + float_bits(f);
        check ^= double_bits(d);
        check += (uint32_t)(int32_t)(f * 0.25f);
        check ^= (uint32_t)(int32_t)d;
        check += float_bits((float)ds[i]);
        check ^= double_bits((double)fs[i]);
        float k = fs[i] * 1000.0f;
        check += k > 0.0f && k < 4.0e9f ? (uint32_t)k : 0u;
    }
    return check;
}

int main(void) {
    uint32_t s = seed;
    for (int i = 0; i < N; i++) {
        uint32_t r = next(&s);
        /* Exponents 2^-27..2^27: products and quotients stay finite. */
        union { uint32_t u; float f; } f = {.u = (r & 0x807fffffu) | (100u + r % 55u) << 23};
        fs[i] = f.f;
        uint64_t hi = next(&s), lo = next(&s);
        union { uint64_t u; double d; } d = {
            .u = (hi & 0x800fffffu) << 32 | lo | (uint64_t)(1000u + hi % 47u) << 52};
        ds[i] = d.d;
        is[i] = (int32_t)next(&s) >> (i % 4 * 6);
    }

    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += float_arith();
        check ^= double_arith();
        check += compares();
        check ^= conversions();
        fs[r] = fs[r] * 1.5f;
        ds[r] = ds[r] - 0.125;
    }
    ramsyscall_printf("float-ops %08x\n", check);
    bench_exit(0);
}
