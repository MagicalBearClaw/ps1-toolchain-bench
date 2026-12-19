#include <stdarg.h>

#include "bench.h"
#include "types.h"

static int checks, failures;

/* The compilers call these for larger aggregates; memset only from Zig's Debug mode. */
void* memset(void* dst, int c, __SIZE_TYPE__ n) {
    uint8_t* d = dst;
    while (n--) *d++ = c;
    return dst;
}

void* memcpy(void* dst, const void* src, __SIZE_TYPE__ n) {
    uint8_t* d = dst;
    const uint8_t* s = src;
    while (n--) *d++ = *s++;
    return dst;
}

void check(const char* who, const char* type, const char* what, int ok) {
    checks++;
    if (!ok) {
        failures++;
        ramsyscall_printf("FAIL %s %s %s\n", who, type, what);
    }
}

/* Aggregates are filled with and compared by bytes; pad marks padding. */
static void fill(void* p, unsigned size, unsigned seed) {
    volatile uint8_t* b = p;
    for (unsigned i = 0; i < size; i++) b[i] = seed + i * 7 + 1;
}

static int same(const void* p, unsigned size, unsigned seed, uint32_t pad) {
    const volatile uint8_t* b = p;
    for (unsigned i = 0; i < size; i++) {
        if (i < 32 && (pad >> i & 1)) continue;
        if (b[i] != (uint8_t)(seed + i * 7 + 1)) return 0;
    }
    return 1;
}

/* <side>_first_T:  the aggregate starts in $a0, or after a return pointer.
   <side>_second_T: at $a1; 8-byte alignment moves it to $a2.
   <side>_fourth_T: at $a3 and on into the stack.
   <side>_ret_T:    returned. Each also has an int after the aggregate. */
