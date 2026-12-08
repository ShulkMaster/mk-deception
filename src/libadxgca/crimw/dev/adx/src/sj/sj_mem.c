#include "cri/sj.h"
#include "dolphin/types.h"
#include "runtime/cstring.h"

typedef struct SJMemory {
    const SJInterface* interface;
    int used;
    const SJUuid* uuid;
    s32 available;
    int read_position;
    u8* buffer;
    int buffer_size;
    SJErrorCallback error_callback;
    void* error_object;
} SJMemory;

RETAIL_LAYOUT_CHECK(SJMemorySizeCheck, sizeof(SJMemory) == 0x24);

static const SJUuid sjmem_uuid = {
    0xDD9EEE41,
    0x1679,
    0x11D2,
    {0x93, 0x6C, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC}
};

SJInterface sjmem_vtbl = {
    {0, 0, 0},
    SJMEM_Destroy,
    SJMEM_GetUuid,
    SJMEM_Reset,
    SJMEM_GetChunk,
    SJMEM_UngetChunk,
    SJMEM_PutChunk,
    SJMEM_GetNumData,
    SJMEM_IsGetChunk,
    SJMEM_EntryErrFunc
};

int sjmem_init_cnt = 0;
SJMemory sjmem_obj[32];

static int sjmem_GetBufSize(SJ* sj)
{
    SJMemory* memory = (SJMemory*)sj;
    int size;

    if (memory == 0) {
        SJERR_CallErr("E2004090251 : NULL pointer is specified.");
        size = 0;
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090252 : Specified handle is invalid.");
        size = 0;
    } else {
        size = memory->buffer_size;
    }

    return size;
}

int SJMEM_GetBufSize(SJ* sj)
{
    int size;

    SJCRS_Lock();
    size = sjmem_GetBufSize(sj);
    SJCRS_Unlock();
    return size;
}

static void* sjmem_GetBufPtr(SJ* sj)
{
    SJMemory* memory = (SJMemory*)sj;
    void* buffer;

    if (memory == 0) {
        SJERR_CallErr("E2004090249 : NULL pointer is specified.");
        buffer = 0;
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090250 : Specified handle is invalid.");
        buffer = 0;
    } else {
        buffer = memory->buffer;
    }

    return buffer;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x74); body from the SJMEM_GetBufSize sibling and its error strings. */
void* SJMEM_GetBufPtr(SJ* sj)
{
    void* buffer;

    SJCRS_Lock();
    buffer = sjmem_GetBufPtr(sj);
    SJCRS_Unlock();
    return buffer;
}

static int sjmem_IsGetChunk(SJ* sj, int channel, int size, int* available)
{
    SJMemory* memory = (SJMemory*)sj;
    int obtainable;
    int result;

    if (memory == 0) {
        SJERR_CallErr("E2004090247 : NULL pointer is specified.");
        result = 0;
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090248 : Specified handle is invalid.");
        result = 0;
    } else {
        if (channel == 0) {
            obtainable = 0;
        } else if (channel == 1) {
            obtainable = size;
            if (memory->available < size) {
                obtainable = memory->available;
            }
        } else {
            obtainable = 0;
            if (memory->error_callback != 0) {
                memory->error_callback(memory->error_object, -3);
            }
        }

        *available = obtainable;
        if (obtainable != size) {
            result = 0;
        } else {
            result = 1;
        }
    }

    return result;
}

int SJMEM_IsGetChunk(SJ* sj, int channel, int size, int* available)
{
    int result;

    SJCRS_Lock();
    result = sjmem_IsGetChunk(sj, channel, size, available);
    SJCRS_Unlock();

    return result;
}

static void sjmem_UngetChunk(SJ* sj, int channel, SJCK* chunk)
{
    int position;
    int clamped_position;
    int data_position;
    SJMemory* memory;

    memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090245 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090246 : Specified handle is invalid.");
    } else if (chunk->len > 0 && chunk->data != 0) {
        if (channel == 0) {
            if (memory->error_callback != 0) {
                memory->error_callback(memory->error_object, -3);
            }
        } else if (channel == 1) {
            position = memory->read_position - chunk->len;
            clamped_position = position > 0 ? position : 0;
            memory->read_position = clamped_position;

            position = memory->available + chunk->len;
            memory->available =
                memory->buffer_size < position ? memory->buffer_size : position;

            data_position = chunk->data - memory->buffer;
            if (clamped_position != data_position &&
                memory->error_callback != 0) {
                memory->error_callback(memory->error_object, -3);
            }
        } else {
            chunk->len = 0;
            chunk->data = 0;
            if (memory->error_callback != 0) {
                memory->error_callback(memory->error_object, -3);
            }
        }
    }
}

void SJMEM_UngetChunk(SJ* sj, int channel, SJCK* chunk)
{
    SJCRS_Lock();
    sjmem_UngetChunk(sj, channel, chunk);
    SJCRS_Unlock();
}

static void sjmem_PutChunk(SJ* sj, int channel, SJCK* chunk)
{
    SJMemory* memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090243 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090244 : Specified handle is invalid.");
    } else if (chunk->len > 0 && chunk->data != 0 && channel != 0 &&
               channel != 1) {
        chunk->len = 0;
        chunk->data = 0;
        if (memory->error_callback != 0) {
            memory->error_callback(memory->error_object, -3);
        }
    }
}

