#ifndef CRI_ADX_BASIC_H
#define CRI_ADX_BASIC_H
#include "dolphin/types.h"
#include "cri/adx_xpnd.h"
#include "cri/sj.h"
typedef struct AdxDecodeParams {
    const unsigned short* input;
    s32 input_blocks;
    s32 channel_count;
    s32 block_size;
    s32 samples_per_block;
    short* pcm_buffer;
    s32 pcm_size;
    s32 pcm_distance;
    s32 write_position;
    s32 room;
    s32 loop_samples;
} AdxDecodeParams;
typedef short* (*AdxGetWriteInfo)(void*, s32*, s32*, s32*);
typedef void (*AdxAddWriteInfo)(void*, s32, s32);
typedef struct AhxDecoder AhxDecoder;
typedef void (*AdxDecodeNotify)(void*, int, int);
typedef struct AdxBasicDecoder {
    short used;
    short header_decoded;
    int status;
    AdxXpnd* expander;
    signed char encoding;
    signed char bits_per_sample;
    signed char channel_count;
    signed char block_length;
    int samples_per_block;
    int sample_rate;
    int total_samples;
    short coefficient;
    int loop_insert_samples;
    short loop_count;
    short loop_type;
    int loop_start_sample;
    int loop_start_offset;
    int loop_end_sample;
    int loop_end_offset;
    int max_channels;
    short* pcm_buffer;
    s32 pcm_size;
    s32 pcm_distance;
    AdxDecodeParams decode;
    int field_74;
    AdxGetWriteInfo get_write_info;
    void* get_write_object;
    AdxAddWriteInfo add_write_info;
    void* add_write_object;
    s32 total_decoded_samples;
    s32 current_write_position;
    s32 decoded_samples;
    s32 decoded_data_length;
    short format_type;
    short raw_format_type;
    short codec_type;
    unsigned char reserved_9E[2];
    short default_key[3];
    short snapshot_key[3];
    short delay_left[2];
    short delay_right[2];
    AhxDecoder* ahx_decoder;
    int ahx_max_decoded_samples;
    int ahx_max_decoded_blocks;
    int ainf_length;
    unsigned char ainf[16];
    short default_out_volume;
    short default_pan[2];
    unsigned char reserved_DA[2];
    void* pl2_context;
    unsigned char reserved_E0[8];
    int last_notified_data_length;
    int field_EC;
    AdxDecodeNotify notify;
    void* notify_object;
} AdxBasicDecoder;

RETAIL_LAYOUT_CHECK(AdxDecodeParamsSizeCheck, sizeof(AdxDecodeParams) == 0x2C);
RETAIL_LAYOUT_CHECK(AdxBasicDecoderSizeCheck, sizeof(AdxBasicDecoder) == 0xF8);

void ADXB_ExecOneAiff(AdxBasicDecoder*);
void ADXB_ExecOneAu(AdxBasicDecoder*);
void ADXB_ExecOneWav(AdxBasicDecoder*);
int ADXB_CheckAiff(const signed char*);
int ADXB_CheckAu(const signed char*);
int ADXB_CheckWav(const signed char*);
int ADXB_DecodeHeaderAiff(AdxBasicDecoder*, signed char*, int);
int ADXB_DecodeHeaderAu(AdxBasicDecoder*, signed char*, int);
int ADXB_DecodeHeaderWav(AdxBasicDecoder*, signed char*, int);

int ADXB_GetFormat(AdxBasicDecoder*);
int ADXB_CheckSpsd(const signed char*);
void ADXB_ExecOneSpsd(AdxBasicDecoder*);
int ADXB_DecodeHeaderSpsd(AdxBasicDecoder*, signed char*, int);
int ADX_DecodeInfoSpsd(signed char*, int, short*, signed char*, signed char*, signed char*, signed char*, int*, int*, int*, short*);

