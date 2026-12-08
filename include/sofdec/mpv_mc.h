#ifndef MKD_SOFDEC_MPV_MC_H
#define MKD_SOFDEC_MPV_MC_H

#include "dolphin/types.h"
#include "cri/sj.h"
#include "sofdec/dct_fsri.h"
#include "sofdec/mpv_error.h"

static inline u32 mpvmc_avg_words(u32 left, u32 right)
{
    u32 different = left ^ right;
    return (left & right) + ((different & 0xFEFEFEFE) >> 1) +
           (different & 0x01010101);
}

#define MPV_DECODER_VERSION_SIZE 0x1378U

typedef struct MPVMCContext MPVMCContext;
typedef void (*MPVMCFunction)(MPVMCContext* context);

struct MPVMCContext {
    MPVMCFunction functions08[4];
    u8 field_10[8];
    u8* destination;
    u32 field_1c;
    s32 reference_stride;
    const u8* reference0;
    const u8* reference1;
    u8 field_2c[8];
    MPVMCFunction functions16[4];
};

typedef struct MPVPlaneSet {
    u8* planes[3];
    s16 chroma_stride;
    s16 luma_stride;
} MPVPlaneSet;

typedef struct MPVBlockOffsets {
    s32 chroma;
    s32 luma;
} MPVBlockOffsets;

typedef struct MPVOutputBlock {
    u8* destination;
    s32 stride;
} MPVOutputBlock;

typedef struct MPVOutputBlocks {
    s32 count;
    MPVOutputBlock blocks[6];
} MPVOutputBlocks;

typedef struct MPVMacroblockSources {
    void* field_00;
    s16* residual;
    u8* prediction0;
    u8* prediction1;
} MPVMacroblockSources;

typedef struct MPVMotionInfo {
    s32 full_pel;
    s32 r_size;
    s32 shift;
    s32 limit;
    s32 previous_horizontal;
    s32 previous_vertical;
    s32 horizontal;
    s32 vertical;
    u8 field_20[4];
} MPVMotionInfo;

typedef struct MPVPictureAttributes {
    int width;
    int height;
    int macroblocks_per_row;
    int macroblock_rows;
    int frame_rate_code;
    int temporal_reference;
    int picture_type;
    int drop_frame_flag;
    int time_code_hours;
    int time_code_minutes;
    int time_code_seconds;
    int time_code_pictures;
    int group_count;
    int sequence_header_count;
    int field_38;
    int field_3C;
    int field_40;
    int field_44;
    int bit_rate;
    int vbv_buffer_size;
    s16 field_50;
    s16 field_52;
    u8 field_54;
    s8 field_55;
    s8 field_56;
    s8 field_57;
    u8 field_58;
    u8 aspect_ratio;
    u8 constrained_parameters;
    u8 field_5B;
    u8 field_5C;
    u8 field_5D;
    s8 field_5E;
    s8 field_5F;
    s8 field_60;
    u8 field_61;
    u8 field_62;
    u8 field_63;
    u8 field_64;
    u8 padding_65[0x1B];
} MPVPictureAttributes;

typedef MPVPictureAttributes MPVPictureInfo;

typedef struct MPVFrameBuffers {
    MPVPlaneSet forward;
    MPVPlaneSet backward;
    u8* output_rfb;
    MPVPictureInfo* picture_info;
    s32 decoded_dct_count;
    s32 skipped_dct_count;
} MPVFrameBuffers;

typedef struct MPVBitReader {
    u32 bits;
    u32 next_bits;
    s32 bit_offset;
    const u32* words;
} MPVBitReader;

typedef struct MPVConditionState {
    int conditions[16];
    MPVPictureAttributes picture;
} MPVConditionState;

typedef struct MPVTransformWorkspace {
    DctFsriBlock blocks[6];
    float coefficients[6][64];
} MPVTransformWorkspace;

typedef struct MPVCodingBlock {
    s32 run;
    s32 level;
    s32 sign;
    u32 code_length;
    s32 first_scan;
    s32 current_scan;
    u8 field_18[4];
    void* coefficients;
    const u8* quant_matrix;
    s32 quantizer_scale;
    s32* dc_predictor;
    const u8* dc_size_lut;
} MPVCodingBlock;

