#include "mw/mwMem.h"
#include "mw/mwMemFixed.h"
#include "mw/mwMemHdrless.h"
#include "mw/mwMemHeap.h"
#include "mw/mwMemNormal.h"
#include "mw/mwMemPlatform.h"
#include "mw/mwMemPriv.h"
#include "mw/mwMem_MultiThread.h"
#include "runtime/cstdlib.h"
#include "runtime/cstring.h"
#include "dolphin/os.h"
#include "dolphin/os/OSAlloc.h"

#ifdef VERSION_GQNE5D
#define MW_MEM_LINE(gc, ps2) (gc)
#endif
#ifdef VERSION_SLUS_208_81
#define MW_MEM_LINE(gc, ps2) (ps2)
#endif

static const char* mwMemVersion = "1.5 rev 1";

_mwMemHeap* HeapList = 0;
_mwMemHeap* SystemHeap = 0;
static _mwMemHeap* newWrapperDefaultHeap = 0;
static _mwMemHeap* mwMemSystemOverflowHeap = 0;
int heapCount = 0;
static int SystemInitialize = 0;
static MwMemSystemParams systemParams;

static u8 heapIndexArray[0x100];

_mwMemHeap** SystemHeapTable[3] = {
    &SystemHeap,
    &mwMemSystemOverflowHeap,
    &newWrapperDefaultHeap,
};

static void _mwMemFreeVirtual(void* ptr, const char* file, u32 line);
static void* _mwMemMallocVirtual(MwMemMallocRequest* request);
static int privSystemCreateFromBuffer(u8* buffer, u32 size, _mwMemHeap** outHeap,
                                      const char* name);
static int privSystemCreateAutomated(u32 size, _mwMemHeap** outHeap, const char* name);
static int privInitSystemHeap(u32 arenaSize, u8* buffer, u32 strategyType,
                              _mwMemHeap** outHeap, const char* name);
static void privAddHeapToHeapList(_mwMemHeap* heap, _mwMemHeap* parent);
static void privSetupHeap(_mwMemHeap* heap, _mwMemHeap* parent, u32 arenaSize, const char* name,
                          int strategy);
static void privFreeHeapHierarchy(_mwMemHeap* heap);
static void privFreeVirtual(_mwMemHeap* heap);
static void privFreeHeap(_mwMemHeap* heap);
static void privRemoveHeapFromHeapList(_mwMemHeap* heap);
static void privWipeHeapHierarchy(_mwMemHeap* heap);
static void privWipeVirtual(_mwMemHeap* virtualHeap);
static void privWipeHeap(_mwMemHeap* heap);

static inline void mwMemResetHeapByStrategy(_mwMemHeap* heap, int wipeMode) {
    switch (heap->strategy) {
    case MW_MEM_STRATEGY_FIXED:
        fixedBlockHeapResetHeap(heap, wipeMode);
        break;
    case MW_MEM_STRATEGY_HDRLESS:
        hdrlessHeapResetHeap(heap);
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        normHeapResetHeap(heap, wipeMode);
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        break;
    }
}

static inline void mwMemInitHeapByStrategy(_mwMemHeap* heap, u32 strategy,
                                           MwMemHeapCreateParams* create) {
    switch (strategy) {
    case MW_MEM_STRATEGY_FIXED:
        fixedBlockHeapInitHeap(heap, create->fixedInitParams);
        break;
    case MW_MEM_STRATEGY_HDRLESS:
        hdrlessHeapInitHeap(heap, create->headerlessInitParams);
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        normHeapInitHeap(heap);
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        break;
    }
}

static inline int mwMemIsHeapValid(_mwMemHeap* heap) {
    if (heap->magic == MW_MEM_HEAP_MAGIC_VALID) {
        return 1;
    }
    return 0;
}

static inline u32 mwMemAllocStatSize(_mwMemHeap* heap, void* block) {
    MwMemUsedHeader* usedHdr;
    u32 size;

    switch (heap->strategy) {
    case MW_MEM_STRATEGY_HDRLESS:
        return heap->blockSize + heap->blockPrefixSize;
    case MW_MEM_STRATEGY_FIXED:
        size = heap->blockSize + heap->blockPrefixSize + sizeof(MwMemUsedHeader);
        return size;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        usedHdr = privGetUsedHdrFromBlock(block);
        size = privGetStatSizeFromUsed(usedHdr);
        return size;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        return 0;
    }
}

static void privAttemptingOverflowCallBack(MwMemMallocRequest* request, void* ptr) {
    MwMemOverflowInfo info;

    info.reason = 0;
    info.ptr = ptr;
    info.originHeap = request->heap;
    info.destHeap = mwMemSystemOverflowHeap;
    info.field_0x10 = 0;
    info.size = request->size;
    info.field_0x24 = 0;
    info.field_0x28 = 0;
    info.field_0x20 = 0;
    info.field_0x1C = 0;
    info.field_0x18 = 0;
    info.systemParam = systemParams.field_0x00;
    info.heapDiagnostic = request->heap->diagnosticValue;
    info.field_0x34 = 0;
    info.sourceFunction = request->function;
    info.line = request->line;
    info.file = request->file;
    mwMemUserConfigAttemptingOverflowHeapCallback(&info);
}

