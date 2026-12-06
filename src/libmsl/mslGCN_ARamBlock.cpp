#include "msl/ExtHeapMgr.h"
#include "dolphin/os.h"
#include "runtime/cstring.h"
#include "msl/mslStreamFile.h"
#include "msl/mslARam.h"
#include "msl/mslgcn.h"
#include "msl/mslgcn_globals.h"
#include "mw/mwMemHeap.h"
#include "mw/mwMemNewDelete.h"
mslARQRequest mslARQ_Req_Pool[24];
mslARQRequest* mslARQ_Req_FreeList;

MSLGCN_ARamBlock* MSLGCN_ARamBlock::GetObject(void) {
    return new (MWSOUND_HEAP, (mwMemFlags)0x10, "MSLGCN_ARamBlock", 0, 0)
        MSLGCN_ARamBlock;
}

void MSLGCN_ARamBlock::FreeObject(MSLGCN_ARamBlock* block) {
    delete block;
}

void MSLGCN_ARamBlock::ResetValues(void) {
    parent = 0;
    channel_count = 1;
    unknown09 = 0;
    allocation_kind = 0;
    owns_buffers = 0;
    buffer_size = 0;
    base = 0;
    secondary_base = 0;
}

MSLGCN_ARamBlock::MSLGCN_ARamBlock() {
    ResetValues();
    reference_count = 1;
}

MSLGCN_ARamBlock::~MSLGCN_ARamBlock() {
    FreeResources();
}

void MSLGCN_ARamBlock::AddRef(void) {
    u32 enabled = OSDisableInterrupts();
    reference_count++;
    OSRestoreInterrupts(enabled);
}

void MSLGCN_ARamBlock::Release(void) {
    u32 enabled = OSDisableInterrupts();

    if (--reference_count == 0) {
        if (unknown09 != 0) {
            _MSL_GCN_BREAK();
        } else {
            FreeResources();
            SetParent(0);
            FreeObject(this);
        }
    }
    OSRestoreInterrupts(enabled);
}

void MSLGCN_ARamBlock::SetParent(MSLGCN_ARamBlock* new_parent) {
    if (parent != new_parent) {
        if (new_parent != 0) {
            new_parent->AddRef();
        }
        if (parent != 0) {
            parent->Release();
        }
        parent = new_parent;
    }
}

void MSLGCN_ARamBlock::FreeResources(void) {
    if (owns_buffers != 0) {
        owns_buffers = 0;
        if (base != 0) {
            ExternalHeap_Free(g_MSL_GCN_ARAM_Heap, base);
        }
        if (secondary_base != 0) {
            ExternalHeap_Free(g_MSL_GCN_ARAM_Heap, secondary_base);
        }
    }

    buffer_size = 0;
    base = 0;
    secondary_base = 0;
    allocation_kind = 2;
}

void MSLGCN_ARamBlock::SetNumChannels(int channels) {
    if (channels < 2) {
        channel_count = 1;
    } else {
        channel_count = 2;
    }
}

int MSLGCN_ARamBlock::AllocateBuffers(int size) {
    FreeResources();
    owns_buffers = 1;
    buffer_size = size;
    base = ExternalHeap_Alloc(g_MSL_GCN_ARAM_Heap, size);
    if (base == 0) {
        FreeResources();
        return 0;
    }
    if (channel_count == 2) {
        secondary_base = ExternalHeap_Alloc(g_MSL_GCN_ARAM_Heap, size);
        if (secondary_base == 0) {
            FreeResources();
            return 0;
        }
    }
    allocation_kind = 0;
    return size;
}

int MSLGCN_ARamBlock::AllocateBuffers(int size, int channels) {
    SetNumChannels(channels);
    return AllocateBuffers(size);
}

int MSLGCN_ARamBlock::BankAllocateBuffers(int size) {
    int allocated_size = AllocateBuffers(size, 1);
    if (allocated_size != 0) {
        allocation_kind = 1;
    }
    return allocated_size;
}

void MSLGCN_ARamBlock::SetARamBuffers(
    int primary, int secondary, int size) {
    FreeResources();
    buffer_size = size;
    base = primary;
    secondary_base = secondary;
    allocation_kind = 0;
}

MSLGCN_ARamBlock* MSLGCN_ARamBlock::CreateBankBlock(int size) {
    MSLGCN_ARamBlock* block = GetObject();

    if (block != 0) {
        if (block->BankAllocateBuffers(size) == 0) {
            FreeObject(block);
            block = 0;
        }
    }
    return block;
}

extern "C" void mslArqRequest_Init(void) {
    int index;

    mslARQ_Req_FreeList = mslARQ_Req_Pool;
    for (index = 0; index < (int)(sizeof(mslARQ_Req_Pool) / sizeof(mslARQ_Req_Pool[0])) - 1; index++) {
        mslARQ_Req_Pool[index].next_free =
            &mslARQ_Req_Pool[index + 1];
    }
    mslARQ_Req_Pool[sizeof(mslARQ_Req_Pool) / sizeof(mslARQ_Req_Pool[0]) - 1].next_free = 0;
}

extern "C" mslARQRequest* mslGetArqRequest(void) {
    mslARQRequest* request;
    u32 enabled = OSDisableInterrupts();

    request = mslARQ_Req_FreeList;
    if (request != 0) {
        mslARQ_Req_FreeList = request->next_free;
        memset(request, 0, sizeof(mslARQRequest));
    }
    OSRestoreInterrupts(enabled);
    return request;
}

extern "C" void i_ARQCALLBACK_ReturnArq(uptr request_address) {
    mslARQRequest* request = (mslARQRequest*)request_address;
    memset(request, 0, sizeof(mslARQRequest));
    request->next_free = mslARQ_Req_FreeList;
    mslARQ_Req_FreeList = request;
}

extern "C" void i_ARQCALLBACK_ReturnArqAndUserStreamBuffer(
    uptr request_address) {
    mslARQRequest* request = (mslARQRequest*)request_address;
    mslStreamFile_ReturnBuffer_FromInterrupt(
        request->stream_buffer);
    memset(request, 0, sizeof(mslARQRequest));
    request->next_free = mslARQ_Req_FreeList;
    mslARQ_Req_FreeList = request;
}
