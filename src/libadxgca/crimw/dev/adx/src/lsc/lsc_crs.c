#include "cri/sj.h"
#include "cri/lsc.h"

void LSC_UnlockCrs(s32* state)
{
    SJCRS_Unlock();
}

void LSC_LockCrs(s32* state)
{
    SJCRS_Lock();
}
