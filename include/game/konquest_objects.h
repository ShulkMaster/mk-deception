#ifndef GAME_KONQUEST_OBJECTS_H
#define GAME_KONQUEST_OBJECTS_H

#include "dolphin/types.h"
#include "game/konquest.h"
#include "runtime/sound_tracker.h"

struct KonquestObject {
    MkHdr hdr;
    int uid;
    int tile_index;
    int hidden;
    unsigned int collision_art_id;
    MkPtr* collisions;
    char attached_pfx_name[0x20];
    int attached_pfx_state;
    Vec attached_pfx_position;
    MkPtr* render_records;
    TrackedSound* tracked_sound;
};

RETAIL_LAYOUT_CHECK(KonquestObjectSizeCheck,
    sizeof(struct KonquestObject) == 0x54);

struct KonquestSobjInfo {
    MkHdr hdr;
    int uid;
    int enumeration_index;
    struct PebbleData* pebbles;
    MkSobj* object;
    unsigned int object_instance;
    int hidden;
    Vec position;
    unsigned int art_id;
};

typedef struct KonquestChildObject KonquestChildObject;
struct KonquestChildObject {
    MkHdr hdr;
    struct KonquestObject* owner;
    int matrix_index;
    struct KonquestSobjInfo* info;
    Vec position;
    Vec angles;
    Vec base_position;
    Vec base_angles;
    int state;
    MkHdr* state_object;
    unsigned int state_object_instance;
    KonquestWaypoint* path_waypoints;
};

void konquest_open_door_sobj(KonquestChildObject* door, int remain_open);

#endif
