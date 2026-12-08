#include "movie/mwsfx.h"

void mwPlyFxCnvFrmARGB8888(MwsPlayer* player, MwsFrameInfo* frame,
                           void* output) {
    SfxFrameInfo frame_info;
    SFXHandle* sfx_handle;

    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error("E201195: mwPlyFxCnvFrmARGB8888: handle is invalid.");
    } else if (frame->frame == 0) {
        MWSFSVM_Error("E201196: mwPlyFxCnvFrmARGB8888: getfrm is failed.");
    } else {
        sfx_handle = MWSFSFX_GetSfxHn(player);
        MWSFSFX_CnvFrmInfToSfx(player, frame, &frame_info);
        SFX_CnvFrmARGB8888(sfx_handle, &frame_info, output);
    }
}
