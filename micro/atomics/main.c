/* Atomic libcalls on the PS1.
 *
 * The R3000A has no LL/SC: GCC (and clang, after MIC-23) call __atomic_*_N
 * and __sync_*_N functions, which the runtime implements by masking
 * interrupts. This test checks
 *   1. the result of every operation, for 1, 2, 4 and 8 bytes;
 *   2. that SR comes back unchanged, with interrupts on and off;
 *   3. that no update is lost when a VBlank interrupt handler and the main
 *      program increment the same counter.
 * It prints one line per group and exits with the number of failures. */
#include <stdbool.h>
#include <stdint.h>

#include "bench.h"
#include "common/hardware/hwregs.h"
#include "common/psxlibc/handlers.h"

static int failures;

static void check(const char *what, int line, uint64_t got, uint64_t want) {
    if (got != want) {
        failures++;
        ramsyscall_printf("FAIL %s (line %d): got %08x%08x, want %08x%08x\n", what, line,
                          (uint32_t)(got >> 32), (uint32_t)got, (uint32_t)(want >> 32),
                          (uint32_t)want);
    }
}
#define CHECK(what, got, want) check(what, __LINE__, (uint64_t)(got), (uint64_t)(want))

/* GCC has no __sync min/max builtins; clang's atomicrmw min/max on MIPS I
 * calls these, so call them directly. */
#define DECLARE_MINMAX(n, t)                                       \
    t __sync_fetch_and_min_##n(volatile t *, t);                   \
    t __sync_fetch_and_max_##n(volatile t *, t);                   \
    t __sync_fetch_and_umin_##n(volatile t *, t);                  \
    t __sync_fetch_and_umax_##n(volatile t *, t);
DECLARE_MINMAX(1, uint8_t)
DECLARE_MINMAX(2, uint16_t)
DECLARE_MINMAX(4, uint32_t)
DECLARE_MINMAX(8, uint64_t)

/* Every operation on one object of type T. a and b are two test values with
 * different bits; sa is a value that is negative as the signed type. */
