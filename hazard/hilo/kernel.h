#pragma once

#include <stdint.h>

#define HZ_KERNEL_RESULTS 4

void hz_kernel_run(uint32_t seed, int32_t out[HZ_KERNEL_RESULTS]);
