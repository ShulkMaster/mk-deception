#ifndef DOLPHIN_TYPES_H
#define DOLPHIN_TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;
typedef signed long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
typedef int BOOL;
typedef unsigned long size_t;
typedef unsigned long uptr;
typedef signed long sptr;

#ifndef RETAIL_LAYOUT_CHECK
#define RETAIL_LAYOUT_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#endif

#endif