static void privOutOfMemoryCallBack(MwMemMallocRequest* request, u32 reason, void* ptr) {
    MwMemOverflowInfo info;

    info.reason = reason;
    info.ptr = ptr;
    info.originHeap = request->heap;
    info.destHeap = request->heap;
    info.field_0x10 = 0;
    info.size = request->size;
    info.field_0x24 = 0;
    info.field_0x28 = 0;
    info.field_0x20 = 0;
    info.field_0x1C = 0;
    info.field_0x18 = 0;
    info.systemParam = systemParams.field_0x00;
    info.heapDiagnostic = request->heap->diagnosticValue;
    info.field_0x34 = 0;
    info.sourceFunction = request->function;
    info.line = request->line;
    info.file = request->file;
    mwMemUserConfigOutofMemoryCallback(&info);
}

static inline _mwMemHeap* privGeneralGetHeapFromPtr(void* ptr) {
    _mwMemHeap* cursor;
    _mwMemHeap* heap;

    heap = 0;
    cursor = *SystemHeapTable[0];
    do {
        if ((u8*)ptr >= cursor->heapStart && (u8*)ptr < cursor->heapEnd) {
            heap = cursor;
            if (cursor->hierFirstChild == 0) {
                break;
            }
            cursor = cursor->hierFirstChild;
        } else {
            cursor = cursor->hierNext;
        }
    } while (cursor != 0);
    return heap;
}

static inline u32 privGetUserSizeFromBlock(_mwMemHeap* heap, void* block) {
    if (heap->strategy == MW_MEM_STRATEGY_HDRLESS || heap->strategy == MW_MEM_STRATEGY_FIXED) {
        return heap->blockSize;
    }
    return privGetUserSizeFromUsed(privGetUsedHdrFromBlock(block));
}

static inline u32 privGetNewValidHeapIndex(void) {
    int index;

    for (index = 0; index < 0x100; index++) {
        if (heapIndexArray[index] == 0) {
            heapIndexArray[index] = 1;
            break;
        }
    }
    return index;
}

int mwMemSystemIsCreated(void) {
    return SystemInitialize;
}

_mwMemHeap* mwMemExtSystemHeapCreate(_mwMemHeap* parent, void* buffer, u32 size,
                                     const char* name) {
    _mwMemHeap* heap;

    privSystemCreateFromBuffer(buffer, size, &heap, name);
    return heap;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x11C); body from PS2 retail, GC compiles to 0x1A4. */
int mwMemExtSystemHeapDestroy(_mwMemHeap* heap, void** outBuffer) {
    _mwMemHeap* previous;
    _mwMemHeap* cursor;

    while (heap->hierFirstChild != 0) {
        mwMemHeapDestroy(heap->hierFirstChild);
    }
    if (HeapList != 0) {
        if (heap != 0) {
            privWipeHeapHierarchy(heap);
        } else {
            cursor = HeapList;
            do {
                _mwMemHeap* listPrev = cursor->listPrev;
                if (cursor != SystemHeap) {
                    privWipeHeapHierarchy(cursor);
                }
                cursor = listPrev;
            } while (cursor != 0);
        }
    }
    cursor = SystemHeap;
    previous = SystemHeap;
    while (cursor != heap) {
        previous = cursor;
        cursor = cursor->hierNext;
    }
    previous->hierNext = cursor->hierNext;
    privRemoveHeapFromHeapList(heap);
    heapCount--;
    heapIndexArray[heap->heapIndex] = 0;
    *outBuffer = heap->originalBuffer;
    return 1;
}

int mwMemSystemCreateSystemHeap(void* buffer, u32 size, MwMemSystemParams* params) {
    static const char* const heapName = "System Heap";
    _mwMemHeap* heap;
    int result;

    heap = 0;
    result = 0;
    if (SystemInitialize == 0) {
        memset(heapIndexArray, 0, sizeof(heapIndexArray));
        if (buffer == 0 && size != 0) {
            result = privSystemCreateAutomated(size, &heap, heapName);
        } else {
            result = privSystemCreateFromBuffer(buffer, size, &heap, heapName);
        }
    }
    if (result != 0) {
        mwMemSystemSetParams(params);
        SystemHeap = heap;
        SystemInitialize = result;
    }
    return result;
}

