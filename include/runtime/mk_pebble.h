#ifndef MK_PEBBLE_H
#define MK_PEBBLE_H

#include "runtime/mk_obj.h"
#include "rw/rtquat.h"

typedef RpAtomic* (*PebbleRenderCallback)(RpAtomic* atomic);

typedef struct PebbleRenderData {
    void* field_00;
    PebbleRenderCallback callback;
} PebbleRenderData;

typedef union PebbleFlags {
    unsigned int word;
    struct {
        int visible : 1;
        unsigned int partly_visible : 1;
        unsigned int pad_high : 6;
    } bits;
} PebbleFlags;

typedef struct Pebble {
    RwMatrix matrix;
} Pebble;

typedef struct PebbleData {
    MkHdr hdr;
    Pebble* pebbles;
    int count;
    int active_count;
    PebbleRenderData* render_data;
    void* user_data;
    PebbleFlags* flags;
} PebbleData;

PebbleData* create_pebble_userdata(MkSobj* sobj, int count, int user_data_size);
void vdestroy_pebble(PebbleData* pebble_data);

#endif
