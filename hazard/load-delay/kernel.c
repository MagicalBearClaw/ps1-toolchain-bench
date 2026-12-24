/* H1 and H2 in compiled code: loads whose results feed a branch, a call
 * argument, a return value or the first instruction of another block. A
 * missing load-delay nop, or a load left in a delay slot whose next
 * instruction reads it, makes a result differ from the native build.
 * No PS1 dependencies, so the expected values come from a native build. */
#include <stdint.h>

#include "kernel.h"

#define NOINLINE __attribute__((noinline))
#define N 64

struct node {
    struct node *next;
    int32_t v;
};

static int32_t table[N];
static uint8_t ops[N];
static struct node nodes[N];

static uint32_t lcg(uint32_t *s) {
    *s = *s * 1103515245u + 12345u;
    return *s >> 8;
}

void hz_kernel_init(uint32_t seed) {
    for (int i = 0; i < N; i++) {
        table[i] = (int32_t)(lcg(&seed) % 2000) - 1000;
        ops[i] = (uint8_t)(lcg(&seed) % 6);
        nodes[i].v = (int32_t)(lcg(&seed) & 0xff);
        nodes[i].next = (i + 7 < N) ? &nodes[i + 7] : 0;
    }
    /* Sorted copy for the search, in the upper half. */
    for (int i = 0; i < N / 2; i++)
        table[N / 2 + i] = i * 3 - 40;
}

/* The loaded value is the return value: the caller reads it right after. */
static NOINLINE int32_t get(const int32_t *p) { return *p; }

static NOINLINE int32_t get_byte(const uint8_t *p) { return (int8_t)*p; }

/* A load feeding the loop branch and the next iteration's address. */
static NOINLINE int32_t walk(const struct node *n) {
    int32_t s = 0;
    while (n) {
        s = s * 3 + n->v;
        n = n->next;
    }
    return s;
}

/* Loads feeding compares and branches in both directions. */
static NOINLINE int search(const int32_t *t, int n, int32_t key) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        int32_t v = t[mid];
        if (v == key)
            return mid;
        if (v < key)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1 - lo;
}

/* A loaded byte selects a block whose first instruction uses another load. */
static NOINLINE int32_t dispatch(const uint8_t *o, const int32_t *t, int n) {
    int32_t acc = 1;
    for (int i = 0; i < n; i++) {
        switch (o[i]) {
        case 0: acc += t[i]; break;
        case 1: acc -= t[(i + 1) & (N - 1)]; break;
        case 2: acc ^= t[(i * 5) & (N - 1)]; break;
        case 3: acc = acc * 3 + t[i]; break;
        case 4: acc = (acc >> 1) + get(&t[i]); break;
        default: acc += get_byte(&o[(i + 3) & (N - 1)]); break;
        }
    }
    return acc;
}

/* Loads before calls, used after them, and return values used at once. */
static NOINLINE int32_t calls(const int32_t *t, int n) {
    int32_t s = 0;
    for (int i = 0; i + 1 < n; i++) {
        int32_t a = t[i];
        int32_t b = get(&t[i + 1]);
        s += a * b + get(&t[(i + 2) & (N - 1)]);
    }
    return s;
}

void hz_kernel_run(int32_t out[HZ_KERNEL_RESULTS]) {
    out[0] = walk(&nodes[0]);
    out[1] = walk(&nodes[3]);
    out[2] = search(&table[N / 2], N / 2, 17);
    out[3] = search(&table[N / 2], N / 2, 18);
    out[4] = dispatch(ops, table, N);
    out[5] = calls(table, N);
}
