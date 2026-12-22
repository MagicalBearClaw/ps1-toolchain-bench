/* The native half of psn00b-gte: gte_run.h's computation, with the GTE
 * functions modelled from psx-spx ("Geometry Transformation Engine (GTE)").
 * It prints what expected.txt holds.
 *
 * It needs psxgte.h, but not the rest of PSn00bSDK's include directory,
 * whose libc headers would replace the host's. From this directory:
 *
 *   mkdir inc && cp ../../third_party/psn00bsdk/libpsn00b/include/psxgte.h inc/
 *   clang -O2 -fwrapv -Iinc host_model.c \
 *       ../../third_party/psn00bsdk/libpsn00b/psxgte/isin.c
 *
 * isin.c is PSn00bSDK's, which RotMatrix uses. -fwrapv: it shifts signed
 * values out of range, which wraps on the R3000A.
 */
#include <stdint.h>
#include <stdio.h>

#include "psxgte.h"

#define PRINT printf

static int32_t clamp(int64_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : (int32_t)v; }

/* MVMVA with sf=1, lm=0: MAC = (M * V) >> 12, IR = MAC saturated to 16 bits. */
static void mvmva(const int16_t m[3][3], const int32_t v[3], const int32_t tr[3], int32_t ir[3]) {
    for (int i = 0; i < 3; i++) {
        int64_t mac = (int64_t)tr[i] * 4096;
        for (int j = 0; j < 3; j++) mac += (int64_t)m[i][j] * v[j];
        ir[i] = clamp(mac >> 12, -0x8000, 0x7fff);
    }
}

static const int32_t zero[3] = {0, 0, 0};

/* MulMatrix0(m0, m1, m2): m2 = m0 * m1, one column of m1 per MVMVA. */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2) {
    MATRIX r = *m2;
    for (int c = 0; c < 3; c++) {
        int32_t col[3] = {m1->m[0][c], m1->m[1][c], m1->m[2][c]}, ir[3];
        mvmva(m0->m, col, zero, ir);
        for (int i = 0; i < 3; i++) r.m[i][c] = (int16_t)ir[i];
    }
    for (int i = 0; i < 3; i++)
        for (int c = 0; c < 3; c++) m2->m[i][c] = r.m[i][c];
    return m2;
}

/* MulMatrix(m0, m1): psxgte/matrix.s loads m1 into the GTE and multiplies
 * m0's columns, so m0 = m1 * m0. */
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1) { return MulMatrix0(m1, m0, m0); }

/* psxgte/matrix.c, unchanged but for the GTE matrix stack, which it only
 * uses to leave the GTE's rotation as it was. */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    short s[3], c[3];
    MATRIX tm[3];
    s[0] = isin(r->vx); s[1] = isin(r->vy); s[2] = isin(r->vz);
    c[0] = icos(r->vx); c[1] = icos(r->vy); c[2] = icos(r->vz);
    m->m[0][0] = ONE;  m->m[0][1] = 0;     m->m[0][2] = 0;
    m->m[1][0] = 0;    m->m[1][1] = c[0];  m->m[1][2] = -s[0];
    m->m[2][0] = 0;    m->m[2][1] = s[0];  m->m[2][2] = c[0];
    tm[0].m[0][0] = c[1];  tm[0].m[0][1] = 0;    tm[0].m[0][2] = s[1];
    tm[0].m[1][0] = 0;     tm[0].m[1][1] = ONE;  tm[0].m[1][2] = 0;
    tm[0].m[2][0] = -s[1]; tm[0].m[2][1] = 0;    tm[0].m[2][2] = c[1];
    tm[1].m[0][0] = c[2];  tm[1].m[0][1] = -s[2]; tm[1].m[0][2] = 0;
    tm[1].m[1][0] = s[2];  tm[1].m[1][1] = c[2];  tm[1].m[1][2] = 0;
    tm[1].m[2][0] = 0;     tm[1].m[2][1] = 0;     tm[1].m[2][2] = ONE;
    MulMatrix0(m, &tm[0], &tm[2]);
    MulMatrix0(&tm[2], &tm[1], m);
    return m;
}

MATRIX *TransMatrix(MATRIX *m, VECTOR *r) {
    m->t[0] = r->vx; m->t[1] = r->vy; m->t[2] = r->vz;
    return m;
}

/* ApplyMatrixLV: the vector goes in IR1-3, which keep 16 bits of it. */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1) {
    int32_t v[3] = {(int16_t)v0->vx, (int16_t)v0->vy, (int16_t)v0->vz}, ir[3];
    mvmva(m->m, v, zero, ir);
    v1->vx = ir[0]; v1->vy = ir[1]; v1->vz = ir[2];
    return v1;
}

static MATRIX gte;               /* rotation and translation */
static const int32_t OFX = 160 << 16, OFY = 120 << 16, H = 320;

static void set_gte(const MATRIX *m) { gte = *m; }

/* psx-spx, "GTE Division Inaccuracy": the UNR table and the division RTPS
 * uses for perspective. */
static uint32_t divide(uint32_t h, uint32_t sz3) {
    if (h >= sz3 * 2) return 0x1ffff;
    int z = 0;
    while (z < 16 && !(sz3 & (0x8000 >> z))) z++;
    uint32_t n = h << z, d = sz3 << z;
    uint32_t i = (d - 0x7fc0) >> 7;
    int32_t unr = (0x40000 / (int32_t)(i + 0x100) + 1) / 2 - 0x101;
    uint32_t u = (unr < 0 ? 0 : (uint32_t)unr) + 0x101;
    d = (0x2000080 - d * u) >> 8;
    d = (0x0000080 + d * u) >> 8;
    uint64_t q = ((uint64_t)n * d + 0x8000) >> 16;
    return q > 0x1ffff ? 0x1ffff : (uint32_t)q;
}

/* RTPS, sf=1, lm=0: transform, then project with SX = (OFX + IR1 * q) >> 16. */
static void rtps(const SVECTOR *v, int32_t *sxy, int32_t *sz) {
    int32_t in[3] = {v->vx, v->vy, v->vz}, ir[3];
    int64_t mac3 = (int64_t)gte.t[2] * 4096;
    for (int j = 0; j < 3; j++) mac3 += (int64_t)gte.m[2][j] * in[j];
    mvmva(gte.m, in, gte.t, ir);
    uint32_t sz3 = (uint32_t)clamp(mac3 >> 12, 0, 0xffff);
    uint32_t q = divide(H, sz3);
    int32_t sx = clamp(((int64_t)ir[0] * q + OFX) >> 16, -0x400, 0x3ff);
    int32_t sy = clamp(((int64_t)ir[1] * q + OFY) >> 16, -0x400, 0x3ff);
    *sxy = (int32_t)((uint32_t)(uint16_t)sx | (uint32_t)(uint16_t)sy << 16);
    *sz = (int32_t)sz3;
}

#include "gte_run.h"

int main(void) {
    run();
    return 0;
}
