#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __3DS__
#include <3ds/types.h>
#else
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
#endif

typedef struct { s16 x, y, w, h; } Area;
#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int inside(Area a, int x, int y) { return x >= a.x && x < a.x + a.w && y >= a.y && y < a.y + a.h; }
