#include "mw/mwMemNormal.h"

#include "mw/mwMemPriv.h"

static void privDeleteFreeHdr(_mwMemHeap* heap, MwMemFreeHeader* block) {
    if (block != 0 && heap->freeList != 0) {
        MwMemFreeHeader* previous = block->previous;
        MwMemFreeHeader* next = block->next;
        if (previous == 0) {
            if (next == 0) {
                heap->freeList = 0;
                heap->freeTail = 0;
            } else {
                heap->freeList = next;
                next->previous = 0;
            }
        } else if (next == 0) {
            previous->next = 0;
            heap->freeTail = previous;
        } else {
            previous->next = next;
            next->previous = previous;
        }
    }
}

static void privReturnUsedBlockToFreeList(_mwMemHeap* heap, MwMemUsedHeader* block);

static MwMemFreeHeader* privCoalesceFreeBlocksBoundaryTags(_mwMemHeap* heap,
                                                            MwMemFreeHeader* block) {
    u8 flags[1];
    u8 next_flags[1];
    u32 previous_is_free;
    u32 next_is_free;
    MwMemFreeHeader* result;
    MwMemFreeHeader* next_block;

    flags[0] = block->flags;
    previous_is_free = privGetBitFromBitFlag(flags, 4);
    next_is_free = 0;
    next_block = (MwMemFreeHeader*)((u8*)block + block->allocationSize + sizeof(MwMemFreeHeader));
    if (heap->heapEnd != (u8*)next_block) {
        next_flags[0] = next_block->flags;
        next_is_free = privGetBitFromBitFlag(next_flags, 5);
    }
    result = block;
    if (block->next != 0 || block->previous != 0) {
        if (block->next != 0 && block->previous == 0) {
            if ((u8*)block + block->allocationSize + sizeof(MwMemFreeHeader) == (u8*)block->next) {
                block->allocationSize =
                    block->allocationSize + sizeof(MwMemFreeHeader) + block->next->allocationSize;
                privDeleteFreeHdr(heap, block->next);
            }
        } else if (block->next == 0 && block->previous != 0) {
            MwMemFreeHeader* previous_block = block->previous;
            next_block = (MwMemFreeHeader*)((u8*)previous_block + previous_block->allocationSize +
                                            sizeof(MwMemFreeHeader));
            if (next_block == block) {
                previous_block->allocationSize =
                    previous_block->allocationSize + (block->allocationSize + sizeof(MwMemFreeHeader));
                privDeleteFreeHdr(heap, block);
                result = block->previous;
            }
        } else {
            if (next_is_free == 1) {
                next_block = (MwMemFreeHeader*)((u8*)block + block->allocationSize +
                                                sizeof(MwMemFreeHeader));
                block->allocationSize =
                    block->allocationSize + sizeof(MwMemFreeHeader) + next_block->allocationSize;
                privDeleteFreeHdr(heap, next_block);
            }
            if (previous_is_free == 1) {
                MwMemFreeHeader* previous_block = block->previous;
                previous_block->allocationSize =
                    block->allocationSize + sizeof(MwMemFreeHeader) + previous_block->allocationSize;
                privDeleteFreeHdr(heap, block);
                result = previous_block;
            }
        }
    }
    return result;
}

static void privInsertFreeHdr(_mwMemHeap* heap, MwMemFreeHeader* block,
                                     MwMemFreeHeader* previous, MwMemFreeHeader* next) {
    if (block != 0) {
        if (previous == 0) {
            if (next == 0) {
                heap->freeList = block;
                heap->freeTail = block;
            } else {
                block->next = next;
                block->previous = 0;
                next->previous = block;
                heap->freeList = block;
            }
        } else if (next == 0) {
            block->next = 0;
            block->previous = previous;
            previous->next = block;
            heap->freeTail = block;
        } else {
            block->next = next;
            block->previous = previous;
            previous->next = block;
            next->previous = block;
        }
    }
}

