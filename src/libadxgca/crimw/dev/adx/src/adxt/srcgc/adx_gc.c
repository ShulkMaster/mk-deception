#include "cri/adxt_internal.h"
#include "cri/adx_rna.h"
#include "cri/adx_sugc.h"

void ADXGC_SetAdjsfreqFlg(ADXTHandle* handle, int enabled)
{
    ADXRNA_SetAdjsfreqFlg(handle->rna, enabled);
}
