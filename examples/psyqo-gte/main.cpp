/* psyqo's GTE kernels on the PS1, through psyqo's own register accessors
 * (third_party/nugget/psyqo, unmodified). Every write is Unsafe except the
 * last one before a command, which is Safe: psyqo's rule for code that does
 * not rely on the assembler to pad GTE writes. Reads are Safe (psyqo's
 * default). host_model.c prints what the GTE should produce.
 *
 * main is extern "C": clang mangles main in freestanding C++, and crt0
 * calls the C name. */
#include <stdint.h>

#include "bench.h"
#include "inputs.h"
#include "psyqo/gte-kernels.hh"
#include "psyqo/gte-registers.hh"

namespace GTE = psyqo::GTE;
namespace K = psyqo::GTE::Kernels;
using R = psyqo::GTE::Register;

static uint32_t pack(int16_t lo, int16_t hi) { return uint32_t(uint16_t(lo)) | uint32_t(uint16_t(hi)) << 16; }

template <R xy, R z, GTE::Safety last = GTE::Safe>
static inline void vertex(const int16_t v[3]) {
    GTE::write<xy, GTE::Unsafe>(pack(v[0], v[1]));
    GTE::write<z, last>(uint32_t(v[2]));
}

static void setup() {
    GTE::write<R::R11R12, GTE::Unsafe>(pack(IN_RT[0][0], IN_RT[0][1]));
    GTE::write<R::R13R21, GTE::Unsafe>(pack(IN_RT[0][2], IN_RT[1][0]));
    GTE::write<R::R22R23, GTE::Unsafe>(pack(IN_RT[1][1], IN_RT[1][2]));
    GTE::write<R::R31R32, GTE::Unsafe>(pack(IN_RT[2][0], IN_RT[2][1]));
    GTE::write<R::R33, GTE::Unsafe>(uint32_t(IN_RT[2][2]));
    GTE::write<R::TRX, GTE::Unsafe>(uint32_t(IN_TR[0]));
    GTE::write<R::TRY, GTE::Unsafe>(uint32_t(IN_TR[1]));
    GTE::write<R::TRZ, GTE::Unsafe>(uint32_t(IN_TR[2]));
    GTE::write<R::OFX, GTE::Unsafe>(uint32_t(IN_OFX));
    GTE::write<R::OFY, GTE::Unsafe>(uint32_t(IN_OFY));
    GTE::write<R::H, GTE::Unsafe>(IN_H);
    GTE::write<R::DQA, GTE::Unsafe>(uint32_t(IN_DQA));
    GTE::write<R::DQB, GTE::Unsafe>(uint32_t(IN_DQB));
    GTE::write<R::ZSF3, GTE::Unsafe>(uint32_t(IN_ZSF3));
    GTE::write<R::ZSF4, GTE::Safe>(uint32_t(IN_ZSF4));
}

/* One kernel's results, in the order host_model.c prints them. The index is
 * a local, so the stores need no alias analysis to stay in registers. */
struct Result {
    const char *kernel;
    const char *const *names;
    int count;
    uint32_t values[13];
};

static Result results[10];

template <R... regs>
static inline void save(Result &r, const char *kernel, const char *const (&names)[sizeof...(regs)]) {
    r.kernel = kernel;
    r.names = names;
    r.count = sizeof...(regs);
    uint32_t *out = r.values;
    ((*out++ = GTE::readRaw<regs>()), ...);
}

static const char *const MVMVA_NAMES[] = {"MAC1", "MAC2", "MAC3", "IR1", "IR2", "IR3", "FLAG"};
static const char *const RTPS_NAMES[] = {"SXY2", "SZ3", "IR0", "IR1", "IR2", "IR3", "MAC0", "FLAG"};
static const char *const RTPT_NAMES[] = {"SXY0", "SXY1", "SXY2", "SZ0", "SZ1", "SZ2", "SZ3",
                                         "IR0",  "IR1",  "IR2",  "IR3", "MAC0", "FLAG"};
static const char *const NCLIP_NAMES[] = {"MAC0", "FLAG"};
static const char *const AVSZ_NAMES[] = {"MAC0", "OTZ", "FLAG"};

#define MVMVA_REGS R::MAC1, R::MAC2, R::MAC3, R::IR1, R::IR2, R::IR3, R::FLAG
#define RTPS_REGS R::SXY2, R::SZ3, R::IR0, R::IR1, R::IR2, R::IR3, R::MAC0, R::FLAG

static void batch() {
    vertex<R::VXY0, R::VZ0>(IN_V0);
    K::rtv0();
    save<MVMVA_REGS>(results[0], "rotate", MVMVA_NAMES);

    vertex<R::VXY0, R::VZ0>(IN_V0);
    K::rtv0tr();
    save<MVMVA_REGS>(results[1], "translate", MVMVA_NAMES);

    vertex<R::VXY1, R::VZ1>(IN_V1);
    K::mvmva<K::MX::RT, K::MV::V1, K::TV::TR, K::Shifted, K::Limited>();
    save<MVMVA_REGS>(results[2], "rotate-lm", MVMVA_NAMES);

    vertex<R::VXY2, R::VZ2>(IN_VSAT);
    K::rtv2();
    save<MVMVA_REGS>(results[3], "rotate-sat", MVMVA_NAMES);

    vertex<R::VXY0, R::VZ0>(IN_V0);
    K::rtps();
    save<RTPS_REGS>(results[4], "project", RTPS_NAMES);

    vertex<R::VXY0, R::VZ0>(IN_VCLIP);
    K::rtps();
    save<RTPS_REGS>(results[5], "project-clip", RTPS_NAMES);

    vertex<R::VXY0, R::VZ0, GTE::Unsafe>(IN_V0);
    vertex<R::VXY1, R::VZ1, GTE::Unsafe>(IN_V1);
    vertex<R::VXY2, R::VZ2>(IN_V2);
    K::rtpt();
    save<R::SXY0, R::SXY1, R::SXY2, R::SZ0, R::SZ1, R::SZ2, R::SZ3, R::IR0, R::IR1, R::IR2, R::IR3,
         R::MAC0, R::FLAG>(results[6], "project3", RTPT_NAMES);

    K::nclip();
    save<R::MAC0, R::FLAG>(results[7], "nclip", NCLIP_NAMES);

    K::avsz3();
    save<R::MAC0, R::OTZ, R::FLAG>(results[8], "avsz3", AVSZ_NAMES);

    K::avsz4();
    save<R::MAC0, R::OTZ, R::FLAG>(results[9], "avsz4", AVSZ_NAMES);
}

extern "C" int main() {
    setup();
    for (int i = 0; i < IN_PASSES; i++) batch();
    for (const Result &r : results)
        for (int i = 0; i < r.count; i++) ramsyscall_printf("%s %s %08x\n", r.kernel, r.names[i], r.values[i]);
    bench_exit(0);
}
