#ifndef GAME_KONQUEST_REGION_H
#define GAME_KONQUEST_REGION_H

#include "dolphin/types.h"
#include "game/konquest.h"
#include "math/gxVect.h"
#include "rw/rwcore_types.h"

typedef struct KonquestColorRow KonquestColorRow;

struct KonquestObjectState {
    int sound;
    Vec position_speed;
    Vec position;
    Vec angle_speed;
    Vec angles;
};

RETAIL_LAYOUT_CHECK(KonquestObjectStateSizeCheck,
    sizeof(struct KonquestObjectState) == 0x34);

struct KonquestEnumerationEntry {
    union {
        int partner_index;
        int locator_uid;
        int field_00;
    };
    union {
        int partner_uid;
        int field_04;
    };
    int enumeration;
    struct KonquestObjectState* states;
    float angle;
    float trigger_offset;
    float trigger_radius;
};

struct KonquestDialogDefinition {
    int string_id;
    int sound_id;
    LipSyncKeyframe* keyframes;
};

struct KonquestRegionTable {
    void* region_asset;
    const char* interior_art_name;
    const char* map_art_name;
    char* art_section_name;
    char* animation_section_name;
#ifdef VERSION_GQNE5D
    char pad14[4];
#endif
    const char* supplemental_art_name;
    char* effect_bank_name;
    int weather_enabled;
    int background_id;
    unsigned int setup_function;
    char* string_bank_name;
    struct KonquestDialogDefinition* dialog_definitions;
    struct KonquestEnumerationEntry* enumerations;
    char pad38[4];
    float far_clip_distance;
    float fog_distance;
    float fog_density;
    KonquestColorRow* directional_light_table;
    KonquestColorRow* ambient_light_table;
    KonquestColorRow* sky_ambient_light_table;
    KonquestColorRow* sky_table;
    char pad58[8];
    int ambient_sound_a;
    int ambient_sound_b;
    int ambient_sound;
    int ambient_effect_a;
    int ambient_effect_b;
    int time_chime_sound;
    Vec map_portal_position;
    void* pui_header;
    void* pui_footer;
    void* pui_event_table;
};

struct KonquestColorRow {
    int hour;
    float alpha;
    RwRGBAReal color;
};

#endif
