#ifndef RW_RWOBJECT_H
#define RW_RWOBJECT_H

#include "dolphin/types.h"

typedef struct RwObject {
    unsigned char type;
    unsigned char subType;
    unsigned char flags;
    unsigned char privateFlags;
    void* parent;
} RwObject;

static inline void rwInitializeObjectHeader(void* object, int objectType,
                                            int objectSubType)
{
    RwObject* header = (RwObject*)object;
    header->type = (unsigned char)objectType;
    header->subType = (unsigned char)objectSubType;
    header->flags = 0;
    header->privateFlags = 0;
    header->parent = 0;
}

typedef enum RwStreamType {
    rwSTREAMFILE = 1,
    rwSTREAMFILENAME = 2,
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4
} RwStreamType;

typedef enum RwStreamAccessType {
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3
} RwStreamAccessType;

#endif
