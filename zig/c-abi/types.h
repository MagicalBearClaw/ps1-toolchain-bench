/* One line per type: AGG(name, bytes of padding as a bit mask). abi.zig has the
   same list. Each is passed in three positions and returned, in both
   directions. */
#pragma once
#include <stdint.h>

typedef struct { uint8_t a; } S1;
typedef struct { uint16_t a; } S2;
typedef struct { uint8_t a[3]; } S3;
typedef struct { uint32_t a; } S4;
typedef struct { uint8_t a[5]; } S5;
typedef struct { uint16_t a[3]; } S6;
typedef struct { uint8_t a[7]; } S7;
typedef struct { uint32_t a, b; } S8;
typedef struct { uint8_t a[11]; } S11;
typedef struct { uint32_t a, b, c; } S12;
typedef struct { uint32_t a[5]; } S20;
typedef struct { uint32_t a[16]; } S64;
typedef struct { uint8_t a; uint16_t b; uint32_t c; } Mixed;
typedef struct { uint64_t a; } LongLong;
typedef struct { uint32_t a; uint64_t b; } IntLongLong;
typedef struct { uint64_t a[3]; } LongLong3;
typedef struct { float a; } Float;
typedef struct { float a, b; } Float2;
typedef struct { double a; } Double;
typedef struct { double a, b; } Double2;
typedef struct { S2 a; S6 b; } Nested;
typedef struct { uint32_t a : 3, b : 11, c : 18; } Bits;
typedef union { uint8_t a; uint16_t b; } U2;
typedef union { uint32_t a; uint8_t b; } U4;
typedef union { uint8_t a[5]; uint8_t b; } U5;
typedef union { uint32_t a[2]; uint8_t b; } U8;
typedef union { uint64_t a; uint32_t b; } ULongLong;
typedef union { double a; uint32_t b; } UDouble;
typedef union { uint32_t a[4]; uint16_t b; } U16;

#define AGGREGATES(AGG) \
    AGG(S1, 0) AGG(S2, 0) AGG(S3, 0) AGG(S4, 0) AGG(S5, 0) AGG(S6, 0) AGG(S7, 0) AGG(S8, 0) \
    AGG(S11, 0) AGG(S12, 0) AGG(S20, 0) AGG(S64, 0) AGG(Mixed, 0x2) AGG(LongLong, 0) \
    AGG(IntLongLong, 0xf0) AGG(LongLong3, 0) AGG(Float, 0) AGG(Float2, 0) AGG(Double, 0) \
    AGG(Double2, 0) AGG(Nested, 0) AGG(Bits, 0) AGG(U2, 0) AGG(U4, 0) AGG(U5, 0) AGG(U8, 0) \
    AGG(ULongLong, 0) AGG(UDouble, 0) AGG(U16, 0)
