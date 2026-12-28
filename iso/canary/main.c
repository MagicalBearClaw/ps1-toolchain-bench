/* The disc's canary (MIC-40): the manifest expects "canary?", so the
 * launcher must find this output wrong. That shows on the console itself
 * that a wrong output is reported. */
#include "bench.h"

int main(void) {
    ramsyscall_printf("canary\n");
    bench_exit(0);
}
