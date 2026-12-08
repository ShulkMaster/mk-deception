#ifndef SOFDEC_SFH_H
#define SOFDEC_SFH_H

#include "dolphin/types.h"

typedef struct SFHHandle SFHHandle;

#ifdef __cplusplus
extern "C" {
#endif

int SFH_AnlyFtrFxType(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrGopM(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrGopN(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrExpand(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrShcFixFlg(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrFixFlg(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrPicType(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyFtrColType(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemPicRate(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemPicSz(SFHHandle* handle, unsigned char stream_id, int* width,
                      int* height);
int SFH_AnlyElemBitRate(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemCodecVid(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemSmpHz(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemChNum(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemLayer(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyElemCodecAud(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_AnlyMaxFrmNum(SFHHandle* handle, int* result);
int SFH_AnlyMaxPlyLenVid(SFHHandle* handle, int* result);
int SFH_AnlyMaxPlyLenAud(SFHHandle* handle, int* result);
int SFH_AnlyByteRate(SFHHandle* handle, int* result);
int SFH_AnlyNumElemPrv(SFHHandle* handle, int* result);
int SFH_AnlyNumElemVid(SFHHandle* handle, int* result);
int SFH_AnlyNumElemAud(SFHHandle* handle, int* result);
int SFH_AnlyNumElemTot(SFHHandle* handle, int* result);
int SFH_AnlyPackSiz(SFHHandle* handle, int* result);
int SFH_AnlyPketSizLen(SFHHandle* handle, int* result);
int SFH_AnlyPackType(SFHHandle* handle, int* result);
int SFH_AnlyHdrSiz(SFHHandle* handle, int* result);
int SFH_AnlyHdrToolVer(SFHHandle* handle, int* major, int* minor);
int SFH_IsEffFtrInf(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_IsExistStmId(SFHHandle* handle, unsigned char stream_id, int* result);
int SFH_IsSfdHeader(SFHHandle* handle, int* result);
void SFH_Destroy(SFHHandle* handle);
SFHHandle* SFH_Create(const void* header, int header_size);
void SFH_Init(int capacity, SFHHandle* objects);
void SFH_Finish(void);

#ifdef __cplusplus
}
#endif

#endif
