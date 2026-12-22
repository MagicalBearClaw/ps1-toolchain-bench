/* nugget's GPUDUMP player (third_party/nugget/gpdplayer, unmodified) playing
 * its test stream from memory, as fast as the GPU takes it.
 *
 * nugget's demo waits for a vblank between frames and loops; here each frame
 * follows the last, once. The expected values come from mktest.py, which made
 * test.gpd (test.toml):
 * - 60 frames, from GPU version 2;
 * - a 64x64 pattern uploaded to VRAM at (512, 0), split across two GP0
 *   packets to exercise the player's streaming. It is read back with
 *   GP0(C0h) (psx-spx, "GPU Memory Transfer Commands") and its CRC-32 must
 *   be zlib's of the pattern mktest.py builds, ec87b3e9.
 * The exit code is the number of values that are wrong.
 */
#include <stdint.h>

#include "bench.h"
#include "common/hardware/gpu.h"
#include "common/hardware/hwregs.h"
#include "crc32/crc32.h"
#include "gpdplayer/gpdplayer.h"

extern const uint8_t test_gpd[], test_gpd_end[];

/* VRAM to CPU: the rectangle's pixels, two per word. */
static uint32_t readVRAM(int16_t x, int16_t y, int16_t w, int16_t h, uint32_t crc) {
    waitGPU();
    GPU_DATA = 0xc0000000;
    GPU_DATA = (uint16_t)x | (uint32_t)(uint16_t)y << 16;
    GPU_DATA = (uint16_t)w | (uint32_t)(uint16_t)h << 16;
    while ((GPU_STATUS & 0x08000000) == 0) {
    }
    for (unsigned n = (unsigned)w * h / 2; n > 0; n--) {
        uint32_t word = GPU_DATA;
        crc = process_crc32_unaligned((uint8_t *)&word, 4, crc);
    }
    return crc;
}

int main(void) {
    int wrong = 0;
    init_crc32();
    if (!GPD_InitMemory(test_gpd, test_gpd_end - test_gpd)) {
        ramsyscall_printf("invalid stream\n");
        bench_exit(1);
    }
    unsigned frames = 0;
    while (GPD_PlayFrame() && frames < 1000) frames++;
    ramsyscall_printf("%u frames, GPD_Frame %u, GPU version %u\n", frames, (unsigned)GPD_Frame,
                      (unsigned)GPD_GPUVersion);
    wrong += frames != 60 || GPD_Frame != 60 || GPD_GPUVersion != 2;

    uint32_t crc = finish_crc32(readVRAM(512, 0, 64, 64, start_crc32()));
    ramsyscall_printf("pattern crc32 %08x\n", (unsigned)crc);
    wrong += crc != 0xec87b3e9;
    bench_exit(wrong);
}