static void privAddFreeHdrSorted(_mwMemHeap* heap, MwMemFreeHeader* block) {
    MwMemFreeHeader* previous;
    MwMemFreeHeader* next;
    MwMemFreeHeader* current = heap->freeList;

    previous = 0;
    next = 0;

    if (current == 0) {
        heap->freeList = block;
        heap->freeTail = block;
        block->next = previous;
        block->previous = previous;
    } else {
        for (; current != 0; current = current->next) {
            if ((uptr)block > (uptr)current) {
                previous = current;
            } else {
                next = current;
                break;
            }
        }
    }
    if (previous == 0 && next == 0) {
        return;
    }
    privInsertFreeHdr(heap, block, previous, next);
    if (block > heap->freeTail) {
        heap->freeTail = block;
    }
}

static void privChangeFreeHdr(_mwMemHeap* heap, MwMemFreeHeader* block, MwMemFreeHeader* replacement) {
    if (block->previous == 0 && block->next == 0) {
        replacement->next = 0;
        replacement->previous = 0;
        heap->freeList = replacement;
        heap->freeTail = replacement;
    } else if (block->previous == 0 && block->next != 0) {
        replacement->next = block->next;
        replacement->previous = 0;
        heap->freeList = replacement;
        replacement->next->previous = replacement;
    } else if (block->previous != 0 && block->next == 0) {
        replacement->previous = block->previous;
        replacement->next = 0;
        heap->freeTail = replacement;
        replacement->previous->next = replacement;
    } else {
        replacement->previous = block->previous;
        replacement->next = block->next;
        replacement->previous->next = replacement;
        replacement->next->previous = replacement;
    }
}

static _mwMemHeap* privGetHeapFromUsed(MwMemUsedHeader* block) {
    _mwMemHeap* heap;
    _mwMemHeap* fallback;

    if (HeapList == 0) {
        return 0;
    }
    heap = SystemHeap;
    while (heap->hierNext != 0) {
        if ((u8*)block >= (u8*)heap && (u8*)block < heap->heapEnd) {
            break;
        }
        heap = heap->hierNext;
    }
    fallback = heap;
    do {
        if ((u8*)block >= heap->heapStart && (u8*)block < heap->heapEnd) {
            fallback = heap;
            if (heap->hierFirstChild != 0) {
                heap = heap->hierFirstChild;
            } else {
                return heap;
            }
        } else {
            if (heap->hierNext != 0) {
                heap = heap->hierNext;
            } else {
                return fallback;
            }
        }
    } while (heap != 0);
    return 0;
}

static void privDeleteUsedHdr(_mwMemHeap* heap, MwMemUsedHeader* block) {
    MwMemUsedHeader* previous = block->previous;

    if (previous == 0 && block->next == 0) {
        heap->usedList = 0;
    } else if (previous == 0 && block->next != 0) {
        heap->usedList = block->next;
        heap->usedList->previous = 0;
    } else if (previous != 0 && block->next == 0) {
        previous->next = 0;
    } else {
        (previous->next = block->next)->previous = previous;
    }
}

static void privFreeMemFromUsed(MwMemUsedHeader* block) {
    _mwMemHeap* heap;
    MwMemFreeHeader* merged;
    MwMemUsedHeader* next_block;

    if (block == 0) {
        return;
    }
    heap = privGetHeapFromUsed(block);
    if (heap == 0) {
        return;
    }
    privDeleteUsedHdr(heap, block);
    privReturnUsedBlockToFreeList(heap, block);
    privSetBitFromBitFlag(&block->flags, 5);
    merged = privCoalesceFreeBlocksBoundaryTags(heap, (MwMemFreeHeader*)block);
    privSetBoundaryTags(merged);
    next_block = (MwMemUsedHeader*)((u8*)merged + merged->allocationSize + sizeof(MwMemUsedHeader));
    if (heap->heapEnd != (u8*)next_block) {
        privSetBitFromBitFlag(&next_block->flags, 4);
    }
}

static void privReturnUsedBlockToFreeList(_mwMemHeap* heap, MwMemUsedHeader* block) {
    privAddFreeHdrSorted(heap, (MwMemFreeHeader*)block);
}

