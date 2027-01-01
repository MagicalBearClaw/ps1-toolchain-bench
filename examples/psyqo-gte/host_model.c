/* The native half of psyqo-gte: main.cpp's kernels on a model of the GTE
 * written from psx-spx ("Geometry Transformation Engine (GTE)"). It prints
 * what expected.txt holds. From this directory:
 *
 *   clang -O2 -o model host_model.c && ./model > expected.txt
 *
 * It models only what the inputs reach, and aborts on anything it does not
 * model (a MAC1-3 or MAC0 overflow), so a change of inputs cannot pass
 * through an unmodelled case silently. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "inputs.h"

static int32_t mac[4], ir[4], sz[4], sxy[3], otz;
static uint32_t flag;

static int32_t clamp(int64_t v, int32_t lo, int32_t hi, uint32_t bit) {
    if (v < lo) { flag |= bit; return lo; }
    if (v > hi) { flag |= bit; return hi; }
    return (int32_t)v;
}

/* FLAG bit 31 is the OR of bits 30-23 and 18-13. */
static uint32_t read_flag(void) { return flag | ((flag & 0x7f87e000) ? 0x80000000u : 0); }

static int32_t mac0(int64_t v) {
    assert(v >= INT32_MIN && v <= INT32_MAX); /* FLAG 16/15 are not modelled */
    return (int32_t)v;
}

/* MAC1-3 = (TR * 1000h + RT * V) SAR 12 (sf=1), IR1-3 saturated to
 * -8000h..7FFFh, or 0..7FFFh with lm=1. FLAG 24, 23, 22. */
static void rt_times(const int16_t v[3], const int32_t *tr, int lm) {
    for (int i = 0; i < 3; i++) {
        int64_t m = tr ? (int64_t)tr[i] * 4096 : 0;
        for (int j = 0; j < 3; j++) m += (int64_t)IN_RT[i][j] * v[j];
        assert(m >= -((int64_t)1 << 43) && m < ((int64_t)1 << 43)); /* FLAG 30-25 */
        mac[i + 1] = (int32_t)(m >> 12);
        ir[i + 1] = clamp(mac[i + 1], lm ? 0 : -0x8000, 0x7fff, 1u << (24 - i));
    }
}

static void mvmva(const int16_t v[3], const int32_t *tr, int lm) {
    flag = 0;
    rt_times(v, tr, lm);
}

/* psx-spx, "GTE Division Inaccuracy": the UNR table division, as in
 * examples/psn00b-gte/host_model.c. */
