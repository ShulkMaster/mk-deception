#ifndef RW_NODEGAMECUBE_H
#define RW_NODEGAMECUBE_H

#include "rw/rpworld_types.h"
#include "rw/rxpipeline.h"
#include "gameware/baresour.h"

typedef struct RxGameCubeAtomicAllInOneInstanceData {
    RWbaresourUnk03* resourceEntry;
    RpMeshHeader* meshHeader;
    int geometryFlags;
    RwRGBAReal ambient;
    int hasAmbient;
    unsigned int lightMask;
    int lightIndex;
    struct RWgcpipeUnk01* callbacks;
} RxGameCubeAtomicAllInOneInstanceData;

typedef void* (*RxGCAtomicInstanceCallBack)(
    void*, RxGameCubeAtomicAllInOneInstanceData*);
typedef RpAtomic* (*RxGCAtomicLightingCallBack)(
    RpAtomic*, RxGameCubeAtomicAllInOneInstanceData*);
typedef void* (*RxGCAtomicRenderCallBack)(
    void*, RxGameCubeAtomicAllInOneInstanceData*);

RWp2coreUnk01* _rpDlAtomicPipelineCreate(
    int pluginId, int pluginData,
    RxGCAtomicInstanceCallBack instanceCallback,
    RxGCAtomicInstanceCallBack reinstanceCallback,
    RxGCAtomicLightingCallBack lightingCallback,
    RxGCAtomicRenderCallBack renderCallback);

#endif
