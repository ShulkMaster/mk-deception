#ifndef RUNTIME_CAM_H
#define RUNTIME_CAM_H

#include "math/gxVect.h"
#include "rw/rtquat.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"
#include "runtime/anim_types.h"
#include "runtime/cam_api.h"

typedef struct MkSobj MkSobj;
typedef struct MkObj MkObj;
typedef struct RwCamera RwCamera;
struct ScriptSlot;
typedef struct RWbarasterUnk03 RwRect;

void CameraDestroy(RwCamera* camera);
void run_camera_script(
    struct ScriptSlot* script_slot, unsigned int function_index, int flags);
int player_is_stationary(struct PlyrPdata* player);
typedef struct RpAtomic RpAtomic;
typedef struct CameraAnimEvent CameraAnimEvent;
typedef struct BackgroundDangerZone BackgroundDangerZone;

BackgroundDangerZone* add_background_danger_zone(
    RpAtomic* atomic, int type, int mode);
void initialize_background_danger_zones(void);
void set_danger_zone_properties(
    BackgroundDangerZone* zone, float scale, float y_offset);

enum CameraMovementMode {
    CAMERA_MOVE_NONE = 0,
    CAMERA_MOVE_FOCUS_OFFSET_FIXED_Y = 1,
    CAMERA_MOVE_FOCUS_OFFSET = 2,
    CAMERA_MOVE_FOCUS_DIRECTION = 3,
    CAMERA_MOVE_POINT = 4,
    CAMERA_MOVE_FOCUS_LOCAL = 5,
    CAMERA_MOVE_FOCUS_LOCAL_FIXED_Y = 6,
    CAMERA_MOVE_RADIAL_SWEEP = 7,
};

enum CameraLookMode {
    CAMERA_LOOK_NONE = 0,
    CAMERA_LOOK_ANGLES = 1,
    CAMERA_LOOK_ANGLES_SNAP = 2,
    CAMERA_LOOK_FOCUS_ANGLE = 3,
    CAMERA_LOOK_POINT = 4,
    CAMERA_LOOK_FOCUS = 5,
    CAMERA_LOOK_FOCUS_SNAP = 6,
    CAMERA_LOOK_FOCUS_FIXED_Y = 7,
    CAMERA_LOOK_FOCUS_FIXED_Y_SNAP = 8,
    CAMERA_LOOK_FOCUS_LOCAL = 9,
};

typedef struct VictoryCameraConfig {
    float radius;
    float side_angle;
    float forward_offset;
    float camera_angle;
    float look_height;
    int rotation_ticks;
    float travel_time;
} VictoryCameraConfig;

typedef struct CameraPdataFlags {
    unsigned int pos_done : 1;
    unsigned int konquest_mode : 1;
    unsigned int animation_mirror : 1;
    unsigned int pad4_3 : 2;
    unsigned int parent_relative : 1;
    unsigned int pad1_0 : 2;
} CameraPdataFlags;

typedef struct CameraPdata {
    MkHdr hdr;
    RwCamera* camera;
    Vec target_pos;
    Vec target_ang;
    char pad24[0x18];
    MkObj* movement_focus;
    MkObj* attacker;
    MkObj* victim;
    char pad48[4];
    VictoryCameraConfig* victory_camera_config;
    float speed;
    AnimPdata* anim_pdata;
    unsigned int anim_instance;
    MkObj* bone_obj;
    unsigned int bone_instance;
    AnimScript* anim_path;
    struct CameraAnimEvent* aux_data;
    CameraPdataFlags flags;
    float pause_ticks;
    void* intro_path;
    char pad_78[8];
    RwMatrix mat_parent;
    RwMatrix mat_mirror;
    RwMatrix mat_offset;
} CameraPdata;

typedef struct CameraInfo {
    MkProc* proc;
    CameraPdata* pdata;
} CameraInfo;

typedef struct BezierCamera {
    Vec control[4];
    float step;
    float acceleration;
    float time;
    unsigned int phase;
    float decel_step;
    float accel_end;
    float decel_start;
    float minimum_step;
    float maximum_step;
} BezierCamera;