typedef struct MPVCodingWorkspace {
    MPVCodingBlock block;
    s32 non_intra_mode;
} MPVCodingWorkspace;

typedef struct MPVUserStream {
    SJ* stream;
    void (*callback)(void* argument, int index);
    void* callback_argument;
} MPVUserStream;

typedef struct MPVPictureUserBuffer {
    void* buffer;
    s32 capacity;
    s32 size;
} MPVPictureUserBuffer;

typedef struct MPVContext MPVContext;
struct MPVContext {
    MPVBitReader bit_reader;
    u32* run_level_8;
    s16* run_level_4;
    s16* run_level_2;
    s16* run_level_1;
    s16* run_level_0a;
    s16* run_level_0b;
    s16* run_level_0c;
    s8* scan;
    s16* dc_sign_masks;
    f32* coefficient_scale;
    u8* vlc_group;
    struct MPVBDECVlcDescriptor* vlc_desc;
    u8* clip_base;
    MPVCodingWorkspace coding;
    DctFsriParams dct_state;
    MPVMCContext mc;
    MPVMacroblockSources sources;
    MPVOutputBlocks output_blocks;
    MPVOutputBlocks secondary_output_blocks;
    s32 state;
    s32 field_18C;
    MPVConditionState condition_state;
    MPVErrorInfo error_info;
    MPVFrameBuffers frame_buffers;
    MPVPlaneSet output;
    u32 aspect_ratio;
    s32 bit_rate;
    s32 vbv_buffer_units;
    u32 constrained_parameters;
    s32 link_flag_0;
    s32 link_flag_1;
    s32 vbv_delay;
    void (*decode_macroblock)(MPVContext*, SJ*);
    void (*skip_macroblocks)(MPVContext*, int);
    s32 (*decode_intra_blocks)(MPVContext*);
    s32 (*decode_nonintra_blocks)(MPVContext*);
    void (*motion_intra)(MPVContext*);
    void (*motion_skipped)(MPVContext*);
    void (*motion_backward)(MPVContext*);
    void (*motion_forward)(MPVContext*);
    void (*motion_bidirect)(MPVContext*);
    s32 field_2E4;
    u32 quantizer_scale;
    MPVMotionInfo forward_motion;
    MPVMotionInfo backward_motion;
    s32 macroblock_index;
    s32 macroblock_row;
    s32 macroblock_column;
    s32 last_macroblock_index;
    u32 field_344;
    s32 cbp_mask;
    s32 dc_predictor_y;
    s32 dc_predictor_cb;
    s32 dc_predictor_cr;
    s32 m2v_mode;
    s32 stc_code_0;
    s32 stc_code_1;
    s32 stc_code_2;
    DctFsriBlock* dct_output_blocks[6];
    MPVTransformWorkspace transform;
    s8 intra_quant_matrix[64];
    s8 nonintra_quant_matrix[64];
    u8 field_D00[0x600];
    s32 field_1300;
    s32 field_1304;
    SJCK header_chunk;
    s32 field_1310;
    s32 field_1314;
    s32 (*decode_intra_block)(void*, void*);
    s32 (*decode_nonintra_block)(void*, void*);
    u8 field_1320[4];
    s32 field_1324;
    u8* y_dc_size;
    u8* chroma_dc_size;
    void* m2v_handle;
    s32 user_data_index;
    MPVUserStream user_streams[4];
    MPVPictureUserBuffer picture_user;
    u8 field_1374[0x0C];
};

RETAIL_LAYOUT_CHECK(MPVMCContextSizeCheck, sizeof(MPVMCContext) == 0x44);
RETAIL_LAYOUT_CHECK(MPVPlaneSetSizeCheck, sizeof(MPVPlaneSet) == 0x10);
RETAIL_LAYOUT_CHECK(MPVBlockOffsetsSizeCheck, sizeof(MPVBlockOffsets) == 0x08);
RETAIL_LAYOUT_CHECK(MPVOutputBlockSizeCheck, sizeof(MPVOutputBlock) == 0x08);
RETAIL_LAYOUT_CHECK(MPVOutputBlocksSizeCheck, sizeof(MPVOutputBlocks) == 0x34);
RETAIL_LAYOUT_CHECK(MPVMacroblockSourcesSizeCheck,
    sizeof(MPVMacroblockSources) == 0x10);
