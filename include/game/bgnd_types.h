#ifndef MKD_BGND_TYPES_H
#define MKD_BGND_TYPES_H

#include "dolphin/types.h"
#include "math/gxVect.h"

typedef struct LightDef LightDef;

typedef struct BgndMisc {
    float ground_plane;
    unsigned int enter_script;
    unsigned int fatality_script;
    Vec player0_start;
    Vec player0_angles;
    Vec player1_start;
    Vec player1_angles;
    Vec beetle_target;
    LightDef** lights_bgnd;
    LightDef** lights_spec;
    LightDef** lights_plyr;
    float shadow_strength;
    float shadow_cam_light[3];
    unsigned int script;
    float mirror_plane_offset;
} BgndMisc;
RETAIL_LAYOUT_CHECK(BgndMiscSizeCheck, (sizeof(BgndMisc) == 0x6C));

typedef struct BgndDataTable {
    char* art_name;
    float near_clip;
    float far_clip_cam;
    float fog_r;
    float fog_g;
    float fog_b;
    float fog_a;
    float fog_density;
    float fog_distance;
    int fog_enable;
    float bg_r;
    float bg_g;
    float bg_b;
    float bg_a;
    int sound_bank_0;
    int sound_bank_1;
    int sound_bank_2;
    int sound_bank_3;
    int music_id_round_0_1;
    int music_id_round_2_plus;
    int secondary_music_id;
    int finish_music_id;
    int end_music_id;
    void (*start_music_callback)(void);
    void (*end_music_callback)(void);
    unsigned int load_script;
    char pad68[8];
    unsigned int flags70;
    char* obstacle_data;
    char pad78[0x10];
    unsigned int flags88;
    char* sky_name;
    float far_clip;
    const char* field_94;
    void* anims;
    char** effect_banks;
    unsigned int cam_setup_script;
    unsigned int cam_ended_script;
    BgndMisc* misc;
} BgndDataTable;

typedef BgndDataTable ArtSection;

typedef struct GlobalBackgroundEntry {
    const struct MkFileEntry* ssf_entry;
    char* script_name;
    int field8;
    unsigned int flags;
} GlobalBackgroundEntry;

#endif
