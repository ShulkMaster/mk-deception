#ifndef RW_RPMESH_INTERNAL_H
#define RW_RPMESH_INTERNAL_H

#include "gameware/bamemory.h"
#include "rw/rwplcore.h"

typedef struct RpMeshGlobals {
    short nextSerialNum;
    unsigned short field_0x02;
    RWbamemoryUnk00* triStripListEntryFreeList;
    unsigned char meshFlags[0x20];
    unsigned char primitiveType[6];
} RpMeshGlobals;

extern RwModuleInfo meshModule;

#endif
