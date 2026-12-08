#include "cri/sj.h"
#include "dolphin/types.h"
#include "runtime/cstring.h"
#include "cri/cri_build.h"

typedef struct SJRingBuffer {
    const SJInterface* interface;
    s32 used;
    const SJUuid* uuid;
    s32 data_size;
    s32 free_size;
    s32 write_position;
    s32 read_position;
    u8* buffer;
    s32 buffer_size;
    s32 extra_size;
    s32 flow_count[2][2];
    SJErrorCallback error_callback;
    void* error_object;
} SJRingBuffer;

RETAIL_LAYOUT_CHECK(SJRingBufferSizeCheck, sizeof(SJRingBuffer) == 0x40);

static const char sj_build[] =
    "\nSJ/GC Ver.6.25 Build:" SJ_BUILD_DATE " " SJ_BUILD_TIME "\n";

static const SJUuid sjrbf_uuid = {
    0x3B9A9E81,
    0x0DBB,
    0x11D2,
    {0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}
};

SJInterface sjrbf_vtbl = {
    {0, 0, 0},
    SJRBF_Destroy,
    SJRBF_GetUuid,
    SJRBF_Reset,
    SJRBF_GetChunk,
    SJRBF_UngetChunk,
    SJRBF_PutChunk,
    SJRBF_GetNumData,
    SJRBF_IsGetChunk,
    SJRBF_EntryErrFunc
};

int sjrbf_init_cnt = 0;
SJRingBuffer sjrbf_obj[256];

static int sjrbf_GetFlowCnt(SJ* sj, int channel, int counter)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    int flow_count;

    if (ring == 0) {
        SJERR_CallErr("E2004090229 : NULL pointer is specified.");
        flow_count = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090230 : Specified handle is invalid.");
        flow_count = 0;
    } else {
        flow_count = ring->flow_count[channel][counter];
    }
    return flow_count;
}

int SJRBF_GetFlowCnt(SJ* sj, int channel, int counter)
{
    int flow_count;

    SJCRS_Lock();
    flow_count = sjrbf_GetFlowCnt(sj, channel, counter);
    SJCRS_Unlock();

    return flow_count;
}

static void sjrbf_SetFlowCnt(SJ* sj, int channel, int counter, int flow_count)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;

    if (ring == 0) {
        SJERR_CallErr("E2004090227 : NULL pointer is specified.");
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090228 : Specified handle is invalid.");
    } else {
        ring->flow_count[channel][counter] = flow_count;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x9C, helper sjrbf_SetFlowCnt 0x64); body mirrors SJRBF_GetFlowCnt with the retail E2004090227/228 strings; parameter order unverified. */
void SJRBF_SetFlowCnt(SJ* sj, int channel, int counter, int flow_count)
{
    SJCRS_Lock();
    sjrbf_SetFlowCnt(sj, channel, counter, flow_count);
    SJCRS_Unlock();
}

static int sjrbf_GetXtrSize(SJ* sj)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    int size;

    if (ring == 0) {
        SJERR_CallErr("E2004090225 : NULL pointer is specified.");
        size = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090226 : Specified handle is invalid.");
        size = 0;
    } else {
        size = ring->extra_size;
    }
    return size;
}

int SJRBF_GetXtrSize(SJ* sj)
{
    int size;

    SJCRS_Lock();
    size = sjrbf_GetXtrSize(sj);
    SJCRS_Unlock();

    return size;
}

static int sjrbf_GetBufSize(SJ* sj)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    int size;

    if (ring == 0) {
        SJERR_CallErr("E2004090223 : NULL pointer is specified.");
        size = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090224 : Specified handle is invalid.");
        size = 0;
    } else {
        size = ring->buffer_size;
    }
    return size;
}

int SJRBF_GetBufSize(SJ* sj)
{
    int size;

    SJCRS_Lock();
    size = sjrbf_GetBufSize(sj);
    SJCRS_Unlock();

    return size;
}

