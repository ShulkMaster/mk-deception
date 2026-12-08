#ifndef GAME_WEAPON_TYPES_H
#define GAME_WEAPON_TYPES_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "game/weapon.h"

typedef struct WeaponTrailMap {
    int trail_bone_index;
    int weapon_bone_index;
    int enabled;
    Vec offset;
} WeaponTrailMap;

typedef struct WeaponImpaleData {
    int bone_index;
    Vec position;
    char pad10[4];
    Vec child_offset;
    Vec rotation;
    Vec gusher_direction;
} WeaponImpaleData;

struct WeaponCollisionDef {
    float radius;
    Vec offset;
};

struct WeaponDefinition {
    const char* model_name;
    const int* bone_tags;
    int attachment_bone;
    Vec attachment_position;
    Vec attachment_child_offset;
    Vec attachment_rotation;
    const char* secondary_model_name;
    const int* trail_bone_tags;
    int trail_map_count;
    WeaponTrailMap* trail_maps;
    int* trail_chain_roots;
    const char* reflection_model_name;
    int field_48;
    Vec field_4c;
    float field_58;
    int field_5c;
    Vec clash_fx_offset;
    WeaponImpaleData* impale_data;
};

typedef WeaponDefinition MkObjItemAttachData;
RETAIL_LAYOUT_CHECK(WeaponDefinitionSizeCheck, sizeof(WeaponDefinition) == 0x70);

#endif
