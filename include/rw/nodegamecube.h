#ifndef RW_NODEGAMECUBE_H
#define RW_NODEGAMECUBE_H

#include "rw/rpworld_types.h"
#include "rw/rxpipeline.h"
#include "gameware/baresour.h"

typedef struct RwGameCubeLightingData {
    unsigned char reserved_0x00[0x0C];
    RwRGBAReal ambient;
    int hasAmbient;
    unsigned int lightMask;
    int lightIndex;
} RwGameCubeLightingData;
typedef struct RxGameCubeAtomicAllInOneInstanceData {
    RWbaresourUnk03* resourceEntry;
    RpMeshHeader* meshHeader;
    int geometryFlags;
    RwRGBAReal ambient;
    int hasAmbient;
    unsigned int lightMask;
    int lightIndex;
    void* morphData;
} RxGameCubeAtomicAllInOneInstanceData;

typedef struct RxGameCubeWorldSectorAllInOneInstanceData {
    RWbaresourUnk03* resourceEntry;
    RpMeshHeader* meshHeader;
    unsigned int worldFlags;
    RwRGBAReal ambient;
    int hasAmbient;
    unsigned int lightMask;
    int lightIndex;
} RxGameCubeWorldSectorAllInOneInstanceData;

typedef void* (*RxGCAtomicInstanceCallBack)(
    void*, RxGameCubeAtomicAllInOneInstanceData*);
typedef RpAtomic* (*RxGCAtomicLightingCallBack)(
    RpAtomic*, RwGameCubeLightingData*);
typedef void* (*RxGCAtomicRenderCallBack)(
    void*, RxGameCubeAtomicAllInOneInstanceData*);

typedef RpWorldSector* (*RxGCSectorInstanceCallBack)(
    RpWorldSector*, RWbaresourUnk03**);
typedef RpWorldSector* (*RxGCSectorLightingCallBack)(
    RpWorldSector*, RwGameCubeLightingData*);
typedef RpWorldSector* (*RxGCSectorRenderCallBack)(
    RpWorldSector*, RxGameCubeWorldSectorAllInOneInstanceData*);

RWp2coreUnk01* _rpDlAtomicPipelineCreate(
    int pluginId, int pluginData,
    RxGCAtomicInstanceCallBack instanceCallback,
    RxGCAtomicInstanceCallBack reinstanceCallback,
    RxGCAtomicLightingCallBack lightingCallback,
    RxGCAtomicRenderCallBack renderCallback);
void* _rxGCAtomicDefaultInstanceCallback(
    void*, RxGameCubeAtomicAllInOneInstanceData*);
void* _rxGCDefaultRenderCallback(
    void*, RxGameCubeAtomicAllInOneInstanceData*);

RWp2coreUnk01* _rpDlSectorPipelineCreate(
    unsigned int pluginId, unsigned int pluginData,
    RxGCSectorInstanceCallBack instanceCallback,
    RxGCSectorInstanceCallBack reinstanceCallback,
    RxGCSectorLightingCallBack lightingCallback,
    RxGCSectorRenderCallBack renderCallback);
RpWorldSector* _rxGCSectorDefaultLightingCallback(
    RpWorldSector* sector, RwGameCubeLightingData* lighting);
RpWorldSector* _rxGCSectorDefaultInstanceCallback(
    RpWorldSector* sector, RWbaresourUnk03** resourceEntry);
RWp2coreUnk03* RxNodeDefinitionGetGameCubeWorldSectorAllInOne(void);

#endif
