#include "runtime/cstring.h"
#include "sofdec/sfd_error.h"
#include "sofdec/sfd_transport.h"

typedef struct SfdPtsBufferHn {
    unsigned char player_prefix[0x1308];
    SfdBufferState buffer;
} SfdPtsBufferHn;

RETAIL_LAYOUT_CHECK(SfdPtsBufferHnSizeCheck, sizeof(SfdPtsBufferHn) == 0x137C);

#define SFPTS_WRAP(n, num) (((n) < (num)) ? (n) : (n) - (num))

int SFPTS_IsPtsQueFull(SfdHandle* handle, int buffer_index)
{
    if (handle->buffers[buffer_index].work.ring.pts_queue.entries == 0) {
        return 0;
    }
    return handle->buffers[buffer_index].work.ring.pts_queue.count >=
           handle->buffers[buffer_index].work.ring.pts_queue.capacity;
}

static int sfpts_SearchPtsQue(SfdPtsQueue* queue, unsigned int position,
                              unsigned int buffer_start, unsigned int buffer_size)
{
    SfdPtsEntry* entry;
    int index;
    int offset;
    int capacity;
    unsigned int buffer_end;
    unsigned int data;

    buffer_end = buffer_start + buffer_size;
    capacity = queue->capacity;
    index = queue->read_index;
    for (offset = 0; offset < queue->count; offset++) {
        entry = &queue->entries[index];
        data = (unsigned int)entry->data;
        if (data + entry->size <= buffer_end) {
            if (data <= position &&
                position < data + entry->size) {
                return offset;
            }
        } else if ((data <= position &&
                    position < buffer_end) ||
                   (buffer_start <= position &&
                    position < data + entry->size -
                                   buffer_size)) {
            return offset;
        }
        index = SFPTS_WRAP(index + 1, capacity);
    }
    return -1;
}

static void sfpts_ReadPtsQueSub(SfdPtsQueue* queue, unsigned int position,
                                SfdPtsEntry* output, unsigned int buffer_start,
                                unsigned int buffer_size)
{
    int offset;
    int index;

    if (queue->count == 0) {
        return;
    }
    offset = sfpts_SearchPtsQue(queue, position, buffer_start, buffer_size);
    if (offset != -1) {
        index = SFPTS_WRAP(queue->read_index + offset, queue->capacity);
        queue->count -= offset;
        queue->read_index = index;
        *output = queue->entries[index];
    }
}

int SFPTS_ReadPtsQue(SfdHandle* handle, int buffer_index,
                     unsigned int position, SfdPtsEntry* output)
{
    SfdPtsBufferHn* hn;
    SfdPtsEntry* entries;
    unsigned int buffer_start;
    unsigned int buffer_size;

    output->pts = -1;
    buffer_start = (unsigned int)handle->buffers[buffer_index].work.ring.supply.buffer;
    hn = (SfdPtsBufferHn*)((unsigned char*)handle +
                           buffer_index * sizeof(SfdBufferState));
    entries = hn->buffer.work.ring.pts_queue.entries;
    buffer_size = hn->buffer.work.ring.supply.buffer_size;
    if (entries == 0) {
        return 0;
    }
    if (position >= buffer_start + buffer_size) {
        position -= buffer_size;
    }
    sfpts_ReadPtsQueSub(&hn->buffer.work.ring.pts_queue, position, output,
                        buffer_start, buffer_size);
    return 0;
}

static inline int sfpts_WritePtsQueSub(SfdPtsQueue* queue, SfdPtsEntry* entry,
                                int* full)
{
    int write_index;
    int next;

    if (queue->count == queue->capacity) {
        *full = 1;
        return -1;
    }
    write_index = queue->write_index;
    queue->entries[write_index] = *entry;
    next = write_index + 1;
    write_index = next - queue->capacity;
    if (next < queue->capacity) {
        write_index = next;
    }
    queue->count++;
    queue->write_index = write_index;
    if (queue->count >= queue->capacity) {
        *full = 1;
    } else {
        *full = 0;
    }
    return 0;
}

int SFPTS_WritePtsQue(SfdHandle* handle, int buffer_index,
                      SfdPtsEntry* entry, int* full)
{
    *full = 0;
    if (entry->pts < 0) {
        return 0;
    }
    if (handle->buffers[buffer_index].work.ring.pts_queue.entries == 0) {
        return 0;
    }
    if (sfpts_WritePtsQueSub(&handle->buffers[buffer_index].work.ring.pts_queue,
                             entry, full) == -1) {
        return SFLIB_SetErr(handle, 0xFF000421);
    }
    return 0;
}

static inline void sfpts_SetupPtsQue(SfdPtsQueue* queue, unsigned char* memory,
                              int size)
{
    unsigned char* aligned;

    aligned = (unsigned char*)(((uptr)memory + 7) & ~7UL);
    size -= aligned - memory;
    memset(aligned, 0, size);
    queue->entries = (SfdPtsEntry*)aligned;
    queue->capacity = size / (int)sizeof(SfdPtsEntry);
    queue->count = 0;
    queue->write_index = 0;
    queue->read_index = 0;
}

int SFD_SetVideoPts(SfdHandle* handle, unsigned char* memory, int size)
{
    if (memory == 0 || size <= 0) {
        return 0;
    }
    if (SFLIB_CheckHn(handle) != 0) {
        return SFLIB_SetErr(0, 0xFF000165);
    }
    sfpts_SetupPtsQue(&handle->buffers[1].work.ring.pts_queue, memory, size);
    return 0;
}

void SFPTS_InitPtsQue(SfdPtsQueue* queue)
{
    queue->entries = 0;
    queue->capacity = 0;
    queue->count = 0;
    queue->write_index = 0;
    queue->read_index = 0;
}
