#ifndef CRI_GCCI_H
#define CRI_GCCI_H

#include "dolphin/types.h"
#include "cri/cri_cvfs.h"

typedef struct DVDFileInfo DVDFileInfo;

#ifdef __cplusplus
extern "C" {
#endif

extern int gcg_ci_rdmode[1];
extern char gcg_ci_root_dir[256];

void gcci_rd_cbfn(s32 result, DVDFileInfo* file_info);
int gcCiGetNumTr(void* object);
void gcCiSetSctLen(void* object, int sector_length);
int gcCiGetSctLen(void* object);
void gcCiStopTr(void* object);
int gcCiReqRd(void* object, int sectors, void* buffer);
int gcCiTell(void* object);
int gcCiSeek(void* object, int offset, int origin);
void gcCiClose(void* object);
void* gcCiOpen(const char* filename, void* parameter, int mode);
int gcCiGetFileSize(const char* filename);
void gcCiExecServer(void);
void gcCiSetRdMode(int unused0, int unused1, int unused2, int mode);
CvFsInterface* gcCiGetInterface(void);

#ifdef __cplusplus
}
#endif

#endif
