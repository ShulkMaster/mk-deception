#ifndef MKD_SOFDEC_UTY_MEM_H
#define MKD_SOFDEC_UTY_MEM_H

#include "dolphin/types.h"

void UTY_MemcpyDword(unsigned int* destination,
                     unsigned int* source, unsigned int count);
void UTY_MemsetDword(unsigned int* destination, unsigned int value,
                     unsigned int count);
void* MEM_Copy(void* destination, const void* source, u32 size);
void UTY_PushGqr(u32 saved[8]);
void UTY_PopGqr(u32 saved[8]);

#endif
