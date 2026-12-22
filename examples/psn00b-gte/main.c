/* PSn00bSDK's GTE library (third_party/psn00bsdk/libpsn00b/psxgte,
 * unmodified): RotMatrix, MulMatrix and ApplyMatrixLV, and RTPS through
 * PSn00bSDK's inline GTE macros, on 32 rotations of a cube.
 *
 * gte_run.h holds the computation; host_model.c runs the same one natively
 * against a model of the GTE written from psx-spx, which gave expected.txt.
 */
#include <stdint.h>

#include "bench.h"
#include "inline_c.h"
#include "psxgte.h"

#define PRINT ramsyscall_printf

/* PSn00bSDK's gte_SetRotMatrix and gte_SetTransMatrix use $t0 and $t1 but
 * only list $t2 as clobbered, so the compiler may keep a value there. These
 * do the same with the registers as operands. */
static void set_gte(const MATRIX *m) {
    const uint32_t *w = (const uint32_t *)m->m;
    __asm__ volatile("ctc2 %0, $0\n\tctc2 %1, $1\n\tctc2 %2, $2\n\tctc2 %3, $3\n\tctc2 %4, $4"
                     :
                     : "r"(w[0]), "r"(w[1]), "r"(w[2]), "r"(w[3]), "r"((uint32_t)(uint16_t)m->m[2][2]));
    __asm__ volatile("ctc2 %0, $5\n\tctc2 %1, $6\n\tctc2 %2, $7"
                     :
                     : "r"(m->t[0]), "r"(m->t[1]), "r"(m->t[2]));
}

static void rtps(const SVECTOR *v, int32_t *sxy, int32_t *sz) {
    gte_ldv0(v);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stsz(sz);
}

#include "gte_run.h"

int main(void) {
    InitGeom();
    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(320);
    run();
    bench_exit(0);
}
