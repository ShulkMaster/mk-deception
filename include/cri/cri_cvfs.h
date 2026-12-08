#ifndef CRI_CRI_CVFS_H
#define CRI_CRI_CVFS_H

#include "dolphin/types.h"

typedef enum CvFsStatus {
    CVFS_STATUS_IDLE = 0,
    CVFS_STATUS_COMPLETE = 1,
    CVFS_STATUS_TRANSFERRING = 2,
    CVFS_STATUS_ERROR = 3
} CvFsStatus;

typedef void (*CvFsErrorCallback)(void* object, const char* message,
                                  void* handle);

typedef struct CvFsInterface {
    void (*ExecServer)(void);
    void (*EntryErrFunc)(CvFsErrorCallback callback, void* object);
    int (*GetFileSize)(const char* filename);
    int (*GetFreeSize)(void);
    void* (*Open)(const char* filename, void* parameter, int mode);
    void (*Close)(void* object);
    int (*Seek)(void* object, int offset, int origin);
    int (*Tell)(void* object);
    int (*ReqRd)(void* object, int sectors, void* buffer);
    int (*ReqWr)(void* object, int sectors, void* buffer);
    void (*StopTr)(void* object);
    CvFsStatus (*GetStat)(void* object);
    int (*GetSctLen)(void* object);
    void (*SetSctLen)(void* object, int sector_length);
    int (*GetNumTr)(void* object);
    int (*ChangeDir)(const char* dirname);
    int (*IsExistFile)(const char* filename);
    int (*GetNumFiles)(void);
    int (*LoadDirInfo)(const char* dirname, void* info, int count);
    int (*GetMaxByteRate)(void* object);
    int (*MakeDir)(const char* dirname);
    int (*RemoveDir)(const char* dirname);
    int (*DeleteFile)(const char* filename);
    int (*GetFileSizeEx)(const char* filename, void* parameter);
    int (*OptFn1)(void* object, int operation, int arg2, int arg3);
    int (*OptFn2)(void* object, int arg1, int arg2, int arg3);
} CvFsInterface;

typedef CvFsInterface* (*CvFsInterfaceFactory)(void);
typedef struct CvFsObject CvFsObject;

#ifdef __cplusplus
extern "C" {
#endif

int cvFsGetFileSize(const char* filename);
void cvFsExecServer(void);
void cvFsSetDefDev(char* name);
void cvFsCallUsrErrFn(void* object, const char* message, void* handle);
void cvFsEntryErrFunc(CvFsErrorCallback callback, void* object);
void cvFsAddDev(char* name, CvFsInterfaceFactory factory, void* init_parameter);
CvFsStatus cvFsGetStat(CvFsObject* handle);
void cvFsStopTr(CvFsObject* handle);
int cvFsReqRd(CvFsObject* handle, int sectors, void* buffer);
int cvFsSeek(CvFsObject* handle, int offset, int origin);
int cvFsTell(CvFsObject* handle);
void cvFsClose(CvFsObject* handle);
CvFsObject* cvFsOpen(const char* filename, void* parameter, int mode);

#ifdef __cplusplus
}
#endif

#endif