static int privSystemCreateAutomated(u32 size, _mwMemHeap** outHeap, const char* name) {
    u8* buffer;
    u32 arenaSize;
    void* probe;
    int available;

    privConsoleMemSystemInit();
#ifdef VERSION_GQNE5D
    probe = OSAllocFromHeap(GameCubeSystemHeap, size);
#endif
#ifdef VERSION_SLUS_208_81
    probe = malloc(size);
#endif
    if (probe == 0) {
        available = 0;
    } else {
#ifdef VERSION_GQNE5D
        OSFreeToHeap(GameCubeSystemHeap, probe);
#endif
#ifdef VERSION_SLUS_208_81
        free(probe);
#endif
        available = 1;
    }
    if (!available) {
        return 0;
    }
    arenaSize = (size - (sizeof(_mwMemHeap) + 1)) & ~0xFU;
    buffer = privGetOSMemory(arenaSize + sizeof(_mwMemHeap));
    return privInitSystemHeap(arenaSize, buffer, 1, outHeap, name);
}

static int privSystemCreateFromBuffer(u8* buffer, u32 size, _mwMemHeap** outHeap,
                                      const char* name) {
    u32 arenaSize;

    if (size == 0 || buffer == 0) {
        return 0;
    }
    arenaSize = (size - (sizeof(_mwMemHeap) + 1)) & ~0xFU;
    return privInitSystemHeap(arenaSize, buffer, MW_MEM_STRATEGY_NORMAL, outHeap, name);
}

u32 mwMemVirtualHeapGetHeapSize(void) {
    return sizeof(_mwMemHeap) + 0x1F;
}

int mwMemHeapDestroy(_mwMemHeap* heap) {
    _mwMemHeap* cursor;
    int result;

    if (HeapList == 0) {
        result = 1;
    } else if (heap == 0) {
        cursor = HeapList;
        do {
            _mwMemHeap* previous = cursor->listPrev;
            if (cursor != SystemHeap) {
                privFreeHeapHierarchy(cursor);
            }
            cursor = previous;
        } while (cursor != 0);
        HeapList = 0;
        result = 1;
    } else if (heap->hierPrev == 0) {
        result = 0;
    } else {
        privFreeHeapHierarchy(heap);
        result = 1;
    }
    return result;
}

int mwMemHeapWipe(_mwMemHeap* heap) {
    _mwMemHeap* cursor;

    if (HeapList == 0) {
        return 1;
    }
    if (heap == 0) {
        cursor = HeapList;
        do {
            _mwMemHeap* previous = cursor->listPrev;
            if (cursor != SystemHeap) {
                privWipeHeapHierarchy(cursor);
            }
            cursor = previous;
        } while (cursor != 0);
    } else {
        privWipeHeapHierarchy(heap);
    }
    return 1;
}

int mwMemSystemSetHeap(int which, _mwMemHeap* heap) {
    switch (which) {
    case MW_MEM_SYSTEM_HEAP_MAIN:
        return 0;
    case MW_MEM_SYSTEM_HEAP_OVERFLOW:
        mwMemSystemOverflowHeap = heap;
        return 1;
    case MW_MEM_SYSTEM_HEAP_NEW_DEFAULT:
        newWrapperDefaultHeap = heap;
        return 1;
    case MW_MEM_SYSTEM_HEAP_FORCE_32BIT:
    default:
        return 0;
    }
}

_mwMemHeap* mwMemSystemGetHeap(u32 which) {
    return *SystemHeapTable[which];
}

int mwMemHeapSetParams(_mwMemHeap* heap, const MwMemHeapParams* params) {
    MwMemHeapParams defaults;

    if (params != 0) {
        heap->strategyCallback = params->strategyCallback;
        heap->field_0x68 = params->field_0x04;
        heap->paramByte0 = params->paramByte0;
        heap->paramByte1 = params->paramByte1;
        heap->overflowEnable = params->overflowEnable;
        heap->diagnosticValue = params->diagnosticValue;
        heap->field_0x44 = params->field_0x10;
        return 1;
    }

    mwMemHeapGetDefaultParams(&defaults);
    mwMemHeapSetParams(heap, &defaults);
    return 1;
}

int mwMemHeapGetParams(const _mwMemHeap* heap, MwMemHeapParams* params) {
    params->strategyCallback = heap->strategyCallback;
    params->field_0x04 = heap->field_0x68;
    params->paramByte0 = heap->paramByte0;
    params->paramByte1 = heap->paramByte1;
    params->overflowEnable = heap->overflowEnable;
    params->diagnosticValue = heap->diagnosticValue;
    params->field_0x10 = heap->field_0x44;
    return 1;
}

int mwMemHeapGetDefaultParams(MwMemHeapParams* params) {
    params->strategyCallback = 0;
    params->field_0x04 = 0;
    params->paramByte0 = 0xAB;
    params->paramByte1 = 0xDC;
    params->overflowEnable = 1;
    params->diagnosticValue = 0;
    params->field_0x10 = 0;
    return 1;
}

