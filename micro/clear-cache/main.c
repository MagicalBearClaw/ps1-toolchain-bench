/* Run code from RAM, replace it, flush the instruction cache, run it again. */
#include <stdint.h>

#include "bench.h"

/* Called by name: clang lowers __builtin___clear_cache to this, but GCC for
 * MIPS calls _flush_cache, which the program has to supply. */
void __clear_cache(void *begin, void *end);

/* jr $ra; addiu $v0, $zero, n */
static uint32_t code[2] __attribute__((aligned(16)));

static int run(int n) {
    volatile uint32_t *p = code;
    p[0] = 0x03e00008;
    p[1] = 0x24020000 | n;
    __clear_cache(code, code + 2);
    return ((int (*)(void))code)();
}

int main(void) {
    int failures = 0;
    for (int n = 1; n <= 100; n++)
        failures += run(n) != n;
    ramsyscall_printf("clear_cache: %s\n", failures ? "stale code ran" : "ok");
    bench_exit(failures);
}
