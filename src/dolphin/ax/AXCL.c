#include "dolphin/ax.h"
#include "dolphin/ax/__ax.h"
#include "dolphin/os/OSCache.h"

static unsigned short __AXCommandList[2][384];
static u32 __AXCommandListPosition;
static unsigned short* __AXClWrite;
static u32 __AXCommandListCycles;
static u32 __AXCompressor;
u32 __AXClMode;

u32 __AXGetCommandListCycles(void)
{
    return __AXCommandListCycles;
}

uptr __AXGetCommandListAddress(void)
{
    uptr address;

    address = (uptr)&__AXCommandList[__AXCommandListPosition][0];
    __AXCommandListPosition += 1;
    __AXCommandListPosition &= 1;
    __AXClWrite = &__AXCommandList[__AXCommandListPosition][0];
    return address;
}

static inline void __AXWriteToCommandList(unsigned short data)
{
    *__AXClWrite = data;
    __AXClWrite++;
}

void __AXNextFrame(void* sbuffer, void* buffer)
{
    uptr data;
    unsigned short* command_list;

    __AXCommandListCycles = 0x1A9;
    command_list = __AXClWrite;
    data = __AXGetStudio();
    __AXWriteToCommandList(0);
    __AXWriteToCommandList((data >> 16));
    __AXWriteToCommandList(data);
    __AXCommandListCycles += 0x2E44;

    switch (__AXClMode) {
    case 0:
        __AXWriteToCommandList(7);
        __AXWriteToCommandList(((uptr)sbuffer >> 16));
        __AXWriteToCommandList((uptr)sbuffer);
        __AXCommandListCycles += 0x546;
        break;
    case 1:
        __AXWriteToCommandList(0x11);
        __AXWriteToCommandList(((uptr)sbuffer >> 16));
        __AXWriteToCommandList((uptr)sbuffer);
        __AXCommandListCycles += 0x5E6;
        break;
    case 2:
        break;
    }

    data = (uptr)__AXGetPBs();
    __AXWriteToCommandList(2);
    __AXWriteToCommandList((data >> 16));
    __AXWriteToCommandList(data);
    __AXWriteToCommandList(3);

    if (__AXClMode == 2) {
        __AXGetAuxAInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(0x13);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXGetAuxAInputDpl2(&data);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXGetAuxAOutput(&data);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXGetAuxAOutputDpl2R(&data);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXGetAuxAOutputDpl2Ls(&data);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXGetAuxAOutputDpl2Rs(&data);
            __AXWriteToCommandList(data >> 16);
            __AXWriteToCommandList(data);
            __AXCommandListCycles += 0xDED;
        }
        __AXWriteToCommandList(0x10);
        __AXGetAuxBForDPL2(&data);
        __AXWriteToCommandList(data >> 16);
        __AXWriteToCommandList(data);
        __AXGetAuxBOutputDPL2(&data);
        __AXWriteToCommandList(data >> 16);
        __AXWriteToCommandList(data);
        __AXCommandListCycles += 0xDED;
    } else {
        __AXGetAuxAInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(4);
            __AXWriteToCommandList((data >> 16));
            __AXWriteToCommandList(data);
            __AXGetAuxAOutput(&data);
            __AXWriteToCommandList((data >> 16));
            __AXWriteToCommandList(data);
            __AXCommandListCycles += 0xDED;
        }

        __AXGetAuxBInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(5);
            __AXCommandListCycles += 0xDED;
            __AXWriteToCommandList((data >> 16));
            __AXWriteToCommandList(data);
            __AXGetAuxBOutput(&data);
            __AXWriteToCommandList((data >> 16));
            __AXWriteToCommandList(data);
        }
    }

    if (__AXCompressor) {
        __AXWriteToCommandList(0x12);
        __AXWriteToCommandList(0x8000);
        __AXWriteToCommandList(0xA);
        __AXWriteToCommandList((uptr)__AXCompressorTable >> 16);
        __AXWriteToCommandList((uptr)__AXCompressorTable);
        __AXCommandListCycles += 0xBB8;
    }

    __AXWriteToCommandList(0xE);
    __AXWriteToCommandList(((uptr)sbuffer >> 16));
    __AXWriteToCommandList((uptr)sbuffer);
    __AXWriteToCommandList(((uptr)buffer >> 16));
    __AXWriteToCommandList((uptr)buffer);
    __AXCommandListCycles += 0x2710;
    __AXWriteToCommandList(0xF);
    __AXCommandListCycles += 2;
    DCFlushRange(command_list, sizeof(__AXCommandList[0]));
}

void __AXClInit(void)
{
    __AXClMode = 0;
    __AXCommandListPosition = 0;
    __AXClWrite = &__AXCommandList[0][0];
    __AXCompressor = 1;
}

void AXSetMode(u32 mode)
{
    if (__AXClMode != mode) {
        __AXClMode = mode;
    }
}
