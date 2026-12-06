#ifndef MSL_ARAM_H
#define MSL_ARAM_H

#include "dolphin/ar.h"

struct mslARQRequest {
    ARQRequest request;
    union {
        void* stream_buffer;
        mslARQRequest* next_free;
    };
    void* callback_data;
};

RETAIL_LAYOUT_CHECK(MslARQRequestSize, sizeof(mslARQRequest) == 0x28);

class MSLGCN_ARamBlock {
public:
    int reference_count;
    MSLGCN_ARamBlock* parent;
    unsigned char channel_count;
    unsigned char unknown09;
    unsigned char allocation_kind;
    unsigned char owns_buffers;
    int buffer_size;
    int base;
    int secondary_base;

    static MSLGCN_ARamBlock* CreateBankBlock(int size);
    static MSLGCN_ARamBlock* GetObject(void);
    static void FreeObject(MSLGCN_ARamBlock* block);
    MSLGCN_ARamBlock();
    ~MSLGCN_ARamBlock();
    void ResetValues(void);
    void FreeResources(void);
    void AddRef(void);
    void Release(void);
    void SetParent(MSLGCN_ARamBlock* parent);
    void SetARamBuffers(int primary, int secondary, int size);
    void SetNumChannels(int channels);
    int AllocateBuffers(int size);
    int AllocateBuffers(int size, int channels);
    int BankAllocateBuffers(int size);
};

#ifdef __cplusplus
extern "C" {
#endif

void i_ARQCALLBACK_ReturnArqAndUserStreamBuffer(
    uptr request_address);
void i_ARQCALLBACK_ReturnArq(uptr request_address);
mslARQRequest* mslGetArqRequest(void);
void mslArqRequest_Init(void);

#ifdef __cplusplus
}
#endif

#endif
