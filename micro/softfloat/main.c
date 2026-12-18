/* Soft-float runtime functions, bit for bit.
 *
 * Every operation goes through a libcall: the R3000A has no FPU. Inputs are
 * volatile so that no operation is folded at compile time, and results are
 * printed as raw bits. Comparisons print their truth value, which is what a
 * program sees, not the raw __ltsf2 return value. */
#include <stdint.h>

#include "bench.h"

typedef union { uint32_t u; float f; } F;
typedef union { uint64_t u; double d; } D;

/* Zero, signs, denormals, the normal range limits, infinities, NaNs in both
 * MIPS encodings (0x7fbfffff is a quiet NaN under the legacy encoding MIPS I
 * uses; 0x7fc00000 is signaling under it), and values that exercise rounding.
 * The last three are NaNs with other payloads and signs: quiet, quiet and
 * negative, signaling and negative. */
static const uint32_t fbits[] = {
    0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x3fc00000, 0x00000001,
    0x007fffff, 0x00800000, 0x7f7fffff, 0x7f800000, 0xff800000, 0x7fbfffff,
    0x7fc00000, 0x3f800001, 0x3eaaaaab, 0x4b800001, 0xc0700000, 0x501502f9,
    0x7f800001, 0xff812345, 0xffe00001,
};
#define NF (sizeof fbits / sizeof fbits[0])

static const uint64_t dbits[] = {
    0x0000000000000000ull, 0x8000000000000000ull, 0x3ff0000000000000ull,
    0xbff0000000000000ull, 0x3ff8000000000000ull, 0x0000000000000001ull,
    0x000fffffffffffffull, 0x0010000000000000ull, 0x7fefffffffffffffull,
    0x7ff0000000000000ull, 0xfff0000000000000ull, 0x7ff7ffffffffffffull,
    0x7ff8000000000000ull, 0x3ff0000000000001ull, 0x3fd5555555555555ull,
    0x4340000000000001ull, 0xc00e000000000000ull, 0x4202a05f20000000ull,
    0x7ff0000000000001ull, 0xfff0123456789abcull, 0xfffc000000000001ull,
};
#define ND (sizeof dbits / sizeof dbits[0])

static volatile float fv[NF];
static volatile double dv[ND];

static void hex64(uint64_t v) {
    ramsyscall_printf(" %08x%08x", (uint32_t)(v >> 32), (uint32_t)v);
}

static void float_binops(void) {
    static const char *const names[] = {"add", "sub", "mul", "div"};
    for (int op = 0; op < 4; op++) {
        for (unsigned i = 0; i < NF; i++) {
            ramsyscall_printf("f%s %2d:", names[op], i);
            for (unsigned j = 0; j < NF; j++) {
                F r;
                float a = fv[i], b = fv[j];
                switch (op) {
                case 0: r.f = a + b; break;
                case 1: r.f = a - b; break;
                case 2: r.f = a * b; break;
                default: r.f = a / b; break;
                }
                ramsyscall_printf(" %08x", r.u);
            }
            ramsyscall_printf("\n");
        }
    }
}

static void double_binops(void) {
    static const char *const names[] = {"add", "sub", "mul", "div"};
    for (int op = 0; op < 4; op++) {
        for (unsigned i = 0; i < ND; i++) {
            ramsyscall_printf("d%s %2d:", names[op], i);
            for (unsigned j = 0; j < ND; j++) {
                D r;
                double a = dv[i], b = dv[j];
                switch (op) {
                case 0: r.d = a + b; break;
                case 1: r.d = a - b; break;
                case 2: r.d = a * b; break;
                default: r.d = a / b; break;
                }
                hex64(r.u);
            }
            ramsyscall_printf("\n");
        }
    }
}