int mwMemSystemSetParams(const MwMemSystemParams* params) {
    MwMemSystemParams defaults;

    if (params != 0) {
        systemParams.field_0x00 = params->field_0x00;
        systemParams.field_0x04 = params->field_0x04;
    } else {
        mwMemSystemGetDefaultParams(&defaults);
        mwMemSystemSetParams(&defaults);
    }
    return 1;
}

int mwMemSystemGetDefaultParams(MwMemSystemParams* params) {
    params->field_0x00 = 0;
    params->field_0x04 = 0;
    return 1;
}

int mwMemHeapGetInfo(const _mwMemHeap* heap, MwMemHeapInfo* info) {
    info->name = heap->name;
    info->heapStart = heap->heapStart;
    info->heapEnd = heap->heapEnd;
    info->arenaSize = heap->arenaSize;
    info->hierFirstChild = heap->hierFirstChild;
    info->hierPrev = heap->hierPrev;
    info->hierNext = heap->hierNext;
    info->strategy = heap->strategy;
    info->overflowFlag = heap->overflowFlag;
    info->heapIndex = heap->heapIndex;
    info->currentUsedSize = heap->currentUsedSize;
    info->peakUsedSize = heap->peakUsedSize;
    info->totalManagedSize = heap->totalManagedSize;
    info->currentAllocationCount = heap->currentAllocationCount;
    info->peakAllocationCount = heap->peakAllocationCount;
    info->totalSize = heap->currentFreeSize;
    info->blockSize = heap->blockSize;
    return 1;
}

#pragma dont_inline on
#pragma opt_common_subs off
void* _mwMemMalloc(_mwMemHeap* heap, u32 size, u32 flags, const char* file,
                   const char* function, u32 line) {
    MwMemMallocRequest request;
    void* result;

    request.heap = heap;
    request.file = file;
    request.function = function;
    request.line = line;
    request.size = size;
    request.flags = flags;
    result = _mwMemMallocVirtual(&request);
    if (result == 0) {
        privOutOfMemoryCallBack(&request, 1, 0);
    }
    return result;
}

void* _mwMemCalloc(_mwMemHeap* heap, u32 nmemb, u32 size, u32 flags,
                   const char* file, const char* function, u32 line) {
    MwMemMallocRequest request;
    u32 total;
    void* result;
    int align;
    u32 aligned_total;
    u32* request_size;

    total = nmemb * size;
    request.heap = heap;
    request.file = file;
    request.function = function;
    request.line = line;
    request_size = &request.size;
    *request_size = total;
    request.flags = flags;
    align = privGetAlignFromMwMemFlags(flags);
    if (align == 4) {
        u32 alignment_mask = (1U << align) - 1U;
        aligned_total = (total + alignment_mask) & ~alignment_mask;
    } else {
        aligned_total = (total + (1U << align) + 0xF) & ~0xFU;
    }

    *request_size = aligned_total;
    result = _mwMemMallocVirtual(&request);
    if (result != 0) {
        result = memset(result, 0, aligned_total);
    } else {
        privOutOfMemoryCallBack(&request, 2, 0);
    }
    return result;
}
#pragma opt_common_subs reset
#pragma dont_inline reset

void* _mwMemRealloc(void* ptr, _mwMemHeap* heap, u32 size, u32 flags,
                    const char* file, const char* function, u32 line) {
    MwMemMallocRequest request;
    _mwMemHeap* owner;
    void* newBlock;
    u32 oldSize;
    unsigned int copySize;

    copySize = size;
    request.file = file;
    request.function = function;
    request.line = line;
    request.size = copySize;
    request.heap = heap;
    request.flags = flags;
    privGetAlignFromMwMemFlags(flags);

    if (ptr == 0) {
        newBlock = _mwMemMallocVirtual(&request);
        if (newBlock == 0) {
            privOutOfMemoryCallBack(&request, 3, ptr);
        }
    } else if (copySize != 0) {
        owner = privGeneralGetHeapFromPtr(ptr);
        oldSize = privGetUserSizeFromBlock(owner, ptr);

        newBlock = _mwMemMallocVirtual(&request);
        if (newBlock != 0) {
            copySize = copySize > oldSize ? oldSize : copySize;
            newBlock = memcpy(newBlock, ptr, copySize);
            _mwMemFreeVirtual(ptr, "mwMem.c", MW_MEM_LINE(0x867, 0x864));
        } else {
            privOutOfMemoryCallBack(&request, 3, ptr);
        }
    } else {
        newBlock = 0;
        _mwMemFreeVirtual(ptr, "mwMem.c", MW_MEM_LINE(0x878, 0x875));
    }
    return newBlock;
}

