/* MIC-55 (unaligned access): 16- and 32-bit fields at odd offsets, as in
 * packed file formats and Zig's align(1) pointers. MIPS I reads an unaligned
 * word with an lwl/lwr pair, which needs no delay between the two, and a
 * halfword with two byte loads. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define RECORDS 64
#define ROUNDS 12

/* 11 bytes: every field after the first is misaligned somewhere in the array. */
struct __attribute__((packed)) record {
    uint8_t kind;
    uint32_t id;
    int16_t dx;
    uint32_t value;
};

static struct record records[RECORDS];
static uint8_t stream[RECORDS * 7 + 3];
static volatile uint32_t seed = 0xa5a5f00d;

static NOINLINE uint32_t read_records(const struct record *r, int n) {
    uint32_t check = 0;
    for (int i = 0; i < n; i++)
        check = check * 17 + r[i].id + (uint32_t)r[i].dx + (r[i].value ^ r[i].kind);
    return check;
}

static NOINLINE void write_records(struct record *r, int n, uint32_t k) {
    for (int i = 0; i < n; i++) {
        r[i].id += k;
        r[i].value ^= r[i].id;
        r[i].dx = (int16_t)(r[i].dx - 1);
    }
}

/* Read a little-endian u32 and u16 at any offset through a packed struct. */
struct __attribute__((packed)) u32le { uint32_t v; };
struct __attribute__((packed)) u16le { uint16_t v; };

static NOINLINE uint32_t parse(const uint8_t *p, int n) {
    uint32_t check = 0;
    for (int i = 0; i + 7 <= n; i += 7) {
        uint32_t word = ((const struct u32le *)(p + i + 1))->v;
        uint16_t half = ((const struct u16le *)(p + i + 5))->v;
        check ^= word + half + p[i];
    }
    return check;
}

int main(void) {
    uint32_t s = seed;
    for (int i = 0; i < RECORDS; i++) {
        s = s * 22695477u + 1u;
        records[i] = (struct record){(uint8_t)s, s ^ 0xdeadbeef, (int16_t)(s >> 9), s * 3u};
    }
    for (unsigned i = 0; i < sizeof stream; i++) {
        s = s * 22695477u + 1u;
        stream[i] = (uint8_t)(s >> 24);
    }

    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += read_records(records, RECORDS);
        write_records(records, RECORDS, check);
        check ^= parse(stream + (r & 3), sizeof stream - 3);
    }
    ramsyscall_printf("unaligned %08x\n", check);
    bench_exit(0);
}