static MwMemFreeHeader* privAllocFromTopDownFirstFree(_mwMemHeap* heap, u32 size) {
    MwMemFreeHeader* current = heap->freeTail;
    MwMemFreeHeader* found = 0;

    while (current != 0) {
        if (current->allocationSize >= size) {
            found = current;
            break;
        } else {
            current = current->previous;
        }
    }
    return found;
}

static MwMemFreeHeader* privAllocFromBottomUpFirstFree(_mwMemHeap* heap, u32 size) {
    MwMemFreeHeader* current = heap->freeList;
    MwMemFreeHeader* found = 0;

    while (current != 0) {
        if (current->allocationSize >= size) {
            found = current;
            break;
        } else {
            current = current->next;
        }
    }
    return found;
}

static MwMemFreeHeader* privAllocBestFit(_mwMemHeap* heap, u32 size) {
    u32 block_size;
    MwMemFreeHeader* current;
    MwMemFreeHeader* found;
    u32 best_size;

    current = heap->freeTail;
    found = 0;
    best_size = heap->arenaSize;
    while (current != 0) {
        block_size = current->allocationSize;
        if (block_size >= size) {
            if (block_size == size) {
                found = current;
                break;
            } else if (block_size < best_size) {
                best_size = block_size;
                found = current;
            }
        }
        current = current->previous;
    }
    return found;
}

void normHeapFreeMemFromBlock(void* block) {
    privFreeMemFromUsed(privGetUsedHdrFromBlock(block));
}

void* normHeapMallocMem(u32 size, _mwMemHeap* heap, u32 flags, MwMemMallocRequest* request) {
    MwMemUsedHeader* used;
    u32 candidate_size;
    MwMemFreeHeader* candidate;
    MwMemFreeHeader* remainder;
    u32 used_size;
    MwMemUsedHeader* next_block;
    int alignment;
    u32 requested_size;
    u32 user_size;
    int load_high;
    u8* block;
    u32 alignment_mask;
    u8 alignment_padding;

    load_high = 0;
    requested_size = size == 0 ? 0x10 : size;
    alignment = privGetAlignFromMwMemFlags(flags);
    if (privIsAlignValid(alignment) == 0) {
        alignment = 4;
    }
    user_size = MW_MEM_ALIGN_UP_16(requested_size);
    if (alignment == 4 || alignment == 0) {
        requested_size = user_size;
    } else {
        requested_size = MW_MEM_ALIGN_UP_16(requested_size + (1 << alignment));
    }
    if (heap->freeList == 0) {
        return 0;
    }
    if (heap->strategy == 3) {
        candidate = privAllocBestFit(heap, requested_size);
    } else if (privGetLoadHighFromFlags(flags) != 0) {
        candidate = privAllocFromBottomUpFirstFree(heap, requested_size);
        load_high = 1;
    } else {
        candidate = privAllocFromTopDownFirstFree(heap, requested_size);
    }
    if (candidate == 0) {
        return 0;
    }
    candidate_size = candidate->allocationSize;
    if (candidate_size <= requested_size + 0x20) {
        privDeleteFreeHdr(heap, candidate);
        used_size = candidate->allocationSize;
        used = (MwMemUsedHeader*)candidate;
        privClearBitFlag(&used->flags);
        privClearBitFromBitFlag(&used->flags, 4);
        privClearBitFromBitFlag(&used->flags, 5);
        next_block = (MwMemUsedHeader*)((u8*)used + used_size + sizeof(MwMemUsedHeader));
        if (heap->heapEnd != (u8*)next_block) {
            privClearBitFromBitFlag(&next_block->flags, 4);
        }
    } else if (load_high != 0) {
        used = (MwMemUsedHeader*)candidate;
        used_size = requested_size;
        remainder = (MwMemFreeHeader*)((u8*)(candidate + 1) + requested_size);
        privChangeFreeHdr(heap, candidate, remainder);
        remainder->prefixSize = 0;
        remainder->allocationSize = candidate->allocationSize - (requested_size + sizeof(MwMemUsedHeader));
        remainder->heapIndex = candidate->heapIndex;
        remainder->flags = candidate->flags;
        remainder->alignmentPadding = candidate->alignmentPadding;
        privClearBitFlag(&remainder->flags);
        privClearBitFromBitFlag(&remainder->flags, 4);
        privSetBoundaryTags(remainder);
        privClearBitFlag(&used->flags);
        privClearBitFromBitFlag(&used->flags, 4);
        privClearBitFromBitFlag(&used->flags, 5);
    } else {
        used_size = requested_size;
        used = (MwMemUsedHeader*)((u8*)candidate + candidate_size - requested_size);
        candidate->allocationSize = candidate_size - (requested_size + sizeof(MwMemUsedHeader));
        privClearBitFromBitFlag(&candidate->flags, 4);
        privSetBoundaryTags(candidate);
        privClearBitFlag(&used->flags);
        privSetBitFromBitFlag(&used->flags, 4);
        privClearBitFromBitFlag(&used->flags, 5);
        next_block = (MwMemUsedHeader*)((u8*)used + requested_size + sizeof(MwMemUsedHeader));
        if ((u8*)next_block != heap->heapEnd) {
            privClearBitFromBitFlag(&next_block->flags, 4);
        }
    }
    used->allocationSize = used_size;
    used->prefixSize = used_size - requested_size;
    privSetAlignInBitFlag(&used->flags, alignment);
    used->heapIndex = request->heap->heapIndex;
    if (heap->usedList == 0) {
        used->next = 0;
        used->previous = 0;
        heap->usedList = used;
    } else {
        used->next = heap->usedList;
        used->previous = 0;
        heap->usedList->previous = used;
        heap->usedList = used;
    }
    block = (u8*)used + sizeof(MwMemUsedHeader);
    alignment_mask = (1 << alignment) - 1;
    block = (u8*)(((u32)block + alignment_mask) & ~alignment_mask);
    alignment_padding = block - ((u8*)used + sizeof(MwMemUsedHeader));
    used->alignmentPadding = alignment_padding;
    request->allocationSize = used->allocationSize;
    request->alignmentPadding = used->alignmentPadding;
    request->allocationFlags = flags;
    request->allocationHeap = heap;
    request->prefixSize = used->prefixSize;
    request->userSize = user_size;
    block[-1] = alignment_padding;
    return block;
}

