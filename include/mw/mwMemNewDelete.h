#ifndef MW_MWMEM_NEW_DELETE_H
#define MW_MWMEM_NEW_DELETE_H

#include "mw/mwMem.h"

void operator delete(void* pointer);
void* operator new(size_t size);
void* operator new(size_t size, _mwMemHeap* heap, mwMemFlags flags,
                   const char* file, const char* function,
                   unsigned int line);

#endif
