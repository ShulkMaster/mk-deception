#ifndef LIGHT_H
#define LIGHT_H

#include "dolphin/types.h"
#include "rw/rplight.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"
#include "math/gxVect.h"

typedef struct MkObj MkObj;
typedef struct LightDef LightDef;
typedef struct LightPdata LightPdata;
typedef struct MkxRpLight MkxRpLight;

struct LightDefAmbient {
    int type;
    MkProcEntryFn procFn;
    int flags;
    RwRGBAReal color;
};

struct LightDefDirectional {
    int type;
    MkProcEntryFn procFn;
    int flags;
    RwRGBAReal color;
    Vec angles;
};

struct LightDefPoint {
    int type;
    MkProcEntryFn procFn;
    int flags;
    RwRGBAReal color;
    float radius;
    Vec position;
};

struct LightDef {
    int type;
    MkProcEntryFn procFn;
    int flags;
    RwRGBAReal color;
    float field1C;
    float field20;
    float field24;
    float field28;
    float field2C;
    float field30;
    float spotRadius;
    float coneAngle;
};

struct LightPdata {
    MkHdr hdr;
    RpLight* light;
    MkObj* obj;
    unsigned int obj_instance;
};

struct MkxRpLight {
    MkHdr hdr;
    RpLight* light;
    MkObj* obj;
    unsigned int obj_instance;
};

RETAIL_LAYOUT_CHECK(LightDefSizeCheck, sizeof(LightDef) == 0x3C);
RETAIL_LAYOUT_CHECK(LightPdataSizeCheck, sizeof(LightPdata) == 0x14);
RETAIL_LAYOUT_CHECK(MkxRpLightSizeCheck, sizeof(MkxRpLight) == 0x14);

#define MKX_RPLIGHT_FROM_HDR(hdr_) ((MkxRpLight*)(hdr_))
#define LIGHT_PDATA_FROM_HDR(hdr_) ((LightPdata*)(hdr_))

int adjust_point_light_associated_with_obj_radius(MkObj* obj, float delta);
void obj_add_to_skinned_obj_light_list_with_ambient(MkObj* obj, LightDef* def);
void obj_change_to_bgnd_obj_light_list(MkObj* obj, LightDef* def);
void obj_change_to_skinned_obj_light_list(MkObj* obj, LightDef* def);
RpLight* create_spot_light(MkObj* parent, LightDef* def);
RpLight* create_default_bgnd_specular_light(void);
RpLight* create_default_specular_light(void);
RpLight* get_bgnd_specular_light(void);
RpLight* get_specular_light(void);
void load_back_in_lights(LightDef** defs, MkPtr** list);
void clear_all_lights_in(MkPtr** list);
void load_lights(LightDef** defs, MkPtr** list);
MkObj* load_light(LightDef* def, MkPtr** list, MkObj* parent);
MkxRpLight* find_mkx_rplight_in_obj(MkObj* obj);
MkxRpLight* get_mkx_rplight(RpLight* light);
void vdestroy_mkx_rplight(MkxRpLight* light);

extern MkObj* light_obj;
extern LightPdata* light_pdata;
extern MkPtr* bgnd_light_list;

#endif
