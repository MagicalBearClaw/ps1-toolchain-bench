/* A VBlank interrupt handler that calls Zig; see main.zig. */
#include "bench.h"
#include "common/hardware/hwregs.h"
#include "common/psxlibc/handlers.h"

void zig_vblank(void);

static int verifier(void) {
    if (!(HW_U32(0xbf801070) & HW_U32(0xbf801074) & 1)) return 0;
    HW_U32(0xbf801070) = ~1u; /* acknowledge VBlank */
    return 1;
}

static void handler(int unused) {
    (void)unused;
    zig_vblank();
}

static struct HandlerInfo info = {0, handler, verifier, 0};

void irq_start(void) {
    enterCriticalSection();
    syscall_sysEnqIntRP(0, &info);
    IMASK |= 1;
    leaveCriticalSection();
}

void irq_stop(void) {
    enterCriticalSection();
    IMASK &= ~1u;
    syscall_sysDeqIntRP(0, &info);
    leaveCriticalSection();
}

void finish(int code) { bench_exit(code); }
void print(const char* format, int a) { ramsyscall_printf(format, a); }
