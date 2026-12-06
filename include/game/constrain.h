#ifndef MKD_GAME_CONSTRAIN_H
#define MKD_GAME_CONSTRAIN_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "runtime/mk_struct.h"

extern Vec tightrope_perp_uv;

struct PlyrPdata;

typedef struct BgndObstacleEventData {
    unsigned int event_id; /* +0x00 */
    int field_04;
    Vec* impact_vector;  /* +0x08 */
    struct PlyrPdata* player_pdata; /* +0x0C */
    union {
        unsigned int flags;
        struct {
            unsigned int player_side : 1; /* bit31 */
            unsigned int pad_low : 31;
        } flag_bits;
    }; /* +0x10 */
} BgndObstacleEventData;

RETAIL_LAYOUT_CHECK(BgndObstacleEventDataSizeCheck,
    (sizeof(BgndObstacleEventData) == 0x14));
typedef int (*ArenaObstacleCallback)(BgndObstacleEventData* event);

typedef struct ConstrainInfo {
    MkPtr* obstacles;
    ArenaObstacleCallback callback;
} ConstrainInfo;

typedef struct ArenaObstacleFlags {
    unsigned char repel : 1;
    unsigned char disabled : 1;
    unsigned char danger_zone : 1;
    unsigned char inverted : 1;
    unsigned char callback_handled : 1;
    unsigned char pad : 3;
} ArenaObstacleFlags;

struct ArenaObstacleInternalBits {
    unsigned short internal_id : 14;
    unsigned short flag_1 : 1;
    unsigned short flag_0 : 1;
};

typedef union ArenaObstacleInternalFlags {
    unsigned short value;
    struct ArenaObstacleInternalBits bits;
} ArenaObstacleInternalFlags;

typedef struct ArenaObstacle {
    MkHdr hdr;
    unsigned int obstacle_id;
    ArenaObstacleInternalFlags internal;
    unsigned char pad0E[2];
    union {
        unsigned int flags_word;
        ArenaObstacleFlags flags;
    };
    int type;
    MkPtr* shapes;
} ArenaObstacle;

struct CollisionShape;

void start_constrain_proc(void);
void set_constrain_last_pos(int player, Vec* position);
void set_constrain_last_pos_pdata(Vec* position);
ArenaObstacle* add_shape_to_background_obstacle_list(
    const struct CollisionShape* shape, unsigned int obstacle_id);
void set_background_obstacle_disable_flag(
    int obstacle_id, int disabled);
void set_background_obstacle_repel_flag(
    int obstacle_id, int repel_disabled);
int get_obstacle_type_from_id(unsigned int obstacle_id);
extern ConstrainInfo constrain_info;
int local_obstacle_callback(ArenaObstacle* obstacle);
struct PlyrPdata;
typedef struct BgndDataTable BgndDataTable;
int local_collision_allowed(struct PlyrPdata* player);
void vdestroy_obstacle(ArenaObstacle* obstacle);

void uv_to_opponent(Vec* direction);
extern void delete_obstacle_from_background_by_id(int obstacle_id);
int local_collision_allowed_plyr_pdata(void);
extern Vec tightrope_uv;
float get_constrain_player_distance(void);
ArenaObstacle* get_obstacle(void);
float dist_behind_me(void);
void terminate_bgnd_collisions(void);
void reset_obstacle_internal_id(void);

float xz_ray_circle_intersection_dist(Vec* ray_origin, const Vec* ray_direction, float radius);

void initialize_bgnd_collisions(BgndDataTable* background);

#endif
