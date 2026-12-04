#ifndef _DOLPHIN_OSMUTEX
#define _DOLPHIN_OSMUTEX

#include "dolphin/types.h"
#include "platform/os_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
BOOL OSTryLockMutex(OSMutex* mutex);
void OSInitCond(OSCond* cond);
void OSWaitCond(OSCond* cond, OSMutex* mutex);
void OSSignalCond(OSCond* cond);

#ifdef __cplusplus
}
#endif

#endif
