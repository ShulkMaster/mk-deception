#ifndef MW_MWMEMHEAP_H
#define MW_MWMEMHEAP_H

#include "mw/mwMem.h"

typedef struct FixedHeapConfig {
    u32 mkobjCount;
    u32 mksobjCount;
    u32 mkprocCount;
    u32 bigstackCount;
    u32 tinystackCount;
    u32 mkptrCount;
    u32 field_0x18;
    u32 fixed16Count;
    u32 fixed32Count;
    u32 fixed64Count;
    u32 fixed128Count;
    u32 fixed512Count;
    u32 fixed1024Count;
    u32 field_0x34;
} FixedHeapConfig;
RETAIL_LAYOUT_CHECK(FixedHeapConfigSizeCheck, sizeof(FixedHeapConfig) == 0x38);

#ifdef __cplusplus
extern "C" {
#endif

extern _mwMemHeap* overflow_heap;
extern _mwMemHeap* permanent_heap;
extern _mwMemHeap* mwfile_heap;
extern _mwMemHeap* section_heap;
extern _mwMemHeap* wave_heap;
extern _mwMemHeap* MWSOUND_HEAP;
extern _mwMemHeap* MWSOUND_TEMP_HEAP;
extern _mwMemHeap* movie_heap;
extern _mwMemHeap* mkobj_heap;
extern _mwMemHeap* mksobj_heap;
extern _mwMemHeap* konquest_objects_heap;
extern _mwMemHeap* konquest_subobjects_heap;
extern _mwMemHeap* mkproc_heap;
extern _mwMemHeap* tinystack_heap;
extern _mwMemHeap* bigstack_heap;
extern _mwMemHeap* section_table_heap;
extern _mwMemHeap* fixed_block_16_heap;
extern _mwMemHeap* fixed_block_32_heap;
extern _mwMemHeap* fixed_block_64_heap;
extern _mwMemHeap* fixed_block_128_heap;
extern _mwMemHeap* fixed_block_512_heap;
extern _mwMemHeap* fixed_block_1024_heap;

void mwMemUserConfigAttemptingOverflowHeapCallback(MwMemOverflowInfo* info);
void mwMemUserConfigOutofMemoryCallback(MwMemOverflowInfo* info);
void mwMemUserConfigInitMemSystem(void);
int mwMemUserConfigAssert(const char* expression, const char* file, u32 line);
void mwMemUserConfigPrintf(const char* format, ...);
void mwMemDestroyFixedBlockHeaps(void);
void mwMemAllocateFixedBlockHeaps(FixedHeapConfig* config);

#ifdef __cplusplus
}
#endif

#endif
