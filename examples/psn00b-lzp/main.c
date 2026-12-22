/* PSn00bSDK's lzp library (third_party/psn00bsdk, unmodified) compressing and
 * decompressing two files, with PSn00bSDK's own malloc and string functions.
 *
 * Each file is compressed at LZP_COMPRESS_NORMAL, then decompressed. The
 * compressed size must be what a native build of the same lzp sources gives,
 * and the result must be the original: its size, and lzCRC32 equal to zlib's
 * CRC-32 of the file (test.toml). The exit code is the number of values that
 * are wrong.
 */
#include <stdint.h>
#include <stdlib.h>

#include "bench.h"
#include "lzp/lzp.h"

extern const uint8_t timewarped_hit[], timewarped_hit_end[];
extern const uint8_t test_gpd[], test_gpd_end[];
extern uint8_t __bss_end[];

struct file {
    const char *name;
    const uint8_t *start, *end;
    int packedSize;
    uint32_t crc;
};

static uint8_t packed[24 * 1024], unpacked[24 * 1024];

static int check(const struct file *f) {
    int size = f->end - f->start;
    int packedSize = lzCompress(packed, f->start, size, LZP_COMPRESS_NORMAL);
    int unpackedSize = lzDecompress(unpacked, packed, packedSize);
    /* lzCRC32 is zlib's CRC-32, final inversion included. */
    uint32_t crc = lzCRC32(unpacked, unpackedSize, LZP_CRC32_REMAINDER);
    ramsyscall_printf("%s: %d -> %d -> %d bytes, crc32 %08x\n", f->name, size, packedSize,
                      unpackedSize, (unsigned)crc);
    return (packedSize != f->packedSize) + (unpackedSize != size) + (crc != f->crc);
}

int main(void) {
    static const struct file files[] = {
        {"timewarped.hit", timewarped_hit, timewarped_hit_end, 17027, 0x7b4ccfad},
        {"test.gpd", test_gpd, test_gpd_end, 5117, 0x3a047f8f},
    };
    /* PSn00bSDK's start code gives malloc the RAM after the program; so does
     * this, up to 64 KB below the top of RAM, where the stack is. */
    InitHeap(__bss_end, (uint8_t *)0x801f0000 - __bss_end);
    int wrong = 0;
    for (unsigned i = 0; i < sizeof(files) / sizeof(files[0]); i++) wrong += check(&files[i]);
    bench_exit(wrong);
}
