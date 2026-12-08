#ifndef MOVIE_MWSFX_H
#define MOVIE_MWSFX_H

#include "sofdec/sfx.h"

typedef struct MwsPlayer MwsPlayer;
typedef struct SJ SJ;

typedef struct MwsTransportPair {
    int first;
    int second;
} MwsTransportPair;

typedef struct MwsTransportFrameInfo {
    MwsTransportPair pairs[7];
} MwsTransportFrameInfo;

typedef struct MwsFrameInfo {
    void* frame;
    int frame_structure;
    int width;
    int height;
    int macroblocks_per_row;
    int macroblock_rows;
    int picture_type;
    int frame_rate;
    int display_time;
    int display_time_source;
    int display_scale;
    int picture_order;
    int presentation_time;
    int presentation_source;
    int decoded_dct_count;
    int skipped_dct_count;
    void* picture_user_data;
    int picture_user_size;
    int display_mode;
    int reserved_4C;
    MwsTransportFrameInfo transport;
} MwsFrameInfo;

RETAIL_LAYOUT_CHECK(MwsFrameInfoSizeCheck, sizeof(MwsFrameInfo) == 0x88);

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

void MWSFSFX_DecideCompoMode(MwsPlayer* player);
int MWSFD_IsFrmDivField(MwsPlayer* player);
int MWSFSFX_IsFrmCcs(MwsPlayer* player);
void MWSFSFX_SetPicUsrDat(MwsPlayer* player, const char* data, int size);
void MWSFTAG_UpdateTagInf(MwsPlayer* player);
void MWSFTAG_ResetAinfSj(MwsPlayer* player);
void MWSFTAG_InitTagInf(MwsPlayer* player);
int MWSFTAG_SetAinfSj(MwsPlayer* player);
void MWSFTAG_DestroyAinfSj(MwsPlayer* player);
SJ* MWSFTAG_CreateAinfSj(MwsPlayer* player);
void MWSFD_SetColAdj(MwsPlayer* player, int adjustment);
void MWSFSFX_SetColAdj(MwsPlayer* player, int adjustment);
void MWSFSFX_SetFxType(MwsPlayer* player, int type);
void MWSFSFX_SetCompoMode(MwsPlayer* player, int mode);
void MWSFSFX_Destroy(SFXHandle* sfx);
SFXHandle* MWSFSFX_Create(void* buffer, int buffer_size, int width, int height);
int MWSFSFX_CalcHnWorkSiz(int width, int height);
void MWSFSFX_Finish(void);
void MWSFSFX_Init(void);

#ifdef __cplusplus
}
#endif

#endif
