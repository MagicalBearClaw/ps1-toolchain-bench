/* MIC-57 (tail calls and leaf frames): wrappers that end in a call, which
 * static non-PIC code can turn into a plain j with no frame, and leaf
 * functions, which need neither a frame nor a $ra save. The report's Frames
 * column counts the functions that still move the stack pointer. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define ROUNDS 2000

struct object {
    int32_t x, y;
    uint32_t kind;
};

static NOINLINE uint32_t leaf(uint32_t a, uint32_t b) { return a * 3 + (b ^ 0x55); }

static NOINLINE uint32_t leaf_branchy(int32_t v) {
    if (v < 0) return (uint32_t)-v;
    if (v > 1000) return 1000;
    return (uint32_t)v * 2;
}

/* Tail calls with the same, shuffled and new arguments. */
static NOINLINE uint32_t forward(uint32_t a, uint32_t b) { return leaf(a, b); }
static NOINLINE uint32_t swap(uint32_t a, uint32_t b) { return leaf(b, a); }
static NOINLINE uint32_t adjust(uint32_t a, uint32_t b) { return leaf(a + 1, b << 2); }

/* A tail call whose argument is loaded: the load can go in the j delay slot. */
static NOINLINE uint32_t field(const struct object *o) { return leaf_branchy(o->y); }

/* A conditional tail call on each path. */
static NOINLINE uint32_t dispatch(const struct object *o, uint32_t k) {
    switch (o->kind % 3) {
    case 0: return forward(k, (uint32_t)o->x);
    case 1: return swap(k, (uint32_t)o->y);
    default: return field(o);
    }
}

/* Not a tail call: the result is used after the call, so this needs a frame. */
static NOINLINE uint32_t not_tail(uint32_t a) { return leaf(a, a) + 1; }

static struct object objects[8];
static volatile uint32_t seed = 0x0badcafe;

int main(void) {
    uint32_t s = seed;
    for (int i = 0; i < 8; i++) {
        s = s * 69069u + 1u;
        objects[i] = (struct object){(int32_t)(s >> 20) - 2048, (int32_t)(s >> 8 & 0xfff) - 1500, s};
    }
    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += dispatch(&objects[r & 7], check);
        check ^= adjust(check, (uint32_t)r);
        check += not_tail(check >> 5);
    }
    ramsyscall_printf("tail-calls %08x\n", check);
    bench_exit(0);
}