RETAIL_LAYOUT_CHECK(MPVMotionInfoSizeCheck, sizeof(MPVMotionInfo) == 0x24);
RETAIL_LAYOUT_CHECK(MPVConditionStateSizeCheck,
    sizeof(MPVConditionState) == 0xC0);
RETAIL_LAYOUT_CHECK(MPVPictureAttributesSizeCheck,
    sizeof(MPVPictureAttributes) == 0x80);
RETAIL_LAYOUT_CHECK(MPVPictureInfoSizeCheck, sizeof(MPVPictureInfo) == 0x80);
RETAIL_LAYOUT_CHECK(MPVTransformWorkspaceSizeCheck,
    sizeof(MPVTransformWorkspace) == 0x900);
RETAIL_LAYOUT_CHECK(MPVCodingWorkspaceSizeCheck,
    sizeof(MPVCodingWorkspace) == 0x34);
RETAIL_LAYOUT_CHECK(MPVUserStreamSizeCheck, sizeof(MPVUserStream) == 0x0C);
RETAIL_LAYOUT_CHECK(MPVPictureUserBufferSizeCheck,
    sizeof(MPVPictureUserBuffer) == 0x0C);
RETAIL_LAYOUT_CHECK(MPVContextSizeCheck, sizeof(MPVContext) == 0x1380);

int MPV_GetCond(MPVContext* handle, int index, int* value);
int MPV_SetCond(MPVContext* handle, int index, int value);
int MPVLIB_CheckHn(MPVContext* handle);
s32 MPVCDEC_IntraBlocks(MPVContext* context);
s32 MPVCDEC_NintraBlocks(MPVContext* context);
int MPV_Init(int handle_count, void* work);
MPVContext* MPV_Create(void);
int MPV_Destroy(MPVContext* handle);
void MPV_Finish(void);
int MPV_DecodePicAtrSj(void* handle, SJ* stream);
int MPV_DecodePicAtr(MPVContext* handle, SJCK* input,
                     int* consumed_size);
int MPV_GetPicAtr(MPVContext* handle, MPVPictureInfo* picture);
void MPV_GetPicUsr(MPVContext* handle, void** buffer, int* size);
void MPV_SetPicUsrBuf(MPVContext* handle, void* buffer, int capacity);
int MPV_GetBitRate(MPVContext* handle, int* bit_rate);
int MPV_GetVbvBufSiz(MPVContext* handle, int* buffer_size, int* delay,
                     int* byte_rate);
int MPV_DecodeFrmSj(void* handle, SJ* stream,
                    MPVFrameBuffers* buffers);
int MPV_SkipFrmSj(void* handle, SJ* stream);
void MPV_GetDctCnt(MPVContext* handle, int* decoded, int* skipped);
int MPV_GetLinkFlg(MPVContext* handle, int* first, int* second);

void MPVMC08_OneRef1p_TuneC(MPVMCContext* context);
void MPVMC08_OneRefH2_TuneC(MPVMCContext* context);
void MPVMC08_OneRefV2_TuneC(MPVMCContext* context);
void MPVMC08_OneRef4p_TuneC(MPVMCContext* context);
void MPVMC08_Init(MPVMCFunction functions[4]);

void MPVMC16_OneRef1p_TuneC(MPVMCContext* context);
void MPVMC16_OneRefH2_TuneC(MPVMCContext* context);
void MPVMC16_OneRefV2_TuneC(MPVMCContext* context);
void MPVMC16_OneRef4p_TuneC(MPVMCContext* context);
void MPVMC16_Init(MPVMCContext* context);

void MPV_MbCbFn(void);
int MPV_MoveChunk(SJ* stream, int channel, int size);
int MPVHDEC_DecPicture(MPVContext* context, SJ* stream);
int MPV_GoNextDelimSj(SJ* stream);
void MPV_SetUsrSj(
    MPVContext* context, int index, void* stream,
    void (*callback)(void* argument, int index), void* callback_argument);
