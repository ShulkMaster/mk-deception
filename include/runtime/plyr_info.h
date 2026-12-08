#ifndef MKD_PLYR_INFO_H
#define MKD_PLYR_INFO_H

#include "dolphin/types.h"

typedef struct MkObj MkObj;
typedef struct Vec Vec;
typedef struct PlayerCollisionData PlayerCollisionData;
typedef struct FighterRuntimeData FighterAiTableContainer;
typedef struct FighterRuntimeData FighterRuntimeData;
typedef struct MkProc MkProc;
typedef struct MkFileEntry MkFileEntry;
typedef struct ShadowObject ShadowObject;
typedef struct ShadowboxObject ShadowboxObject;

typedef struct LinkedNode {
    void* data;
    void* link;
} LinkedNode;

typedef struct FighterObjectRef {
    MkObj* object;
    unsigned int instance;
} FighterObjectRef;

typedef struct PlyrScreenLatch {
    void* object;
    unsigned int instance;
} PlyrScreenLatch;

typedef struct PlyrFightingLightState {
    union {
        unsigned int flags_word;
        struct {
            unsigned char red_active : 1;
            unsigned char green_active : 1;
            unsigned char airborne_active : 1;
            unsigned char green_trigger : 1;
            unsigned char pad_flags : 4;
            unsigned char flags_pad[3];
        };
    };
    PlyrScreenLatch base;
    PlyrScreenLatch red;
    PlyrScreenLatch green;
    PlyrScreenLatch airborne;
} PlyrFightingLightState;

typedef struct FighterAiMoveRow {
    union {
        int move_id;
        int commands[16];
    };
} FighterAiMoveRow;

typedef struct FighterAiTable {
    int usable_row_count;
    FighterAiMoveRow* rows;
} FighterAiTable;

struct FighterRuntimeData {
    unsigned int flags;
    const char* primary_art_section;
    const char* primary_face_texture;
    const char* animation_section;
    const int* primary_bone_tags;
    void* primary_mirror_bone_map;
    void* primary_ground_collision;
    float primary_mirror_offset;
    unsigned int primary_start_script;
    unsigned int primary_script_24;
    const char* alternate_art_section;
    const char* alternate_face_texture;
    const char* alternate_animation_section;
    const int* alternate_bone_tags;
    void* alternate_mirror_bone_map;
    void* alternate_ground_collision;
    float alternate_mirror_offset;
    unsigned int alternate_start_script;
    unsigned int alternate_script_48;
    const char* palette_art_section;
    const char* palette_face_texture;
    const char* alternate_palette_art_section;
    const char* alternate_palette_face_texture;
    const char* shared_art_section;
    unsigned int fields_60[3];
    int win_sound_id;
    unsigned int fields_70[4];
    char* const* style_scripts;
    union {
        struct FatalityDefinition* fatality_definition;
        struct FatalityDefinition* fatality_limits;
    };
    float fields_88[4];
    const char* chess_animation_section;
    void* table_9C;
    const char* const* effect_banks;
    const char* const* alternate_effect_banks;
    int puzzle_supermove_index;
    Vec* half_sever_velocities;
    void* table_B0;
    struct TrialWrapupData* trial_wrapup_data;
    void* move_table;
    FighterAiTable tables[14];
    unsigned int getup_script_12C;
    unsigned int getup_script_130;
    unsigned int reaction_cleanup;
    unsigned int script_138;
    unsigned int throw_script;
    unsigned int pain_voice;
};

RETAIL_LAYOUT_CHECK(FighterAiMoveRowSizeCheck, sizeof(FighterAiMoveRow) == 0x40);
RETAIL_LAYOUT_CHECK(FighterAiTableSizeCheck, sizeof(FighterAiTable) == 0x08);
RETAIL_LAYOUT_CHECK(FighterRuntimeDataSizeCheck, sizeof(FighterRuntimeData) == 0x144);

typedef struct GlobalPlayerEntry {
    char* name;
    const MkFileEntry* model_files;
    const MkFileEntry* alternate_model_files;
    const char* model_script;
} GlobalPlayerEntry;

typedef FighterRuntimeData MoveTableContainer;

typedef struct FighterSlot {
    union {
        struct PlyrPdata* pdata;
        ShadowObject* shadow;
    };
    union {
        MkObj* mirror_a;
        MkObj* shadow_object;
    };
    union {
        MkObj* mirror_b;
        ShadowboxObject* shadow_ground;
    };
} FighterSlot;

typedef struct PlyrInfoFlags14 {
    unsigned int alternate_costume : 1;
    unsigned int alternate_palette : 1;
    unsigned int pad : 6;
} PlyrInfoFlags14;

typedef struct PlyrInfo {
    int pad_index;
    union {
        int field_04;
        int controller_slot;
    };
    int player_state;
    float field_0C;
    float field_10;
    union {
        int field_14;
        PlyrInfoFlags14 flags_14_bits;
    };
    PlayerCollisionData* collision_data;
    PlyrFightingLightState fighting_lights;
    int field_40;
    int field_44;
    int field_48;
    PlyrScreenLatch name_latch;
    int player_index;
    FighterSlot slot;
    MkProc* idle_proc;
    MkProc* field_68;
} PlyrInfo;

typedef PlyrInfo GameInfoPlyr;

#endif
