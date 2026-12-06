#include "cri/ax_rna.h"
#include "cri/sj.h"

void GCRNA_UnlockCs(void)
{
    SJCRS_Unlock();
}

void GCRNA_LockCs(void)
{
    SJCRS_Lock();
}
