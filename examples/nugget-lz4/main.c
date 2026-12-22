/* nugget's lz4 decompressor and crc32, on two of nugget's own assets.
 *
 * make_lz4.py compressed modplayer/timewarped.hit and gpdplayer/test.gpd; the
 * sizes and CRCs below are what it printed for the originals (zlib.crc32).
 * Each block is checked with both of crc32's paths, byte by byte and word by
 * word. The exit code is the number of wrong CRCs.
 */
#include <stdint.h>

#include "bench.h"
#include "crc32/crc32.h"
#include "lz4/lz4.h"

extern const uint8_t timewarped_lz4[], timewarped_lz4_end[];
extern const uint8_t gpd_lz4[], gpd_lz4_end[];

/* Word-aligned for process_crc32_aligned; both sizes are multiples of 4. */
static uint8_t out[22172] __attribute__((aligned(4)));

struct block {
    const char *name;
    const uint8_t *start, *end;
    unsigned size;
    uint32_t crc;
};

static int check(const struct block *b) {
    lz4_decompress_block(b->start, b->end, out);
    uint32_t crc = finish_crc32(process_crc32_unaligned(out, b->size, start_crc32()));
    uint32_t crcw = finish_crc32(process_crc32_aligned((uint32_t *)out, b->size / 4,
                                                       start_crc32()));
    ramsyscall_printf("%s: %u -> %u bytes, crc32 %08x / %08x\n", b->name,
                      (unsigned)(b->end - b->start), b->size, crc, crcw);
    return (crc != b->crc) + (crcw != b->crc);
}

int main(void) {
    static const struct block blocks[] = {
        {"timewarped.hit", timewarped_lz4, timewarped_lz4_end, 22172, 0x7b4ccfad},
        {"test.gpd", gpd_lz4, gpd_lz4_end, 16788, 0x3a047f8f},
    };
    int wrong = 0;
    init_crc32();
    for (unsigned i = 0; i < sizeof(blocks) / sizeof(blocks[0]); i++) {
        wrong += check(&blocks[i]);
    }
    bench_exit(wrong);
}