static uint32_t divide(uint32_t h, uint32_t sz3) {
    if (h >= sz3 * 2) {
        flag |= 1u << 17;
        return 0x1ffff;
    }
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

/* One RTPS step: the SZ and SXY FIFOs advance. FLAG 18, 17, 14, 13, 12. */
static void rtp(const int16_t v[3]) {
    rt_times(v, IN_TR, 0);
    sz[0] = sz[1], sz[1] = sz[2], sz[2] = sz[3];
    sz[3] = clamp(mac[3], 0, 0xffff, 1u << 18);
    uint32_t q = divide(IN_H, (uint32_t)sz[3]);
    int32_t sx = clamp(mac0((int64_t)ir[1] * q + IN_OFX) >> 16, -0x400, 0x3ff, 1u << 14);
    int32_t sy = clamp(mac0((int64_t)ir[2] * q + IN_OFY) >> 16, -0x400, 0x3ff, 1u << 13);
    sxy[0] = sxy[1], sxy[1] = sxy[2];
    sxy[2] = (int32_t)((uint32_t)(uint16_t)sx | (uint32_t)(uint16_t)sy << 16);
    mac[0] = mac0((int64_t)IN_DQA * q + IN_DQB);
    ir[0] = clamp(mac[0] >> 12, 0, 0x1000, 1u << 12);
}

static void rtps(const int16_t v[3]) {
    flag = 0;
    rtp(v);
}

static void rtpt(void) {
    flag = 0;
    rtp(IN_V0);
    rtp(IN_V1);
    rtp(IN_V2);
}

static int16_t sx_of(int32_t v) { return (int16_t)(v & 0xffff); }
static int16_t sy_of(int32_t v) { return (int16_t)((uint32_t)v >> 16); }

static void nclip(void) {
    flag = 0;
    int64_t x0 = sx_of(sxy[0]), y0 = sy_of(sxy[0]), x1 = sx_of(sxy[1]), y1 = sy_of(sxy[1]);
    int64_t x2 = sx_of(sxy[2]), y2 = sy_of(sxy[2]);
    mac[0] = mac0(x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1);
}

/* MAC0 = ZSF * sum of SZ, OTZ = MAC0 SAR 12 saturated to 0..FFFFh (FLAG 18). */
static void avsz(int16_t zsf, int from) {
    flag = 0;
    int64_t sum = 0;
    for (int i = from; i < 4; i++) sum += sz[i];
    mac[0] = mac0(zsf * sum);
    otz = clamp(mac[0] >> 12, 0, 0xffff, 1u << 18);
}

static void show(const char *kernel, const char *reg, uint32_t v) {
    printf("%s %s %08x\n", kernel, reg, v);
}

/* Register reads as mfc2 returns them: IR sign-extended, SZ and OTZ
 * zero-extended 16 bits. */
static void show_mvmva(const char *k) {
    show(k, "MAC1", (uint32_t)mac[1]);
    show(k, "MAC2", (uint32_t)mac[2]);
    show(k, "MAC3", (uint32_t)mac[3]);
    show(k, "IR1", (uint32_t)ir[1]);
    show(k, "IR2", (uint32_t)ir[2]);
    show(k, "IR3", (uint32_t)ir[3]);
    show(k, "FLAG", read_flag());
}

static void show_ir_mac0(const char *k) {
    show(k, "IR0", (uint32_t)ir[0]);
    show(k, "IR1", (uint32_t)ir[1]);
    show(k, "IR2", (uint32_t)ir[2]);
    show(k, "IR3", (uint32_t)ir[3]);
    show(k, "MAC0", (uint32_t)mac[0]);
    show(k, "FLAG", read_flag());
}

static void show_rtps(const char *k) {
    show(k, "SXY2", (uint32_t)sxy[2]);
    show(k, "SZ3", (uint32_t)sz[3]);
    show_ir_mac0(k);
}

int main(void) {
    mvmva(IN_V0, 0, 0);
    show_mvmva("rotate");
    mvmva(IN_V0, IN_TR, 0);
    show_mvmva("translate");
    mvmva(IN_V1, IN_TR, 1);
    show_mvmva("rotate-lm");
    mvmva(IN_VSAT, 0, 0);
    show_mvmva("rotate-sat");

    rtps(IN_V0);
    show_rtps("project");
    rtps(IN_VCLIP);
    show_rtps("project-clip");
    rtpt();
    show("project3", "SXY0", (uint32_t)sxy[0]);
    show("project3", "SXY1", (uint32_t)sxy[1]);
    show("project3", "SXY2", (uint32_t)sxy[2]);
    show("project3", "SZ0", (uint32_t)sz[0]);
    show("project3", "SZ1", (uint32_t)sz[1]);
    show("project3", "SZ2", (uint32_t)sz[2]);
    show("project3", "SZ3", (uint32_t)sz[3]);
    show_ir_mac0("project3");

    nclip();
    show("nclip", "MAC0", (uint32_t)mac[0]);
    show("nclip", "FLAG", read_flag());
    avsz(IN_ZSF3, 1);
    show("avsz3", "MAC0", (uint32_t)mac[0]);
    show("avsz3", "OTZ", (uint32_t)otz);
    show("avsz3", "FLAG", read_flag());
    avsz(IN_ZSF4, 0);
    show("avsz4", "MAC0", (uint32_t)mac[0]);
    show("avsz4", "OTZ", (uint32_t)otz);
    show("avsz4", "FLAG", read_flag());
    return 0;
}
