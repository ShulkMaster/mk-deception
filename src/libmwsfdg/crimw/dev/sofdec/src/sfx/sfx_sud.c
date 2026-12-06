#include "sofdec/sfx.h"
#include "sofdec/sud.h"

int SFX_GetTypeCcs(SFXHandle* decoder) {
    return SUD_AnalyTypeCcs(
        decoder->picture_user_data, decoder->picture_user_data_size);
}

int SFX_GetTypeDivField(SFXHandle* decoder) {
    return SUD_AnalyTypeDivField(
        decoder->picture_user_data, decoder->picture_user_data_size);
}

void SFX_SetPicUsrDat(SFXHandle* decoder, const char* data, int size) {
    decoder->picture_user_data = data;
    decoder->picture_user_data_size = size;
}

void SFXSUD_Finish(void) {
    SUD_Finish();
}

void SFXSUD_Init(void) {
    SUD_Init();
}