void MPVHDEC_Init(void);
void MPVFRM_Init(void);
void MPVDEC_DecDpicMb(MPVContext* context, SJ* stream);
void MPVDEC_DecBpicMb(MPVContext* context, SJ* stream);
void MPVDEC_ResetDc(MPVContext* context);
void MPVDEC_ResetMv(MPVMotionInfo* motion);
void MPVDEC_DecPpicMb(MPVContext* context, SJ* stream);
void MPVDEC_DecIpicMb(MPVContext* context, SJ* stream);
int MPVDEC_CheckVersion(const char* version, int object_size, int picture_attribute_size);
void MPVUMC_BpicSkipped(MPVContext* context, int count);
void MPVUMC_PpicSkipped(MPVContext* context, int count);
void MPVUMC_BiDirect(MPVContext* context);
void MPVUMC_Backward(MPVContext* context);
void MPVUMC_Forward(MPVContext* context);
void MPVUMC_SetGqr(void);
void MPVUMC_Intra(MPVContext* context);
void MPVUMC_EndOfFrame(MPVContext* context);
void MPVUMC_InitOutRfb(MPVContext* context);
void MPVUMC_Finish(void);
void MPVUMC_Init(void);
int MPVM2V_DecodeFrm(MPVContext* context, SJ* stream, MPVFrameBuffers* buffers);
int MPVM2V_DecodePicAtr(MPVContext* context, SJ* stream);
void MPVM2V_SetCond(MPVContext* context, int index, int value);
void MPVM2V_Destroy(MPVContext* context);
void* MPVM2V_Create(void);
void MPVM2V_Finish(void);
void MPVM2V_Init(void);
void MPVCMC_SetCcnt(MPVContext* object);
void MPVCMC_InitMcOiRt(MPVContext* object);
void MPVCMC_InitObj(MPVContext* object);
void MPVCMC_Init(void);
void MPVCDEC_InitFrm(MPVContext* context);
#define MPVVLC_VLC_AREA_SIZE 0x5B0

typedef struct MPVBDECVlcDescriptor {
    const s16* table;
    s32 code_length;
} MPVBDECVlcDescriptor;

typedef struct MPVIndexWork {
    u8 field_0x0000[0x1100];
    s16 dc_sign_masks[16];
    s8 scan[64];
    f32 coefficient_scale[64];
    u8 vlc_group[32];
    MPVBDECVlcDescriptor vlc_desc[6];
    u8 vlc[MPVVLC_VLC_AREA_SIZE];
    u8 clip_tbl[0x400];
} MPVIndexWork;

RETAIL_LAYOUT_CHECK(MPVIndexWorkSizeCheck, sizeof(MPVIndexWork) == 0x1C60);

s32 MPVVLC_IsVlcSizErr(void);
void MPVVLC_Init(u8 *vlc, void *ixa);
void MPVBDEC_Init(MPVIndexWork* index_work);

extern s16* mpvvlc_mbai_i_0;
extern s16* mpvvlc_mbai_i_1;
extern s16* mpvvlc_mbai_p_0;
extern s16* mpvvlc_mbai_p_1;
extern s16* mpvvlc_mbai_b_0;
extern s16* mpvvlc_mbai_b_1;
extern s16* mpvvlc_p_mbtype;
extern s16* mpvvlc_b_mbtype;
extern s16* mpvvlc_motion_0;
extern s16* mpvvlc_motion_1;
extern s16* mpvvlc_cbp;
extern u8* mpvvlc_y_dcsiz;
extern u8* mpvvlc_c_dcsiz;
extern u8* mpvvlc2_y_dcsiz;
extern u8* mpvvlc2_c_dcsiz;
extern u32* mpvvlc_run_level_8;
extern s16* mpvvlc_run_level_4;
extern s16* mpvvlc_run_level_2;
extern s16* mpvvlc_run_level_1;
extern s16* mpvvlc_run_level_0a;
extern s16* mpvvlc_run_level_0b;
extern s16* mpvvlc_run_level_0c;
extern u8 mpvbdec_dfl_iqm[64];
extern u8 mpvbdec_zigzag[64];

#endif
