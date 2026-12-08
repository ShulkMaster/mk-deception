#include "cri/sj.h"
#include "sofdec/sfx.h"

int SFX_GetColAdj(SFXHandle* handle) {
    return handle->color_adjustment;
}

void SFX_SetColAdj(SFXHandle* handle, int adjustment) {
    handle->color_adjustment = adjustment;
}

void SFX_GetTagInf(SFXHandle* handle, void** tag_data, int* tag_size) {
    if (handle->tag_info_set != 1) {
        *tag_data = 0;
        *tag_size = 0;
        return;
    }
    *tag_data = handle->tag_data;
    *tag_size = handle->tag_size;
}

void SFX_SetTagInf(SFXHandle* handle, void* data, int size) {
    SJCK source;
    SJCK result;
    const char* tag;
    SFXZObject* effect;

    tag = "SFXZ";
    effect = handle->depth;
    handle->tag_data = data;
    handle->tag_size = size;
    source.data = data;
    source.len = size;
    if (SJ_SearchTag(&source, tag, "SFXINFE", &result) == 0) {
        SFXZ_SetTagInf(effect, 0, 0);
    } else {
        SFXZ_SetTagInf(effect, result.data, result.len);
    }
    handle->tag_info_set = 1;
}

void SFX_SetUnitWidth(SFXHandle* handle, int width) {
    handle->unit_width = width;
}

void SFX_SetOutBufSize(SFXHandle* handle, int buffer_size, int buffer_count) {
    handle->output_width = buffer_size;
    handle->output_height = buffer_count;
}

int SFX_GetFxType(SFXHandle* handle) {
    return handle->effect_type;
}

void SFX_SetFxType(SFXHandle* handle, int effect_type) {
    handle->effect_type = effect_type;
}

void SFX_SetCompoMode(SFXHandle* handle, int mode) {
    handle->composition_mode = mode;
}
