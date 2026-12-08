#include "cri/adxt_internal.h"
#include "cri/sj.h"
#include "runtime/cstring.h"
#include "cri/adx_sje.h"
#include "cri/adx_tlk.h"

extern unsigned char adxt_dmybuf[0x40];
extern unsigned char adxt_hdbuf[0x400];

void ADXT_InsertHdrSfa(ADXTHandle* decoder, int channels,
                       int sample_rate, int sample_count)
{
    SJ* inputs[2];
    SJCK header;
    SJCK destination;
    SJ* header_stream;
    SJ* destination_stream;
    AdxSjeHandle* encoder;

    ADXSJE_Init();
    header_stream = SJRBF_Create(adxt_hdbuf, sizeof(adxt_hdbuf), 0);
    inputs[0] = SJMEM_Create(adxt_dmybuf, 0x20);
    inputs[1] = SJMEM_Create(adxt_dmybuf + 0x20, 0x20);
    destination_stream = decoder->input_sj;
    encoder = ADXSJE_Create(2, inputs, header_stream);
    ADXSJE_SetConfigSfa(encoder, channels, sample_rate, sample_count);
    ADXSJE_Start(encoder);
    ADXSJE_ExecServer();

    SJ_GetChunk(header_stream, 1, sizeof(adxt_hdbuf), &header);
    if (header.len == 0) {
        for (;;) {
        }
    }
    SJ_GetChunk(destination_stream, 0, header.len, &destination);
    if (destination.len < header.len) {
        for (;;) {
        }
    }
    memcpy(destination.data, header.data, header.len);
    SJ_PutChunk(header_stream, 0, &header);
    SJ_PutChunk(destination_stream, 1, &destination);

    ADXSJE_Stop(encoder);
    ADXSJE_Destroy(encoder);
    SJ_Destroy(header_stream);
    SJ_Destroy(inputs[1]);
    SJ_Destroy(inputs[0]);
    ADXSJE_Finish();
}

unsigned char adxt_hdbuf[0x400];
unsigned char adxt_dmybuf[0x40];
