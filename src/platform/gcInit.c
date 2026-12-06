#include "platform/gcInit.h"

#include "dolphin/dvd.h"
#include "runtime/cstdlib.h"
#include "mw/mwMem.h"
#include "mw/mwMemHeap.h"
#include "platform/gcutils.h"
#include "platform/io.h"
#include "platform/display_metrics.h"

static void* _rwDolphinHeapRealloc(void* memory, unsigned int size,
                                    unsigned int hint);
static void* _rwDolphinHeapCalloc(unsigned int count, unsigned int size);
static void* _rwDolphinHeapAlloc(unsigned int size, unsigned int hint);
static void _rwDolphinHeapFree(void* memory);

RWbamemoryUnk02* setup_memory_functions(void) {
    mem_funcs.unk00 = _rwDolphinHeapAlloc;
    mem_funcs.unk0C = _rwDolphinHeapCalloc;
    mem_funcs.unk08 = _rwDolphinHeapRealloc;
    mem_funcs.unk04 = _rwDolphinHeapFree;
    return &mem_funcs;
}

static void* _rwDolphinHeapRealloc(void* memory, unsigned int size,
                                    unsigned int hint) {
    return _mwMemRealloc(memory, permanent_heap, size, 3, 0, 0, 0);
}

static void* _rwDolphinHeapCalloc(unsigned int count, unsigned int size) {
    return _mwMemCalloc(permanent_heap, count, size, 3, 0, 0, 0);
}

static void* _rwDolphinHeapAlloc(unsigned int size, unsigned int hint) {
    return _mwMemMalloc(permanent_heap, size, 3, 0, 0, 0);
}

static void _rwDolphinHeapFree(void* memory) {
    _mwMemFree(memory, 0, 0);
}

int select_display_device(void) {
    return 1;
}

void init_debug_message_handler(void) {
    debug_message_handler_set = 1;
}

int hardware_init(void) {
    DVDInit();
    screen_width = 640;
    screen_height = 480;
    init_debug_timers();
    return 1;
}

void free(void* memory) {
    _mwMemFree(memory, 0, 0);
}

void* malloc(size_t size) {
    return _mwMemMalloc(permanent_heap, size, 3, 0, 0, 0);
}
