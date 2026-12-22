/* Dhrystone 2.1 port for the PS1: the library functions it calls.
 *
 * dhry_1.c and dhry_2.c (third_party/dhrystone) are built unmodified, as
 * pre-ANSI C (-std=gnu89). strcpy and strcmp are inside the timed loop, so
 * they are plain C here: both compilers build them, and the comparison stays
 * about the compilers rather than about a hand-tuned library.
 */
#include <stdarg.h>
#include <stddef.h>

#include "bench.h"
#include "bench_timer.h"
#include "dhry.h"

/* test.toml renames Dhrystone's main to dhry_main; this file has the real one. */
#undef main

/* 10000 runs take about 0.6 seconds on the R3000A at -Os (2000 cycles a
 * run): well under the 2 seconds below which Dhrystone declines to report a
 * rate, which would need %f from the BIOS printf. Its result is the harness's
 * cycle count. */
#define DHRY_RUNS 10000

/* Dhrystone asks for the number of runs on stdin. */
int scanf(const char *fmt, ...) {
    va_list ap;
    int *n;
    (void)fmt;
    va_start(ap, fmt);
    n = va_arg(ap, int *);
    *n = DHRY_RUNS;
    va_end(ap);
    return 1;
}

char *strcpy(char *dst, const char *src) {
    char *d = dst;
    while ((*d++ = *src++) != '\0') {
    }
    return dst;
}

int strcmp(const char *a, const char *b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

/* Dhrystone allocates its two records once, before timing starts. dhry_1.c
 * declares malloc as returning char *, so it does here too. */
static char heap[256] __attribute__((aligned(8)));
static size_t heap_used;

char *malloc(size_t size) {
    char *p;
    size = (size + 7) & ~(size_t)7;
    if (size > sizeof(heap) - heap_used) {
        return NULL;
    }
    p = heap + heap_used;
    heap_used += size;
    return p;
}

/* Built with -DTIME, Dhrystone times itself with time(), in seconds. The first
 * call, at the start of the timed loop, starts the hblank timer. */
long time(long *t) {
    static int started;
    long secs;
    if (!started) {
        bench_timer_start();
        started = 1;
    }
    secs = (long)(bench_timer_read() / BENCH_TIMER_HZ);
    if (t != NULL) {
        *t = secs;
    }
    return secs;
}

extern Rec_Pointer Ptr_Glob, Next_Ptr_Glob;
extern int Int_Glob;
extern Boolean Bool_Glob;
extern char Ch_1_Glob, Ch_2_Glob;
extern int Arr_1_Glob[50];
extern int Arr_2_Glob[50][50];
int dhry_main();

static int same(const char *a, const char *b) {
    return strcmp(a, b) == 0;
}

/* Run Dhrystone, then check the globals against the "should be" values it
 * prints. Its locals are only printed; expected.txt checks those. The exit
 * code is the number of values that are wrong. */
int main(void) {
    int wrong = 0;
    dhry_main();
    wrong += Int_Glob != 5;
    wrong += Bool_Glob != 1;
    wrong += Ch_1_Glob != 'A';
    wrong += Ch_2_Glob != 'B';
    wrong += Arr_1_Glob[8] != 7;
    wrong += Arr_2_Glob[8][7] != DHRY_RUNS + 10;
    wrong += Ptr_Glob->Ptr_Comp != Next_Ptr_Glob->Ptr_Comp;
    wrong += Ptr_Glob->Discr != Ident_1;
    wrong += Ptr_Glob->variant.var_1.Enum_Comp != Ident_3;
    wrong += Ptr_Glob->variant.var_1.Int_Comp != 17;
    wrong += !same(Ptr_Glob->variant.var_1.Str_Comp, "DHRYSTONE PROGRAM, SOME STRING");
    wrong += Next_Ptr_Glob->Discr != Ident_1;
    wrong += Next_Ptr_Glob->variant.var_1.Enum_Comp != Ident_2;
    wrong += Next_Ptr_Glob->variant.var_1.Int_Comp != 18;
    wrong += !same(Next_Ptr_Glob->variant.var_1.Str_Comp, "DHRYSTONE PROGRAM, SOME STRING");
    printf("PS1 port: %d wrong values\n", wrong);
    bench_exit(wrong);
}
