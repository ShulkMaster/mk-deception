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

enum StyleAnimation {
    STYLE_ANI_DUCK_EXIT,
    STYLE_ANI_WALK_FORWARD_START,
    STYLE_ANI_WALK_BACKWARD_START,
    STYLE_ANI_STRAFE_LEFT_START,
    STYLE_ANI_STRAFE_RIGHT_START,
    STYLE_ANI_WALK_FORWARD_LOOP,
    STYLE_ANI_WALK_BACKWARD_LOOP,
    STYLE_ANI_STRAFE_LEFT_LOOP,
    STYLE_ANI_STRAFE_RIGHT_LOOP,
    STYLE_ANI_WEAPON_BLOCK,
    STYLE_ANI_WEAPON_BLOCK_LOOP,
    STYLE_ANI_DUCK_BLOCK_INTRO = 13,
    STYLE_ANI_DUCK_BLOCK,
    STYLE_ANI_WEAPON_BLOCK_REACTION,
    STYLE_ANI_DUCK = 20,
    STYLE_ANI_SPEAR_THROW_START = 32,
    STYLE_ANI_SPEAR_THROW_LOOP,
    STYLE_ANI_SPEAR_THROW_END,
    STYLE_ANI_SPEAR_HIT,
    STYLE_ANI_SPEAR_TUG_START,
    STYLE_ANI_SPEAR_TUG_LOOP,
    STYLE_ANI_SPEAR_TUG_END,
    STYLE_ANI_ALTERNATE_FIRST = 57,
    STYLE_ANI_JUDO_THROW_REACTION = 57,
    STYLE_ANI_WEAPON_REST = 77,
    STYLE_ANI_COUNT
};

typedef struct GlobalMoveset {
    int fighter_id;
    PlyrStyleDefinition* definition;
    ScriptSlot* cmo;
    PlyrMirrorSlots mirror_slots;
    ScreenObjLatch style_sign;
    AnimScript* animation_data[STYLE_ANI_COUNT];
} GlobalMoveset;


#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(GlobalMovesetSizeCheck, sizeof(GlobalMoveset) == 0x1AC);
#ifndef __cplusplus
RETAIL_LAYOUT_CHECK(GlobalMovesetPrimaryCheck, (unsigned int)&((GlobalMoveset*)0)->animation_data[STYLE_ANI_DUCK_EXIT] == 0x74);
#endif
#endif

#ifdef VERSION_SLUS_208_81
RETAIL_LAYOUT_CHECK(GlobalMovesetSizeCheck, sizeof(GlobalMoveset) == 0x17C);
#ifndef __cplusplus
RETAIL_LAYOUT_CHECK(GlobalMovesetPrimaryCheck, (unsigned int)&((GlobalMoveset*)0)->animation_data[STYLE_ANI_DUCK_EXIT] == 0x44);
#endif
#endif

#define GLOBAL_MOVESET_COUNT 8
extern GlobalMoveset global_movesets[GLOBAL_MOVESET_COUNT];

#endif