_mwMemHeap* _mwMemHeapCreate(MwMemHeapCreateParams* create, MwMemHeapParams* defaults,
                              const char* function, u32 line) {
    _mwMemHeap* heap;
    _mwMemHeap* parent;
    u8 savedOverflow;
    MwMemStrategyCallback savedCallback;
    u32 strategy;
    const char* name;
    u32 arenaSize;
    u32 allocSize;
    u32 extraSizeShift;

    if (heapCount > 0x100) {
        return 0;
    }
    if (create == 0) {
        return 0;
    }

    parent = create->parentHeap;
    arenaSize = create->arenaSize;
    strategy = create->strategyType;
    name = create->name;
    extraSizeShift = create->extraSizeShift;
    if (parent->strategy == MW_MEM_STRATEGY_VIRTUAL) {
        return 0;
    }

    switch (strategy) {
    case MW_MEM_STRATEGY_FIXED:
        if (create->fixedInitParams != 0) {
            arenaSize = mwMemFixedBlockHeapGetHeapSize(create->fixedInitParams);
        }
        break;
    case MW_MEM_STRATEGY_HDRLESS:
        if (create->headerlessInitParams != 0) {
            arenaSize = mwMemHeaderlessFixedBlockGetHeapSize(create->headerlessInitParams);
        }
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        if (arenaSize != 0) {
            arenaSize += extraSizeShift << 4;
        }
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        arenaSize = 0;
        break;
    }

    if (arenaSize == 0) {
        return 0;
    }

    arenaSize = (arenaSize - sizeof(*heap)) & ~0xFU;
    allocSize = arenaSize + sizeof(*heap);
    allocSize = MW_MEM_ALIGN_UP_16(allocSize);
    savedCallback = parent->strategyCallback;
    parent->strategyCallback = 0;
    savedOverflow = parent->overflowEnable;
    parent->overflowEnable = 0;
    heap = _mwMemMalloc(parent, allocSize, 0x10, name, function, line);
    parent->strategyCallback = savedCallback;
    parent->overflowEnable = savedOverflow;

    privSetupHeap(heap, parent, arenaSize, name, strategy);
    mwMemInitHeapByStrategy(heap, strategy, create);
    mwMemHeapSetParams(heap, defaults);
    return heap;
}

void _mwMemFree(void* ptr, const char* file, u32 line) {
    _mwMemFreeVirtual(ptr, file, line);
}

static void* _mwMemMallocVirtual(MwMemMallocRequest* request) {
#ifdef VERSION_GQNE5D
    static u32 StrategyAllocationActive;
#endif
    void* result;
    _mwMemHeap* heap;
    u32 statSize;
    int strategy;

    priv_mwMem_CritSecEnter();
    heap = request->heap;
    if (heap->magic != MW_MEM_HEAP_MAGIC_VALID) {
        priv_mwMem_CritSecExit();
        return 0;
    }

    request->allocationSize = 0;
    request->userSize = 0;
    request->alignmentPadding = 0;
    request->allocationFlags = 0;
    request->allocationHeap = 0;
    request->prefixSize = 0;

    if (heap->strategyCallback != 0) {
#ifdef VERSION_GQNE5D
        StrategyAllocationActive = 1;
#endif
        result = heap->strategyCallback(request->size, heap, request->flags, request);
#ifdef VERSION_GQNE5D
        StrategyAllocationActive = 0;
#endif
    } else {
        strategy = heap->strategy;
        switch (strategy) {
        case MW_MEM_STRATEGY_FIXED:
            result = fixedBlockHeapAlloc(request->size, heap, request->flags, request);
            break;
        case MW_MEM_STRATEGY_HDRLESS:
            result = hdrlessHeapAlloc(request->size, heap, request->flags, request);
            break;
        case MW_MEM_STRATEGY_NORMAL:
        case MW_MEM_STRATEGY_VIRTUAL:
        case 3:
        case MW_MEM_STRATEGY_OVERFLOW:
            result = normHeapMallocMem(request->size, heap, request->flags, request);
            break;
        case MW_MEM_STRATEGY_FORCE_32BIT:
        default:
            result = 0;
            break;
        }
    }

    if (result == 0 && heap->overflowEnable != 0) {
        privAttemptingOverflowCallBack(request, 0);
        heap->overflowFlag = 1;
        if (mwMemIsHeapValid(mwMemSystemOverflowHeap)) {
            heap = mwMemSystemOverflowHeap;
            result = normHeapMallocMem(request->size, heap, request->flags, request);
        }
    }

    if (result != 0) {
        _mwMemHeap* originHeap = request->allocationHeap;

        statSize = mwMemAllocStatSize(originHeap, result);
        privUpdateStatsAddMemory(originHeap, statSize);
    }

    priv_mwMem_CritSecExit();
    return result;
}

