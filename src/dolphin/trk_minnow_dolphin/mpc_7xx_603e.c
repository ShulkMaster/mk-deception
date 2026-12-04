#include "PowerPC_EABI_Support/MetroTRK/trk.h"
#include "runtime/asm_sequences.inc"
#include "TRK_MINNOW_DOLPHIN/ppc/Generic/targimpl.h"


asm void TRKSaveExtended1Block(void)
{
    SEQ_TRKSaveExtended1Block();
}

asm void TRKRestoreExtended1Block(void)
{
    SEQ_TRKRestoreExtended1Block();
}
