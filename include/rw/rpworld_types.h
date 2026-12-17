#ifndef RW_RPWORLD_TYPES_H
#define RW_RPWORLD_TYPES_H

#include "dolphin/types.h"
#include "rw/rwobject.h"
#include "rw/rwcore_types.h"
#include "gameware/babbox.h"
#include "gameware/baresour.h"
#include "gameware/p2core.h"

typedef struct RpGeometry RpGeometry;
typedef struct RpClump RpClump;
typedef struct RwFrame RwFrame;
typedef struct RpAtomic RpAtomic;
typedef struct RwCamera RwCamera;
typedef struct RWbaworldUnk00 RpWorld;
typedef struct RpMaterial RpMaterial;
typedef struct RpTriangle RpTriangle;
typedef struct RpLight RpLight;
typedef RpLight* (*RpLightCallBack)(RpLight*, void*);

typedef struct RwTexCoords {
    float u;
    float v;
} RwTexCoords;

typedef struct RpMeshHeader {
    unsigned int flags;
    unsigned short numMeshes;
    unsigned short serialNum;
    unsigned int totalIndices;
    unsigned int firstMeshOffset;
} RpMeshHeader;
RETAIL_LAYOUT_CHECK(RpMeshHeaderSizeCheck, sizeof(RpMeshHeader) == 0x10);

typedef RpMaterial* (*RpMaterialCallBack)(RpMaterial*, void*);

struct RpTriangle {
    unsigned short vertIndex[3];
    unsigned short matIndex;
};
RETAIL_LAYOUT_CHECK(RpTriangleSizeCheck, sizeof(RpTriangle) == 0x08);

typedef struct RpSurfaceProperties {
    float ambient;
    float specular;
    float diffuse;
} RpSurfaceProperties;

typedef struct RpMaterial {
    RwTexture* texture;
    RwRGBA color;
    RWp2coreUnk01* pipeline;
    RpSurfaceProperties surface;
    short refCount;
    short pad;
} RpMaterial;
RETAIL_LAYOUT_CHECK(RpMaterialSizeCheck, sizeof(RpMaterial) == 0x1C);

typedef RpAtomic* (*RpAtomicCallBackRender)(RpAtomic* atomic);
typedef RpAtomic* (*RpAtomicCallBack)(RpAtomic* atomic, void* data);
typedef RpClump* (*RpClumpCallBack)(RpClump* clump, void* data);

int RpAtomicRegisterPlugin(
    int size, unsigned int pluginID,
    RWCBPluginDefaultConstructor constructCB,
    RWCBPluginDefaultDestructor destructCB, RWCBPluginDefaultCopy copyCB);
int RpAtomicRegisterPluginStream(
    unsigned int pluginID, RWCBStreamRead readCB,
    RWCBStreamWrite writeCB,
    RWCBStreamSize getSizeCB);
int RpClumpRegisterPlugin(
    int size, unsigned int pluginID,
    RWCBPluginDefaultConstructor constructCB,
    RWCBPluginDefaultDestructor destructCB, RWCBPluginDefaultCopy copyCB);
int RpClumpRegisterPluginStream(
    unsigned int pluginID, RWCBStreamRead readCB,
    RWCBStreamWrite writeCB,
    RWCBStreamSize getSizeCB);

typedef struct RpInterpolator {
    int flags;
    short startMorphTarget;
    short endMorphTarget;
    float time;
    float recipTime;
    float position;
} RpInterpolator;

typedef struct RpMaterialList {
    RpMaterial** materials;
    int numMaterials;
    int space;
} RpMaterialList;
RETAIL_LAYOUT_CHECK(RpMaterialListSizeCheck, sizeof(RpMaterialList) == 0x0C);

RpMaterialList* _rpMaterialListInitialize(RpMaterialList* materialList);
RpMaterial* _rpMaterialListGetMaterial(RpMaterialList* materialList, int index);
RpMaterial* RpMaterialSetTexture(RpMaterial* material, RwTexture* texture);

