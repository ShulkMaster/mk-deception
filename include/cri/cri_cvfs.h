#ifndef CRI_CRI_CVFS_H
#define CRI_CRI_CVFS_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

int cvFsGetFileSize(const char* filename);
void cvFsExecServer(void);
void cvFsSetDefDev(char* name);
void cvFsCallUsrErrFn(void* object, const char* message, void* handle);

#ifdef __cplusplus
}
#endif

#endif
