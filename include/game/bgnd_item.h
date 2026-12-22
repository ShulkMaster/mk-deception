#ifndef GAME_BGND_ITEM_H
#define GAME_BGND_ITEM_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "runtime/mk_struct.h"

typedef struct MkObj MkObj;
typedef struct MkSobj MkSobj;
typedef struct ArenaObstacle ArenaObstacle;

typedef struct BgndDisplayedItem {
    MkHdr hdr;
    int type;
    MkObj* primary_object;
    MkObj* secondary_object;
    MkSobj* display_sobj;
    MkSobj* secondary_sobj;
    int object_id;
    int secondary_object_id;
    int sobj_id;
    int field_28;
    int source_sobj_id;
    int field_30;
    Vec position;
    Vec angles;
    Vec secondary_position;
    Vec secondary_angles;
    Vec collision_center;
    float collision_radius;
    float collision_height;
    float field_78;
    unsigned int pickup_script;
    ArenaObstacle* obstacle;
    union {
        unsigned int placement_flags;
        struct {
            unsigned int placement_id : 31;
            unsigned int flag_0 : 1;
        };
    };
} BgndDisplayedItem;
RETAIL_LAYOUT_CHECK(BgndDisplayedItemSize, (sizeof(BgndDisplayedItem) == 0x88));

void bgnd_make_object_pickable(BgndDisplayedItem* item);
void bgnd_make_object_available(BgndDisplayedItem* item);
BgndDisplayedItem* bgnd_get_item_from_displayed_list(int item_id);
void bgnd_set_object_visual_position(BgndDisplayedItem* item, Vec* position, Vec* secondary_position);
void disable_bgnd_obj_repel(BgndDisplayedItem* item);
void enable_bgnd_obj_repel(BgndDisplayedItem* item);

#endif