extern BezierCamera g_bezier_cam;

void BezierCamera_Init(BezierCamera* camera, float step, Vec* p0, Vec* p1, Vec* p2, Vec* p3);
void BezierCamera_LinearAccelerateDeccelerate(BezierCamera* camera, float acceleration,
                                              float decel_step, float accel_end,
                                              float decel_start, float minimum_step,
                                              float maximum_step);
void BezierCamera_SetOverallCameraTimeInTicks(BezierCamera* camera, float ticks);
float p_krypt_camera_loop(void);
float p_krypt_camera_proc(void);
float p_konquest_camera_proc(void);
void xfer_camera(MkProcEntryFn entry, int reset_projection);
float p_camera_proc(void);
void adj_cam_pos(void);
void turn_camera_on(void);
void turn_camera_off(void);
void camera_idle(void);
void set_camera_destination(Vec* position);
void set_camera_target_angle(Vec* angle);
void set_camera_velocity(Vec* velocity);
void get_camera_velocity(Vec* velocity);
void look_at_target(Vec* target);
void go_to_camera_cut_with_angle(Vec* position,
                                 Vec* angle);
void go_to_camera_cut(Vec* position, Vec* target);
void add_widescreen_bars(float height);
float p_hold_camera_in_place(void);
void remove_camera_offsets(void);
void add_camera_offsets(void);
int init_camera(void);
void skip_camera_intro(void);
void do_victory_camera(VictoryCameraConfig* config);
void camera_exit_script(void);
float get_pan_value(Vec* position);
void get_target_movement_vector(const Vec* current_position,
                                const Vec* target_position, Vec* movement,
                                float duration);
void get_new_target(const Vec* target, const Vec* step, Vec* current);
void interaction_cam_set_target_info(
    float camera_yaw, float camera_radius, float camera_height, float look_yaw,
    float look_radius, float look_height, int duration);
void special_move_cam_setup2(
    float orbit_yaw_offset, float orbit_radius, float camera_height,
    float look_yaw_offset, float look_pitch, int ease_ticks, int total_ticks,
    int unused, MkObj* target, MkObj* reference_object);
void special_move_cam_setup(
    float orbit_yaw_offset, float orbit_radius, float camera_height,
    float look_yaw_offset, float look_pitch, int ease_ticks, int total_ticks,
    int unused);
void cam_set_ground_plane(float ground_plane);
float camera_get_pos(unsigned int axis);
float camera_wait_for_pos_and_ang_move_done(void);
float camera_wait_for_ang_move_done(void);
float camera_wait_for_pos_move_done(void);
MkProc* get_camera_proc(void);
CameraPdata* get_pdata_of_camera(void);

void cam_set_intro_cam_speed(float speed);
void cam_set_intro_cam_pause_ticks(float ticks);
void camera_init_animation(AnimScript* anim_path, MkProcEntryFn override_entry);
void camera_run_animation(int wait_flag);
void camera_wait_for_animation_completion(void);
void camera_run_animation_start_end(float start_frame, float end_frame,
                                    int wait_flag, int use_frame_range);
void camera_set_anim_aux_data(CameraAnimEvent* data);
void camera_set_animation_mirror_plane(int mode);
void camera_set_animation_parent_position(Vec* position);
void camera_set_animation_parent_angle(const Vec* angle, int relative);
void* get_intro_camera_path(void);
void set_intro_camera_path(void* path);
MkObj* camera_get_victim(void);
void camera_set_victim(MkObj* object);
MkObj* camera_get_attacker(void);
void camera_set_attacker(MkObj* object);
void camera_unpause_player(void);
void camera_pause_player(void);
void camera_set_lookat_focus(MkObj* object);
void camera_set_movement_focus_obj(MkObj* object);
void camera_check_reverse_move_offset(int expected_mask, int skip_mask);
int camera_get_mirror_flag(void);
void hide_sobj_if_camera_is_in_rectangle(MkSobj* object, const Vec* center, float min_x,
                                         float min_z, float max_x,
                                         float max_z);
void hide_sobj_if_camera_is_in_cylinder(MkSobj* object, const Vec* center, float radius,
                                        float height);
