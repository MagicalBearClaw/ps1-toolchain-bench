/* MIC-48 (load-delay hazard recognizer): code where a load's result is used
 * soon after. The R3000A does not interlock on loads: the next instruction
 * sees the old register, so the compiler must put an independent instruction
 * or a NOP there. Table lookups and struct field sums have independent work
 * to fill the slot with; pointer chasing mostly does not. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define NODES 64
#define BYTES 512
#define ROUNDS 6

struct node {
    struct node *next;
    int16_t weight;
    uint8_t tag, flags;
    int32_t value;
};

struct point {
    int32_t x, y, z;
    uint16_t id;
    int8_t dx, dy;
};

static uint32_t crc_table[256];
static uint8_t data[BYTES];
static struct node nodes[NODES];
static struct point points[NODES];
static volatile uint32_t seed = 0x9e3779b9;

static NOINLINE void make_table(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
        crc_table[i] = c;
    }
}

/* Byte load, then table load indexed by it: two dependent loads per byte. */
static NOINLINE uint32_t crc32(const uint8_t *p, int n) {
    uint32_t c = 0xffffffffu;
    for (int i = 0; i < n; i++) c = crc_table[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return ~c;
}

/* Each step loads the next pointer, then loads through it. */
static NOINLINE uint32_t walk(const struct node *n) {
    uint32_t check = 0;
    while (n) {
        check = check * 31u + (uint32_t)(n->value + n->weight) + n->tag;
        if (n->flags & 1) check ^= check >> 7;
        n = n->next;
    }
    return check;
}

/* Many independent field loads per element. */
static NOINLINE int32_t sum_points(const struct point *p, int n) {
    int32_t s = 0;
    for (int i = 0; i < n; i++) s += p[i].x - p[i].y + p[i].z + p[i].id + p[i].dx * p[i].dy;
    return s;
}

int main(void) {
    uint32_t s = seed;
    make_table();
    for (int i = 0; i < BYTES; i++) {
        s = s * 1103515245u + 12345u;
        data[i] = (uint8_t)(s >> 16);
    }
    /* Link the nodes in a scrambled order: 37 is coprime with 64. */
    for (int i = 0; i < NODES; i++) {
        struct node *n = &nodes[i * 37 % NODES];
        s = s * 1103515245u + 12345u;
        n->weight = (int16_t)(s >> 8);
        n->tag = (uint8_t)s;
        n->flags = (uint8_t)(s >> 24);
        n->value = (int32_t)(s ^ 0x5a5a5a5a) >> 4;
        n->next = i + 1 < NODES ? &nodes[(i + 1) * 37 % NODES] : 0;
        points[i] = (struct point){(int32_t)s >> 12, (int32_t)(s << 3) >> 10, i * 1000 - 7,
                                   (uint16_t)(s >> 3), (int8_t)(s >> 9), (int8_t)(s >> 17)};
    }

    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check ^= crc32(data, BYTES);
        check += walk(&nodes[0]);
        check += (uint32_t)sum_points(points, NODES);
        data[r] = (uint8_t)check;
    }
    ramsyscall_printf("load-delay %08x\n", check);
    bench_exit(0);
}
