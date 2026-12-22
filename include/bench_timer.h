/* A wall-clock timer for benchmarks that time themselves (CoreMark, Dhrystone).
 *
 * Root counter 1 counting horizontal blanks (psx-spx, "Timers"): about 15734
 * per second on NTSC, 15625 on PAL. It is 16 bits wide, so it measures up to
 * about 4 seconds. The harness's own cycle count is the precise figure; this
 * only lets a benchmark print its usual report.
 */
#pragma once

#include <stdint.h>

#define BENCH_TIMER_HZ 15734u

/* Count hblanks from 0: writing the mode register resets the counter.
 * Mode bit 8 selects hblank as timer 1's clock; no sync, no IRQ, free run. */
static inline void bench_timer_start(void) {
    *(volatile uint32_t *)0xbf801114 = 0x100;
}

static inline uint32_t bench_timer_read(void) {
    return *(volatile uint32_t *)0xbf801110 & 0xffff;
}
