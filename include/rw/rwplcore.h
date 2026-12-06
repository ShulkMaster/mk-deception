#ifndef RW_RWPLCORE_H
#define RW_RWPLCORE_H

#include "dolphin/types.h"
#include "gameware/batkbin.h"
#include "gameware/batkreg.h"

typedef union RwSplitBits {
    float nReal;
    volatile int nInt;
    volatile unsigned int nUInt;
} RwSplitBits;
#ifndef NULL
#define NULL 0
#endif
typedef struct RwModuleInfo { int globalsOffset; int numInstances; } RwModuleInfo;
typedef struct RwV2d { float x; float y; } RwV2d;
typedef struct RwV3d { float x; float y; float z; } RwV3d;
typedef struct RwBBox { RwV3d sup; RwV3d inf; } RwBBox;
typedef struct RwSphere {
    RwV3d center;
    float radius;
} RwSphere;
RETAIL_LAYOUT_CHECK(RwV2dSizeCheck, sizeof(RwV2d) == 0x08);
RETAIL_LAYOUT_CHECK(RwV3dSizeCheck, sizeof(RwV3d) == 0x0C);
RETAIL_LAYOUT_CHECK(RwBBoxSizeCheck, sizeof(RwBBox) == 0x18);
RETAIL_LAYOUT_CHECK(RwSphereSizeCheck, sizeof(RwSphere) == 0x10);
typedef struct RWbastreamUnk02 RWbastreamUnk02;
typedef void* (*RwPluginObjectCopy)(void*, const void*, int, int);
typedef RWbastreamUnk02* (*RwPluginDataChunkReadCallBack)(RWbastreamUnk02*, int,
                                                          void*, int, int);
typedef RWbastreamUnk02* (*RwPluginDataChunkWriteCallBack)(RWbastreamUnk02*, int,
                                                           const void*, int, int);
typedef int (*RwPluginDataChunkGetSizeCallBack)(const void*, int, int);
int RwEngineRegisterPlugin(int, unsigned int,
                               RWCBPluginDefaultConstructor,
                               RWCBPluginDefaultDestructor);
int RwEngineGetPluginOffset(unsigned int pluginID);
#endif
