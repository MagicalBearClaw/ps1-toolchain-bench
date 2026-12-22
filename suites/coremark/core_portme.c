/* CoreMark port for the PS1: timing, seeds and the exit code. See core_portme.h. */
#include "coremark.h"

#include "bench.h"
#include "bench_timer.h"

/* check_data_types() would report these at run time. */
_Static_assert(sizeof(ee_u8) == 1 && sizeof(ee_u16) == 2 && sizeof(ee_u32) == 4, "type sizes");
_Static_assert(sizeof(ee_ptr_int) >= sizeof(void *), "ee_ptr_int holds a pointer");

/* The performance run's seeds. Volatile, so the compiler cannot fold the
 * benchmark away. */
volatile ee_s32 seed1_volatile = 0x0;
volatile ee_s32 seed2_volatile = 0x0;
volatile ee_s32 seed3_volatile = 0x66;
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0;

ee_u32 default_num_contexts = 1;

static CORE_TICKS start_ticks, stop_ticks;

void start_time(void) {
    bench_timer_start();
    start_ticks = bench_timer_read();
}

void stop_time(void) {
    stop_ticks = bench_timer_read();
}

CORE_TICKS get_time(void) {
    return stop_ticks - start_ticks;
}

secs_ret time_in_secs(CORE_TICKS ticks) {
    return ticks / BENCH_TIMER_HZ;
}

void portable_init(core_portable *p, int *argc, char *argv[]) {
    (void)argc;
    (void)argv;
    p->portable_id = 1;
}

/* core_main.c calls this last, with the first context's results. They are
 * where CoreMark keeps its verdict: main's total_errors is local, and it also
 * counts the run being under the 10 seconds a reportable score needs, which a
 * harness run always is. So the exit code checks the CRCs alone:
 * - the seeds and data size are the 2K performance run's (seed CRC 0xe9f5,
 *   found the way core_main.c finds it), so core_main.c knew the expected
 *   CRCs and compared them;
 * - err, the number of CRCs that did not match, is 0. */
void portable_fini(core_portable *p) {
    core_results *r = (core_results *)((char *)p - offsetof(core_results, port));
    ee_u16 seedcrc = 0;
    seedcrc = crc16(r->seed1, seedcrc);
    seedcrc = crc16(r->seed2, seedcrc);
    seedcrc = crc16(r->seed3, seedcrc);
    seedcrc = crc16(r->datasize, seedcrc);
    int known = seedcrc == 0xe9f5;
    int ok = known && r->err == 0;
    ee_printf("PS1 port: CRCs %s\n", ok ? "validated" : "NOT validated");
    p->portable_id = 0;
    bench_exit(ok ? 0 : 1);
}
