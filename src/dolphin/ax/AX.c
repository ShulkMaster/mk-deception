#include "dolphin/ax.h"
#include "dolphin/ax/__ax.h"
#include "dolphin/os.h"
#include "dolphin/sdk_build.h"

const char* __AXVersion =
    "<< Dolphin SDK - AX\trelease build: " AX_BUILD_DATE " " AX_RBUILD_TIME " (0x2301) >>";

void AXInitEx(u32 outputBufferMode)
{
    OSRegisterVersion(__AXVersion);
    __AXAllocInit();
    __AXVPBInit();
    __AXSPBInit();
    __AXAuxInit();
    __AXClInit();
    __AXOutInit(outputBufferMode);
}
