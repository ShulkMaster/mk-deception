#ifndef CRI_ADX_BASIC_H
#define CRI_ADX_BASIC_H
#include "dolphin/types.h"
#include "cri/adx_xpnd.h"
typedef struct AdxDecodeParams {
    const unsigned short* input;
    long input_blocks;
    long channel_count;
    long block_size;
    long samples_per_block;
    short* pcm_buffer;
    long pcm_size;
    long pcm_distance;
    long write_position;
    long room;
    long loop_samples;
} AdxDecodeParams;
typedef short* (*AdxGetWriteInfo)(void*, long*, long*, long*);
typedef void (*AdxAddWriteInfo)(void*, long, long);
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
    long pcm_size;
    long pcm_distance;
    AdxDecodeParams decode;
    int field_74;
    AdxGetWriteInfo get_write_info;
    void* get_write_object;
    AdxAddWriteInfo add_write_info;
    void* add_write_object;
    long total_decoded_samples;
    long current_write_position;
    long decoded_samples;
    long decoded_data_length;
    short format_type;
    short raw_format_type;
    short codec_type;
} AdxBasicDecoder;

RETAIL_LAYOUT_CHECK(AdxDecodeParamsSizeCheck, sizeof(AdxDecodeParams) == 0x2C);
RETAIL_LAYOUT_CHECK(AdxBasicDecoderSizeCheck, sizeof(AdxBasicDecoder) == 0xA0);

typedef struct AhxDecoder AhxDecoder;
typedef void (*AdxDecodeNotify)(void*, int, int);

/* RE4's ADXB_OBJ confirms the +0xA0 keys and reserved +0xDA/+0xE0 spans;
 * MKD's decoder uses the same 0xF8 extent across ADXB and ADXSJD. */
typedef struct AdxBasicDecoderExt {
    AdxBasicDecoder base;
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
} AdxBasicDecoderExt;

RETAIL_LAYOUT_CHECK(AdxBasicDecoderExtSizeCheck,
    sizeof(AdxBasicDecoderExt) == 0xF8);

void ADXB_ExecOneAiff(AdxBasicDecoder*);
void ADXB_ExecOneAu(AdxBasicDecoder*);
void ADXB_ExecOneWav(AdxBasicDecoder*);
int ADXB_CheckAiff(const signed char*);
int ADXB_CheckAu(const signed char*);
int ADXB_CheckWav(const signed char*);
int ADXB_DecodeHeaderAiff(AdxBasicDecoder*, signed char*, int);
int ADXB_DecodeHeaderAu(AdxBasicDecoder*, signed char*, int);
int ADXB_DecodeHeaderWav(AdxBasicDecoder*, signed char*, int);

int ADXB_GetFormat(AdxBasicDecoderExt*);
int ADXB_CheckSpsd(const signed char*);
void ADXB_ExecOneSpsd(AdxBasicDecoder*);
int ADXB_DecodeHeaderSpsd(AdxBasicDecoder*, signed char*, int);
int ADX_DecodeInfoSpsd(signed char*, int, short*, signed char*, signed char*, signed char*, signed char*, int*, int*, int*, short*);
#endif
