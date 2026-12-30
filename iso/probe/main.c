/* Hardware probes for the disc (MIC-40). Each line is a reading and, in
 * brackets, what psx-spx says; nothing here is checked against an expected
 * output, since the console is the authority. Lines fit the 40-column TV. */
#include <stdint.h>

#include "bench.h"
#include "../../hazard/common/exc.h"

uint32_t probe_mflo_mult(uint32_t a, uint32_t b), probe_mflo_padded(uint32_t a, uint32_t b);
uint32_t probe_sb_madr(uint32_t v), probe_sh_madr(uint32_t v);
uint32_t probe_cu2_0(uint32_t off, uint32_t on), probe_cu2_1(uint32_t off, uint32_t on),
    probe_cu2_2(uint32_t off, uint32_t on);

static inline uint32_t read_sr(void) {
    uint32_t sr;
    __asm__ volatile("mfc0 %0, $12" : "=r"(sr));
    return sr;
}

#define SR_CU2 (1u << 30)

int main(void) {
    ramsyscall_printf("H4 mflo;mult  %08x [corrupt]\n", probe_mflo_mult(5, 7));
    ramsyscall_printf("H4 padded     %08x [00000023]\n", probe_mflo_padded(5, 7));
    ramsyscall_printf("H14 sb MADR   %08x [00345678]\n", probe_sb_madr(0x12345678));
    ramsyscall_printf("H14 sh MADR   %08x [00345678]\n", probe_sh_madr(0x12345678));

    uint32_t (*const cu2[])(uint32_t, uint32_t) = {probe_cu2_0, probe_cu2_1, probe_cu2_2};
    /* SR as hz_install() leaves it, interrupts off: the catcher would count
     * an interrupt as an exception and never acknowledge it. */
    hz_install();
    uint32_t sr = read_sr();
    for (int n = 0; n < 3; n++) {
        hz_clear();
        cu2[n](sr & ~SR_CU2, sr | SR_CU2);
        ramsyscall_printf("H7 cu2+%d mfc2 exc=%d [~2 cycles]\n", n, hz_exc.count);
    }
    hz_remove(); /* puts back the SR from before hz_install() */
    bench_exit(0);
}