struct RpAtomic {
    RwObject object;
    RwLLLink frameLink;
    RwObjectHasFrameSyncFunction sync;
    RWbaresourUnk03* repEntry;
    RpGeometry* geometry;
    RwSphere boundingSphere;
    RwSphere worldBoundingSphere;
    RpClump* clump;
    RwLLLink inClumpLink;
    RpAtomicCallBackRender renderCallBack;
    RpInterpolator interpolator;
    unsigned short renderFrame;
    unsigned short reserved62;
    RwLinkList worldSectorsInAtomic;
    RWp2coreUnk01* pipeline;
};
RETAIL_LAYOUT_CHECK(RpAtomicSizeCheck, sizeof(RpAtomic) == 0x70);

static inline RpAtomic* rpAtomicFromClumpNode(RwLLLink* link)
{
    return RW_CONTAINER_OF(link, RpAtomic, inClumpLink);
}

typedef struct RpGeometryChunkInfo {
    unsigned int format;
    int numTriangles;
    int numVertices;
    int numMorphTargets;
} RpGeometryChunkInfo;

typedef struct RpMorphTargetChunkInfo {
    RwSphere sphere;
    int hasVertices;
    int hasNormals;
} RpMorphTargetChunkInfo;

typedef struct RpGeometry {
    RwObject object;
    unsigned int flags;
    unsigned short lockedSinceLastInst;
    short refCount;
    int numTriangles;
    int numVertices;
    int numMorphTargets;
    int numTexCoordSets;
    RpMaterialList matList;
    RpTriangle* triangles;
    void* preLitLum;
    void* texCoords[8];
    RpMeshHeader* meshHeader;
    RWbaresourUnk03* repEntry;
    struct RpMorphTarget* morphTarget;
} RpGeometry;
RETAIL_LAYOUT_CHECK(RpGeometrySizeCheck, sizeof(RpGeometry) == 0x60);

RpGeometry* RpGeometryForAllMaterials(RpGeometry* geometry,
                                      RpMaterialCallBack callback, void* data);
RpGeometry* RpGeometryUnlock(RpGeometry* geometry);
int RpGeometryDestroy(RpGeometry* geometry);
int RpGeometryRegisterPlugin(int size, unsigned int pluginID,
                                 RWCBPluginDefaultConstructor constructCB,
                                 RWCBPluginDefaultDestructor destructCB,
                                 RWCBPluginDefaultCopy copyCB);
RpGeometry* RpGeometryStreamRead(RWbastreamUnk02* stream);

typedef struct RpMorphTarget {
    RpGeometry* parentGeom;
    RwSphere sphere;
    void* verts;
    void* normals;
} RpMorphTarget;
RETAIL_LAYOUT_CHECK(RpMorphTargetSizeCheck, sizeof(RpMorphTarget) == 0x1C);

typedef struct RpClump {
    RwObject object;
    RwLLLink atomicList;
    RwLLLink lightList;
    RwLLLink cameraList;
    RwLLLink inWorldLink;
    RpClumpCallBack callback;
} RpClump;
RETAIL_LAYOUT_CHECK(RpClumpSizeCheck, sizeof(RpClump) == 0x2C);

RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
RpClump* RpClumpRender(RpClump* clump);
RpAtomic* RpAtomicCreate(void);
RpAtomic* RpAtomicSetGeometry(RpAtomic*, RpGeometry*, unsigned int);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
int RpAtomicDestroy(RpAtomic*);
RpClump* RpClumpCreate(void);
int RpClumpDestroy(RpClump*);
RpClump* RpClumpAddAtomic(RpClump*, RpAtomic*);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomicCallBack callback,
                              void* data);

int RpWorldDestroy(RpWorld* world);
RpWorld* RpWorldCreate(RWbabboxUnk00* boundingBox);
RpWorld* RpWorldAddClump(RpWorld* world, RpClump* clump);
RpWorld* RpWorldRemoveClump(RpWorld* world, RpClump* clump);
RpWorld* RpClumpGetWorld(RpClump* clump);
RpWorld* RpWorldForAllLights(RpWorld*, RpLightCallBack, void*);
int RpWorldPluginAttach(void);

#endif
