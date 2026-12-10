#ifndef SHADOW_H
#define SHADOW_H

#include "rw/rwcamera_internal.h"

typedef struct PlyrPdata PlyrPdata;
typedef struct RpClump RpClump;
typedef struct MkObj MkObj;

void init_shadow(PlyrPdata* owner, MkObj* object);
void UpdateShadow(MkObj* fighter, PlyrPdata* owner, MkObj* object);
int UpdateShadowCameraLightSource(const float* angles);
void destroy_shadow_system(void);
void TearDownShadow(PlyrPdata* owner);
void shadow_set_new_ground_plane(PlyrPdata* owner, MkObj* ground, float y);
int SetupShadow(PlyrPdata* owner);
int init_shadow_system(void);

int ShadowRasterBlur(RwRaster* srcRaster, RwRaster* dstRaster,
                     RwCamera* ipCamera, unsigned int passCount);
RwCamera* ShadowCameraUpdate(RwCamera* camera, RpClump* clump, int clear);

extern float ShadowStrength;

#endif
