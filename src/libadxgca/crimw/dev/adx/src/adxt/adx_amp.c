#include "cri/sj.h"
#include "dolphin/types.h"
#include "runtime/cstring.h"
#include "cri/adx_crs.h"
#include "cri/adx_amp.h"

void ADXAMP_SetSfreq(ADXAMP amp, s32 sfreq)
{
    amp->sfreq = sfreq;
}

void ADXAMP_Stop(ADXAMP amp)
{
    amp->stat = 0;
}

void ADXAMP_Start(ADXAMP amp)
{
    SJCK chunk;
    SJ* stream;
    s32 channel;

    for (channel = 0; channel < amp->maxnch; channel++) {
        amp->total_exsmpl[channel] = 0;
    }

    amp->frm_no = 0;

    for (channel = 0; channel < amp->maxnch; channel++) {
        stream = amp->sji[channel];
        SJ_Reset(stream);
        SJ_GetChunk(stream, 0, SJ_GetNumData(stream, 0), &chunk);
        memset(chunk.data, 0, chunk.len);
        SJ_UngetChunk(stream, 0, &chunk);
    }

    for (channel = 0; channel < amp->maxnch; channel++) {
        stream = amp->sjo[channel];
        SJ_Reset(stream);
        SJ_GetChunk(stream, 0, SJ_GetNumData(stream, 0), &chunk);
        memset(chunk.data, 0, chunk.len);
        SJ_UngetChunk(stream, 0, &chunk);
    }

    amp->stat = 2;
}

void ADXAMP_Destroy(ADXAMP amp)
{
    if (amp != 0) {
        ADXCRS_Lock();
        memset(amp, 0, sizeof(*amp));
        ADXCRS_Unlock();
    }
}
