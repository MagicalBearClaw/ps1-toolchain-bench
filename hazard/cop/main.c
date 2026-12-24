/* H5-H8 (docs/ps1/hazards.md): COP0 and GTE read delays, the COP2 enable
 * bit and rfe. PCSX-Redux models the read delays and the exceptions, but not
 * the COP2 enable latency: that line passes on the emulator either way and
 * is checked on hardware (MIC-40). The GTE write latency is in hazard/gte. */
#include <stdint.h>

#include "bench.h"
#include "../common/exc.h"

uint32_t hz_old_mfc0(void);
uint32_t hz_old_mfc2(uint32_t v);
uint32_t hz_rfe(uint32_t low6);
uint32_t hz_new_mfc0(void);
uint32_t hz_cu2_enable(uint32_t sr, uint32_t v);
uint32_t hz_cu2_off(void);

static inline uint32_t read_sr(void) {
    uint32_t sr;
    __asm__ volatile("mfc0 %0, $12" : "=r"(sr));
    return sr;
}

static inline void write_sr(uint32_t sr) { __asm__ volatile("mtc0 %0, $12" ::"r"(sr) : "memory"); }

#define SR_CU2 (1u << 30)

int main(void) {
    uint32_t sr = read_sr();
    ramsyscall_printf("cop2 enabled       %d\n", (sr & SR_CU2) != 0);

    ramsyscall_printf("noreorder mfc0     %08x\n", hz_old_mfc0());
    ramsyscall_printf("noreorder mfc2     %08x\n", hz_old_mfc2(0x12345678));
    ramsyscall_printf("reorder mfc0 = sr  %d\n", hz_new_mfc0() == read_sr());

    static const uint32_t patterns[] = {0x00, 0x10, 0x20, 0x30};
    for (int i = 0; i < 4; i++)
        ramsyscall_printf("rfe %02x             %02x\n", patterns[i], hz_rfe(patterns[i]));

    hz_install();
    uint32_t on = read_sr();
    write_sr(on & ~SR_CU2);
    uint32_t off_value = hz_cu2_off();
    uint32_t off_count = hz_exc.count, off_code = hz_code(), off_ce = (hz_exc.cause >> 28) & 3;
    hz_clear();
    uint32_t enable_value = hz_cu2_enable(on, 0x600df00d);
    uint32_t enable_count = hz_exc.count;
    hz_remove();
    ramsyscall_printf("cop2 off mfc2      %08x exc=%d code=%d ce=%d\n", off_value, off_count, off_code,
                      off_ce);
    ramsyscall_printf("cop2 on, then gte  %08x exc=%d\n", enable_value, enable_count);
    bench_exit(0);
}
