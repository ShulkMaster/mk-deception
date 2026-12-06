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
typedef struct RwSphere {
    RwV3d center;
    float radius;
} RwSphere;
RETAIL_LAYOUT_CHECK(RwV2dSizeCheck, sizeof(RwV2d) == 0x08);
RETAIL_LAYOUT_CHECK(RwV3dSizeCheck, sizeof(RwV3d) == 0x0C);
RETAIL_LAYOUT_CHECK(RwSphereSizeCheck, sizeof(RwSphere) == 0x10);
typedef struct RWbastreamUnk02 RWbastreamUnk02;
int RwEngineRegisterPlugin(int, unsigned int,
                               RWCBPluginDefaultConstructor,
                               RWCBPluginDefaultDestructor);
int RwEngineGetPluginOffset(unsigned int pluginID);
#endif
