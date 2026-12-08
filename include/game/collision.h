#ifndef MKD_GAME_COLLISION_H
#define MKD_GAME_COLLISION_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "runtime/mk_struct.h"
#include "runtime/plyr_info.h"

typedef struct CollisionPaddedVec {
    Vec value;
    float pad;
} CollisionPaddedVec; /* 0x10 */

typedef struct CollisionQuad {
    CollisionPaddedVec vertices[4];
} CollisionQuad;

typedef struct CollisionSphere {
    Vec center;
    float radius;
} CollisionSphere;

typedef struct CollisionCylinder {
    CollisionPaddedVec axis;
    CollisionPaddedVec center;
    float radius;
    float height;
} __attribute__((aligned(16))) CollisionCylinder;

RETAIL_LAYOUT_CHECK(CollisionCylinderSizeCheck,
    sizeof(CollisionCylinder) == 0x30);

typedef struct CollisionBox {
    CollisionPaddedVec corners[4];
    Vec axis_0;
    float axis_0_min;
    Vec axis_1;
    float axis_0_max;
    Vec axis_2;
    float axis_1_min;
    float axis_1_max;
    float axis_2_min;
    float axis_2_max;
    float bounding_radius;
} __attribute__((aligned(16))) CollisionBox;

RETAIL_LAYOUT_CHECK(CollisionBoxSizeCheck, sizeof(CollisionBox) == 0x80);

typedef struct CollisionShape {
    union {
        CollisionCylinder cylinder;
        CollisionBox box;
        CollisionSphere sphere;
        CollisionQuad quad;
    };
    unsigned int type;
} __attribute__((aligned(16))) CollisionShape;

typedef struct CollisionObjList {
    MkHdr hdr;
    MkPtr* objects; /* +0x08 */
} CollisionObjList; /* 0x0C */

typedef struct CollisionObj {
    MkHdr hdr;
    unsigned int flags;       /* +0x08 */
    unsigned int obstacle_id; /* +0x0C */
    CollisionShape shape; /* +0x10 */
} CollisionObj; /* 0xA0 */

/* Runtime-owned node: local and transformed shapes share one bone owner. */
typedef struct PlayerCollisionNode {
    struct MkBone* bone; /* +0x00 */
    CollisionShape local_shape; /* +0x10 */
    CollisionShape world_shape; /* +0xA0 */
} PlayerCollisionNode; /* 0x130 */

struct PlayerCollisionData {
    struct MkObj* object; /* +0x0000 */
    CollisionShape body_shape; /* +0x0010 */
    PlayerCollisionNode joints[28]; /* +0x00A0 */
    PlayerCollisionNode attacks[36]; /* +0x21E0 */
    PlayerCollisionNode saved_attacks[36]; /* +0x4CA0 */
    CollisionShape recorded_shapes[36]; /* +0x7760 */
    PlayerCollisionNode active_nodes[7]; /* +0x8BA0 */
    unsigned int joint_count; /* +0x93F0 */
    unsigned int field_93F4; /* current attack count */
    union {
        unsigned int field_93F8; /* saved attack count */
        int attack_region_index;
    };
    unsigned int recorded_count; /* +0x93FC */
    unsigned int active_count; /* +0x9400 */
    int render_recorded; /* +0x9404 */
    float active_scale; /* +0x9408 */
    float attack_radius; /* +0x940C */
};

RETAIL_LAYOUT_CHECK(CollisionPaddedVecSizeCheck, sizeof(CollisionPaddedVec) == 0x10);
RETAIL_LAYOUT_CHECK(CollisionSphereSizeCheck, sizeof(CollisionSphere) == 0x10);
RETAIL_LAYOUT_CHECK(CollisionQuadSizeCheck, sizeof(CollisionQuad) == 0x40);
RETAIL_LAYOUT_CHECK(CollisionShapeSizeCheck, sizeof(CollisionShape) == 0x90);
RETAIL_LAYOUT_CHECK(PlayerCollisionNodeSizeCheck, sizeof(PlayerCollisionNode) == 0x130);
RETAIL_LAYOUT_CHECK(PlayerCollisionDataSizeCheck, sizeof(PlayerCollisionData) == 0x9410);

typedef int (*GlobalCollisionCallback)(unsigned int* collision_id);

struct ConstrainInfo;

void generate_obstacles(int handle, char* name, MkPtr** obstacle_list);
void generate_collision_objects(
    int handle, unsigned int art_oid, Vec* position,
    const Vec* angles, MkPtr** secondary_list);
CollisionObj* get_collision_obj(void);
float repel_check_plyrs(void);
int repel_against_global_collision_list(
    Vec* position, Vec* movement, Vec* result_position);
int npc_repel_against_global_collision_list(
    Vec* position, Vec* movement, Vec* result_position,
    unsigned int ignored_flags);
void repel_against_obstacle_list(
    PlyrInfo* player, Vec* previous_position, Vec* movement,
    Vec* position, struct ConstrainInfo* info);

void build_col_shape_vertical_cylinder(
    CollisionShape* shape, const Vec* center, float radius, float height);
void build_col_shape_vertical_box(
    CollisionShape* shape, const Vec* center, float width, float height,
    float depth, float angle);
CollisionObj* add_shape_to_global_collision_list(
    const CollisionShape* shape, unsigned int flags);
int is_point_inside_shape(const CollisionShape* shape, const Vec* point);
int get_shape_center_for_collision_obstacle(
    CollisionObj* obstacle, Vec* center);
int get_first_shape_center_for_obstacle_id(int obstacle_id, Vec* center);
int collide_segment_against_global_collision_list(
    Vec* start, Vec* end, Vec* hit_point,
    unsigned int ignored_flags);
int repel_point_against_global_collision_list_toward_target(
    Vec* target, Vec* start, Vec* result_point,
    unsigned int ignored_flags);
void update_collision_obj_pos(CollisionObj* object, const Vec* position);
void collision_obj_set_shape(
    CollisionObj* object, const CollisionShape* shape);
void init_player_collision(PlyrInfo* player);
void term_player_collision(PlyrInfo* player);
int collide_cylinder_vs_plyr(
    PlyrInfo* player, Vec* center, const Vec* angles,
    float radius, float height);
int collide_sphere_vs_plyr(PlyrInfo* player, Vec* center, float radius);

void start_plyr_attack(float scale);
void init_collision_system(void);
void set_flag_for_all_collisions(MkPtr** list, unsigned int flags);
int segment_against_obstacle_list(
    Vec* start, Vec* end, Vec* hit_point, MkPtr** obstacle_list);
void destroy_konquest_shadow_collision_lists(void);
void remove_collision_list_from_konquest_shadow_lists(MkHdr* collision_list);
void insert_collision_list_on_konquest_shadow_lists(MkHdr* collision_list);
void purge_global_collision_list(void);
CollisionObjList* get_collision_obj_list(void);
void insert_on_collision_obj_list(MkHdr* object, CollisionObjList* list);
int collide_segment_against_global_collision_list_quads(
    Vec* start, Vec* end, Vec* hit_point);
void set_global_collision_callback(GlobalCollisionCallback callback);
void exclusive_or_flags_for_all_collisions(MkPtr** list, unsigned int flags);
int is_point_inside_shadow_exclusion_zone(const Vec* point, float radius);
void generate_shadow_collision_objects(int handle, unsigned int art_id);
void render_col_shape(CollisionShape* shape, const unsigned int* color);
void set_collision_render_state(int enabled);
int collide_plyr_vs_plyr(void);
void term_collision_system(void);
#endif
