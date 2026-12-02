#include "cri/adxt_internal.h"

extern s32 ADXSTM_GetStat(ADXStream* stream);
extern void ADXSTM_StopNw(ADXStream* stream);
extern void ADXSTM_ReleaseFileNw(ADXStream* stream);
extern s32 ADXSTM_Start(ADXStream* stream);
extern void ADXSTM_BindFileNw(ADXStream* stream, const char* filename,
                              void* directory, s32 file_offset,
                              s32 file_sectors);
extern void ADXSTM_SetEos(ADXStream* stream, s32 sector_count);
extern void ADXSTM_Destroy(ADXStream* stream);
extern ADXStream* ADXSTM_Create(SJ* sj, s32 priority);
extern s32 ADXSTM_SetBufSize(ADXStream* stream, s32 minimum_size, s32 maximum_size);

int MWSTM_GetStat(ADXStream* stream)
{
    return ADXSTM_GetStat(stream);
}

void MWSTM_ReqStop(ADXStream* stream)
{
    ADXSTM_StopNw(stream);
    ADXSTM_ReleaseFileNw(stream);
}

int MWSTM_ReqStart(ADXStream* stream)
{
    return ADXSTM_Start(stream);
}

void MWSTM_SetFileRange(ADXStream* stream, const char* filename,
                        void* directory, int file_offset, int file_sectors)
{
    ADXSTM_ReleaseFileNw(stream);
    ADXSTM_BindFileNw(stream, filename, directory, file_offset, file_sectors);
    ADXSTM_SetEos(stream, file_sectors);
}

void MWSTM_Destroy(ADXStream* stream)
{
    ADXSTM_Destroy(stream);
}

ADXStream* MWSTM_Create(void* source)
{
    return ADXSTM_Create(source, 0);
}

void MWSTM_SetFlowLimit(ADXStream* stream, int minimum_size, int maximum_size)
{
    if (stream != 0) {
        ADXSTM_SetBufSize(stream, minimum_size, maximum_size);
    }
}

int MWSTM_IsFsStatErr(ADXStream* stream)
{
    return ADXSTM_GetStat(stream) == 4;
}

int MWSTM_FinishStatic(void)
{
    return 0;
}

int MWSTM_InitStatic(void)
{
    return 0;
}
