/*
 * Utility Macros:
 * - Better data types
 * - Better pointer access
 * - Better "static" definitions
 * - Data sizes
 */

#pragma once

#include <stdint.h>

// Static is confusing
#define local static inline
#define persist static
#define global static

using byte = char;
using ubyte = unsigned char;

// Fixed data types without weird names
using s8 = int8_t;
using u8 = uint8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using s64 = int64_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;
using f128 = long double;

// Sizes, be sure that the datatype is big enough for gigabyte
#define KILOBYTE(x) (x * 1024ULL)
#define MEGABYTE(x) (KILOBYTE (x) * 1024ULL)
#define GIGABYTE(x) (MEGABYTE (x) * 1024ULL)
