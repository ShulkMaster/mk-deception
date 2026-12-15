#ifndef MKD_GAME_MOVESET_H
#define MKD_GAME_MOVESET_H

#include "dolphin/types.h"
#include "runtime/plyr_info.h"
#include "runtime/mk_struct.h"

typedef struct ScreenObj ScreenObj;
typedef struct MkObj MkObj;
typedef struct MkPtr MkPtr;
typedef struct ScriptSlot ScriptSlot;
typedef struct WeaponDefinition WeaponDefinition;
typedef struct AnimScript AnimScript;

typedef struct AiFightstyleAttack {
    int opcode;
    union {
        int argument;
        float (*entry)(void);
    };
} AiFightstyleAttack;

typedef struct PlyrStyleDefinition {
    unsigned int animation_header;
    WeaponDefinition* primary_weapon;
    WeaponDefinition* secondary_weapon;
    const char* style_sign_name;
    int style_sign_width;
    const char* style_section_name;
    const char* animation_section_name;
    int use_fighting_stance;
    float fields_20[2];
    float walk_forward_start_step;
    float walk_forward_start_weight;
    float walk_forward_start_frame;
    unsigned int field_34;
    float walk_backward_start_step;
    float walk_backward_start_weight;
    float walk_backward_start_frame;
    unsigned int field_44;
    float walk_forward_step;
    float field_4C;
    float walk_backward_step;
    float field_54;
    float strafe_start_frame;
    float strafe_start_step;
    float strafe_start_weight;
    float field_64;
    unsigned int field_68;
    float fields_6C_78[4];
    float camera_distance_offset;
    FighterAiTable ai_tables[14];
    AiFightstyleAttack attacks[25];
} PlyrStyleDefinition;

typedef struct BoneMatcherLatch {
    struct BoneMatcherState* matcher;
    unsigned int instance;
} BoneMatcherLatch;

typedef struct PlyrWeaponMirrorSlot {
    MkObjRef primary;
    MkObjRef mirror;
    BoneMatcherLatch secondary;
} PlyrWeaponMirrorSlot;

#ifdef VERSION_GQNE5D
#define PLYR_WEAPON_SLOT_COUNT 4
#endif

#ifdef VERSION_SLUS_208_81
#define PLYR_WEAPON_SLOT_COUNT 2
#endif

typedef struct PlyrMirrorSlots {
    PlyrWeaponMirrorSlot weapon[PLYR_WEAPON_SLOT_COUNT];
} PlyrMirrorSlots;

typedef struct GlobalMoveset {
    int fighter_id;
    PlyrStyleDefinition* definition;
    ScriptSlot* cmo;
    PlyrMirrorSlots mirror_slots;
    ScreenObj* style_sign;
    unsigned int style_sign_instance;
    union {
        AnimScript* animation_data[78];
        struct {
            union {
                AnimScript* primary_animations[57];
                struct {
                    AnimScript* duck_exit_animation;
                    AnimScript* walk_forward_start;
                    AnimScript* walk_backward_start;
                    AnimScript* strafe_left_start;
                    AnimScript* strafe_right_start;
                    AnimScript* walk_forward_loop;
                    AnimScript* walk_backward_loop;
                    AnimScript* strafe_left_loop;
                    AnimScript* strafe_right_loop;
                    AnimScript* weapon_block_animation;
                    AnimScript* weapon_block_loop;
                    AnimScript* animations_A0[2];
                    AnimScript* duck_block_intro;
                    AnimScript* duck_block_animation;
                    AnimScript* weapon_block_reaction;
                    AnimScript* animations_B4[4];
                    AnimScript* duck_animation;
                    AnimScript* animations_C8[11];
                    AnimScript* spear_throw_start;
                    AnimScript* spear_throw_loop;
                    AnimScript* spear_throw_end;
                    AnimScript* spear_hit;
                    AnimScript* spear_tug_start;
                    AnimScript* spear_tug_loop;
                    AnimScript* spear_tug_end;
                    AnimScript* animations_110[18];
                };
            };
            union {
                AnimScript* alternate_animations[21];
                struct {
                    AnimScript* judo_throw_reaction;
                    AnimScript* animations_15C[19];
                    AnimScript* weapon_rest_animation;
                };
            };
        };
    };
} GlobalMoveset;


#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(GlobalMovesetSizeCheck, sizeof(GlobalMoveset) == 0x1AC);
#ifndef __cplusplus
RETAIL_LAYOUT_CHECK(GlobalMovesetPrimaryCheck, (unsigned int)&((GlobalMoveset*)0)->primary_animations == 0x74);
RETAIL_LAYOUT_CHECK(GlobalMovesetAlternateCheck, (unsigned int)&((GlobalMoveset*)0)->alternate_animations == 0x158);
#endif
#endif

#ifdef VERSION_SLUS_208_81
RETAIL_LAYOUT_CHECK(GlobalMovesetSizeCheck, sizeof(GlobalMoveset) == 0x17C);
#ifndef __cplusplus
RETAIL_LAYOUT_CHECK(GlobalMovesetPrimaryCheck, (unsigned int)&((GlobalMoveset*)0)->primary_animations == 0x44);
RETAIL_LAYOUT_CHECK(GlobalMovesetAlternateCheck, (unsigned int)&((GlobalMoveset*)0)->alternate_animations == 0x128);
#endif
#endif

#define GLOBAL_MOVESET_COUNT 8
extern GlobalMoveset global_movesets[GLOBAL_MOVESET_COUNT];

#endif
