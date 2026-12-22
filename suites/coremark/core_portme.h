/* CoreMark port for the PS1, after CoreMark's barebones/ port.
 *
 * The CoreMark sources in third_party/coremark are built unmodified; this file
 * and core_portme.c are the whole port. Output goes through the BIOS printf,
 * which has no %f, so the port is built without floating point.
 */
#ifndef CORE_PORTME_H
#define CORE_PORTME_H

#include <stddef.h>
#include <stdint.h>

#include "common/syscalls/syscalls.h"

#define HAS_FLOAT 0
#define HAS_TIME_H 0
#define USE_CLOCK 0
#define HAS_STDIO 0
#define HAS_PRINTF 0
#define HAS_C99 0

/* The 2K performance run: CoreMark knows its CRCs, so it validates itself.
 * 10 iterations take about a third of a second on the R3000A: long enough to
 * dwarf the setup, short enough for the hblank timer and the emulator. */
#define PERFORMANCE_RUN 1
#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define COMPILER_VERSION __VERSION__
#define COMPILER_FLAGS "see build.log"
#define MEM_LOCATION "STATIC"

typedef signed short ee_s16;
typedef unsigned short ee_u16;
typedef int32_t ee_s32;
typedef float ee_f32;
typedef unsigned char ee_u8;
typedef uint32_t ee_u32;
typedef ee_u32 ee_ptr_int;
typedef size_t ee_size_t;
typedef ee_u32 CORE_TICKS;

#define align_mem(x) (void *)(4 + (((ee_ptr_int)(x)-1) & ~3))

#define SEED_METHOD SEED_VOLATILE
#define MEM_METHOD MEM_STATIC
#define MULTITHREAD 1
#define USE_PTHREAD 0
#define USE_FORK 0
#define USE_SOCKET 0
#define MAIN_HAS_NOARGC 1
#define MAIN_HAS_NORETURN 0

extern ee_u32 default_num_contexts;

typedef struct CORE_PORTABLE_S {
    ee_u8 portable_id;
} core_portable;

void portable_init(core_portable *p, int *argc, char *argv[]);
void portable_fini(core_portable *p);

#define ee_printf ramsyscall_printf

#endif /* CORE_PORTME_H */