static void _mwMemFreeVirtual(void* ptr, const char* file, u32 line) {
    _mwMemHeap* heap;
    _mwMemHeap* cursor;
    u32 statSize;
    int strategy;

    priv_mwMem_CritSecEnter();
    if (ptr == 0) {
        priv_mwMem_CritSecExit();
        return;
    }

    heap = 0;
    cursor = *SystemHeapTable[0];
    do {
        if ((u8*)ptr >= cursor->heapStart && (u8*)ptr < cursor->heapEnd) {
            heap = cursor;
            if (cursor->hierFirstChild == 0) {
                break;
            }
            cursor = cursor->hierFirstChild;
        } else {
            cursor = cursor->hierNext;
        }
    } while (cursor != 0);

    strategy = heap->strategy;
    switch (strategy) {
    case MW_MEM_STRATEGY_HDRLESS:
        statSize = heap->blockSize + heap->blockPrefixSize;
        break;
    case MW_MEM_STRATEGY_FIXED:
        statSize = heap->blockSize + heap->blockPrefixSize + sizeof(MwMemUsedHeader);
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        statSize = privGetStatSizeFromUsed(privGetUsedHdrFromBlock(ptr));
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        statSize = 0;
        break;
    }
    privUpdateStatsRemoveMemory(heap, statSize);
    strategy = heap->strategy;
    switch (strategy) {
    case MW_MEM_STRATEGY_HDRLESS:
        hdrlessHeapFreeBlock(heap, ptr);
        break;
    case MW_MEM_STRATEGY_FIXED:
        fixedBlockHeapFreeBlock(heap, ptr);
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        normHeapFreeMemFromBlock(ptr);
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        break;
    }
    priv_mwMem_CritSecExit();
}

void* mwMemHeapStrategyCallback(u32 size, _mwMemHeap* heap, u32 flags,
                                MwMemMallocRequest* request) {
    void* result;

    switch (heap->strategy) {
    case MW_MEM_STRATEGY_VIRTUAL:
        result = 0;
        break;
    case MW_MEM_STRATEGY_FIXED:
        result = fixedBlockHeapAlloc(size, heap, flags, request);
        break;
    case MW_MEM_STRATEGY_HDRLESS:
        result = hdrlessHeapAlloc(size, heap, flags, request);
        break;
    case MW_MEM_STRATEGY_NORMAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        result = normHeapMallocMem(size, heap, flags, request);
        break;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
#ifdef VERSION_GQNE5D
        if (mwMemUserConfigAssert("MEM_ALWAYS_FAIL", "mwMem.c", 0x1060) != 0) {
            OSPanic("mwMem.c", 0x1060, "Assertion failure: MEM_ALWAYS_FAIL");
        }
#endif
#ifdef VERSION_SLUS_208_81
        if (mwMemUserConfigAssert("MEM_ALWAYS_FAIL", "mwMem.c", 0x1050) != 0) {
            exit(-1);
        }
#endif
        result = 0;
        break;
    }

    if (result != 0 && request->heap->strategy == MW_MEM_STRATEGY_VIRTUAL) {
        request->allocationHeap->virtAllocCount++;
    }
    return result;
}

void mwMemHeapGetMaxFreeBlock(_mwMemHeap* heap, u32* outSize, u32* outCount) {
    MwMemFreeHeader* freeNode;
    u32 maxSize;
    u32 count;

    switch (heap->strategy) {
    case MW_MEM_STRATEGY_HDRLESS: {
        u32 block_size = heap->blockSize;
        u32 block_prefix_size = heap->blockPrefixSize;

        *outCount = heap->currentFreeSize / (block_size + block_prefix_size);
        if (*outCount == 0) {
            *outSize = 0;
        } else {
            *outSize = block_size;
        }
        return;
    }
    case MW_MEM_STRATEGY_FIXED: {
        u32 block_prefix_size = heap->blockPrefixSize;
        u32 block_size = heap->blockSize;

        *outCount = heap->currentFreeSize / (block_size + block_prefix_size + sizeof(MwMemUsedHeader));
        if (*outCount == 0) {
            *outSize = 0;
        } else {
            *outSize = block_size;
        }
        return;
    }
    case MW_MEM_STRATEGY_NORMAL:
    case MW_MEM_STRATEGY_VIRTUAL:
    case 3:
    case MW_MEM_STRATEGY_OVERFLOW:
        freeNode = heap->freeList;
        maxSize = 0;
        count = 0;
        while (freeNode != 0) {
            if (freeNode->allocationSize > maxSize) {
                maxSize = freeNode->allocationSize;
            }
            freeNode = freeNode->next;
            count++;
        }
        *outCount = count;
        *outSize = maxSize;
        return;
    case MW_MEM_STRATEGY_FORCE_32BIT:
    default:
        *outCount = 0;
        *outSize = 0;
        return;
    }
}

