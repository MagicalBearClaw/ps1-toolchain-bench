/* H14, H15 (docs/ps1/hazards.md): MMIO store width and DMA buffer ordering.
 *
 * H14: the PCSX-Redux exit port 0x1f802082 reacts to a 16-bit store only. A
 * byte store there must not end the test.
 *
 * H15: DMA channel 6 (OTC) writes an ordering table into RAM: entry i holds
 * the address of entry i - 1 (24 bits), and entry 0 holds the end marker
 * 0xffffff. The CPU fills the buffer with plain stores first. A compiler
 * barrier before the start keeps those stores ahead of it (else the DMA's
 * entries could be overwritten after it ran), and one after the busy poll
 * makes the buffer be read again (else values loaded before the DMA could be
 * reused). Neither barrier emits an instruction. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define ENTRIES 32

#define DPCR (*(volatile uint32_t *)0x1f8010f0)
#define D6_MADR (*(volatile uint32_t *)0x1f8010e0)
#define D6_BCR (*(volatile uint32_t *)0x1f8010e4)
#define D6_CHCR (*(volatile uint32_t *)0x1f8010e8)

#define BARRIER() __atomic_signal_fence(__ATOMIC_SEQ_CST)

static uint32_t table[ENTRIES];

/* Inline, as a DMA start usually is, so only the barriers order the buffer
 * accesses against it. (GCC 16 and clang keep this order today even without
 * them; the barriers are what makes it guaranteed.) */
static inline __attribute__((always_inline)) void otc_clear(uint32_t *t, int n) {
    DPCR |= 0x08000000; /* channel 6 on */
    D6_MADR = (uint32_t)&t[n - 1];
    D6_BCR = (uint32_t)n;
    D6_CHCR = 0x11000002; /* start, trigger, addresses decrement */
    while (D6_CHCR & 0x01000000) {
    }
}

/* Counts entries that hold what the DMA wrote. */
static NOINLINE int check(const uint32_t *t, int n) {
    int good = 0;
    for (int i = 0; i < n; i++) {
        uint32_t want = i ? ((uint32_t)&t[i - 1] & 0xffffff) : 0xffffff;
        good += t[i] == want;
    }
    return good;
}

/* Fills, starts and reads back in one function, so the compiler sees the
 * stores, the MMIO accesses and the loads together. */
static NOINLINE int fill_dma_read(uint32_t *t, int n, uint32_t fill) {
    for (int i = 0; i < n; i++)
        t[i] = fill + (uint32_t)i;
    uint32_t before = t[5]; /* a value the compiler could keep in a register */
    BARRIER();
    otc_clear(t, n);
    BARRIER();
    uint32_t after = t[5];
    return (after != before) + 2 * (after == ((uint32_t)&t[4] & 0xffffff));
}

int main(void) {
    *(volatile uint8_t *)0x1f802082 = 3; /* sb: ignored by the exit port */
    ramsyscall_printf("after sb to exit port\n");

    int flags = fill_dma_read(table, ENTRIES, 0xdead0000);
    ramsyscall_printf("dma reread flags %d\n", flags);
    ramsyscall_printf("dma entries      %d of %d\n", check(table, ENTRIES), ENTRIES);

    for (int i = 0; i < ENTRIES; i++)
        table[i] = 0;
    BARRIER();
    otc_clear(table, 8);
    BARRIER();
    ramsyscall_printf("dma partial      %d of 8, next %08x\n", check(table, 8), table[8]);
    bench_exit(0);
}