#define AGG(T, pad)                                                                    \
    const uint32_t c_size_##T = sizeof(T), c_align_##T = _Alignof(T);                  \
    int c_first_##T(T s, int b) { return same(&s, sizeof s, 1, pad) && b == -2; }      \
    int c_second_##T(int a, T s, int b) {                                              \
        return a == 11 && same(&s, sizeof s, 2, pad) && b == -3;                       \
    }                                                                                  \
    int c_fourth_##T(int a, int b, int c, T s, int d) {                                \
        return a == 11 && b == 12 && c == 13 && same(&s, sizeof s, 3, pad) && d == -4; \
    }                                                                                  \
    T c_ret_##T(int seed) {                                                            \
        T s;                                                                           \
        fill(&s, sizeof s, seed);                                                      \
        return s;                                                                      \
    }                                                                                  \
    int zig_first_##T(T s, int b);                                                     \
    int zig_second_##T(int a, T s, int b);                                             \
    int zig_fourth_##T(int a, int b, int c, T s, int d);                               \
    T zig_ret_##T(int seed);                                                           \
    static __attribute__((noinline)) void c_calls_zig_##T(void) {                      \
        T s;                                                                           \
        fill(&s, sizeof s, 1);                                                         \
        check("c->zig", #T, "first", zig_first_##T(s, -2));                            \
        fill(&s, sizeof s, 2);                                                         \
        check("c->zig", #T, "second", zig_second_##T(11, s, -3));                      \
        fill(&s, sizeof s, 3);                                                         \
        check("c->zig", #T, "fourth", zig_fourth_##T(11, 12, 13, s, -4));              \
        s = zig_ret_##T(5);                                                            \
        check("c->zig", #T, "return", same(&s, sizeof s, 5, pad));                     \
    }
AGGREGATES(AGG)
#undef AGG

/* Scalars. Narrow ones are extended by the caller. */
typedef enum { RED = 1, GREEN = 0x12345678 } Color;

int c_narrow(int8_t a, uint8_t b, int16_t c, uint16_t d, _Bool e, int8_t f) {
    return (int)a == -5 && (int)b == 250 && (int)c == -300 && (int)d == 65000 && (int)e == 1 && (int)f == -6;
}
int c_longs(int a, int64_t b, int c, uint64_t d) {
    return a == 1 && b == -0x123456789abcdefLL && c == 2 && d == 0xfedcba9876543210ULL;
}
int c_floats(float a, float b, int c, float d) { return a == 1.5f && b == -2.25f && c == 3 && d == 4.75f; }
int c_doubles(int a, double b, float c, double d) { return a == 1 && b == 1.0e100 && c == 0.5f && d == -3.125; }
int c_float_double(float a, double b) { return a == 1.5f && b == -2.5; }
int c_pointer(const int* p, Color e) { return *p == 77 && e == GREEN; }
int8_t c_ret_i8(int x) { return x; }
uint16_t c_ret_u16(int x) { return x; }
_Bool c_ret_bool(int x) { return x; }
int64_t c_ret_i64(int x) { return (int64_t)x * 0x100000001LL; }
float c_ret_float(int x) { return x + 0.5f; }
double c_ret_double(int x) { return x + 0.25; }

int zig_narrow(int8_t a, uint8_t b, int16_t c, uint16_t d, _Bool e, int8_t f);
int zig_longs(int a, int64_t b, int c, uint64_t d);
int zig_floats(float a, float b, int c, float d);
int zig_doubles(int a, double b, float c, double d);
int zig_float_double(float a, double b);
int zig_pointer(const int* p, Color e);
int8_t zig_ret_i8(int x);
uint16_t zig_ret_u16(int x);
_Bool zig_ret_bool(int x);
int64_t zig_ret_i64(int x);
float zig_ret_float(int x);
double zig_ret_double(int x);

/* Keeps the compiler from computing the arguments and results early. */
static int opaque(int x) {
    __asm__ volatile("" : "+r"(x));
    return x;
}

static void c_calls_zig_scalars(void) {
    const char* who = "c->zig";
    int x = 77;
    check(who, "narrow", "args", zig_narrow(opaque(-5), opaque(250), opaque(-300), opaque(65000), opaque(1), opaque(-6)));
    check(who, "i64", "args", zig_longs(opaque(1), -0x123456789abcdefLL, 2, 0xfedcba9876543210ULL));
    check(who, "float", "args", zig_floats(1.5f, -2.25f, 3, 4.75f));
    check(who, "double", "args", zig_doubles(1, 1.0e100, 0.5f, -3.125));
    check(who, "float, double", "args", zig_float_double(1.5f, -2.5));
    check(who, "pointer, enum", "args", zig_pointer(&x, GREEN));
    check(who, "i8", "return", (int)zig_ret_i8(opaque(0x1fb)) == -5);
    check(who, "u16", "return", (int)zig_ret_u16(opaque(0x1fde8)) == 65000);
    check(who, "bool", "return", (int)zig_ret_bool(opaque(4)) == 1);
    check(who, "i64", "return", zig_ret_i64(opaque(-9)) == -9 * 0x100000001LL);
    check(who, "float", "return", zig_ret_float(opaque(7)) == 7.5f);
    check(who, "double", "return", zig_ret_double(opaque(-7)) == -6.75);
}

/* Variadic: int, i64 (aligned), double (aligned), int, 8-byte struct. */
int c_variadic(int n, ...) {
    va_list ap;
    va_start(ap, n);
    int ok = n == 5;
    ok &= va_arg(ap, int) == -1;
    ok &= va_arg(ap, int64_t) == 0x1122334455667788LL;
    ok &= va_arg(ap, double) == 2.5;
    ok &= va_arg(ap, int) == 42;
    S8 s = va_arg(ap, S8);
    ok &= same(&s, sizeof s, 9, 0);
    va_end(ap);
    return ok;
}
int zig_variadic(int n, ...);

void zig_calls_c(void);

int main(void) {
#define AGG(T, pad) c_calls_zig_##T();
    AGGREGATES(AGG)
#undef AGG
    c_calls_zig_scalars();
    check("c->zig", "variadic", "args", zig_variadic(4, -1, 0x1122334455667788LL, 2.5, 42));
    zig_calls_c();
    ramsyscall_printf("%d checks, %d failed\n", checks, failures);
    bench_exit(failures != 0);
}
