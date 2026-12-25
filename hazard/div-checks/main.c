/* H12, H13 with compiled C (MIC-22): divides that carry the compiler's own
 * checks. The same file is built three ways:
 *
 *   div-checks       default checks: bnez; div; break 7 (GCC 16 and clang)
 *   div-checks-off   -mno-check-zero-division: no check at all, so each
 *                    divide gives what the R3000A leaves in LO/HI
 *   div-checks-psyq  clang -mpsyq-div-check: the Psy-Q (ASPSX) check, which
 *                    also traps INT_MIN / -1 with break 6
 *
 * psx-spx: div by zero gives LO = -1 (rs >= 0) or +1 (rs < 0) and HI = rs;
 * divu gives LO = 0xffffffff, HI = rs. div 0x80000000 / -1 gives
 * LO = 0x80000000, HI = 0, with no exception. The handler in hazard/common
 * skips the break, so the mflo/mfhi after it reads what the hardware left
 * in LO/HI. brk is the code of the break that trapped. */
#include <stdint.h>

#include "bench.h"
#include "../common/exc.h"

#define NOINLINE __attribute__((noinline))

/* One divide per function. Arguments come from volatiles, so neither
 * compiler can fold the divide or specialise the function. */
static NOINLINE int32_t sdiv(int32_t a, int32_t b) { return a / b; }
static NOINLINE int32_t srem(int32_t a, int32_t b) { return a % b; }
static NOINLINE uint32_t udiv(uint32_t a, uint32_t b) { return a / b; }
static NOINLINE uint32_t urem(uint32_t a, uint32_t b) { return a % b; }

static volatile int32_t seven = 7, minus_seven = -7, zero = 0;
static volatile int32_t min = INT32_MIN, minus_one = -1;

struct result {
    uint32_t value, count, brk;
};

static struct result results[16];
static int nresults;

/* Called with the handler installed: no printf here. */
static void record(uint32_t value) {
    struct result *r = &results[nresults++];
    r->value = value;
    r->count = hz_exc.count;
    /* break's code field: bits 25..16, as both assemblers write `break n`. */
    r->brk = hz_exc.count ? (*(const volatile uint32_t *)hz_exc.epc >> 16) & 0x3ff : 0;
    hz_clear();
}

static const char *const names[] = {
    "sdiv 7/0", "sdiv -7/0", "srem 7/0", "srem -7/0", "udiv 7/0", "urem 7/0",
    "sdiv min/-1", "srem min/-1", "sdiv 7/-1", "srem -7/7",
};

int main(void) {
    hz_install();
    record((uint32_t)sdiv(seven, zero));
    record((uint32_t)sdiv(minus_seven, zero));
    record((uint32_t)srem(seven, zero));
    record((uint32_t)srem(minus_seven, zero));
    record(udiv((uint32_t)seven, (uint32_t)zero));
    record(urem((uint32_t)seven, (uint32_t)zero));
    record((uint32_t)sdiv(min, minus_one));
    record((uint32_t)srem(min, minus_one));
    record((uint32_t)sdiv(seven, minus_one));
    record((uint32_t)srem(minus_seven, seven));
    hz_remove();

    for (int i = 0; i < nresults; i++) {
        const struct result *r = &results[i];
        ramsyscall_printf("%-12s %08x exc=%d brk=%d\n", names[i], r->value, r->count, r->brk);
    }
    bench_exit(0);
}
