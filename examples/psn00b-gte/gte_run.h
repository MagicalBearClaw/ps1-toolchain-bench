/* The computation psn00b-gte checks, shared by the PS1 build (main.c) and
 * the native model (host_model.c). The includer provides PRINT, the psxgte
 * functions, and:
 *   set_gte(m)          load m's rotation and translation into the GTE
 *   rtps(v, sxy, sz)    RTPS one vertex: packed screen XY and SZ3
 */

#define ITERATIONS 32

static uint32_t fnv(uint32_t h, int32_t v) {
    for (int i = 0; i < 4; i++) {
        h ^= (uint32_t)v & 0xff;
        h *= 16777619u;
        v >>= 8;
    }
    return h;
}

static const SVECTOR cube[8] = {
    {-300, -300, -300, 0}, {300, -300, -300, 0}, {-300, 300, -300, 0}, {300, 300, -300, 0},
    {-300, -300, 300, 0},  {300, -300, 300, 0},  {-300, 300, 300, 0},  {300, 300, 300, 0},
};

static void run(void) {
    MATRIX acc = {{{ONE, 0, 0}, {0, ONE, 0}, {0, 0, ONE}}, {0, 0, 0}};
    uint32_t math = 2166136261u, proj = 2166136261u;
    for (int i = 0; i < ITERATIONS; i++) {
        SVECTOR r = {(int16_t)(i * 128), (int16_t)(i * 72), (int16_t)(i * 40), 0};
        MATRIX m;
        RotMatrix(&r, &m);
        VECTOR v = {1000 - 50 * i, -2000 + 30 * i, 3000}, o;
        ApplyMatrixLV(&m, &v, &o);
        MulMatrix(&acc, &m);
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 3; x++) math = fnv(math, m.m[y][x]);
        math = fnv(fnv(fnv(math, o.vx), o.vy), o.vz);

        VECTOR t = {i * 8 - 128, 64 - i * 4, 1500 + i * 16};
        TransMatrix(&m, &t);
        set_gte(&m);
        for (int k = 0; k < 8; k++) {
            int32_t sxy, sz;
            rtps(&cube[k], &sxy, &sz);
            proj = fnv(fnv(proj, sxy), sz);
        }
    }
    PRINT("matrices and vectors: %08x\n", (unsigned)math);
    PRINT("product row 0: %d %d %d\n", acc.m[0][0], acc.m[0][1], acc.m[0][2]);
    PRINT("projections: %08x\n", (unsigned)proj);
}
