#ifndef MKD_GAME_LATCHES_H
#define MKD_GAME_LATCHES_H

#include "runtime/mk_struct.h"

typedef struct MkPfxLatch {
    struct MkPfx* pfx;
    unsigned int instance;
} MkPfxLatch;

#define MK_LATCH_LIVE(pointer_) \
    MK_LIVE(((MkHdrLatch*)&(pointer_))->hdr, \
            ((MkHdrLatch*)&(pointer_))->instance)

#define MK_LATCH_DESTROY(pointer_, instance_) \
    do { \
        if (MK_LATCH_LIVE(pointer_) != 0) { \
            if (((MkHdr*)(pointer_))->instance != 0) { \
                ((MkHdr*)(pointer_))->vtbl->destroy((MkHdr*)(pointer_)); \
            } \
            (pointer_) = 0; \
            (instance_) = 0; \
        } \
    } while (0)

#define MK_LATCH_CLEAR(pointer_, instance_) \
    do { \
        (pointer_) = 0; \
        (instance_) = 0; \
    } while (0)

#define MK_LATCH_SET(pointer_, instance_, target_) \
    do { \
        (pointer_) = (target_); \
        (instance_) = (target_)->hdr.instance; \
    } while (0)

#endif
