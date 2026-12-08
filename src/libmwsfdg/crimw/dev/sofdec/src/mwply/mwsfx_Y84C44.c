#include "movie/mwsfx.h"

void mwPlyFxCnvFrmY84C44(MwsPlayer* player, MwsFrameInfo* frame, void* y,
                         void* c) {
    SfxFrameInfo frame_info;
    SFXHandle* sfx_handle;

    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error("E201199: mwPlyFxCnvFrmYUV422: handle is invalid.");
    } else if (frame->frame == 0) {
        MWSFSVM_Error("E2011910: mwPlyFxCnvFrmYUV422: getfrm is failed.");
    } else {
        sfx_handle = MWSFSFX_GetSfxHn(player);
        MWSFSFX_CnvFrmInfToSfx(player, frame, &frame_info);
        SFX_CnvFrmY84C44(sfx_handle, &frame_info, y, c);
    }
}
