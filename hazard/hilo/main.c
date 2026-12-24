/* H4 (docs/ps1/hazards.md): mflo/mfhi followed by mult, div, mtlo or mthi,
 * in hand-written reorder code (ops.s) and in compiled code (kernel.c). */
#include <stdint.h>

#include "bench.h"
#include "kernel.h"

uint32_t hz_mflo_mult(uint32_t a, uint32_t b);
uint32_t hz_mfhi_div(uint32_t a, uint32_t b);
uint32_t hz_mflo_mtlo(uint32_t a, uint32_t b);
uint32_t hz_mflo_label(uint32_t a, uint32_t b);

static volatile uint32_t seed = 0xdeadbeef;
static volatile uint32_t a = 0x12345678, b = 0x9abc;

int main(void) {
    ramsyscall_printf("mflo; mult  %08x\n", hz_mflo_mult(a, b));
    ramsyscall_printf("mfhi; div   %08x\n", hz_mfhi_div(a, b));
    ramsyscall_printf("mflo; mtlo  %08x\n", hz_mflo_mtlo(a, b));
    ramsyscall_printf("mflo; label %08x\n", hz_mflo_label(a, b));

    int32_t out[HZ_KERNEL_RESULTS];
    hz_kernel_run(seed, out);
    for (int i = 0; i < HZ_KERNEL_RESULTS; i++)
        ramsyscall_printf("kernel %d %d\n", i, out[i]);
    bench_exit(0);
}
