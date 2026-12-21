/* MIC-49 (branch delay slot fill rate): branchy code with short basic blocks
 * and many calls. Every branch and jump has a delay slot that always runs;
 * the compiler fills it from before the branch, from the target, or from the
 * fall-through path, or leaves a NOP. A tokenizer, a clamp-heavy loop and
 * calls with argument setup give each of those a chance. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define ROUNDS 20

static const char text[] =
    "let x1 = 42 + y * (z - 7); if (x1 >= 100) { print(x1); } else { x1 = -x1; }\n"
    "while (n != 0) { n = n / 2; count = count + 1; } return count; // done\n";

enum { SPACE, ALPHA, DIGIT, PUNCT, OTHER };

static NOINLINE int classify(char c) {
    if (c == ' ' || c == '\n' || c == '\t') return SPACE;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') return ALPHA;
    if (c >= '0' && c <= '9') return DIGIT;
    if (c > ' ' && c < 127) return PUNCT;
    return OTHER;
}

/* A state machine: one branch or call per character. */
static NOINLINE uint32_t tokenize(const char *s) {
    uint32_t words = 0, numbers = 0, puncts = 0, value = 0, hash = 0;
    int state = SPACE;
    for (; *s; s++) {
        int k = classify(*s);
        switch (k) {
        case ALPHA:
            if (state != ALPHA) words++;
            hash = hash * 33 + (uint8_t)*s;
            break;
        case DIGIT:
            if (state == ALPHA) {
                hash = hash * 33 + (uint8_t)*s;
                continue;
            }
            if (state != DIGIT) numbers++, value = 0;
            value = value * 10 + (uint32_t)(*s - '0');
            break;
        case PUNCT:
            puncts++;
            hash ^= (uint8_t)*s << (puncts & 15);
            break;
        default:
            break;
        }
        state = k;
    }
    return words << 24 ^ numbers << 16 ^ puncts << 8 ^ value ^ hash;
}

static NOINLINE int clamp(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

static NOINLINE int max3(int a, int b, int c) {
    int m = a > b ? a : b;
    return m > c ? m : c;
}

/* Calls whose argument setup can go in the jal delay slot. */
static NOINLINE uint32_t calls(int n) {
    uint32_t check = 0;
    for (int i = -n; i < n; i++) {
        check += (uint32_t)clamp(i * 3, -50, 50);
        check ^= (uint32_t)max3(i, -i, i >> 1) << 3;
        if (i & 4) check += 9;
        else if (i & 2) check -= 5;
    }
    return check;
}

int main(void) {
    uint32_t check = 0;
    for (int r = 0; r < ROUNDS; r++) {
        check += tokenize(text);
        check ^= calls(64 + r);
    }
    ramsyscall_printf("delay-slots %08x\n", check);
    bench_exit(0);
}
