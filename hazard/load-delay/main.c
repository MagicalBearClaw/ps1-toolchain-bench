/* H1, H2, H3, H9 (docs/ps1/hazards.md): load delay in hand-written
 * noreorder and reorder code (ops.s) and in compiled code (kernel.c).
 * Every ops.s helper reads the word 0x44332211 over an old value of 7. */
#include <stdint.h>

#include "bench.h"
#include "kernel.h"

#define NOINLINE __attribute__((noinline))

uint32_t hz_old_lb(const void *p), hz_old_lbu(const void *p), hz_old_lh(const void *p),
    hz_old_lhu(const void *p), hz_old_lw(const void *p);
uint32_t hz_lw_lwr(const void *p), hz_lwl_lwr(const void *p);
uint32_t hz_old_branch(const void *p), hz_old_call(const void *p), hz_old_return(const void *p);
uint32_t hz_new_lb(const void *p), hz_new_lbu(const void *p), hz_new_lh(const void *p),
    hz_new_lhu(const void *p), hz_new_lw(const void *p), hz_new_lwl_lwr(const void *p);

static const uint32_t words[2] = {0x44332211, 0x88776655};

struct check {
    const char *name;
    uint32_t (*fn)(const void *);
};

static const struct check checks[] = {
    {"noreorder lb", hz_old_lb},       {"noreorder lbu", hz_old_lbu},
    {"noreorder lh", hz_old_lh},       {"noreorder lhu", hz_old_lhu},
    {"noreorder lw", hz_old_lw},       {"lw; lwr", hz_lw_lwr},
    {"lwl; lwr", hz_lwl_lwr},          {"branch slot", hz_old_branch},
    {"jal slot", hz_old_call},         {"jr slot", hz_old_return},
    {"reorder lb", hz_new_lb},         {"reorder lbu", hz_new_lbu},
    {"reorder lh", hz_new_lh},         {"reorder lhu", hz_new_lhu},
    {"reorder lw", hz_new_lw},         {"reorder lwl; lwr", hz_new_lwl_lwr},
};

static volatile uint32_t seed = 0x1234abcd;

int main(void) {
    for (unsigned i = 0; i < sizeof checks / sizeof checks[0]; i++)
        ramsyscall_printf("%-18s %08x\n", checks[i].name, checks[i].fn(words));

    int32_t out[HZ_KERNEL_RESULTS];
    hz_kernel_init(seed);
    hz_kernel_run(out);
    for (int i = 0; i < HZ_KERNEL_RESULTS; i++)
        ramsyscall_printf("kernel %d %d\n", i, out[i]);
    bench_exit(0);
}
