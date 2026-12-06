#include "dolphin/os/OSCache.h"
#include "cri/adxf_internal.h"

void ADXF_Ocbi(void* address, u32 size)
{
    DCInvalidateRange(address, size);
}