void ADXB_ExecHndl(AdxBasicDecoder* decoder);
void ADXB_ExecOneAdx(AdxBasicDecoder* decoder);
void ADXB_EvokeDecode(AdxBasicDecoder* decoder);
int ADXB_GetDecNumSmpl(AdxBasicDecoder* decoder);
int ADXB_GetDecDtLen(AdxBasicDecoder* decoder);
void ADXB_Reset(AdxBasicDecoder* decoder);
void ADXB_Stop(AdxBasicDecoder* decoder);
void ADXB_Start(AdxBasicDecoder* decoder);
void ADXB_EntryData(AdxBasicDecoder* decoder, signed char* input, int length);
int ADXB_GetStat(AdxBasicDecoder* decoder);
void ADXB_RestoreSnapshot(AdxBasicDecoder* decoder);
void ADXB_TakeSnapshot(AdxBasicDecoder* decoder);
short ADXB_GetDefPan(AdxBasicDecoder* decoder, int channel);
short ADXB_GetDefOutVol(AdxBasicDecoder* decoder);
int ADXB_GetAinfLen(AdxBasicDecoder* decoder);
int ADXB_GetLpEndOfst(AdxBasicDecoder* decoder);
int ADXB_GetLpEndPos(AdxBasicDecoder* decoder);
int ADXB_GetLpStartOfst(AdxBasicDecoder* decoder);
int ADXB_GetLpStartPos(AdxBasicDecoder* decoder);
int ADXB_GetNumLoop(AdxBasicDecoder* decoder);
int ADXB_GetTotalNumSmpl(AdxBasicDecoder* decoder);
int ADXB_GetBlkSmpl(AdxBasicDecoder* decoder);
int ADXB_GetOutBps(AdxBasicDecoder* decoder);
int ADXB_GetNumChan(AdxBasicDecoder* decoder);
int ADXB_GetSfreq(AdxBasicDecoder* decoder);
short* ADXB_GetPcmBuf(AdxBasicDecoder* decoder);
void ADXB_EntryGetWrFunc(AdxBasicDecoder* decoder, AdxGetWriteInfo function, void* object);
int ADXB_DecodeHeader(AdxBasicDecoder* decoder, signed char* input, int length);
void ADXB_SetDefPrm(AdxBasicDecoder* decoder);
int ADXB_DecodeHeaderAdx(AdxBasicDecoder* decoder, signed char* input, int length);
void ADXB_Destroy(AdxBasicDecoder* decoder);
AdxBasicDecoder* ADXB_Create(
    int max_channels, short* pcm_buffer, int pcm_size, int pcm_distance);
void adxb_DefAddWr(void* object, s32 data_length, s32 samples);
short* adxb_DefGetWr(void* object, s32* write_position, s32* room, s32* loop_samples);
void ADXB_Init(void);
void ADXB_ExecOneWav4(AdxBasicDecoder* decoder);
void ADXB_ExecOneWav8(AdxBasicDecoder* decoder);
void ADXB_ExecOneWav16(AdxBasicDecoder* decoder);
int ADX_DecodeInfoWav(
    unsigned char* input, int input_length, short* data_length,
    signed char* encoding, signed char* bits_per_sample,
    signed char* block_length, signed char* channel_count, int* sample_rate,
    int* total_samples, int* samples_per_block, short* codec_type);
void ADXB_ExecOneAuUlaw(AdxBasicDecoder* d);
void ADXB_ExecOneAu8(AdxBasicDecoder* d);
void ADXB_ExecOneAu16(AdxBasicDecoder* d);
void ADXB_ExecOneAiff8(AdxBasicDecoder* d);
void ADXB_ExecOneAiff16(AdxBasicDecoder* d);
void ADXB_AhxTermSupply(AdxBasicDecoder* adxb);
void ADXB_ExecOneAhx(AdxBasicDecoder* adxb);
void ADXB_SetAhxDecSmpl(AdxBasicDecoder* adxb, int samples);
void ADXB_SetAhxInSj(AdxBasicDecoder* adxb, SJ* input_sj);
#endif
