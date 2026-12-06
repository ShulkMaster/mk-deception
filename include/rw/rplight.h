#ifndef RW_RPLIGHT_H
#define RW_RPLIGHT_H

#include "dolphin/types.h"
#include "rw/rwtypehf.h"

typedef enum RpLightType {
    rpNALIGHTTYPE = 0,
    rpLIGHTDIRECTIONAL = 1,
    rpLIGHTAMBIENT = 2,
    rpLIGHTPOINT = 0x80,
    rpLIGHTSPOT = 0x81,
    rpLIGHTSPOTSOFT = 0x82
} RpLightType;

typedef struct RpLight {
    RwObjectHasFrame object;
    float radius;
    RwRGBAReal color;
    float minusCosAngle;
    RwLinkList worldSectorsInLight;
    RwLLLink inWorld;
    unsigned short lightFrame;
    unsigned short reserved3E;
} RpLight;

RETAIL_LAYOUT_CHECK(RpLightInWorldOffsetCheck,
    RW_OFFSET_OF(RpLight, inWorld) == 0x34);
RETAIL_LAYOUT_CHECK(RpLightSizeCheck, sizeof(RpLight) == 0x40);

static inline int rpLightObjectType(const RpLight* light)
{
    return light->object.object.subType;
}

static inline RwFrame* rpLightParentFrame(const RpLight* light)
{
    return (RwFrame*)light->object.object.parent;
}

RpLight* RpLightCreate(int type);
int RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
RpLight* RpLightSetRadius(RpLight* light, float radius);
float RpLightGetConeAngle(const RpLight* light);
RpLight* RpLightSetConeAngle(RpLight* light, float angle);
int RpLightRegisterPlugin(int size, unsigned int pluginID,
                              RWCBPluginDefaultConstructor constructCB,
                              RWCBPluginDefaultDestructor destructCB,
                              RWCBPluginDefaultCopy copyCB);
void* _rpLightOpen(void* instance, int offset, int size);
void* _rpLightClose(void* instance, int offset, int size);
struct RpWorld* RpLightGetWorld(const RpLight* light);
struct RpWorld* RpWorldAddLight(struct RpWorld* world, RpLight* light);
struct RpWorld* RpWorldRemoveLight(struct RpWorld* world, RpLight* light);

#endif
