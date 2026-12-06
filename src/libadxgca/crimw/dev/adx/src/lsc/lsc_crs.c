#include "cri/sj.h"
#include "cri/lsc.h"

void LSC_UnlockCrs(void)
{
    SJCRS_Unlock();
}

void LSC_LockCrs(void)
{
    SJCRS_Lock();
}
