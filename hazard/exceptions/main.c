/* H11, H12, H13 (docs/ps1/hazards.md): what the R3000A does on unaligned
 * accesses, divide by zero, divide overflow, add overflow and break.
 *
 * psx-spx: a misaligned lh/lhu/lw raises AdEL (4) and sh/sw AdES (5), with
 * BadVaddr set to the address; lwl/lwr and byte accesses never fault. div by
 * zero gives LO = -1 (rs >= 0) or +1 (rs < 0) and HI = rs; divu gives
 * LO = 0xffffffff, HI = rs. div 0x80000000 / -1 gives LO = 0x80000000,
 * HI = 0, with no exception. add traps on signed overflow (Ov, 12); addu
 * does not. break raises Bp (9). */
#include <stdint.h>

#include "bench.h"
#include "../common/exc.h"

uint32_t hz_lw(const void *p);
uint32_t hz_lh(const void *p);
uint32_t hz_lhu(const void *p);
uint32_t hz_lb(const void *p);
void hz_sw(void *p, uint32_t v);
void hz_sh(void *p, uint32_t v);
void hz_sb(void *p, uint32_t v);
uint32_t hz_lwlr(const void *p);
int32_t hz_div(int32_t a, int32_t b, int32_t *hi);
uint32_t hz_divu(uint32_t a, uint32_t b, uint32_t *hi);
int32_t hz_add(int32_t a, int32_t b);
int32_t hz_addu(int32_t a, int32_t b);
void hz_break(void);

static uint8_t buf[16] __attribute__((aligned(4))) = {
    0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87,
    0x98, 0xa9, 0xba, 0xcb, 0xdc, 0xed, 0xfe, 0x0f,
};

struct result {
    uint32_t value, count, code, offset;
};

static struct result results[24];
static int nresults;

/* Called with the handler installed: no printf here. */
static void record(uint32_t value) {
    struct result *r = &results[nresults++];
    r->value = value;
    r->count = hz_exc.count;
    r->code = hz_exc.count ? hz_code() : 0;
    r->offset = hz_exc.count ? hz_exc.badvaddr - (uint32_t)buf : 0;
    hz_clear();
}

static const char *const names[] = {
    "lw +0", "lw +1", "lw +2", "lh +0", "lh +1", "lhu +3", "lb +3",
    "sw +4", "sw +6", "sh +5", "sb +7", "lwl/lwr +1",
    "div 7/0", "div -7/0", "divu 7/0", "div min/-1", "div 7/0 (C)",
    "add max+1", "addu max+1", "break 7",
};

static volatile int32_t zero = 0;
static volatile int32_t seven = 7;

int main(void) {
    int32_t hi;
    uint32_t uhi;

    hz_install();
    record(hz_lw(buf));
    record(hz_lw(buf + 1));
    record(hz_lw(buf + 2));
    record(hz_lh(buf));
    record(hz_lh(buf + 1));
    record(hz_lhu(buf + 3));
    record(hz_lb(buf + 3));
    hz_sw(buf + 4, 0x11223344);
    record(hz_lw(buf + 4));
    hz_sw(buf + 6, 0x55667788);
    record(hz_lw(buf + 4));
    hz_sh(buf + 5, 0x99aa);
    record(hz_lw(buf + 4));
    hz_sb(buf + 7, 0xbb);
    record(hz_lw(buf + 4));
    record(hz_lwlr(buf + 1));

    record((uint32_t)hz_div(7, 0, &hi) ^ ((uint32_t)hi << 8));
    record((uint32_t)hz_div(-7, 0, &hi) ^ ((uint32_t)hi << 8));
    record(hz_divu(7, 0, &uhi) ^ (uhi << 8));
    record((uint32_t)hz_div(INT32_MIN, -1, &hi) ^ (uint32_t)hi);
    /* The compiler's own check: bnez; div; break 7; mflo (H12). The handler
     * skips the break, so mflo reads what the hardware left in LO. */
    record((uint32_t)(seven / zero));

    record((uint32_t)hz_add(INT32_MAX, 1));
    record((uint32_t)hz_addu(INT32_MAX, 1));
    hz_break();
    record(0);
    hz_remove();

    for (int i = 0; i < nresults; i++) {
        const struct result *r = &results[i];
        ramsyscall_printf("%-12s %08x exc=%d code=%d", names[i], r->value, r->count, r->code);
        if (r->code == 4 || r->code == 5)
            ramsyscall_printf(" badvaddr=buf+%d", r->offset);
        ramsyscall_printf("\n");
    }
    bench_exit(0);
}
