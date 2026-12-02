#ifndef MOVIE_MWSFX_H
#define MOVIE_MWSFX_H

#include "sofdec/sfx.h"

typedef struct MwsPlayer MwsPlayer;

typedef struct MwsFrameInfo {
    void* frame; /* +0x00 */
} MwsFrameInfo;

typedef SFXFrameInfo SfxFrameInfo;

#ifdef __cplusplus
extern "C" {
#endif

void mwPlyFxCnvFrmARGB8888(MwsPlayer* player, MwsFrameInfo* frame,
                           void* output);
void mwPlyFxCnvFrmY84C44(MwsPlayer* player, MwsFrameInfo* frame, void* y,
                         void* c);
void mwPlyFxSetOutBufPitchHeight(MwsPlayer* player, int pitch, int height);
int MWSFD_IsEnableHndl(MwsPlayer* player);
void MWSFSVM_Error(const char* message, ...);
SFXHandle* MWSFSFX_GetSfxHn(MwsPlayer* player);
void MWSFSFX_CnvFrmInfToSfx(MwsPlayer* player, MwsFrameInfo* frame,
                            SfxFrameInfo* output);
void SFX_CnvFrmARGB8888(SFXHandle* handle,
                        SfxFrameInfo* frame_info, void* output);
void SFX_CnvFrmY84C44(SFXHandle* handle,
                      SfxFrameInfo* frame_info, void* y, void* c);

#ifdef __cplusplus
}
#endif

#endif