static u8* sjrbf_GetBufPtr(SJ* sj)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    u8* buffer;

    if (ring == 0) {
        SJERR_CallErr("E2004090221 : NULL pointer is specified.");
        buffer = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090222 : Specified handle is invalid.");
        buffer = 0;
    } else {
        buffer = ring->buffer;
    }
    return buffer;
}

u8* SJRBF_GetBufPtr(SJ* sj)
{
    u8* buffer;

    SJCRS_Lock();
    buffer = sjrbf_GetBufPtr(sj);
    SJCRS_Unlock();

    return buffer;
}

int SJRBF_IsGetChunk(
    SJ* sj, int channel, int size, int* available)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    s32 chunk_size;

    SJCRS_Lock();
    if (ring == 0) {
        SJERR_CallErr("E2004090217 : NULL pointer is specified.");
        size = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090218 : Specified handle is invalid.");
        size = 0;
    } else {
        if (channel == 0) {
            chunk_size = ring->buffer_size - ring->write_position +
                         ring->extra_size;
            if (ring->free_size < chunk_size) {
                chunk_size = ring->free_size;
            }
            channel = size;
            if (chunk_size < size) {
                channel = chunk_size;
            }
        } else if (channel == 1) {
            chunk_size = ring->buffer_size - ring->read_position +
                         ring->extra_size;
            if (ring->data_size < chunk_size) {
                chunk_size = ring->data_size;
            }
            channel = size;
            if (chunk_size < size) {
                channel = chunk_size;
            }
        } else {
            channel = 0;
            if (ring->error_callback != 0) {
                ring->error_callback(ring->error_object, -3);
            }
        }

        *available = channel;
        if (channel != size) {
            size = 0;
        } else {
            size = 1;
        }
    }
    SJCRS_Unlock();

    return size;
}

static void sjrbf_UngetChunk(
    SJRingBuffer* ring, int channel, SJCK* chunk)
{
    int position;
    int chunk_position;

    if (ring == 0) {
        SJERR_CallErr("E2004090215 : NULL pointer is specified.");
        return;
    }
    if (ring->used == 0) {
        SJERR_CallErr("E2004090216 : Specified handle is invalid.");
        return;
    }
    if (ring->buffer_size == 0) {
        SJERR_CallErr("E2004090220 : Illegal buffer size.");
        return;
    }
    if (chunk->len <= 0 || chunk->data == 0) {
        return;
    }

    if (channel == 0) {
        position = (ring->write_position + ring->buffer_size - chunk->len) %
                   ring->buffer_size;
        chunk_position = (chunk->data - ring->buffer) % ring->buffer_size;
        if (position == chunk_position) {
            ring->write_position = position;
            ring->free_size += chunk->len;
        } else if (ring->error_callback != 0) {
            ring->error_callback(ring->error_object, -3);
        }
        ring->flow_count[0][0] -= chunk->len;
    } else if (channel == 1) {
        position = (ring->read_position + ring->buffer_size - chunk->len) %
                   ring->buffer_size;
        chunk_position = (chunk->data - ring->buffer) % ring->buffer_size;
        if (position == chunk_position) {
            ring->read_position = position;
            ring->data_size += chunk->len;
        } else if (ring->error_callback != 0) {
            ring->error_callback(ring->error_object, -3);
        }
        ring->flow_count[1][0] -= chunk->len;
    } else {
        chunk->len = 0;
        chunk->data = 0;
        if (ring->error_callback != 0) {
            ring->error_callback(ring->error_object, -3);
        }
    }
}

void SJRBF_UngetChunk(SJ* sj, int channel, SJCK* chunk)
{
    SJCRS_Lock();
    sjrbf_UngetChunk((SJRingBuffer*)sj, channel, chunk);
    SJCRS_Unlock();
}