void turn_off_sobj_if_camera_is_in_rectangle(MkSobj* object, const Vec* center,
                                             float min_x, float min_z,
                                             float max_x, float max_z);
void turn_off_sobj_if_camera_is_in_cylinder(MkSobj* object, const Vec* center,
                                            float radius, float height);
float get_volume_from_distance(Vec* position, float far_distance,
                               float near_distance);
void camera_set_speed_scalar(float speed);
void vdestroy_mkpdata_camera(MkHdr* pdata);
void camera_set_rotation_rate(float rate);
void camera_set_movement_rate(float rate);
void camera_set_check_konquest_collisions_flag(int enabled);
void camera_set_glitch_flag(void);
void camera_set_lookat_offset_explicit(float x, float y, float z);
void camera_set_lookat_offset(Vec* offset);
void camera_set_lookat_offset_obj_rel(Vec* offset);
void camera_set_custom_camera_movement_flag(int enabled);
void camera_set_radial_movement(int enabled);
void camera_set_center_of_rotation(Vec* center);
void camera_set_travel_time(float time);
void camera_set_rotation_direction(int direction);
void camera_set_final_speed(float speed);
void camera_set_initial_speed(float speed);
void camera_set_movement_offset_explicit(float x, float y, float z);
void camera_set_movement_offset(Vec* offset);
void camera_set_movement_offset_obj_rel(Vec* offset);
void camera_set_look_mode(int mode);
void camera_set_movement_mode(int mode);
int camera_is_ang_move_done(void);
int camera_is_pos_move_done(void);
void camera_reset_ang_done_flag(void);
void camera_reset_pos_done_flag(void);
void camera_special_function(int mode);
void camera_setup_simple_rotation(int ticks, float rotation);
void camera_setup_tightrope_angle_offset(float height, float angle);
void camera_setup_radial_position(float distance, float angle,
                                  float height);
void camera_setup_radial_sweep(float travel_time, float rotation_step,
                               float initial_speed, float final_speed,
                               float radial_step, float radial_distance,
                               float center_x, float center_y,
                               float start_angle);
void camera_get_screen_pos_from_world_pos(Vec* world, RwV2d* screen);
void find_best_conversation_camera_position(void);
int is_a_to_the_right_of_b(MkObj* a, MkObj* b);

float p_attract_camera(void);
float p_idle_camera(void);
int move_to_end_point(const Vec* endpoint, float time, float* initial_speed,
                      float* final_speed, int reset);
float p_animate_and_freeze(void);
float p_animated_intro_done(void);
void render_background_danger_areas(void);
void reset_camera_paths(void);
void cam_recalc_midpoint(void);
int intro_done(void);
void shake_camera_y(int count, float strength);
void get_current_target(Vec* target);

extern RwMatrix* camera_mat;
extern CameraInfo camera_info;
extern MkObjRef camera_item;
extern MkObj* camera_obj;
extern int force_midpoint_calculation_update;
extern int end_round_cam_done;
extern float DEFAULT_ASPECTRATIO;

float konquest_camera_loop(void);
void kick_the_camera(void);
float p_konquest_interior_camera_proc(void);
float p_mk_chess_cam_control(void);
int interaction_cam_glitched(void);
void special_move_cam_end(void);
void init_scripted_camera(void);
float p_puzzle_game_camera_proc(void);
float p_mk_chess_cam_chase_cursor(void);
float p_mk_chess_cam_bezier_controller(void);
void toggle_danger_zone(int index);
void run_interaction_camera_script(struct ScriptSlot* script_slot, void* script);
void remove_widescreen_bars(void);

void CameraSize(RwCamera* camera, RwRect* rect, float view_window, float aspect_ratio);
float p_scripted_camera(void);
void get_play_camera_position(Vec* position);
int orbit_position_to_end_point(
    Vec* center, Vec* endpoint, float time, float* initial_speed,
    float* final_speed, unsigned int direction, int reset);
int keep_camera_out_of_danger_zones(Vec* position);
void cam_calc_right_at_up_offsets(
    const Vec* position, float* forward_offset, float* right_offset,
    float* up_offset);
#endif
