#include "dolphin/os.h"
#include "dolphin/types.h"
#include "msl/mslgcn.h"
#include "msl/mslStreamCache.h"
#include "runtime/cstring.h"

struct mslStreamCacheBuffer {
    mslStreamCacheBuffer* next;
    mslStreamCacheBuffer* previous;
    int address;
    u8 state;
    u8 lod_field_0d;
    u8 lod_field_0e;
    u8 pad0f;
    u32 lod_field_10;
    u32 lod_field_14;
    u32 lod_field_18;
    u32 lod_field_1c;
};

struct StreamCacheList {
    mslStreamCacheBuffer* first;
    mslStreamCacheBuffer* last;
};

static inline void StreamCacheList_LinkTail(
    StreamCacheList* list, mslStreamCacheBuffer* buffer) {
    mslStreamCacheBuffer* previous = list->last;

    buffer->previous = previous;
    if (previous != 0) {
        list->last->next = buffer;
    } else {
        list->first = buffer;
    }
    list->last = buffer;
    buffer->next = 0;
}

mslStreamCacheBuffer s_StreamCache_ArrayBuffers[32];
StreamCacheList SCB_List_Free = {0, 0};
StreamCacheList SCB_List_LodCache = {0, 0};
StreamCacheList SCB_List_Stream = {0, 0};
int s_StreamCache_NumBuffers;
int s_StreamCache_SizeBuffers;
int s_StreamCache_BaseAddress;
mslStreamCacheBuffer* s_StreamCache_pBuffers;

extern "C" int mslStreamCache_GetSizeBuffer(void) {
    return s_StreamCache_SizeBuffers;
}

extern "C" int mslStreamCache_GetNumBuffers(void) {
    return s_StreamCache_NumBuffers;
}

static void i_mslStreamCache_ClearLodInfo(mslStreamCacheBuffer* buffer) {
    buffer->lod_field_0d = 0;
    buffer->lod_field_0e = 0;
    buffer->lod_field_10 = 0;
    buffer->lod_field_14 = 0;
    buffer->lod_field_18 = 0;
    buffer->lod_field_1c = 0;
}

static mslStreamCacheBuffer* i_mslStreamCache_GetStreamCacheBuffer(void) {
    mslStreamCacheBuffer* buffer = SCB_List_Free.first;

    if (buffer != 0) {
        SCB_List_Free.first = buffer->next;
        if (SCB_List_Free.first != 0) {
            SCB_List_Free.first->previous = 0;
        } else {
            SCB_List_Free.last = 0;
        }
    }

    if (buffer == 0) {
        buffer = SCB_List_LodCache.first;
        if (buffer != 0) {
            SCB_List_LodCache.first = buffer->next;
            if (SCB_List_LodCache.first != 0) {
                SCB_List_LodCache.first->previous = 0;
            } else {
                SCB_List_LodCache.last = 0;
            }
        }
        if (buffer != 0) {
            i_mslStreamCache_ClearLodInfo(buffer);
        }
    }

    return buffer;
}

extern "C" u32 mslStreamCache_GetStreamBuffer(void) {
    u32 result = 0;
    u32 enabled = OSDisableInterrupts();
    mslStreamCacheBuffer* buffer = i_mslStreamCache_GetStreamCacheBuffer();

    if (buffer != 0) {
        mslStreamCacheBuffer* first;

        result = buffer->address;
        buffer->state = 3;
        first = SCB_List_Stream.first;
        buffer->next = first;
        if (first != 0) {
            SCB_List_Stream.first->previous = buffer;
        } else {
            SCB_List_Stream.last = buffer;
        }
        SCB_List_Stream.first = buffer;
        buffer->previous = 0;
    }

    OSRestoreInterrupts(enabled);
    return result;
}

extern "C" void mslStreamCache_ReleaseBuffer(int address) {
    mslStreamCacheBuffer* buffer =
        s_StreamCache_pBuffers +
        (address - s_StreamCache_BaseAddress) /
            s_StreamCache_SizeBuffers;
    u32 enabled = OSDisableInterrupts();
    mslStreamCacheBuffer* first;

    switch (buffer->state) {
    case 1:
        _MSL_GCN_BREAK();
        break;
    case 3:
        if (buffer->previous != 0) {
            mslStreamCacheBuffer* next = buffer->next;

            buffer->previous->next = next;
            if (next != 0) {
                buffer->next->previous = buffer->previous;
            } else {
                SCB_List_Stream.last = buffer->previous;
            }
        } else {
            SCB_List_Stream.first = buffer->next;
            if (SCB_List_Stream.first != 0) {
                SCB_List_Stream.first->previous = 0;
            } else {
                SCB_List_Stream.last = 0;
            }
        }

        buffer->state = 0;
        first = SCB_List_Free.first;
        buffer->next = first;
        if (first != 0) {
            SCB_List_Free.first->previous = buffer;
        } else {
            SCB_List_Free.last = buffer;
        }
        SCB_List_Free.first = buffer;
        buffer->previous = 0;
        break;
    case 0:
    default:
        _MSL_GCN_BREAK();
        break;
    }

    OSRestoreInterrupts(enabled);
}

static inline void StreamCache_Initialize(int base_address) {
    if (s_StreamCache_pBuffers == 0) {
        mslStreamCacheBuffer* buffer;
        int i;

        s_StreamCache_pBuffers = s_StreamCache_ArrayBuffers;
        s_StreamCache_BaseAddress = base_address;
        s_StreamCache_NumBuffers = 32;
        s_StreamCache_SizeBuffers = 0x20000;

        buffer = s_StreamCache_pBuffers;
        for (i = 0; i < 32; i++, buffer++) {
            memset(buffer, 0, sizeof(mslStreamCacheBuffer));
            buffer->state = 0;
            buffer->address = base_address;
            StreamCacheList_LinkTail(&SCB_List_Free, buffer);
            base_address += 0x20000;
        }
    }
}

extern "C" void mslStreamCache_Initialize_A(int base_address) {
    StreamCache_Initialize(base_address);
}
