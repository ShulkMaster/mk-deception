#ifndef RW_RWCAMERA_INTERNAL_H
#define RW_RWCAMERA_INTERNAL_H

#include "rw/rwcore_types.h"
#include "gameware/babbox.h"

typedef struct RwCamera RwCamera;
struct RpWorld;

typedef struct RwPlane {
    RwV3d normal;
    float distance;
} RwPlane;

typedef struct RwFrustumPlane {
    RwPlane plane;
    unsigned char closestX;
    unsigned char closestY;
    unsigned char closestZ;
    unsigned char field_0x13;
} RwFrustumPlane;

typedef RwCamera* (*RwCameraBeginUpdateFunc)(RwCamera* camera);
typedef RwCamera* (*RwCameraEndUpdateFunc)(RwCamera* camera);

struct RwCamera {
    RwObjectHasFrame object;
    int projectionType;
    RwCameraBeginUpdateFunc beginUpdate;
    RwCameraEndUpdateFunc endUpdate;
    RwMatrix viewMatrix;
    RwRaster* frameBuffer;
    RwRaster* zBuffer;
    RwV2d viewWindow;
    RwV2d recipViewWindow;
    RwV2d viewOffset;
    float nearPlane;
    float farPlane;
    float fogPlane;
    float zScale;
    float zShift;
    RwFrustumPlane frustumPlanes[6];
    RWbabboxUnk00 frustumBoundBox;
    RwV3d frustumCorners[8];
};

#ifdef __cplusplus
extern "C" {
#endif

RwCamera* RwCameraCreate(void);
int RwCameraDestroy(RwCamera* camera);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color, int clearMode);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
int RwCameraRegisterPlugin(int size, unsigned int pluginID,
                           RWCBPluginDefaultConstructor constructCB,
                           RWCBPluginDefaultDestructor destructCB,
                           RWCBPluginDefaultCopy copyCB);
int RwCameraFrustumTestSphere(const RwCamera* camera,
                              const RwSphere* sphere);
RwCamera* RwCameraSetViewWindow(RwCamera* camera,
                                const RwV2d* viewWindow);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* device,
                             unsigned int flags);
struct RpWorld* RwCameraGetWorld(const RwCamera* camera);
struct RpWorld* RpWorldAddCamera(struct RpWorld* world, RwCamera* camera);
struct RpWorld* RpWorldRemoveCamera(struct RpWorld* world, RwCamera* camera);
void* _rwCameraOpen(void* instance, int offset, int size);
void* _rwCameraClose(void* instance, int offset, int size);

#ifdef __cplusplus
}
#endif

static inline RwFrame* rwCameraParentFrame(const RwCamera* camera)
{
    return (RwFrame*)camera->object.object.parent;
}

#endif
