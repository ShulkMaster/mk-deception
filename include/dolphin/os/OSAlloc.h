#ifndef _DOLPHIN_OSALLOC
#define _DOLPHIN_OSALLOC

#include "dolphin/types.h"
#include "platform/os_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void* OSInitAlloc(void* arenaStart, void* arenaEnd, int maxHeaps);
OSHeapHandle OSCreateHeap(void* start, void* end);
OSHeapHandle OSSetCurrentHeap(OSHeapHandle heap);
void* OSAllocFromHeap(OSHeapHandle heap, u32 size);
void OSFreeToHeap(OSHeapHandle heap, void* ptr);
long OSCheckHeap(OSHeapHandle heap);

extern volatile OSHeapHandle __OSCurrHeap;

#ifdef __cplusplus
}
#endif

#endif
