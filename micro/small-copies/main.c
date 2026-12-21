/* MIC-56 (inlining small memcpy/memset): struct copies and explicit
 * __builtin_memcpy/__builtin_memset of small sizes, aligned and not. Each
 * compiler decides by size whether to inline loads and stores or to call the
 * library. memcpy and memset are in mem.s, written in assembly so neither
 * compiler can change them, and simple byte loops like nugget's. */
#include <stddef.h>
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define ROUNDS 40

struct s4 { uint32_t a; };
struct s8 { uint32_t a, b; };
struct s12 { uint32_t a[3]; };
struct s16 { uint32_t a[4]; };
struct s24 { uint32_t a[6]; };
struct s32 { uint32_t a[8]; };
struct s64 { uint32_t a[16]; };
struct s6 { uint16_t a[3]; };
struct s3 { uint8_t a[3]; };

static struct s4 a4, b4;
static struct s8 a8, b8;
static struct s12 a12, b12;
static struct s16 a16, b16;
static struct s24 a24, b24;
static struct s32 a32, b32;
static struct s64 a64, b64;
static struct s6 a6, b6;
static struct s3 a3, b3;
static uint8_t bytes[96], dest[96];

static uint32_t sum(const void *p, size_t n) {
    const uint8_t *b = p;
    uint32_t s = 0;
    for (size_t i = 0; i < n; i++) s = s * 31 + b[i];
    return s;
}

/* Struct assignment: the compiler picks loads and stores or a memcpy call. */
static NOINLINE void copy_structs(void) {
    b4 = a4;
    b8 = a8;
    b12 = a12;
    b16 = a16;
    b24 = a24;
    b32 = a32;
    b64 = a64;
    b6 = a6;
    b3 = a3;
}

/* Byte buffers at odd offsets: lwl/lwr and swl/swr, or bytes, or a call. */
static NOINLINE void copy_unaligned(int k) {
    __builtin_memcpy(dest + 1, bytes + 3, 4);
    __builtin_memcpy(dest + 9, bytes + k, 8);
    __builtin_memcpy(dest + 21, bytes + 2, 12);
    __builtin_memcpy(dest + 40, bytes + 5, 16);
    __builtin_memcpy(dest + 61, bytes + 7, 31);
}

static NOINLINE void fill(int k) {
    __builtin_memset(&b8, k, sizeof b8);
    __builtin_memset(&b16, 0, sizeof b16);
    __builtin_memset(&b32, 0xff, sizeof b32);
    __builtin_memset(dest + 3, k, 7);
    __builtin_memset(dest + 70, 0, 20);
}

int main(void) {
    for (unsigned i = 0; i < sizeof bytes; i++) bytes[i] = (uint8_t)(i * 37 + 11);
    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        a4.a = (uint32_t)r * 0x01010101u;
        a8.b = check;
        a12.a[2] = check >> 3;
        a16.a[r & 3] ^= check;
        a24.a[5] = (uint32_t)r;
        a32.a[r & 7] += 7;
        a64.a[r & 15] -= check;
        a6.a[1] = (uint16_t)check;
        a3.a[r % 3] = (uint8_t)r;
        bytes[r & 63] ^= (uint8_t)check;

        copy_structs();
        check += sum(&b4, 4) ^ sum(&b8, 8) ^ sum(&b12, 12) ^ sum(&b16, 16) ^ sum(&b24, 24)
                 ^ sum(&b32, 32) ^ sum(&b64, 64) ^ sum(&b6, 6) ^ sum(&b3, 3);
        copy_unaligned(r & 31);
        check ^= sum(dest, sizeof dest);
        fill(r);
        check += sum(&b8, 8) ^ sum(&b16, 16) ^ sum(&b32, 32) ^ sum(dest, sizeof dest);
    }
    ramsyscall_printf("small-copies %08x\n", check);
    bench_exit(0);
}