void SJMEM_PutChunk(SJ* sj, int channel, SJCK* chunk)
{
    SJCRS_Lock();
    sjmem_PutChunk(sj, channel, chunk);
    SJCRS_Unlock();
}

static void sjmem_GetChunk(SJ* sj, s32 channel, s32 max_size, SJCK* chunk)
{
    SJMemory* memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090241 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090242 : Specified handle is invalid.");
    } else if (channel == 0) {
        chunk->len = 0;
        chunk->data = 0;
    } else if (channel == 1) {
        chunk->len = memory->available < max_size ? memory->available
                                                  : max_size;
        chunk->data = memory->buffer + memory->read_position;
        memory->read_position += chunk->len;
        memory->available -= chunk->len;
    } else {
        chunk->len = 0;
        chunk->data = 0;
        if (memory->error_callback != 0) {
            memory->error_callback(memory->error_object, -3);
        }
    }
}

void SJMEM_GetChunk(SJ* sj, s32 channel, s32 max_size, SJCK* chunk)
{
    SJCRS_Lock();
    sjmem_GetChunk(sj, channel, max_size, chunk);
    SJCRS_Unlock();
}

static int sjmem_GetNumData(SJ* sj, int channel)
{
    SJMemory* memory = (SJMemory*)sj;
    int available;

    if (memory == 0) {
        SJERR_CallErr("E2004090239 : NULL pointer is specified.");
        available = 0;
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090240 : Specified handle is invalid.");
        available = 0;
    } else if (channel == 1) {
        available = memory->available;
    } else if (channel == 0) {
        available = 0;
    } else {
        if (memory->error_callback != 0) {
            memory->error_callback(memory->error_object, -3);
        }
        available = 0;
    }

    return available;
}

int SJMEM_GetNumData(SJ* sj, int channel)
{
    int available;

    SJCRS_Lock();
    available = sjmem_GetNumData(sj, channel);
    SJCRS_Unlock();

    return available;
}

static void sjmem_Reset(SJ* sj)
{
    SJMemory* memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090237 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090238 : Specified handle is invalid.");
    } else {
        memory->available = memory->buffer_size;
        memory->read_position = 0;
    }
}

void SJMEM_Reset(SJ* sj)
{
    SJCRS_Lock();
    sjmem_Reset(sj);
    SJCRS_Unlock();
}

static void sjmem_EntryErrFunc(SJ* sj, SJErrorCallback callback, void* object)
{
    SJMemory* memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090235 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090236 : Specified handle is invalid.");
    } else {
        memory->error_callback = callback;
        memory->error_object = object;
    }
}

void SJMEM_EntryErrFunc(SJ* sj, SJErrorCallback callback, void* object)
{
    SJCRS_Lock();
    sjmem_EntryErrFunc(sj, callback, object);
    SJCRS_Unlock();
}

static const void* sjmem_GetUuid(SJ* sj)
{
    SJMemory* memory = (SJMemory*)sj;
    const SJUuid* uuid;

    if (memory == 0) {
        SJERR_CallErr("E2004090233 : NULL pointer is specified.");
        uuid = 0;
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090234 : Specified handle is invalid.");
        uuid = 0;
    } else {
        uuid = memory->uuid;
    }

    return uuid;
}

const void* SJMEM_GetUuid(SJ* sj)
{
    const SJUuid* uuid;

    SJCRS_Lock();
    uuid = sjmem_GetUuid(sj);
    SJCRS_Unlock();

    return uuid;
}

static void sjmem_Destroy(SJ* sj)
{
    SJMemory* memory = (SJMemory*)sj;

    if (memory == 0) {
        SJERR_CallErr("E2004090231 : NULL pointer is specified.");
    } else if (memory->used == 0) {
        SJERR_CallErr("E2004090232 : Specified handle is invalid.");
    } else {
        memset(memory, 0, sizeof(*memory));
        memory->used = 0;
    }
}

void SJMEM_Destroy(SJ* sj)
{
    SJCRS_Lock();
    sjmem_Destroy(sj);
    SJCRS_Unlock();
}

static SJ* sjmem_Create(void* buffer, int buffer_size)
{
    int index;
    SJMemory* memory;

    for (index = 0; index < 32; index++) {
        if (sjmem_obj[index].used == 0) {
            break;
        }
    }

    if (index == 32) {
        memory = 0;
    } else {
        memory = &sjmem_obj[index];
        memory->used = 1;
        memory->interface = &sjmem_vtbl;
        memory->buffer = buffer;
        memory->buffer_size = buffer_size;
        memory->uuid = &sjmem_uuid;
        memory->error_callback = SJMEM_Error;
        memory->error_object = memory;
        sjmem_Reset((SJ*)memory);
    }

    return (SJ*)memory;
}

SJ* SJMEM_Create(void* buffer, int buffer_size)
{
    SJ* sj;

    SJCRS_Lock();
    sj = sjmem_Create(buffer, buffer_size);
    SJCRS_Unlock();

    return sj;
}

static void sjmem_Finish(void)
{
    sjmem_init_cnt--;
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
}

void SJMEM_Finish(void)
{
    SJCRS_Lock();
    sjmem_Finish();
    SJCRS_Unlock();
}

static void sjmem_Init(void)
{
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    sjmem_init_cnt++;
}

void SJMEM_Init(void)
{
    SJCRS_Lock();
    sjmem_Init();
    SJCRS_Unlock();
}

void SJMEM_Error(void* object, int error)
{
    SJERR_CallErr("SJMEM Error");
}
