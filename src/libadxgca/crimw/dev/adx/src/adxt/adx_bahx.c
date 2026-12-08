#include "cri/adx_basic.h"

typedef void (*AhxSetInputSjFunc)(AhxDecoder* decoder, SJ* input_sj);
typedef void (*AhxSetDecodedSamplesFunc)(AhxDecoder* decoder, int samples);
typedef void (*AhxTermSupplyFunc)(AhxDecoder* decoder);
typedef void (*AhxExecFunc)(AdxBasicDecoder* adxb);

AhxSetInputSjFunc ahxsetsjifunc = 0;
AhxSetDecodedSamplesFunc ahxsetdecsmplfunc = 0;
AhxTermSupplyFunc ahxtermsupplyfunc = 0;
AhxExecFunc ahxexecfunc = 0;

void ADXB_AhxTermSupply(AdxBasicDecoder* adxb)
{
    if (adxb->ahx_decoder != 0) {
        ahxtermsupplyfunc(adxb->ahx_decoder);
    }
}

void ADXB_ExecOneAhx(AdxBasicDecoder* adxb)
{
    ahxexecfunc(adxb);
}

void ADXB_SetAhxDecSmpl(AdxBasicDecoder* adxb, int samples)
{
    if (adxb->ahx_decoder != 0) {
        ahxsetdecsmplfunc(adxb->ahx_decoder, samples);
    }

    adxb->ahx_max_decoded_samples = samples;
    adxb->ahx_max_decoded_blocks = samples / 96;
}

void ADXB_SetAhxInSj(AdxBasicDecoder* adxb, SJ* input_sj)
{
    if (adxb->ahx_decoder != 0) {
        ahxsetsjifunc(adxb->ahx_decoder, input_sj);
    }
}
