#ifndef MKD_BONE_MATCHER_H
#define MKD_BONE_MATCHER_H

#include "dolphin/types.h"
#include "runtime/mk_struct.h"
#include "math/gxVect.h"
#include "math/gxQuat.h"
#include "rw/rwcore_types.h"

typedef struct MkObj MkObj;
typedef struct MkSobj MkSobj;

typedef struct BoneMatcherFlags08 {
    unsigned int inactive : 1;                  /* bit7 */
    unsigned int copy_bone_matrix : 1;          /* bit6 */
    unsigned int copy_clone_matrix : 1;         /* bit5 */
    unsigned int preserve_bone_matrix : 1;      /* bit4 */
    unsigned int copy_parent_angles : 1;        /* bit3 */
    unsigned int flip_parent_angle_y : 1;       /* bit2 */
    unsigned int release_parent_weight : 1;     /* bit1 */
    unsigned int blend_child_transform : 1;     /* bit0 */
} BoneMatcherFlags08;

typedef struct BoneMatcherFlags09 {
    unsigned int : 8;
    unsigned int use_unmirrored_parent : 1;     /* bit7 */
    unsigned int copy_child_flip : 1;           /* bit6 */
    unsigned int snap_child_transform : 1;      /* bit5 */
    unsigned int pad : 5;
} BoneMatcherFlags09;

typedef struct BoneMatcherState {
    MkHdr hdr;
    union {
        unsigned int flags_word_08;
        BoneMatcherFlags08 flags_08;
        BoneMatcherFlags09 flags_09;
    };
    float child_weight;
    MkObj* parent_obj;
    unsigned int parent_instance;
    int parent_bid;
    Vec parent_offset;
    MkObj* child_obj;
    unsigned int child_instance;
    MkSobj* clone_obj;
    unsigned int clone_instance;
    int fake_child_bid;
    Vec child_offset;
    float blend_ticks;
    char pad4C[4];
    RwMatrix child_matrix;
    RwMatrix flipped_child_matrix;
    Quat parent_rotation;
    Vec parent_translation;
    Quat mirrored_parent_rotation;
    Vec mirrored_parent_translation;
    char pad108[8];
} __attribute__((aligned(16))) BoneMatcherState; /* 0x110 */

RETAIL_LAYOUT_CHECK(BoneMatcherStateSize, (sizeof(BoneMatcherState) == 0x110));

#ifdef __cplusplus
extern "C" {
#endif
void bm_force_fake_child_bid(BoneMatcherState* matcher, int bone_id);
BoneMatcherState* start_bone_matcher(
    MkObj* parent, int parent_bone, MkObj* child, int child_bone,
    float blend_ticks);
void bone_matcher_child_set_offset(BoneMatcherState* matcher, Vec* offset);
void bone_matcher_parent_set_offset(BoneMatcherState* matcher, Vec* offset);
#ifdef __cplusplus
}
#endif

#endif
