#ifndef MKD_ANIM_PDATA_H
#define MKD_ANIM_PDATA_H

#include "runtime/anim_types.h"

typedef struct MkBone MkBone;

void set_anim_script(
    AnimPdata* animation, AnimScript* script, unsigned int flags);
int set_anim_script_frame(
    AnimPdata* animation, AnimScript* script, unsigned int flags,
    float frame);
int pose_anim(AnimPdata* animation, int update_object);
int advance_anim(AnimPdata* animation);
void anim_set_hiframe(AnimPdata* anim, float frame);
MkProc* create_mkproc_anim(
    int pid, MkProcEntryFn entry, AnimPdata** pdata_out);
MkProc* create_mkproc_anim2(
    int pid, MkProcEntryFn entry, AnimPdata** pdata_out);
MkProc* create_mkproc_face_anim(
    int pid, MkProcEntryFn entry, AnimPdata** pdata_out);
MkProc* create_mkproc_hand_anim(
    int pid, MkProcEntryFn entry, AnimPdata** pdata_out);
float p_anim_idle(void);
int transition_to_anim_script_frame(
    AnimPdata* animation, AnimScript* script, unsigned int flags,
    float transition_frames, float frame);
extern AnimPdata* anim_pdata;

AnimPdata* get_mkpdata_anim(void);
void toggle_obj_and_ani_flips(AnimPdata* anim);
void vdestroy_mkpdata_anim(AnimPdata* animation);

void mkobj_destroy_bones(MkObj* obj);
MkBone* alloc_bone(void);
void mkbone_remove(MkBone* bone);
void mkbone_insert_child_of_clone_parent(MkBone* bone, MkBone* parent);
void mkbone_insert_child_of_parent(MkBone* child, MkBone* parent);
void bone_make_parents_my_children(MkBone* bone);

int obj_get_bid_for_tid(MkObj* obj, int tag);

#endif
