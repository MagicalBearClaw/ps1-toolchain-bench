/* MIC-52 (-Os code size): the patterns behind most size differences.
 * - Fields of one global struct: one lui (%hi) can serve every access, with
 *   %lo folded into each load or store offset.
 * - Constants: 0x8000, 0xffff0000 and 0x12345678 each have a shortest form.
 * - Elements of a global array at constant indexes, as for the struct.
 * - A function with many live values across a call, which saves and restores
 *   callee-saved registers in its prologue and epilogue. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define ROUNDS 200

struct config {
    int32_t width, height, depth;
    uint16_t mode, rate;
    uint8_t enabled, channels, volume, pad;
    int32_t offsets[4];
} config = {320, 240, 16, 3, 60, 1, 2, 100, 0, {1, -2, 3, -4}};

int32_t table[64];

/* Every field of a global struct, read and written. */
static NOINLINE uint32_t touch_config(int k) {
    config.width += k;
    config.height -= k;
    config.mode ^= (uint16_t)k;
    config.volume = (uint8_t)(config.volume + 1);
    config.offsets[k & 3] += config.depth;
    return (uint32_t)(config.width * config.height) ^ config.mode ^ config.rate ^ config.enabled
           ^ config.channels ^ config.volume ^ (uint32_t)config.offsets[0]
           ^ (uint32_t)config.offsets[3];
}

/* Constants that need lui, ori, addiu or a pair of them. */
static NOINLINE uint32_t constants(uint32_t x) {
    x ^= 0x8000;
    x += 0xffff0000u;
    x ^= 0x12345678;
    x &= 0x7fffffff;
    x -= 0x10000;
    x |= 0xff;
    return x + 0xfffffff0u;
}

/* Elements of a global array at constant and variable indexes. */
static NOINLINE int32_t array(int i) {
    table[0] += i;
    table[63] -= i;
    table[i & 63] ^= table[(i + 1) & 63];
    return table[0] + table[17] + table[i & 63];
}

static NOINLINE uint32_t mix(uint32_t a, uint32_t b) {
    return a * 33 ^ b;
}

/* Eight values live across calls: callee-saved registers to save. */
static NOINLINE uint32_t live_across_calls(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    uint32_t e = a + b, f = c - d, g = a ^ c, h = b | d;
    uint32_t x = mix(a, b);
    x = mix(x, e + f);
    x = mix(x, g - h);
    return x + a + b + c + d + e + f + g + h;
}

int main(void) {
    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += touch_config(r);
        check ^= constants(check);
        check += (uint32_t)array(r);
        check ^= live_across_calls(check, (uint32_t)r, check >> 3, 0x55u * (uint32_t)r);
    }
    ramsyscall_printf("size-addressing %08x\n", check);
    bench_exit(0);
}
