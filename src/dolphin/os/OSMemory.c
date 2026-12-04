#include "dolphin/os/OSCache.h"
#include "dolphin/os.h"
#include "runtime/asm_sequences.inc"

#ifdef __MWERKS__
#define OS_MEMORY_AT_ADDRESS(address) : (address)
volatile unsigned short __MEMRegs[64] OS_MEMORY_AT_ADDRESS(0xCC004000);
u32 __OSPhysicalMemSize OS_MEMORY_AT_ADDRESS(0x80000028);
u32 __OSSimulatedMemSize OS_MEMORY_AT_ADDRESS(0x800000F0);
#else
#define __MEMRegs ((volatile unsigned short*)0xCC004000)
#define __OSPhysicalMemSize (*(u32*)0x80000028)
#define __OSSimulatedMemSize (*(u32*)0x800000F0)
#endif

#define FALSE 0
#define TRUE 1
#define __OS_EXCEPTION_MEMORY_PROTECTION 15

static int OnReset(int final);
static void MEMIntrruptHandler(__OSInterrupt interrupt, OSContext* context);
static void Config24MB(void);
static void Config48MB(void);
static void RealMode(u32 address);

static OSResetFunctionInfo ResetFunctionInfo = {
    OnReset,
    0x7F,
    0,
    0,
};

static inline u32 OSGetPhysicalMemSize(void) {
    return __OSPhysicalMemSize;
}

static inline u32 OSGetConsoleSimulatedMemSize(void) {
    return __OSSimulatedMemSize;
}

static int OnReset(int final) {
    if (final != FALSE) {
        __MEMRegs[8] = 0xFF;
        __OSMaskInterrupts(0xF0000000);
    }
    return TRUE;
}

static void MEMIntrruptHandler(__OSInterrupt interrupt, OSContext* context) {
    u32 addr;
    u32 cause;

    cause = __MEMRegs[0xF];
    addr = ((u32)(__MEMRegs[0x12] & 0x3FF) << 16) | __MEMRegs[0x11];
    __MEMRegs[0x10] = 0;

    if (__OSErrorTable[__OS_EXCEPTION_MEMORY_PROTECTION]) {
        __OSErrorTable[__OS_EXCEPTION_MEMORY_PROTECTION](
            __OS_EXCEPTION_MEMORY_PROTECTION, context, cause, addr);
        return;
    }
    __OSUnhandledException(__OS_EXCEPTION_MEMORY_PROTECTION, context, cause, addr);
}

static asm void Config24MB(void) { SEQ_Config24MB(); }

static asm void Config48MB(void) { SEQ_Config48MB(); }

static asm void RealMode(u32 address)
{
    SEQ_RealMode();
}

void __OSInitMemoryProtection(void) {
    u32 padding[9];
    u32 temp;
    int enabled;
    u32 size;

    size = OSGetConsoleSimulatedMemSize();
    enabled = OSDisableInterrupts();

    __MEMRegs[16] = 0;
    __MEMRegs[8] = 0xFF;

    __OSMaskInterrupts(0xF0000000);
    __OSSetInterruptHandler(0, MEMIntrruptHandler);
    __OSSetInterruptHandler(1, MEMIntrruptHandler);
    __OSSetInterruptHandler(2, MEMIntrruptHandler);
    __OSSetInterruptHandler(3, MEMIntrruptHandler);
    __OSSetInterruptHandler(4, MEMIntrruptHandler);
    OSRegisterResetFunction(&ResetFunctionInfo);

    temp = OSGetConsoleSimulatedMemSize();
    if (temp < OSGetPhysicalMemSize() && temp == 0x01800000) {
        DCInvalidateRange((void*)0x81800000, 0x01800000);
        __MEMRegs[20] = 2;
    }

    if (size <= 0x01800000) {
        RealMode((uptr)&Config24MB);
    } else if (size <= 0x03000000) {
        RealMode((uptr)&Config48MB);
    }

    __OSUnmaskInterrupts(0x08000000);
    OSRestoreInterrupts(enabled);
}