/* One digit per pair: bit 0 ==, 1 <, 2 <=, 3 >, 4 >=, as two hex digits. */
static void compares(void) {
    for (unsigned i = 0; i < NF; i++) {
        ramsyscall_printf("fcmp %2d:", i);
        for (unsigned j = 0; j < NF; j++) {
            float a = fv[i], b = fv[j];
            unsigned m = (a == b) | (a < b) << 1 | (a <= b) << 2 | (a > b) << 3 |
                         (a >= b) << 4 | __builtin_isunordered(a, b) << 5;
            ramsyscall_printf(" %02x", m);
        }
        ramsyscall_printf("\n");
    }
    for (unsigned i = 0; i < ND; i++) {
        ramsyscall_printf("dcmp %2d:", i);
        for (unsigned j = 0; j < ND; j++) {
            double a = dv[i], b = dv[j];
            unsigned m = (a == b) | (a < b) << 1 | (a <= b) << 2 | (a > b) << 3 |
                         (a >= b) << 4 | __builtin_isunordered(a, b) << 5;
            ramsyscall_printf(" %02x", m);
        }
        ramsyscall_printf("\n");
    }
}

static volatile int32_t ints[] = {0, 1, -1, 7, -123456789, 0x7fffffff, (int32_t)0x80000000,
                                  0x01000001, 16777217};
#define NI (sizeof ints / sizeof ints[0])
static volatile int64_t longs[] = {0, 1, -1, 0x7fffffffffffffffll, (int64_t)0x8000000000000000ull,
                                   0x0020000000000001ll, -9007199254740993ll, 0x123456789abcdefll};
#define NL (sizeof longs / sizeof longs[0])

static void conversions(void) {
    /* float <-> double. */
    for (unsigned i = 0; i < NF; i++) {
        D r;
        r.d = fv[i];
        ramsyscall_printf("f2d %2d:", i);
        hex64(r.u);
        ramsyscall_printf("\n");
    }
    for (unsigned i = 0; i < ND; i++) {
        F r;
        r.f = (float)dv[i];
        ramsyscall_printf("d2f %2d: %08x\n", i, r.u);
    }
    /* Integers to floating point. */
    for (unsigned i = 0; i < NI; i++) {
        F f;
        D d;
        F uf;
        D ud;
        f.f = (float)ints[i];
        d.d = (double)ints[i];
        uf.f = (float)(uint32_t)ints[i];
        ud.d = (double)(uint32_t)ints[i];
        ramsyscall_printf("i2fp %d: %08x", i, f.u);
        hex64(d.u);
        ramsyscall_printf(" %08x", uf.u);
        hex64(ud.u);
        ramsyscall_printf("\n");
    }
    for (unsigned i = 0; i < NL; i++) {
        F f;
        D d;
        F uf;
        D ud;
        f.f = (float)longs[i];
        d.d = (double)longs[i];
        uf.f = (float)(uint64_t)longs[i];
        ud.d = (double)(uint64_t)longs[i];
        ramsyscall_printf("l2fp %d: %08x", i, f.u);
        hex64(d.u);
        ramsyscall_printf(" %08x", uf.u);
        hex64(ud.u);
        ramsyscall_printf("\n");
    }
    /* Floating point to integers, for values in range of the target type
     * (out-of-range conversions are undefined in C). */
    for (unsigned i = 0; i < NF; i++) {
        float a = fv[i];
        if (!(a > -2147483648.0f && a < 2147483648.0f))
            continue;
        ramsyscall_printf("f2i %2d: %08x", i, (uint32_t)(int32_t)a);
        if (a > -1.0f && a < 4294967296.0f)
            ramsyscall_printf(" %08x", (uint32_t)a);
        int64_t l = (int64_t)a;
        hex64((uint64_t)l);
        if (a > -1.0f)
            hex64((uint64_t)a);
        ramsyscall_printf("\n");
    }
    for (unsigned i = 0; i < ND; i++) {
        double a = dv[i];
        if (!(a > -2147483649.0 && a < 2147483648.0))
            continue;
        ramsyscall_printf("d2i %2d: %08x", i, (uint32_t)(int32_t)a);
        if (a > -1.0 && a < 4294967296.0)
            ramsyscall_printf(" %08x", (uint32_t)a);
        int64_t l = (int64_t)a;
        hex64((uint64_t)l);
        if (a > -1.0)
            hex64((uint64_t)a);
        ramsyscall_printf("\n");
    }
}

int main(void) {
    for (unsigned i = 0; i < NF; i++) {
        F x = {fbits[i]};
        fv[i] = x.f;
    }
    for (unsigned i = 0; i < ND; i++) {
        D x = {dbits[i]};
        dv[i] = x.d;
    }
    float_binops();
    double_binops();
    compares();
    conversions();
    ramsyscall_printf("done\n");
    bench_exit(0);
}