#define TEST_SIZE(n, T, ST, a, b, sa)                                                    \
    static void test_##n(void) {                                                         \
        static volatile T x;                                                             \
        T e, r;                                                                          \
        __atomic_store_n(&x, (T)(a), __ATOMIC_SEQ_CST);                                  \
        CHECK("load " #n, __atomic_load_n(&x, __ATOMIC_SEQ_CST), (T)(a));                \
        CHECK("exchange " #n, __atomic_exchange_n(&x, (T)(b), __ATOMIC_SEQ_CST), (T)(a)); \
        CHECK("exchange " #n " value", x, (T)(b));                                       \
        e = (T)(b);                                                                      \
        CHECK("cas ok " #n,                                                              \
              __atomic_compare_exchange_n(&x, &e, (T)(a), false, __ATOMIC_SEQ_CST,       \
                                          __ATOMIC_SEQ_CST),                             \
              true);                                                                     \
        CHECK("cas ok " #n " value", x, (T)(a));                                         \
        e = (T)(b);                                                                      \
        CHECK("cas fail " #n,                                                            \
              __atomic_compare_exchange_n(&x, &e, (T)(b), false, __ATOMIC_SEQ_CST,       \
                                          __ATOMIC_SEQ_CST),                             \
              false);                                                                    \
        CHECK("cas fail " #n " expected", e, (T)(a));                                    \
        CHECK("cas fail " #n " value", x, (T)(a));                                       \
        CHECK("fetch_add " #n, __atomic_fetch_add(&x, (T)(b), __ATOMIC_SEQ_CST), (T)(a)); \
        CHECK("fetch_add " #n " value", x, (T)((T)(a) + (T)(b)));                        \
        CHECK("sub_fetch " #n, __atomic_sub_fetch(&x, (T)(b), __ATOMIC_SEQ_CST), (T)(a)); \
        CHECK("fetch_and " #n, __atomic_fetch_and(&x, (T)(b), __ATOMIC_SEQ_CST), (T)(a)); \
        CHECK("fetch_and " #n " value", x, (T)((T)(a) & (T)(b)));                        \
        x = (T)(a);                                                                      \
        CHECK("or_fetch " #n, __atomic_or_fetch(&x, (T)(b), __ATOMIC_SEQ_CST),           \
              (T)((T)(a) | (T)(b)));                                                     \
        x = (T)(a);                                                                      \
        CHECK("fetch_xor " #n, __atomic_fetch_xor(&x, (T)(b), __ATOMIC_SEQ_CST), (T)(a)); \
        CHECK("fetch_xor " #n " value", x, (T)((T)(a) ^ (T)(b)));                        \
        x = (T)(a);                                                                      \
        CHECK("nand_fetch " #n, __atomic_nand_fetch(&x, (T)(b), __ATOMIC_SEQ_CST),       \
              (T)~((T)(a) & (T)(b)));                                                    \
                                                                                         \
        x = (T)(a);                                                                      \
        CHECK("sync add " #n, __sync_fetch_and_add(&x, (T)(b)), (T)(a));                 \
        CHECK("sync sub " #n, __sync_sub_and_fetch(&x, (T)(b)), (T)(a));                 \
        CHECK("sync or " #n, __sync_fetch_and_or(&x, (T)(b)), (T)(a));                   \
        x = (T)(a);                                                                      \
        CHECK("sync and " #n, __sync_and_and_fetch(&x, (T)(b)), (T)((T)(a) & (T)(b)));   \
        x = (T)(a);                                                                      \
        CHECK("sync xor " #n, __sync_xor_and_fetch(&x, (T)(b)), (T)((T)(a) ^ (T)(b)));   \
        x = (T)(a);                                                                      \
        CHECK("sync nand " #n, __sync_fetch_and_nand(&x, (T)(b)), (T)(a));               \
        CHECK("sync nand " #n " value", x, (T)~((T)(a) & (T)(b)));                       \
        x = (T)(a);                                                                      \
        CHECK("sync val cas " #n, __sync_val_compare_and_swap(&x, (T)(a), (T)(b)), (T)(a)); \
        CHECK("sync val cas " #n " value", x, (T)(b));                                   \
        CHECK("sync bool cas fail " #n, __sync_bool_compare_and_swap(&x, (T)(a), (T)(a)), \
              false);                                                                    \
        CHECK("sync bool cas " #n, __sync_bool_compare_and_swap(&x, (T)(b), (T)(a)), true); \
        CHECK("sync tas " #n, __sync_lock_test_and_set(&x, (T)(b)), (T)(a));             \
        __sync_lock_release(&x);                                                         \
        CHECK("sync release " #n, x, 0);                                                 \
        __sync_synchronize();                                                            \
                                                                                         \
        /* Top bit set, and arguments the compiler computes in a 32-bit register, whose  \
         * upper bits it must clear (MIC-141). */                                        \
        volatile uint32_t h = (uint32_t)(sa), one = 1;                                   \
        T high = (T)(h + one);                                                           \
        x = (T)(h + one);                                                                \
        CHECK("high add " #n, __atomic_fetch_add(&x, (T)(h + h), __ATOMIC_SEQ_CST), high);\
        x = (T)(h + one);                                                                \
        CHECK("high val cas " #n, __sync_val_compare_and_swap(&x, (T)(h + one), (T)(h - one)), high);\
        CHECK("high val cas " #n " value", x, (T)(h - one));                             \
        x = (T)(h + one);                                                                \
        CHECK("high bool cas " #n, __sync_bool_compare_and_swap(&x, (T)(h + one), (T)(a)), true);\
        x = (T)(h + one);                                                                \
        e = (T)(h + one);                                                                \
        CHECK("high cas " #n, __atomic_compare_exchange_n(&x, &e, (T)(a), false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST), true);\
        CHECK("high cas " #n " value", x, (T)(a));                                       \
                                                                                         \
        x = (T)(sa);                                                                     \
        CHECK("min " #n, __sync_fetch_and_min_##n(&x, (T)(a)), (T)(sa));                 \
        CHECK("min " #n " value", x, ((ST)(T)(sa) < (ST)(T)(a)) ? (T)(sa) : (T)(a));     \
        x = (T)(sa);                                                                     \
        CHECK("max " #n, __sync_fetch_and_max_##n(&x, (T)(a)), (T)(sa));                 \
        CHECK("max " #n " value", x, ((ST)(T)(sa) > (ST)(T)(a)) ? (T)(sa) : (T)(a));     \
        x = (T)(sa);                                                                     \
        CHECK("umin " #n, __sync_fetch_and_umin_##n(&x, (T)(a)), (T)(sa));               \
        CHECK("umin " #n " value", x, ((T)(sa) < (T)(a)) ? (T)(sa) : (T)(a));            \
        x = (T)(sa);                                                                     \
        CHECK("umax " #n, __sync_fetch_and_umax_##n(&x, (T)(a)), (T)(sa));               \
        CHECK("umax " #n " value", x, ((T)(sa) > (T)(a)) ? (T)(sa) : (T)(a));            \
        (void)r;                                                                         \
    }

TEST_SIZE(1, uint8_t, int8_t, 0x5a, 0x3c, 0x81)
TEST_SIZE(2, uint16_t, int16_t, 0x5aa5, 0x3cc3, 0x8001)
TEST_SIZE(4, uint32_t, int32_t, 0x5aa5f00f, 0x3cc30ff0, 0x80000001)
TEST_SIZE(8, uint64_t, int64_t, 0x5aa5f00f12345678ull, 0x3cc30ff087654321ull,
          0x8000000000000001ull)

/* Objects that are not 1, 2, 4 or 8 bytes use the generic functions. */
struct big {
    uint32_t w[3];
};

static void test_generic(void) {
    static volatile struct big x;
    struct big a = {{1, 2, 3}}, b = {{4, 5, 6}}, r, e;
    __atomic_store((struct big *)&x, &a, __ATOMIC_SEQ_CST);
    __atomic_load((struct big *)&x, &r, __ATOMIC_SEQ_CST);
    CHECK("generic load", r.w[0] | r.w[1] << 8 | r.w[2] << 16, 0x030201);
    __atomic_exchange((struct big *)&x, &b, &r, __ATOMIC_SEQ_CST);
    CHECK("generic exchange", r.w[2], 3);
    CHECK("generic exchange value", x.w[2], 6);
    e = a;
    CHECK("generic cas fail",
          __atomic_compare_exchange((struct big *)&x, &e, &a, false, __ATOMIC_SEQ_CST,
                                    __ATOMIC_SEQ_CST),
          false);
    CHECK("generic cas fail expected", e.w[1], 5);
    CHECK("generic cas",
          __atomic_compare_exchange((struct big *)&x, &e, &a, false, __ATOMIC_SEQ_CST,
                                    __ATOMIC_SEQ_CST),
          true);
    CHECK("generic cas value", x.w[1], 2);
    CHECK("lock-free 4", __atomic_is_lock_free(4, (void *)&x), true);
    CHECK("lock-free 12", __atomic_is_lock_free(sizeof x, (void *)&x), false);
}

static uint32_t read_sr(void) {
    uint32_t sr;
    __asm__ volatile("mfc0 %0, $12\n\tnop" : "=r"(sr));
    return sr;
}

static void write_sr(uint32_t sr) {
    __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(sr) : "memory");
}

/* Run one operation of each family and check that SR is what it was. */
static void test_sr(void) {
    static volatile uint32_t w;
    static volatile uint64_t d;
    uint32_t sr = read_sr();
    for (int pass = 0; pass < 2; pass++) {
        uint32_t want = pass ? sr & ~1u : sr | 1u;
        write_sr(want);
        __atomic_fetch_add(&w, 1, __ATOMIC_SEQ_CST);
        uint32_t after_atomic = read_sr();
        __sync_fetch_and_add(&w, 1);
        uint32_t after_sync = read_sr();
        __atomic_fetch_add(&d, 1, __ATOMIC_SEQ_CST);
        uint32_t after_atomic8 = read_sr();
        write_sr(sr);
        CHECK(pass ? "SR kept (IEc 0) atomic" : "SR kept (IEc 1) atomic", after_atomic, want);
        CHECK(pass ? "SR kept (IEc 0) sync" : "SR kept (IEc 1) sync", after_sync, want);
        CHECK(pass ? "SR kept (IEc 0) atomic8" : "SR kept (IEc 1) atomic8", after_atomic8, want);
    }
}

/* VBlank interrupt handler and main program racing on shared counters.
 *
 * On hardware an interrupt can arrive between any two instructions. The
 * PCSX-Redux interpreter appears to take one only at a taken branch, and the
 * load-to-store window of the 1-, 2-, 4- and 8-byte functions has none, so in
 * the emulator a missing interrupt mask only shows in the generic functions,
 * whose byte loops branch between reading and writing the object. The handler
 * increments word 0 of a 12-byte counter that the main program increments with
 * a generic compare-and-swap loop; with the masking removed from the runtime,
 * this loses updates. The 32-bit counter covers the sized functions on
 * hardware. */
static volatile uint32_t counter;
static volatile struct big big_counter;
static volatile uint32_t ticks;

static int vblank_verifier(void) {
    if (!(HW_U32(0xbf801070) & HW_U32(0xbf801074) & 1))
        return 0;
    HW_U32(0xbf801070) = ~1u; /* acknowledge VBlank */
    return 1;
}

static void vblank_handler(int unused) {
    (void)unused;
    __atomic_fetch_add(&counter, 1, __ATOMIC_SEQ_CST);
    __atomic_fetch_add(&big_counter.w[0], 1, __ATOMIC_SEQ_CST);
    ticks++;
}

static struct HandlerInfo vblank_info = {0, vblank_handler, vblank_verifier, 0};

static void test_irq_race(void) {
    /* Priority 0 runs before the kernel's root counter handlers (priority 1),
       which acknowledge VBlank and end the chain. */
    enterCriticalSection();
    syscall_sysEnqIntRP(0, &vblank_info);
    IMASK |= 1;
    leaveCriticalSection();

    uint32_t iterations = 0;
    while (ticks < 30) {
        __atomic_fetch_add(&counter, 1, __ATOMIC_SEQ_CST);
        uint32_t old;
        do {
            old = counter;
        } while (!__sync_bool_compare_and_swap(&counter, old, old + 1));

        struct big e, d;
        __atomic_load((struct big *)&big_counter, &e, __ATOMIC_SEQ_CST);
        do {
            d = e;
            d.w[0]++;
        } while (!__atomic_compare_exchange((struct big *)&big_counter, &e, &d, false,
                                            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST));
        iterations++;
    }

    enterCriticalSection();
    IMASK &= ~1u;
    syscall_sysDeqIntRP(0, &vblank_info);
    leaveCriticalSection();

    CHECK("no lost update (sized)", counter, 2 * iterations + ticks);
    CHECK("no lost update (generic)", big_counter.w[0], iterations + ticks);
    ramsyscall_printf("irq race: %s\n",
                      counter == 2 * iterations + ticks && big_counter.w[0] == iterations + ticks
                          ? "ok"
                          : "lost updates");
}

int main(void) {
    test_1();
    test_2();
    test_4();
    test_8();
    ramsyscall_printf("operations: %s\n", failures ? "FAIL" : "ok");
    test_generic();
    ramsyscall_printf("generic: %s\n", failures ? "FAIL" : "ok");
    test_sr();
    ramsyscall_printf("SR: %s\n", failures ? "FAIL" : "ok");
    test_irq_race();
    bench_exit(failures);
}