void SJRBF_PutChunk(SJ* sj, int channel, SJCK* chunk)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    int offset;
    int copy_length;
    u32 copy_address;

    SJCRS_Lock();
    if (ring == 0) {
        SJERR_CallErr("E2004090213 : NULL pointer is specified.");
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090214 : Specified handle is invalid.");
    } else if (chunk->len > 0 && chunk->data != 0) {
        if (channel == 1) {
            offset = chunk->data - ring->buffer;
            if (offset < ring->extra_size) {
                copy_length = ring->extra_size - offset;
                if (chunk->len < copy_length) {
                    copy_length = chunk->len;
                }
                copy_address = (u32)(chunk->data - ring->buffer);
                copy_address += (u32)ring->buffer;
                copy_address = (u32)ring->buffer_size + copy_address;
                memcpy((u8*)copy_address, chunk->data, copy_length);
            }

            offset = (chunk->data - ring->buffer) + chunk->len;
            if (offset > ring->buffer_size) {
                copy_length = offset - ring->buffer_size;
                if (chunk->len < copy_length) {
                    copy_length = chunk->len;
                }
                memcpy(ring->buffer,
                       ring->buffer + (offset - copy_length), copy_length);
            }

            ring->data_size += chunk->len;
            ring->flow_count[1][1] += chunk->len;
        } else if (channel == 0) {
            ring->free_size += chunk->len;
            ring->flow_count[0][1] += chunk->len;
        } else {
            chunk->len = 0;
            chunk->data = 0;
            if (ring->error_callback != 0) {
                ring->error_callback(ring->error_object, -3);
            }
        }
    }
    SJCRS_Unlock();
}

static void sjrbf_GetChunk(
    SJRingBuffer* ring, s32 channel, s32 max_size, SJCK* chunk)
{
    s32 chunk_size;

    if (ring == 0) {
        SJERR_CallErr("E2004090211 : NULL pointer is specified.");
        return;
    }
    if (ring->used == 0) {
        SJERR_CallErr("E2004090212 : Specified handle is invalid.");
        return;
    }
    if (ring->buffer_size == 0) {
        SJERR_CallErr("E2004090219 : Illegal buffer size.");
        return;
    }

    if (channel == 0) {
        chunk_size = ring->buffer_size - ring->write_position +
                     ring->extra_size;
        if (ring->free_size < chunk_size) {
            chunk_size = ring->free_size;
        }
        chunk->len = chunk_size;
        if (chunk->len < max_size) {
            max_size = chunk->len;
        }
        chunk->len = max_size;
        chunk->data = ring->buffer + ring->write_position;
        ring->write_position =
            (ring->write_position + chunk->len) % ring->buffer_size;
        ring->free_size -= chunk->len;
        ring->flow_count[0][0] += chunk->len;
    } else if (channel == 1) {
        chunk_size = ring->buffer_size - ring->read_position +
                     ring->extra_size;
        if (ring->data_size < chunk_size) {
            chunk_size = ring->data_size;
        }
        chunk->len = chunk_size;
        if (chunk->len < max_size) {
            max_size = chunk->len;
        }
        chunk->len = max_size;
        chunk->data = ring->buffer + ring->read_position;
        ring->read_position =
            (ring->read_position + chunk->len) % ring->buffer_size;
        ring->data_size -= chunk->len;
        ring->flow_count[1][0] += chunk->len;
    } else {
        chunk->len = 0;
        chunk->data = 0;
        if (ring->error_callback != 0) {
            ring->error_callback(ring->error_object, -3);
        }
    }
}

void SJRBF_GetChunk(
    SJ* sj, s32 channel, s32 max_size, SJCK* chunk)
{
    SJCRS_Lock();
    sjrbf_GetChunk((SJRingBuffer*)sj, channel, max_size, chunk);
    SJCRS_Unlock();
}

static int sjrbf_GetNumData(SJ* sj, int channel)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    int size;

    if (ring == 0) {
        SJERR_CallErr("E2004090209 : NULL pointer is specified.");
        size = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090210 : Specified handle is invalid.");
        size = 0;
    } else if (channel == 1) {
        size = ring->data_size;
    } else if (channel == 0) {
        size = ring->free_size;
    } else {
        if (ring->error_callback != 0) {
            ring->error_callback(ring->error_object, -3);
        }
        size = 0;
    }
    return size;
}

int SJRBF_GetNumData(SJ* sj, int channel)
{
    int size;

    SJCRS_Lock();
    size = sjrbf_GetNumData(sj, channel);
    SJCRS_Unlock();

    return size;
}

