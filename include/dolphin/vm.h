#ifndef DOLPHIN_VM_H
#define DOLPHIN_VM_H

#include "dolphin/types.h"

struct VMPageTableEntry;
typedef struct OSContext OSContext;

#ifdef __cplusplus
extern "C" {
#endif

void VMInit(u32 virtual_memory_size, u32 aram_base,
            u32 aram_size);
void VMQuit(void);
int VMAlloc(void* virtual_address, u32 size);

void VMBASEInit(void (*swap_page_callback)(u32));
void VMBASEQuit(void);
void VMBASESetPageTableEntry(u32 virtual_address, void* physical_address,
                             u32 physical_page);
void VMBASEClearPageTableEntry(u32 virtual_address, u32 physical_page);
BOOL VMBASEIsPageValid(u32 virtual_address);
BOOL VMBASEIsPageReferenced(u32 virtual_address);
BOOL VMBASEIsPageDirty(u32 virtual_address);
void VMBASESetPageReferenced(u32 virtual_address, BOOL referenced);
u32 VMBASEGetVirtualAddrFromPageInMRAM(u32 physical_page);
BOOL VMBASEIsPageLocked(u32 physical_page);
void __VMBASERestoreExceptionHandlers(void);
void __VMBASERestoreVMRegisters(void);
void __VMBASEInvalidateLockedPageTable(void);

u32 __VMGetNumPagesInMRAM(void);
u32 VMGetARAMSize(void);
u32 VMGetARAMBase(void);
void __VMAllocVirtualToARAMLUT(void);
void __VMAllocARAMToVirtualLUT(void);
void __VMSetARAMPageAsDirty(u32 virtual_address);
BOOL __VMIsARAMPageDirty(u32 virtual_address);
u32 __VMTranslateVMPageToARAMPage(u32 virtual_address);
BOOL __VMDoesMappingExist(u32 virtual_address);
void __VMMappingErrorAlert(u32 virtual_address);
void VMSetPageReplacementPolicy(int policy);
void __VMSetNextPageToSwap(u32 page);
void __VMSetFreePagesExist(BOOL free_pages_exist);
u32 __VMGetPageToReplace(void);
void __VMAllocMRAMSwapSpace(void);

void __VMSwapPageIn(u32 virtual_address);

u32 __VMPageReplacementLRU(void);
u32 __VMPageReplacementRandom(void);
u32 __VMPageReplacementFIFO(void);

void __VMBASESetVirtualAddressForPageInMRAM(u32 physical_page, u32 virtual_address);
void VMBASESetPageLocked(u32 physical_page, BOOL locked);
struct VMPageTableEntry* __VMBASEVirtualAddrToPageTableAddr(u32 virtual_address);
void __VMBASESetSwapPageCallback(void (*callback)(u32));
void __VMBASEInitPageTable(void);
void __VMBASEInvalidatePageTable(void);
void __VMBASEInitLockedPageTable(void);
void __VMBASEInitReversePageTable(void);
void __VMBASEInvalidateReversePageTable(void);
void __VMBASESetupExceptionHandlers(void);
void __VMBASEDSIServiceException(OSContext* context, u32 virtual_address);
void __VMBASEISIServiceException(OSContext* context);

#ifdef __cplusplus
}
#endif

#endif
