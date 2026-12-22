#ifndef DOLPHIN_TYPES_H
#define DOLPHIN_TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef __int64 s64;
typedef unsigned __int64 u64;
typedef float f32;
typedef double f64;
typedef int BOOL;
typedef unsigned int size_t;
typedef unsigned int uptr;
typedef signed int sptr;

#define RETAIL_LAYOUT_CHECK(name, condition) typedef char name[1]

#endif
