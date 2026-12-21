/* MIC-58 (section GC): a program where most code and data is never used.
 * Built with -ffunction-sections -fdata-sections and linked with
 * --gc-sections, the image should keep only what main reaches. The unused
 * functions and tables are not static, so the compiler must emit them and
 * only the linker can drop them; lld and GNU ld should drop the same. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))

/* Used. */
const uint32_t used_table[16] = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5, 8, 9, 7, 9, 3};
uint32_t used_counter;

NOINLINE uint32_t used_function(uint32_t x) {
    used_counter++;
    return x * used_table[x & 15] + used_counter;
}

/* Reached only through a function pointer. */
NOINLINE uint32_t used_by_pointer(uint32_t x) { return x ^ 0x5a5a5a5a; }
uint32_t (*const used_pointer)(uint32_t) = used_by_pointer;

/* Not used: functions, read-only tables, initialized and zeroed data. */
const uint32_t unused_table[256] = {1, 2, 3, 4, 5, 6, 7, 8};
uint32_t unused_data[64] = {0xdeadbeef};
uint32_t unused_bss[512];
const char unused_string[] = "this string is never referenced by main or anything it calls";

NOINLINE uint32_t unused_a(uint32_t x) { return x * unused_table[x & 255]; }
NOINLINE uint32_t unused_b(uint32_t x) { return unused_a(x) + unused_data[x & 63]; }
NOINLINE uint32_t unused_c(uint32_t x) {
    for (int i = 0; i < 512; i++) unused_bss[i] = x + (uint32_t)i;
    return unused_b(x) ^ (uint32_t)unused_string[x & 31];
}
NOINLINE uint64_t unused_d(uint64_t a, uint64_t b) { return a / b + a % b; }
NOINLINE float unused_e(float a, float b) { return a * b + a / b; }

int main(void) {
    uint32_t check = 0;
    for (uint32_t i = 0; i < 100; i++) check += used_function(i) ^ used_pointer(check);
    ramsyscall_printf("section-gc %08x\n", check);
    bench_exit(0);
}
