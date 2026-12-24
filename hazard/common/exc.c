#include "exc.h"

#include "common/syscalls/syscalls.h"

volatile struct hz_exc hz_exc;

/* handler.s: the four words copied to the vector, which jump to the handler. */
extern const uint32_t hz_vector[4];

static volatile uint32_t *const vector = (volatile uint32_t *)0x80000080;
static uint32_t saved_vector[4];
static uint32_t saved_sr;

static inline uint32_t read_sr(void) {
    uint32_t sr;
    __asm__ volatile("mfc0 %0, $12" : "=r"(sr));
    return sr;
}

static inline void write_sr(uint32_t sr) { __asm__ volatile("mtc0 %0, $12" ::"r"(sr) : "memory"); }

void hz_clear(void) {
    hz_exc.count = 0;
    hz_exc.cause = 0;
    hz_exc.badvaddr = 0;
    hz_exc.epc = 0;
}

void hz_install(void) {
    saved_sr = read_sr();
    write_sr(saved_sr & ~1u); /* IEc off: no interrupt reaches the handler */
    for (int i = 0; i < 4; i++) {
        saved_vector[i] = vector[i];
        vector[i] = hz_vector[i];
    }
    syscall_flushCache();
    hz_clear();
}

void hz_remove(void) {
    for (int i = 0; i < 4; i++)
        vector[i] = saved_vector[i];
    syscall_flushCache();
    write_sr(saved_sr);
}
