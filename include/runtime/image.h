#ifndef IMAGE_H
#define IMAGE_H

#include "runtime/mk_struct.h"
#include "libmkparticle/pfx2d.h"
#include "rw/rpworld_types.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef struct AniTextureControl AniTextureControl;
typedef struct AniTextureControlItem AniTextureControlItem;
typedef struct ScreenObj ScreenObj;
typedef struct MkSobj MkSobj;
typedef struct StringObj StringObj;

typedef struct ScreenObjFlags {
    unsigned int on : 1;
    unsigned int bit6 : 1;
    unsigned int flip_u : 1;
    unsigned int hidden : 1;
    unsigned int scaled : 1;
    unsigned int bit2 : 1;
    unsigned int bit1 : 1;
    unsigned int bit0 : 1;
} ScreenObjFlags;

typedef struct AtcFlagBits {
    unsigned int filter : 1;
    unsigned int alpha : 1;
    unsigned int multi : 1;
    unsigned int count : 2;
    unsigned int material_id : 8;
} AtcFlagBits;

struct AniTextureControlItem {
    AniTextureControl* atc;
    unsigned int instance;
};

struct AniTextureControl {
    MkHdr hdr;
    int frame;
    union {
        unsigned int flags_word;
        AtcFlagBits flags;
    };
    float frame_f;
    int numframes;
    float framerate;
    const char* name;
    RpMaterial* materials[3];
    RpAtomic* atomic;
    ScreenObjLatch screen;
    RwTexture* textures[44];
    RwTexture* alpha_textures[44];
};

struct ScreenObj {
    MkHdr hdr;
    int oid;
    union {
        unsigned int flags_word;
        ScreenObjFlags flag_bits;
    };
    RwRaster* texture;
    int x;
    int y;
    int priority;
    int field_0x20;
    int field_0x24;
    RwV2d scale;
    unsigned int blend;
    Pfx2dObj* pfx2d;
};

extern int suppress_normal_2d_items;
extern MkPtr* ani_texture_control_list;
extern MkPtr* screen_obj_list;

void toggle_normal_2d_rendering(int enable);
void insert_ani_texture_control_item(AniTextureControl* atc, AniTextureControlItem* item);
AniTextureControl* ck_ani_texture_control_item(AniTextureControlItem* item);

AniTextureControl* append_texture_by_name_to_atomic_material_id(
    int slot, char* name, RpAtomic* atomic, int material_id, int flag);
AniTextureControl* attach_named_wiff_to_first_material(int slot, char* name, MkSobj* sobj);
AniTextureControl* attach_wiff_to_atomic_material(
    int slot, unsigned int art_oid, RpAtomic* atomic, char* tex_name);
AniTextureControl* append_wiff_to_clump_material(int slot, unsigned int art_oid, RpClump* clump, const char* tex_name);
AniTextureControl* append_wiff_to_clump_material_id(int slot, unsigned int art_oid, RpClump* clump, unsigned short material_id);


int is_raster_power_of_two(RwRaster* raster);
ScreenObj* load_wiff_screen_pfxobj(int a, int b, int oid, AniTextureControl** out_atc, int flags, int priority);
void set_ani_texture_screen_obj(AniTextureControl* atc, ScreenObj* obj);
RpMaterial* MaterialFindAniTexture(RpMaterial* material, void* data);

void ani_texture_has_alpha_frames(AniTextureControl* atc);
void set_ani_texture_framerate(AniTextureControl* atc, float rate);
void set_ani_texture_frame(AniTextureControl* atc, int frame);
void set_ani_texture_rwtexture_a(AniTextureControl* atc, int index, RwTexture* tex);
void set_ani_texture_rwtexture(AniTextureControl* atc, int index, RwTexture* tex);
RwTexture* get_ani_texture_rwtexture(AniTextureControl* atc, int index);
void set_ani_texture_numframes(AniTextureControl* atc, int n);
int get_ani_texture_numframes(AniTextureControl* atc);

void stop_ani_texture_control(void);
void start_ani_texture_control(void);
AniTextureControl* find_atc_for_atomic_material_id(RpAtomic* atomic, unsigned int material_id);

AniTextureControl* get_ani_texture_control(void);
void pull_ani_texture_control(AniTextureControl* atc);
void insert_ani_texture_control(AniTextureControl* atc);
void vdestroy_ani_texture_control(AniTextureControl* atc);
int destroy_ani_texture_control(AniTextureControl* atc);

void render_2d_objs(int layer);
ScreenObj* load_named_2d_pfxobj(int slot, int oid, const char* name, int flags, int priority);
ScreenObj* load_2d_pfxobj(int slot, int oid, unsigned int art_oid, int flags, int priority);
ScreenObj* load_named_2d_pfxobj_xy(int slot, int oid, const char* name, int flags, int x, int y,
                                    int priority);
ScreenObj* load_2d_pfxobj_xy(int slot, int oid, unsigned int art_oid, int flags, int x, int y, int priority);
ScreenObj* load_2d_pfxobj_with_texture(int oid, RwTexture* texture, int flags, int priority);

void delete_screen_obj_oid(int oid);
void vdestroy_screen_obj(ScreenObj* obj);
int destroy_screen_obj(ScreenObj* obj);
void pull_screen_obj(ScreenObj* obj);
ScreenObj* insert_2d_obj(ScreenObj* obj);
ScreenObj* insert_string_obj(ScreenObj* obj);
ScreenObj* insert_screen_obj(ScreenObj* obj);
void unhide_screen_obj(ScreenObj* obj);
void hide_screen_obj(ScreenObj* obj);
void init_2d_obj_lists(void);

#ifdef __cplusplus
}
#endif

#endif
