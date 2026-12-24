/* H5 (docs/ps1/hazards.md): GTE write latency. Each helper writes GTE
 * registers in reorder mode and reads them, or runs a command, right after,
 * leaving the padding to the assembler. Every value comes from the write
 * just before, so a read that comes too early sees the previous test's
 * value. PCSX-Redux models the latency. */
#include <stdint.h>

#include "bench.h"

uint32_t hz_new_mtc2_mfc2(uint32_t v);
uint32_t hz_irgb(uint32_t irgb);
uint32_t hz_lzc(uint32_t v);
int32_t hz_nclip(uint32_t sxy0, uint32_t sxy1, uint32_t sxy2);

int main(void) {
    ramsyscall_printf("mtc2; mfc2      %08x\n", hz_new_mtc2_mfc2(0x12345678));
    ramsyscall_printf("mtc2; mfc2      %08x\n", hz_new_mtc2_mfc2(0x0bad0f00));
    /* R 0x14, G 0x11, B 0x04: IR1 0xa00, IR2 0x880, IR3 0x200. */
    ramsyscall_printf("irgb            %08x\n", hz_irgb(0x1234));
    ramsyscall_printf("lzcr 0x00f00000 %d\n", hz_lzc(0x00f00000));
    ramsyscall_printf("lzcr 0xfff00000 %d\n", hz_lzc(0xfff00000));
    ramsyscall_printf("lzcr 0          %d\n", hz_lzc(0));
    /* (0,0), (10,0), (0,10): twice the triangle's area, counter-clockwise. */
    ramsyscall_printf("nclip           %d\n", hz_nclip(0, 10, 10u << 16));
    ramsyscall_printf("nclip reversed  %d\n", hz_nclip(0, 10u << 16, 10));
    bench_exit(0);
}