static int privInitSystemHeap(u32 arenaSize, u8* buffer, u32 strategyType,
                              _mwMemHeap** outHeap, const char* name) {
    _mwMemHeap* heap;
    MwMemHeapParams defaultParams;

    heap = (_mwMemHeap*)(((uptr)buffer + 0xF) & ~(uptr)0xF);
    heap->sizeThreshold = 0;
    heap->blockSize = 0;
    heap->flags = 0;
    heap->originalBuffer = buffer;
    heap->ownsBuffer = strategyType;

    privSetupHeap(heap, 0, arenaSize, name, MW_MEM_STRATEGY_NORMAL);

    mwMemResetHeapByStrategy(heap, 0);
    *outHeap = heap;

    defaultParams.strategyCallback = 0;
    defaultParams.field_0x04 = 0;
    defaultParams.paramByte0 = 0xAB;
    defaultParams.paramByte1 = 0xDC;
    defaultParams.overflowEnable = 1;
    defaultParams.diagnosticValue = 0;
    defaultParams.field_0x10 = 0;
    mwMemHeapSetParams(heap, &defaultParams);

    if (mwMemSystemOverflowHeap == 0) {
        mwMemSystemOverflowHeap = heap;
    }

    return 1;
}

static void privSetupHeap(_mwMemHeap* heap, _mwMemHeap* parent, u32 arenaSize,
                                 const char* name, int strategy) {
    if (heap != 0) {
        heap->heapEnd = (heap->heapStart = (u8*)heap + sizeof(*heap)) + arenaSize;
        heap->name = name;
        heap->magic = MW_MEM_HEAP_MAGIC_VALID;
        heapCount++;
        heap->heapIndex = privGetNewValidHeapIndex();
        heap->arenaSize = arenaSize;
        heap->overflowFlag = 0;
        heap->strategy = strategy;
        heap->strategyCallback = 0;
        heap->peakUsedSize = 0;
        heap->peakAllocationCount = 0;
        privAddHeapToHeapList(heap, parent);
    }
}

static void privAddHeapToHeapList(_mwMemHeap* heap, _mwMemHeap* parent) {
    if (HeapList == 0) {
        heap->listPrev = 0;
        heap->listNext = 0;
        heap->hierPrev = 0;
        heap->hierFirstChild = 0;
        heap->hierNext = 0;
        HeapList = heap;
    } else {
        heap->listPrev = HeapList;
        heap->listNext = 0;
        HeapList->listNext = heap;
        HeapList = heap;

        if (parent == 0) {
            if (SystemHeap->hierNext == 0) {
                heap->hierFirstChild = 0;
                heap->hierPrev = 0;
                heap->hierNext = 0;
                SystemHeap->hierNext = heap;
            } else {
                heap->hierFirstChild = 0;
                heap->hierNext = SystemHeap->hierNext;
                heap->hierPrev = 0;
                SystemHeap->hierNext = heap;
            }
        } else if (parent->hierFirstChild == 0) {
            parent->hierFirstChild = heap;
            heap->hierFirstChild = 0;
            heap->hierNext = 0;
            heap->hierPrev = parent;
        } else {
            heap->hierPrev = parent;
            heap->hierFirstChild = 0;
            heap->hierNext = parent->hierFirstChild;
            parent->hierFirstChild = heap;
        }
    }
}

#pragma dont_inline on
static void privFreeHeapHierarchy(_mwMemHeap* heap) {
    _mwMemHeap* cursor;

    if (heap == 0) {
        return;
    }
    if (heap->magic != MW_MEM_HEAP_MAGIC_VALID) {
        return;
    }

    if (heap->strategy == MW_MEM_STRATEGY_VIRTUAL) {
        privFreeVirtual(heap);
    } else if (heap->hierFirstChild == 0) {
        privFreeHeap(heap);
    } else {
        do {
            cursor = heap;
            while (cursor->hierFirstChild != 0) {
                while (cursor->hierFirstChild != 0) {
                    cursor = cursor->hierFirstChild;
                }
                while (cursor->hierNext != 0) {
                    cursor = cursor->hierNext;
                }
            }
            privFreeHeap(cursor);
        } while (cursor != heap);
    }
}

static void privFreeVirtual(_mwMemHeap* heap) {
    privWipeVirtual(heap);
    privFreeHeap(heap);
}

static void privFreeHeap(_mwMemHeap* heap) {
    _mwMemHeap* parent;
    _mwMemHeap* hier_next;
    _mwMemHeap* sibling;

    if (heap == 0) {
        return;
    }

    heapCount--;
    heapIndexArray[heap->heapIndex] = 0;

    if (heap->magic != MW_MEM_HEAP_MAGIC_VALID) {
        return;
    }

    parent = heap->hierPrev;
    if (parent != 0) {
        sibling = parent->hierFirstChild;
        hier_next = heap->hierNext;
        if (sibling == heap) {
            if (hier_next == 0) {
                parent->hierFirstChild = 0;
            } else {
                parent->hierFirstChild = hier_next;
            }
        } else {
            while (sibling->hierNext != heap) {
                sibling = sibling->hierNext;
            }
            sibling->hierNext = hier_next;
        }
    }

    privRemoveHeapFromHeapList(heap);

    heap->magic = MW_MEM_HEAP_MAGIC_FREED;
    _mwMemFreeVirtual(heap, "mwMem.c", MW_MEM_LINE(0x14F2, 0x14E2));
}

