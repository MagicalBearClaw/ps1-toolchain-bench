/* Calls into Sony's Psy-Q libraries (MIC-33), converted from the SDK's .LIB
 * files by the harness. Each library function comes in through a REL26
 * (jal) relocation, and its tables through HI16/LO16 pairs. sprintf's format
 * switch is a jump table of REL32 words, and so is LIBETC's interrupt
 * dispatch, which the vsync callback goes through. */
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgte.h>
#include <libetc.h>
#include <libgpu.h>

#include "common/hardware/pcsxhw.h"

static int compare(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static volatile int vsyncs;
static void on_vsync(void) { vsyncs++; }

static void strings(void) {
    char buf[64];
    sprintf(buf, "%d|%5d|%-5d|%x|%X|%o|%c|%s|%%|%u|%08x", -42, 42, 42, 0xbeef, 0xbeef, 8, 'Z',
            "psx", 3000000000u, 0x1234);
    printf("sprintf: %s\n", buf);
    sprintf(buf, "%s=%ld", "long", 123456789L);
    printf("sprintf: %s\n", buf);

    strcpy(buf, "PlayStation");
    printf("strlen %d strcmp %d %d strchr %s\n", strlen(buf), strcmp(buf, "PlayStation") == 0,
           strcmp("abc", "abd") < 0, strchr(buf, 'S'));
    memset(buf, 'x', 4);
    memcpy(buf + 4, "!", 2);
    printf("memset/memcpy %s\n", buf);
    printf("atoi %d strtol %ld\n", atoi("-1234"), strtol("ff", 0, 16));
}

static void numbers(void) {
    int i, v[8] = {5, -3, 99, 0, 42, -77, 7, 1};

    srand(1);
    printf("rand");
    for (i = 0; i < 4; i++) printf(" %d", rand());
    printf("\n");

    qsort(v, 8, sizeof(int), compare);
    printf("qsort");
    for (i = 0; i < 8; i++) printf(" %d", v[i]);
    printf("\n");
}

static void geometry(void) {
    SVECTOR angle = {512, 256, 128, 0};
    VECTOR in = {4096, 2048, -1024, 0}, out;
    MATRIX m;

    InitGeom();
    printf("rsin %d rcos %d sqrt %ld\n", rsin(512), rcos(1024), SquareRoot0(10000));
    RotMatrix(&angle, &m);
    printf("rot %d %d %d / %d %d %d / %d %d %d\n", m.m[0][0], m.m[0][1], m.m[0][2], m.m[1][0],
           m.m[1][1], m.m[1][2], m.m[2][0], m.m[2][1], m.m[2][2]);
    ApplyMatrixLV(&m, &in, &out);
    printf("apply %ld %ld %ld\n", out.vx, out.vy, out.vz);
}

static void interrupts(void) {
    ResetGraph(0);
    VSyncCallback(on_vsync);
    VSync(0);
    VSync(0);
    VSync(0);
    VSyncCallback(0);
    printf("vsync callback ran: %d\n", vsyncs >= 2);
}

int main(void) {
    strings();
    numbers();
    geometry();
    interrupts();
    pcsx_exit(0);
    for (;;) {
    }
}
