#ifndef RW_RPSKIN_H
#define RW_RPSKIN_H

#include "rw/rwplcore.h"
#include "gameware/bamemory.h"
#include "gameware/baresour.h"
#include "gameware/bsplit.h"
#include "gameware/p2core.h"

typedef struct RpAtomic RpAtomic;
typedef struct RpGeometry RpGeometry;
typedef struct RpHAnimHierarchy RpHAnimHierarchy;
typedef struct RpSkin RpSkin;
typedef struct RwMatrix RwMatrix;
typedef struct RxGameCubeAtomicAllInOneInstanceData
    RxGameCubeAtomicAllInOneInstanceData;

typedef union RwMatrixWeights {
    struct {
        float w0;
        float w1;
        float w2;
        float w3;
    };
    float values[4];
} RwMatrixWeights;

struct RpSkin {
    unsigned int numBones;
    unsigned int numUsedBones;
    unsigned char* usedBoneList;
    RwMatrix* skinToBoneMatrices;
    unsigned int maxNumWeights;
    unsigned int* vertexBoneIndices;
    RwMatrixWeights* vertexBoneWeights;
    void* nativeData;
    void* nativeData2;
    void* platformWeights;
    void* platformIndices;
    unsigned int platformData;
    RWbsplitUnk00 splitData;
    void* skinData;
};

typedef struct RpSkinGlobals {
    int engineOffset;
    int atomicOffset;
    int geometryOffset;
    RwMatrix* alignedScratchMemory;
    void* scratchMemory;
    unsigned int reserved_0x14;
    RWbamemoryUnk00* skinFreeList;
    unsigned int reserved_0x1C;
    int numInstances;
    RWp2coreUnk01* pipelines[2];
    unsigned char reserved_0x2C[0x10];
} RpSkinGlobals;

extern RpSkinGlobals _rpSkinGlobals;

void* _rpSkinInstanceCallback(
    void* object, RxGameCubeAtomicAllInOneInstanceData* instanceData);
void* _rpSkinAtomicReinstanceCallBack(
    void* object, RxGameCubeAtomicAllInOneInstanceData* instanceData);
void _rpSkinLoadMatrix(RwMatrix* matrix, unsigned int index, int count);

typedef enum RpSkinType {
    rpSKINTYPEGENERIC = 1,
    rpSKINTYPEMATFX = 2,
    rpSKINTYPETOON = 3
} RpSkinType;

int RpSkinPluginAttach(void);
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic,
                                        RpHAnimHierarchy* hierarchy);
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);
RpGeometry* RpSkinGeometrySetSkin(RpGeometry* geometry, RpSkin* skin);
RwMatrix* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
RpAtomic* RpSkinAtomicSetType(RpAtomic* atomic, RpSkinType type);
RWp2coreUnk01* RpSkinGetGameCubePipeline(RpSkinType type);

#endif
