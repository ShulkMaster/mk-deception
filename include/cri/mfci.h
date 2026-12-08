#ifndef CRI_MFCI_H
#define CRI_MFCI_H

#include "dolphin/types.h"
#include "cri/cri_cvfs.h"

#ifdef __cplusplus
extern "C" {
#endif

int mfCiGetNumTr(void* object);
void mfCiSetSctLen(void* object, int sector_length);
int mfCiGetSctLen(void* object);
void mfCiStopTr(void* object);
int mfCiReqRd(void* object, int sectors, void* buffer);
int mfCiTell(void* object);
int mfCiSeek(void* object, int offset, int origin);
void mfCiClose(void* object);
void* mfCiOpen(const char* filename, void* parameter, int mode);
int mfCiGetFileSize(const char* filename);
void mfCiExecServer(void);
CvFsInterface* mfCiGetInterface(void);

#ifdef __cplusplus
}
#endif

#endif
