#include "dolphin/os/OSCache.h"

void ADXF_Ocbi(void* address, u32 size)
{
    DCInvalidateRange(address, size);
}