#pragma dont_inline reset
static void privRemoveHeapFromHeapList(_mwMemHeap* heap) {
    _mwMemHeap* next;
    _mwMemHeap* prev;

    next = heap->listNext;
    if (next == 0 && heap->listPrev == 0) {
        HeapList = 0;
#ifdef VERSION_GQNE5D
        OSFreeToHeap(GameCubeSystemHeap, heap);
#endif
#ifdef VERSION_SLUS_208_81
        free(heap);
#endif
        return;
    }
    if (next == 0 && heap->listPrev != 0) {
        prev = heap->listPrev;
        HeapList = prev;
        prev->listNext = 0;
    } else if (next != 0 && heap->listPrev == 0) {
        next->listPrev = 0;
    } else {
        prev = heap->listPrev;
        next->listPrev = prev;
        prev->listNext = next;
    }
}

#pragma dont_inline on
static void privWipeHeapHierarchy(_mwMemHeap* heap) {
    _mwMemHeap* cursor;

    if (heap == 0) {
        return;
    }
    if (heap->magic != MW_MEM_HEAP_MAGIC_VALID) {
        return;
    }

    if (heap->strategy == MW_MEM_STRATEGY_VIRTUAL) {
        privWipeVirtual(heap);
        return;
    }

    if (heap->hierFirstChild == 0) {
        privWipeHeap(heap);
    } else {
        do {
            cursor = heap;
            while (cursor->hierFirstChild != 0 &&
                   cursor->hierFirstChild->dirty == 0) {
                while (cursor->hierFirstChild != 0 &&
                       cursor->hierFirstChild->dirty == 0) {
                    cursor = cursor->hierFirstChild;
                }
                while (cursor->hierNext != 0 && cursor->hierNext->dirty == 0) {
                    cursor = cursor->hierNext;
                }
            }
            if (cursor->dirty == 0) {
                privWipeHeap(cursor);
            }
        } while (cursor != heap);
    }
}

static void privWipeVirtual(_mwMemHeap* virtualHeap) {
    _mwMemHeap* heap;
    MwMemUsedHeader* usedHdr;
    MwMemUsedHeader* nextHdr;
    void* block;

    if (virtualHeap == 0) {
        return;
    }
    if (virtualHeap->magic != MW_MEM_HEAP_MAGIC_VALID) {
        return;
    }

    for (heap = HeapList; heap != 0; heap = heap->listPrev) {
        if (heap->virtAllocCount != 0) {
            usedHdr = heap->usedList;
            while (usedHdr != 0) {
                nextHdr = usedHdr->next;
                if (usedHdr->heapIndex == virtualHeap->heapIndex) {
                    block = privGetBlockFromUsedHdr(usedHdr);
                    _mwMemFreeVirtual(block, "mwMem.c", MW_MEM_LINE(0x15CA, 0x15BA));
                    heap->virtAllocCount--;
                }
                usedHdr = nextHdr;
            }
        }
    }
}

static void privWipeHeap(_mwMemHeap* heap) {
    MwMemUsedHeader* usedHdr;
    _mwMemHeap* firstChild;
    int keepBlock;
    _mwMemHeap* sibling;
    void* block;

    if (heap != 0 && heap->magic == MW_MEM_HEAP_MAGIC_VALID) {
        usedHdr = heap->usedList;
        while (usedHdr != 0) {
            block = privGetBlockFromUsedHdr(usedHdr);
            keepBlock = 1;
            firstChild = heap->hierFirstChild;
            if (firstChild != 0) {
                sibling = firstChild;
                while (sibling != 0) {
                    if (block == sibling) {
                        keepBlock = 0;
                        break;
                    }
                    sibling = sibling->hierNext;
                }
            }
            if (keepBlock) {
                _mwMemFreeVirtual(block, "mwMem.c", MW_MEM_LINE(0x1625, 0x1615));
                usedHdr = heap->usedList;
            } else {
                usedHdr = usedHdr->next;
            }
        }

        switch (heap->strategy) {
        case MW_MEM_STRATEGY_FIXED:
            fixedBlockHeapResetHeap(heap, 1);
            break;
        case MW_MEM_STRATEGY_HDRLESS:
            hdrlessHeapResetHeap(heap);
            break;
        case MW_MEM_STRATEGY_NORMAL:
        case MW_MEM_STRATEGY_VIRTUAL:
        case 3:
        case MW_MEM_STRATEGY_OVERFLOW:
            normHeapResetHeap(heap, 1);
            break;
        case MW_MEM_STRATEGY_FORCE_32BIT:
        default:
            break;
        }
    }
}
#pragma dont_inline reset
