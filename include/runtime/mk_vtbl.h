#ifndef MK_VTBL_H
#define MK_VTBL_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*MkVtblFn)(void);
struct MkHdr;
struct MkProc;
struct MkSobj;
typedef struct MkHdr* (*MkVtableCastFn)(struct MkHdr* hdr);
typedef void (*MkProcDestroyFn)(struct MkProc* proc);
typedef void (*MkSobjFn)(struct MkSobj* sobj);
typedef void (*MkProcFn)(void);
typedef float (*MkProcJumpFn)(float (*entry)(void), float ticks);

typedef void (*MkHdrDestroyFn)(struct MkHdr* hdr);

typedef struct MkHdrVtable {
    MkVtableCastFn as_mkproc;
    MkVtableCastFn as_mkpdata;
    MkVtableCastFn as_mksobj;
    MkVtblFn as_mkmaterial;
    MkHdrDestroyFn destroy;
} MkHdrVtable;

typedef struct MkVtableMkproc {
    MkVtableCastFn as_mkproc;
    MkVtableCastFn as_mkpdata;
    MkVtableCastFn as_mksobj;
    MkVtblFn as_mkmaterial;
    MkProcDestroyFn destroy;
    MkProcFn dispatch;
    MkProcFn sleep;
    MkProcFn system_stack;
    MkProcFn local_stack;
    MkProcJumpFn jump_sleep;
} MkVtableMkproc;

typedef struct MkVtableMksobj {
    MkVtableCastFn as_mkproc;
    MkVtableCastFn as_mkpdata;
    MkVtableCastFn as_mksobj;
    MkVtblFn as_mkmaterial;
    MkSobjFn destroy;
    MkSobjFn update;
} MkVtableMksobj;

int not_mkmaterial(void);
struct MkHdr* not_mksobj(struct MkHdr* hdr);
struct MkHdr* is_mksobj(struct MkHdr* hdr);
struct MkHdr* not_mkpdata(struct MkHdr* hdr);
struct MkHdr* is_mkpdata(struct MkHdr* hdr);
struct MkHdr* not_mkproc(struct MkHdr* hdr);
struct MkHdr* is_mkproc(struct MkHdr* hdr);

extern MkHdrVtable vtbl_mkx_mem;
extern MkHdrVtable vtbl_mkx_rplight;
extern MkVtableMkproc vtbl_mkproc_nostack;
extern MkVtableMkproc vtbl_mkproc_tinystack;
extern MkVtableMkproc vtbl_mkproc_bigstack;
extern MkVtableMksobj vtbl_mksobj;
extern MkHdrVtable vtbl_mkobj;
extern MkHdrVtable vtbl_mkpdata_screen_obj;
extern MkHdrVtable vtbl_mkpdata_string_obj;
extern MkHdrVtable vtbl_pebble;
extern MkHdrVtable vtbl_pfx;
extern MkHdrVtable vtbl_pfx_clone;
extern MkHdrVtable vtbl_mkpdata_anim;
extern MkHdrVtable vtbl_ani_texture_control;
extern MkHdrVtable vtbl_trigger_struct;
extern MkHdrVtable vtbl_mkpdata_plyr;
extern MkHdrVtable vtbl_mkpdata_camera;
extern MkHdrVtable vtbl_cloth_coll;
extern MkHdrVtable vtbl_cloth_coll_plane;
extern MkHdrVtable vtbl_cloth_coll_volume;
extern MkHdrVtable vtbl_cmdscript;
extern MkHdrVtable vtbl_screen_engine;
extern MkHdrVtable vtbl_mkpdata_generic;
extern MkHdrVtable vtbl_mkhdr_generic;

#ifdef __cplusplus
}
#endif

#endif
