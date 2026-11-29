#ifndef RW_RWRESENTRY_H
#define RW_RWRESENTRY_H

#include "dolphin/types.h"
#include "rw/rwcore_types.h"

typedef struct RwResEntry RwResEntry;
typedef void (*RwResEntryDestroyNotify)(RwResEntry* entry);

struct RwResEntry {
    RwLLLink link;
    int size;
    void* owner;
    RwResEntry** ownerRef;
    RwResEntryDestroyNotify destroyNotify;
};
RETAIL_LAYOUT_CHECK(RwResEntrySizeCheck, sizeof(RwResEntry) == 0x18);

#endif
