#ifndef GAME_KONQUEST_PDATA_H
#define GAME_KONQUEST_PDATA_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "msl/msl_types.h"
#include "runtime/light.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"
#include "game/konquest.h"
#include "game/konquest_time.h"
#include "game/krypt.h"

struct AnimPdata;
struct CollisionObjList;
struct KonquestNavData;
struct KonquestNpc;
struct KonquestNpcData;
struct KonquestObjectiveRow;
struct KonquestRegionTable;
struct MkObj;
struct MkSobj;
struct ScriptSlot;

typedef struct KonquestTileRecord {
    int index;
    int visible;
    Vec position;
    struct MkSobj* scene;
    MkPtr* objects;
    union {
        int state;
        void* visible_set;
    };
    unsigned int collision_art_id;
    MkPtr* collisions;
    struct CollisionObjList* collision_object_list;
    int collisions_active;
    int shadow_collisions_active;
    int navigation_areas[70];
    int navigation_count;
} KonquestTileRecord;

RETAIL_LAYOUT_CHECK(KonquestTileRecordSizeCheck,
    sizeof(KonquestTileRecord) == 0x150);

#ifdef VERSION_GQNE5D
typedef unsigned char KonquestFlagUnit;
#endif
#ifdef VERSION_SLUS_208_81
typedef unsigned int KonquestFlagUnit;
#endif

struct KonquestPdataFlags {
    KonquestFlagUnit region_loaded : 1;
    KonquestFlagUnit triggers_active : 1;
    KonquestFlagUnit bit5 : 1;
    KonquestFlagUnit bit4 : 1;
    KonquestFlagUnit bit3 : 1;
    KonquestFlagUnit bit2 : 1;
    KonquestFlagUnit bit1 : 1;
    KonquestFlagUnit bit0 : 1;
};

struct KonquestObjectiveState {
    int visible;
    Vec position;
    int target_type;
    unsigned int trigger_id;
    struct KonquestNpcData* npc_data;
    Vec target_offset;
    float beam_scale;
    struct KonquestObjectiveRow* table;
};

struct KonquestRandomDialogSequence {
    int dialog;
    int animation;
};

struct KonquestPdata {
    MkHdr hdr;
    MkProc* region_load_proc;
    struct KonquestPdataFlags flag_bits;
#ifdef VERSION_GQNE5D
    char pad0d[3];
#endif
    int game_modes[4];
    int game_mode_index;
    struct ScriptSlot* script_owner;
    struct KonquestRegionTable* region_table;
    int interior_active;
    MkPtr* triggers;
    MkPtr* temporary_triggers;
    int npc_count;
    MkPtr* npc_list;
    MkPtr* visible_npc_list;
    int widescreen_bars_active;
    int hud_visible;
    KryptScreenObjLatch hud_objects[7];
    KryptScreenObjLatch award_picture;
    struct KonquestStringLatch hud_hour_label;
    struct KonquestStringLatch hud_minute_label;
    struct KonquestStringLatch hud_period_label;
    KryptScreenObjLatch hud_day_art;
    KryptScreenObjLatch hud_region_art;
    struct KonquestStringLatch hud_tile_label;
    char padBC[0x20];
    struct KonquestStringLatch hud_date_label;
    struct KonquestStringLatch award_text;
    KryptScreenObjLatch award_art;
    MkProc* collision_proc;
    struct MkObj* hero_object;
    unsigned int hero_instance;
    struct KonquestNpc* hero_grounding;
    unsigned int grounding_instance;
    struct AnimPdata* hero_anim;
    int input_port;
    int current_tile;
    int tile_column;
    int tile_row;
    int hero_state;
    int npc_interaction_state;
    int animation_event_index;
    int current_portal_uid;
    int hero_unconscious;
    unsigned int unconscious_camera_script;
    float time_of_day;
    KonquestTime current_time;
    int time_passing;
    int time_rate_changed;
    int region_index;
    KonquestTileRecord* tile_structs;
    MkPtr* sobj_infos;
    struct MkObj* tile_objects;
    unsigned int tile_objects_instance;
    struct MkObj* tile_model;
    unsigned int tile_model_instance;
    float field_174;
    unsigned int visible_tile_bits;
    int tile_width;
    int tile_height;
    float tile_origin_x;
    float tile_origin_z;
    Vec fallback_tile_position;
    struct LightDefDirectional directional_light;
    struct LightDefAmbient sky_ambient_light;
    struct LightDefAmbient ambient_light;
    struct KonquestNpc* movement_npc;
    unsigned int movement_npc_instance;
    int conversation_state_a;
    int conversation_state_b;
    int conversation_mode_a;
    int conversation_mode_b;
    int conversation_event;
    struct KonquestRandomDialogSequence random_dialog_sequences[20];
    int random_dialog_sequence_count;
    struct MkObj* objective_beam;
    unsigned int objective_beam_instance;
    struct KonquestObjectiveState objective;
    int objective_field_2F0;
    MkPtr* pui_list;
    char pad2F8[4];
    KonquestPuiDefinition* reference_pui;
    struct KonquestTriggerStruct* active_trigger;
    unsigned int active_trigger_instance;
    unsigned char pui_inventory_bits[0xDB];
    unsigned char pad3E3;
    unsigned int pui_begin;
    unsigned int pui_end;
    unsigned int dynamic_pui_begin;
    unsigned int dynamic_pui_end;
    struct KonquestNavData* nav_data;
    int current_nav_area;
    int* area_predecessors;
    int* area_queue;
    int door_overflow_count;
    MkPtr* door_objects;
    int generated_door_count;
    KonquestWaypoint* door_waypoints;
    float base_shadow_strength;
    float directional_light_strength;
    char pad41C[4];
    int weather_type;
    int weather_param_b;
    int weather_param_a;
    float sky_color_multiplier;
    MkPtr* attached_sounds;
    MslSoundHandle ambient_sound_a;
    MslSoundHandle ambient_sound_b;
    MslSoundHandle ambient_sound_main;
    struct MkObj* damashi_object;
    unsigned int damashi_instance;
    struct KonquestNpc* hero_npc;
    unsigned int hero_npc_instance;
    MslSoundHandle damashi_sound;
};

#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(KonquestPdataSizeCheck,
    sizeof(struct KonquestPdata) == 0x454);
#endif

struct KonquestSavedState {
    MkHdr hdr;
    int valid;
    int region;
    Vec hero_position;
    float hero_angle;
    char pad20[0x18];
    char script_name[0x40];
    unsigned int player_a;
    unsigned int player_b;
    int display_flags;
    int drone_difficulty;
    int next_mission;
    unsigned int background_and_flags;
    int passed_last_mission;
    int progression;
};

RETAIL_LAYOUT_CHECK(KonquestSavedStateSizeCheck,
    sizeof(struct KonquestSavedState) == 0x98);

extern struct KonquestPdata* konquest_pdata;
extern struct KonquestSavedState konquest_save_data;

#endif
