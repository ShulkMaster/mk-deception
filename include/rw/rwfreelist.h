#ifndef RW_RWFREELIST_H
#define RW_RWFREELIST_H

#include "dolphin/types.h"
#include "gameware/bamemory.h"
#include "rw/rwdevice.h"

void _rwFreeListEnable(int enable);
RWbamemoryUnk00* RwFreeListCreate(int entrySize, int entriesPerBlock,
                                  int alignment, unsigned int hint);
RWbamemoryUnk00* _rwFreeListFreeReal(RWbamemoryUnk00* freeList, void* entry);
int RwFreeListPurge(RWbamemoryUnk00* freeList);
int RwFreeListPurgeAllFreeLists(void);
int _rwMemoryOpen(const RwMemoryFunctions* memoryFunctions);
void _rwMemoryClose(void);

#endif