void normHeapResetHeap(_mwMemHeap* heap, int preserve_blocks) {
    MwMemFreeHeader* block;
    MwMemUsedHeader* used;

    if (heap != 0) {
        if (preserve_blocks == 0) {
            heap->usedList = 0;
            heap->freeList = (MwMemFreeHeader*)heap->heapStart;
            heap->freeTail = (MwMemFreeHeader*)heap->heapStart;
            block = heap->freeList;
            block->previous = 0;
            block->next = 0;
            block->allocationSize = heap->heapEnd - (heap->heapStart + sizeof(MwMemUsedHeader));
            block->prefixSize = 0;
            block->heapIndex = 0;
            privClearBitFlag(&block->flags);
            privSetAlignInBitFlag(&block->flags, 4);
            privClearBitFromBitFlag(&block->flags, 4);
            privSetBoundaryTags(block);
        }
        heap->arenaAlignmentPadding = 0;
        heap->blockPrefixSize = 0;
        heap->flags = 0;
        heap->sizeThreshold = 0;
        heap->blockSize = 0;
        heap->currentUsedSize = 0;
        heap->totalManagedSize = heap->heapEnd - heap->heapStart;
        heap->currentAllocationCount = 0;
        heap->currentFreeSize = heap->heapEnd - heap->heapStart;
        used = heap->usedList;
        while (used != 0) {
            privUpdateStatsAddMemory(heap, privGetStatSizeFromUsed(used));
            used = used->next;
        }
        heap->dirty = 1;
        heap->virtAllocCount = 0;
    }
}

void normHeapInitHeap(_mwMemHeap* heap) {
    heap->flags = 0;
    heap->sizeThreshold = 0;
    heap->blockSize = 0;
    normHeapResetHeap(heap, 0);
}
