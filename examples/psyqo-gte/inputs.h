/* The inputs of psyqo-gte, shared by main.cpp (on the PS1) and host_model.c
 * (the model that wrote expected.txt). zig/gte copies them. */
#pragma once

#include <stdint.h>

/* Rotation matrix, 4.12 fixed point, row-major. */
static const int16_t IN_RT[3][3] = {
    {3547, 0, 2048},
    {-1024, 3859, 1773},
    {-1773, -1365, 3071},
};
static const int32_t IN_TR[3] = {100, -50, 1200};

/* Screen: offset 16.16, projection distance, depth cueing, Z averaging. */
static const int32_t IN_OFX = 160 << 16, IN_OFY = 120 << 16;
static const uint16_t IN_H = 320;
static const int16_t IN_DQA = 0x100;
static const int32_t IN_DQB = 0x100000;
static const int16_t IN_ZSF3 = 0x555, IN_ZSF4 = 0x400;

/* Vertices. */
static const int16_t IN_V0[3] = {200, -300, 400};
static const int16_t IN_V1[3] = {-500, 250, -100};
static const int16_t IN_V2[3] = {50, 60, 70};
/* Saturates IR1 and IR2 in MVMVA. */
static const int16_t IN_VSAT[3] = {0x7fff, 0x7fff, 0x7fff};
/* Behind the camera and off to the side: RTPS clamps SZ3, overflows the
 * division and clamps SX, SY and IR0. */
static const int16_t IN_VCLIP[3] = {3000, 0, -2000};

/* How many times main.cpp runs the batch before printing the last pass. */
#ifndef IN_PASSES
#define IN_PASSES 16384
#endif
