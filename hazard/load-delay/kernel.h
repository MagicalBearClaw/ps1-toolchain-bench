#pragma once

#include <stdint.h>

#define HZ_KERNEL_RESULTS 6

void hz_kernel_init(uint32_t seed);
void hz_kernel_run(int32_t out[HZ_KERNEL_RESULTS]);