static void sjrbf_Reset(SJRingBuffer* ring)
{
    if (ring == 0) {
        SJERR_CallErr("E2004090207 : NULL pointer is specified.");
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090208 : Specified handle is invalid.");
    } else {
        ring->data_size = 0;
        ring->free_size = ring->buffer_size;
        ring->write_position = 0;
        ring->read_position = 0;
        ring->flow_count[0][0] = 0;
        ring->flow_count[0][1] = 0;
        ring->flow_count[1][0] = 0;
        ring->flow_count[1][1] = 0;
    }
}

void SJRBF_Reset(SJ* sj)
{
    SJCRS_Lock();
    sjrbf_Reset((SJRingBuffer*)sj);
    SJCRS_Unlock();
}

static void sjrbf_EntryErrFunc(
    SJ* sj, SJErrorCallback callback, void* object)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;

    if (ring == 0) {
        SJERR_CallErr("E2004090205 : NULL pointer is specified.");
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090206 : Specified handle is invalid.");
    } else {
        ring->error_callback = callback;
        ring->error_object = object;
    }
}

void SJRBF_EntryErrFunc(
    SJ* sj, SJErrorCallback callback, void* object)
{
    SJCRS_Lock();
    sjrbf_EntryErrFunc(sj, callback, object);
    SJCRS_Unlock();
}

static const void* sjrbf_GetUuid(SJ* sj)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;
    const SJUuid* uuid;

    if (ring == 0) {
        SJERR_CallErr("E2004090203 : NULL pointer is specified.");
        uuid = 0;
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090204 : Specified handle is invalid.");
        uuid = 0;
    } else {
        uuid = ring->uuid;
    }
    return uuid;
}

const void* SJRBF_GetUuid(SJ* sj)
{
    const void* uuid;

    SJCRS_Lock();
    uuid = sjrbf_GetUuid(sj);
    SJCRS_Unlock();

    return uuid;
}

static void sjrbf_Destroy(SJ* sj)
{
    SJRingBuffer* ring = (SJRingBuffer*)sj;

    if (ring == 0) {
        SJERR_CallErr("E2004090201 : NULL pointer is specified.");
    } else if (ring->used == 0) {
        SJERR_CallErr("E2004090202 : Specified handle is invalid.");
    } else {
        memset(ring, 0, sizeof(*ring));
        ring->used = 0;
    }
}

void SJRBF_Destroy(SJ* sj)
{
    SJCRS_Lock();
    sjrbf_Destroy(sj);
    SJCRS_Unlock();
}

static SJ* sjrbf_Create(void* buffer, int buffer_size, int extra_size)
{
    SJRingBuffer* ring;
    int index;

    for (index = 0; index < 256; index++) {
        if (sjrbf_obj[index].used == 0) {
            break;
        }
    }

    if (index == 256) {
        ring = 0;
    } else {
        ring = &sjrbf_obj[index];
        ring->used = 1;
        ring->interface = &sjrbf_vtbl;
        ring->buffer = buffer;
        ring->buffer_size = buffer_size;
        ring->extra_size = extra_size;
        ring->uuid = &sjrbf_uuid;
        ring->error_callback = SJRBF_Error;
        ring->error_object = ring;
        sjrbf_Reset(ring);
    }
    return (SJ*)ring;
}

SJ* SJRBF_Create(void* buffer, int buffer_size, int extra_size)
{
    SJ* sj;

    SJCRS_Lock();
    sj = sjrbf_Create(buffer, buffer_size, extra_size);
    SJCRS_Unlock();

    return sj;
}

static void sjrbf_Finish(void)
{
    sjrbf_init_cnt--;
    if (sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
}

void SJRBF_Finish(void)
{
    SJCRS_Lock();
    sjrbf_Finish();
    SJCRS_Unlock();
}

static void sjrbf_Init(void)
{
    if (sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    sjrbf_init_cnt++;
}

void SJRBF_Init(void)
{
    SJCRS_Lock();
    sjrbf_Init();
    SJCRS_Unlock();
}

void SJRBF_Error(void* object, int error)
{
    SJERR_CallErr("SJRBF Error");
}
