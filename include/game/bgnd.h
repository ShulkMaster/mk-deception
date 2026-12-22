#ifndef GAME_BGND_H
#define GAME_BGND_H

#include "game/bgnd_types.h"

typedef struct MkObj MkObj;
typedef struct MkHdr MkHdr;
typedef struct MkSobj MkSobj;
typedef struct PlyrPdata PlyrPdata;
struct ArenaObstacle;
struct BgndDisplayedItem;
struct BgndWallHiderData;
typedef struct PlyrInfo PlyrInfo;
typedef struct RpAtomic RpAtomic;
typedef struct PebbleData PebbleData;
typedef struct AnimPdata AnimPdata;
typedef struct AnimScript AnimScript;
typedef struct MkFlippedBoneMap MkFlippedBoneMap;
struct LightDefPoint;

typedef struct BgndUvScrollEntry {
    unsigned int object_id;
    float u1;
    float v1;
    float u2;
    float v2;
    unsigned int translucent;
} BgndUvScrollEntry;

typedef struct BgndSwapTextureEntry {
    unsigned int sobj_id;
    int material_id;
} BgndSwapTextureEntry;

typedef struct BgndAppendTextureEntry {
    unsigned int sobj_id;
    int material_id;
    char* texture_name;
    int texture_slot;
} BgndAppendTextureEntry;

typedef struct LoadBgndCtx {
    int art_id;
    MkObj* bgnd_obj;
    void* field_08;
} LoadBgndCtx;

#ifdef __cplusplus
extern "C" {
#endif

void bgnd_pfx_resume_effect(const char* name);
void bgnd_pfx_reset_effect(const char* name);
void bgnd_pebble_set_current_pebble(int player, int index);
void bgnd_pebble_set_current_info(unsigned int field, float value);
void bgnd_set_fx_ang_y(float angle);
void spad_set_heading_vector_to(int index, float heading, float offset);
void spad_set_vector_y(int index, float y);
void spad_set_vector_setting(int index, float x, float y, float z);
void spad_set_y_angle_plus_offset_from_xz_vector(int index, float x, float z, float offset);
MkSobj* bgnd_fetch_sobj(int model_index, unsigned int object_id);
void bgnd_start_script_in_proc(int process_id, unsigned int script_index);
void bgnd_anim_camera_ended(void);
void bgnd_anim_camera_setup(void);
void bgnd_clear_danger_zone_callback(PlyrPdata* pdata);
struct ArenaObstacle* bgnd_create_rect_danger_zone_obstacle(
    unsigned int obstacle_id, Vec* center, float width, float height,
    float depth, float y_angle);
struct ArenaObstacle* bgnd_create_cyl_danger_zone_obstacle(
    unsigned int obstacle_id, Vec* center, float radius, float height);
void generate_bgnd_obj_internal_id(struct BgndDisplayedItem* item);
void bgnd_suspend_wall_hider(struct BgndWallHiderData* hider);
void bgnd_continue_wall_hider(struct BgndWallHiderData* hider);
void bgnd_delete_wall_hider_list(struct BgndWallHiderData* hider);
void bgnd_switch_wall_hider_data_level(struct BgndWallHiderData* hider);
void bgnd_rx_init(void);
void bgnd_rx_set_vars(PlyrInfo* player_info, int reaction,
                      unsigned int power_level, unsigned int flags);
void bl_start_wall_break_downstrairs_cam(PlyrPdata* player);
void bgnd_setup_fog(void);
void run_background_startup_script(void);
void load_background_particle_banks(int art_id);
void load_background_script(int bgnd_id);
void start_bl_beetles_live_bottom_floor(void);
void bl_init_beetle_pebbles_show_full_second_floor(void);
float ani_loop_until_close_to_ground(float distance);
void start_beetle_lair_wall_breaking_fx(PlyrPdata* player);
void start_beetle_lair_wall_breaking_controller(
    PlyrPdata* player, int initial_delay, int remaining_scene_ticks);
void bgnd_rx_notify(PlyrInfo* player_info, int reaction,
                    unsigned int power_level, unsigned int flags);
float bgnd_current_rx_get_info(int info_id);
void bgnd_current_rx_set_info(int info_id, float value);
void pebble_get_pos(int player, int index, Vec* position);
void pebble_set_pos(int player, int index, Vec* position);
void pebble_set_vel(int player, int index, Vec* velocity);
void pebble_set_scale(int player, int index, Vec* scale);
void pebble_set_ang(int player, int index, Vec* angles);
void pebble_set_ang_vel(int player, int index, Vec* velocity);
void pebble_setup_bounce_props(int player, int index, Vec* velocity, int flags);
MkHdr* get_sobj_pebble_obj(MkSobj* object);
void bgnd_start_sobj_uv_scroll(int object_id,
                               float u1, float v1, float u2, float v2,
                               unsigned int translucent);
void bgnd_xfer_attacker(int script_function);
void bgnd_hide_sobj_list(unsigned int* object_ids);
void bgnd_add_fx_to_hide(const char* effect_name);
void bgnd_add_wall_to_hide(int object_id);
void bgnd_add_wall_to_unhide(int object_id);
float bgnd_process_active_sobj_info(int info_id, float angle_component,
                                    float offset);
void bgnd_start_sh_fx(void);
void bgnd_start_sobj_uv_scroll_tbl(BgndUvScrollEntry* entries);
void bgnd_light_set_color(int light_id, float red, float green, float blue);
void bgnd_takeover_plyr(PlyrInfo* player);
void bgnd_start_wall_hider(int unused);
void bgnd_remove_wall_from_hider(unsigned int object_id);
void bgnd_set_new_ground_plane(float ground_y);
void bgnd_sobj_start_morph(MkObj* object, int sobj_id, int script_id,
                           unsigned int flags);
void bgnd_act_at_time(int ticks, int script_function,
                      float x, float y, float z);
void bgnd_pebble_gravity(int player, float gravity);
void bgnd_swap_textures(int sobj_id, int material_id, unsigned int frame);
void bgnd_swap_textures_tbl(const BgndSwapTextureEntry* entries, int frame);
void bgnd_append_texture_to_material(int sobj_id, int material_id,
                                     char* texture_name, int texture_slot);
void bgnd_append_texture_to_material_tbl(
    const BgndAppendTextureEntry* entries);
void bgnd_set_material_color(
    int model_index, unsigned int object_id, int red, int green,
    int blue, int alpha);
void bgnd_fade_object(int object_id, float fade_step);
void bgnd_replace_tex_with_wiff_and_ani(
    int object_id, const char* wiff_name, float frame_rate,
    int first_frame, int texture_type);
void bgnd_pulsate_object(
    int object_id, int max_hold_ticks, float fade_in_step, int min_hold_ticks,
    float fade_out_step);
void bgnd_pulsate_object_with_caps(
    int object_id, int max_hold_ticks, float fade_in_step, int min_hold_ticks,
    float fade_out_step, unsigned int min_alpha, unsigned int max_alpha);
void bgnd_pulsate_object_with_caps_and_scale(
    int object_id, int max_hold_ticks, float fade_in_step, int min_hold_ticks,
    float fade_out_step, unsigned int min_alpha, unsigned int max_alpha,
    float scale_step_xz, float scale_step_y,
    float min_scale_xz, float min_scale_y,
    float max_scale_xz, float max_scale_y);
void pulsate_object(
    MkHdr* owner, int sobj_id, int max_hold_ticks, int min_hold_ticks,
    float fade_in_step, float fade_out_step);
float p_track_cam_ang_y_light(void);
MkObj* bgnd_place_point_light_for_ticks(
    struct LightDefPoint* light_def, int ticks, float radius_step, int offset_from_tightrope);
void skytemple_arrange_fence_pebbles_around_pos(
    int player, unsigned int count, Vec* position);
void skytemple_set_fence_pebble_vel(
    int player, unsigned int count, float x, float y, float z);
void start_bl_beetles_live_top_floor(void);
void sh_lower_level_pebble_unhide(void);
void sh_lower_level_pebble_hide(void);
void bgnd_add_new_normal_check_for_hider(
    float normal_x, float normal_y, float normal_z, float distance);
void bgnd_init_pebbles(unsigned int player, unsigned int first, unsigned int end);
void bgnd_unhide_sobj_list(unsigned int* object_ids);
void load_bgnd_style(int player, const char* script_name);
int is_bgnd_locked(int bgnd_id);
int get_bgnd_flags(void);
int load_background(int bgnd_id);
void destroy_background_extras(void);
extern void bgnd_swap_level(int level);
float spad_xz_dot_xz(int lhs, int rhs);
void bgnd_collision_if_enable_col(int list_id, unsigned int collision_id);
MkObj* bgnd_fetch_obj(int object_id);
float bgnd_pebble_fetch_current_info(unsigned int field);
void bgnd_unhide_pebbles(int group);
void xfer_player_proc_to_script(MkObj* object, int function);
void bgnd_hide_pebbles(int player);
void bgnd_unhide_preload_obj(int model_index);
void bgnd_unhide_active_sobj(void);
void bgnd_collision_if_disable_col(int list_id, unsigned int collision_id);
extern GlobalBackgroundEntry global_background_data[];
float spad_xz_length_vector(int index);
extern MkObj* g_bgnd_preloaded_models[];
unsigned int get_next_bgnd(void);
float bgnd_move_plyrs_to_initial_pos(void);
void bgnd_rotate_sobj(unsigned int, float, float, float);
float bgnd_process_collision_info( unsigned int operation, float value1, float value2, float value3, float value4, float value5, float value6, float value7, float value8);
void bgnd_set_danger_zone_radius(float);
void bgnd_set_active_sobj_scale(float, float, float);
void bgnd_shadow_control(unsigned int);
float bgnd_get_sobj_ang_y(int);
void bgnd_set_player_shadow_ground_plane(int, float);
void bgnd_unhide_sobj_and_children(unsigned int);
void bgnd_delete_proc_by_id(int);
void bgnd_place_object_at_position(int object_id, int sobj_id, Vec* position, Vec* angles, int flags);
float script_fabs(float value);
void scripted_camera_script_exit(void);
void bgnd_hide_sobj_and_children(unsigned int);
void bgnd_collision_if_monitor_col_as(int, unsigned int, unsigned int, int);
void bgnd_unhide_sobj(unsigned int);
int float_to_int(float);
void bgnd_set_danger_zone_width(float);
void bgnd_set_active_danger_zone(unsigned int);
void bgnd_set_danger_zone_depth(float);
void mks_xfer_collision_info_plyr_to_script(int script_function, int player);
void bgnd_get_active_sobj_pos(Vec*);
void bgnd_setup_rx_handler(int);
void bgnd_active_sobj_no_ztest(void);
void bgnd_clean_up_floor(void);
float bgnd_call_script_function(void);
void bgnd_delete_danger_zone(unsigned int zone_index);
unsigned int bgnd_get_u32(int value_id);
void bgnd_set_active_sobj_pos_vel(float, float, float);
void bgnd_set_active_sobj_pos(float x, float y, float z);
void bgnd_set_active_sobj_in_obj(int model_index, unsigned int object_id);
void bgnd_turn_on_backface_culling(int unused);
void bgnd_turn_off_backface_culling(int unused);
void spad_set_vector(int index, unsigned int source);
float spad_get_pos(int index, unsigned int component);
void spad_sub_vectors(int destination, int first, int second);
void spad_norm_vector(int index);
void bgnd_create_named_npc_in_slot(
    unsigned int npc_id, const char* model_name, unsigned int animation_id,
    unsigned int bone_table);
void bgnd_add_brains_to_npc(
    unsigned int npc_id, float (*brain_function)(void));
void bgnd_npc_add_collision_shape(
    unsigned int npc_id, unsigned int obstacle_id, int track,
    float radius, float height, float offset_y, float unused_offset_z);
void xfer_player_proc_to_script_manual_messaging(
    PlyrPdata* fighter, MkObj* object, int function);
void bgnd_sobj_set_alpha(unsigned int, unsigned int);
void pebble_unhide_me(int player, int index);
void obj_sobj_set_material(MkSobj* object, unsigned int alpha);
void pebble_hide_me(int player, int index);
int bgnd_npc_get_aux_int_data(unsigned int, unsigned int);
MkObj* retrieve_bgnd_obj(void);
float bgnd_npc_get_ang_y(unsigned int npc_id);
void bgnd_launch_fx_at_plyr_pos_and_y(const char*, float);
void bgnd_collison_if_to_scripts_activate(void);
void bgnd_npc_set_pos_vel(unsigned int, float, float, float);
void bgnd_apply_active_sobj_pos_vel_drag(float, float, float);
void bgnd_launch_fx_to_sobj(const char*, int);
void set_obj_pos(MkObj* object, float x, float y, float z);
void bgnd_set_wall_hide_distance(float);
void bgnd_level_transition_end(void);
void bgnd_npc_set_y_ang(unsigned int, float);
void bgnd_add_scripted_brains_to_npc(unsigned int, unsigned int);
void bgnd_launch_fx_at_plyr_bid(const char*, int);
void bgnd_place_crack_when_plyr_hits_ground(unsigned int player_index);
void bgnd_apply_zoffset(unsigned int, float);
int bgnd_get_int(int value_id);
void bgnd_npc_adjust_y_ang(unsigned int, float);
void bgnd_force_ground_to(float);
void pebble_turn_culling_on(int player);
void bgnd_sobj_set_pos(unsigned int, float, float, float);
float bgnd_get_float(int value_id);
float rad_to_degrees(float);
void bgnd_init_cracks(void);
void bgnd_launch_plyr_blood_fx(int, int);
void bgnd_set_fx_ang_dir_to_i_vector(void);
void bgnd_set_danger_zone_y_angle(float);
void bgnd_sobj_set_ang(unsigned int, float, float, float);
void bgnd_sobj_set_ani_frame(unsigned int, unsigned int, int);
void bgnd_set_active_sobj(int);
void set_obj_ang(MkObj* object, float x, float y, float z);
void* ncs_bgnd_OBSTACLE_EVENT_get_plyr_pdata(void);
void bgnd_launch_fx_at_position(const char* name, float x, float y, float z);
void ncs_bgnd_nuke_collision_to_script_interface(void);
int bgnd_timer_get_tick_count(int);
void bgnd_collison_if_set_return_result(int);
void spad_add_vector(int, float, float, float);
void spad_scale_vector(int destination, unsigned int source, float scale);
void bgnd_hide_preload_obj(int);
void bgnd_npc_set_pos_y(unsigned int, float);
void bgnd_set_active_sobj_ang(float, float, float);
void bgnd_pebble_change_current_end_behavior(int);
void bgnd_pebble_rand_scale(int, float, float);
void make_subobject_transl(MkSobj* object);
void bgnd_init_timers(int);
void bgnd_clean_slaughterhouse(void);
void bgnd_create_sobjs(void);
void bgnd_reg_col_cb_for_beetle_lair(void);
void bgnd_move_player(unsigned int, int, int);
float spad_xz_cos_two_vectors(int, int);
void bgnd_init_all_uv_scroll_w_control(void);
void bgnd_pebble_burst_at_chunk_pos(int, int, int);
void bgnd_npc_get_pos(unsigned int, Vec*);
void bgnd_enable_danger_zone(unsigned int, int);
void bgnd_kill_fx(const char*);
MkObj* bgnd_preload_named_model(const char* model_name, unsigned int model_index);
MkObj* bgnd_get_preload_obj(int);
void bgnd_level_fatality_start(int player);
void bgnd_make_displayed_item_pickupable_at_active_sobj_pos(int item_id);
int bgnd_get_exec_tick_ctr(void);
void bgnd_set_danger_zone_center_position(float, float, float);
void bgnd_sobj_cam_volume_test_steer_over(unsigned int, float, float);
void bgnd_sobj_set_priority(unsigned int, int);
void bgnd_reset_sobj(int);
void bgnd_sobj_set_ani_framerate(unsigned int, unsigned int, float);
void bgnd_sh_level_1(void);
void bgnd_make_object_transl(unsigned int object_id);
void bgnd_rotate_xz_about_orgin_active_sobj(float);
void bgnd_make_mkobj_transl(MkObj* object);
void init_bgnd_info_struct(void);
void bgnd_allow_dirty_floor(void);
void bgnd_kill_all_launched_sobjs(void);
MkObj* bgnd_fx_get_binded_obj(int);
void bgnd_sh_level_2(void);
void bgnd_collison_if_set_info(void);
void bgnd_destroy_sobj_uv_scroll_w_control(unsigned int);
void bgnd_level_transition_start(void);
void bgnd_remove_cracks(void);
void bgnd_update_active_mksobj(void);
float bgnd_sobj_get_z_pos(int);
void bgnd_pebble_burst_at_pebble_pos(int, int, int);
void bgnd_set_fx_z_offset(const char *, float);
void bgnd_start_preload_sobj_morph(int, int, unsigned int, unsigned int);
void start_sobj_launch_monitor(void);
void bgnd_force_plyr_ground_plane(unsigned int, float);
void bgnd_set_active_sobj_zoffset(float);
void bgnd_npc_set_pos_vel_heading(unsigned int, float);
float bgnd_sobj_get_y_pos(int);
void bgnd_npc_set_ani_speed(unsigned int, float);
void bgnd_level_fatality_end(void);
void bgnd_collision_if_rx_override(unsigned int);
void bgnd_start_timer(unsigned int, int, int);
void bgnd_npc_set_scale(unsigned int, float, float, float);
void bgnd_sobj_set_pos_vel(unsigned int, float, float, float);
void bgnd_start_cracks(void);
float bgnd_blood_control(int, int, float);
void dont_fence_plyr_in(int);
void bgnd_set_plyr_gravity(float);
void pebble_turn_culling_off(int player);
int bgnd_launch_plyr_up_and_forward_running(void);
void bgnd_set_active_sobj_rop(int priority);
float degrees_to_rad(float);
void bgnd_register_danger_zone_callback(PlyrPdata*, int);
void spad_rotate_xz_vector(int, float);
void bgnd_npc_set_aux_int_data(unsigned int, unsigned int, int);
void bgnd_pebble_burst_at_pos(int, int, int, float, float, float);
float bgnd_sobj_get_x_pos(int);
void bgnd_enable_wall_hider(unsigned int);
void start_chunk_launch_monitor(void);
int bgnd_is_active_sobj_hidden(void);
void bgnd_no_z_write(unsigned int);
void bgnd_clean_beetlelair(void);
void bgnd_pebble_simple_launch_at_time(int, int, unsigned int, int);
void bgnd_sobj_get_ang(unsigned int, Vec *);
void set_obj_light_flags(MkObj* object, int flags);
void bgnd_set_kill_plane_for_launched_sobj(int);
void bgnd_no_z_test(unsigned int);
void bgnd_npc_set_pos(unsigned int, float, float, float);
void bgnd_set_viewing_of_danger_zones(int enabled);
void bgnd_sobj_set_rel_pos(unsigned int, float, float, float);
int bgnd_get_obj_pointer(int player);
void bgnd_run_camera_script(int, int);
void bgnd_clear_face_opponent_flags(void);
void bgnd_hide_active_sobj(void);
void bgnd_pebble_burst_set_end_state(int, unsigned int, unsigned int, int);
void bgnd_always_face_y(unsigned int);
float int_to_float(int);
void bgnd_npc_like_plyr(unsigned int);
void bgnd_active_sobj_no_zwrite(void);
void bgnd_hide_sobj(unsigned int);

RpAtomic* force_atomic_material_alpha(RpAtomic* atomic, void* alpha);
void load_bgnd_anim_files(int player, const char* section_name);

void bgnd_end_the_game_and_restart(void);
void bgnd_hide_mirror_guys(void);
void bgnd_reset_players_animation_height(void);
void bgnd_unhide_mirror_guys(void);
void hf_bgnd_set_in_setup_zone(int* ptr, int value);
void hf_bgnd_set_smasher_mode(int* ptr, int value);
void nbc_script_debug_point(int arg0, int arg1, float arg2);
float bgnd_get_camera_y_angle(void);
float bgnd_get_camera_z_pos(void);
float bgnd_get_anim_info(int arg, int arg1, float arg2);

void bgnd_force_specularity_off_for_material(unsigned int object_id, unsigned int material_id);
void bgnd_sobj_set_texture_kl_values(
    unsigned int object_id, unsigned int material_id, int dual_texture, float l,
    int k);
void bgnd_chunk_explosion_match_velocity_with_params(
    float velocity_scale, float vertical_velocity,
    float random_vertical_velocity, char* shard_name, int bounce_limit,
    unsigned int spawn_count, unsigned int scale_mode, int motion_mode);
MkObj* ncs_bgnd_preload_named_model(
    const char* section_name, const char* model_name, int object_type,
    int transl, Vec* position, Vec* angles, Vec* scale);
void bgnd_launch_fx_at_active_sobj_pos_with_offset(
    const char* name, float x_offset, float y_offset, float z_offset);
int bgnd_pfxhandle_spawn_at_bid(const char* name, MkObj* object, int bone);
void bgnd_launch_fx_at_bid_of_mkobj(const char* name, MkObj* object, int bone);
AnimPdata* animate_obj(MkObj* object, AnimScript* script, const int* bone_tags,
                       MkFlippedBoneMap* flipped_bones, void* ground_collisions,
                       float playback_rate, int active);
int pfxhandle_bgnd_spawn_at_position(const char* name, float x, float y, float z);
void bgnd_launch_fx_at_sobj_pos(const char* name, unsigned int object_id, float y_offset);
int bgnd_get_first_shape_center_for_obstacle_id(int obstacle_id, int scratch_index);
void mks_xfer_plyr_to_STYLE_r_make_attacker_prone_in_stance(PlyrPdata* player);
void mks_xfer_collision_info_plyr_to_bgnd_script(PlyrPdata* player, int script_function);
void bgnd_restore_player(void);
void bgnd_collison_if_monitor_col_set(
    int list_index, unsigned int collision_id, int monitor_mode, int bit7,
    int bit6, unsigned int script_function, int return_result,
    int collision_mode);
void bgnd_collison_if_monitor_col(
    int list_index, unsigned int collision_id, int monitor_mode, int bit7,
    int bit6, unsigned int script_function, int return_result);
void bgnd_create_pebbles(
    int model_index, unsigned int object_id, unsigned int player, int mode,
    unsigned int count);
void bgnd_enable_obj_pos_and_ang_setting(MkObj* object, Vec* position, Vec* angles);
void bgnd_npc_start_ani(
    unsigned int npc_id, unsigned int animation_id, unsigned int flags,
    float transition_frames, float speed);
void bgnd_pebble_burst_set_value(
    int player, unsigned int first, unsigned int end, int field, float x,
    float y, float z, float x_spread, float y_spread, float z_spread);
void bgnd_pebble_burst_set_value_min_max(
    int player, unsigned int first, unsigned int end, int field, float minimum,
    float maximum);
void bgnd_set_collision_plane_for_launched_sobj(
    int test_type, unsigned int function_index, unsigned int argument);
void bgnd_set_launch_velocity_based_on_sobj_pos(
    int velocity_index, unsigned int source_id, unsigned int target_id,
    float horizontal_velocity, float vertical_velocity);
void bgnd_set_sobj_launch_params(
    int velocity_index, int angle_index, unsigned int angle_source,
    float impact_scale, float angle_scale, float random_x, float random_y,
    float random_z, float vertical_velocity, float heading);
void bgnd_set_sobj_launch_params_exact(
    int velocity_index, int angle_index, float impact_scale, float angle_x,
    float angle_y, float angle_z, float vertical_velocity, float heading);
void bgnd_sobj_cam_frustum_test_into_transparent(unsigned int sobj_id, float scale, float y_offset);
void bgnd_start_preload_sobj_uv_scroll(
    int model_index, int object_id, float u1, float v1, float u2, float v2);
void bgnd_start_script_in_proc_bigstack(int process_id, unsigned int script_index);
void ncs_set_pebble_pos(PebbleData* data, int index, Vec* position);
void obj_sobj_cam_frustum_test_into_transparent(
    MkObj* object, unsigned int sobj_id, float scale, float y_offset);
void* get_general_pebble_data(PebbleData* pebble_data);
PebbleData* ncs_create_pebbles_with_sobj(MkSobj* object, unsigned int count);
struct BgndPebbleControl* bgnd_create_pebbles_with_sobj(
    MkSobj* object, unsigned int player, int mode, unsigned int count);
struct BgndPebbleMonitor* ncs_create_pebble_monitor_proc(
    MkSobj* object, PebbleData* pebble_data, int mode, unsigned int count);
void bgnd_create_danger_zone(
    int shape_type, unsigned int zone_index, unsigned int obstacle_id,
    float height, unsigned int collision_script_function);
void bgnd_launch_plyr_up_and_forward(
    float ground_y, float gravity, float vertical_velocity,
    float forward_velocity, int duration, float damping, int animation);
void bgnd_launch_sobj(
    int model_index, unsigned int object_id, unsigned int position_index,
    unsigned int velocity_index, unsigned int angular_velocity_index,
    unsigned int angle_index, float parameter, unsigned int scale_index);
void bgnd_pebble_change_current_behavior(
    float velocity_x, float velocity_y, float velocity_z, float angular_x,
    float angular_y, float angular_z, unsigned int ticks, int behavior_param);
void bgnd_pebble_change_current_behavior_to_bounce(
    float velocity_x, float velocity_y, float velocity_z, float angular_x,
    float angular_y, float angular_z, unsigned int ticks, int bounce_param);
void bgnd_pebble_launch_at_time(
    int player, int index, float position_x, float position_y, float position_z,
    float scale_x, float scale_y, float scale_z, float angle_x, float angle_y,
    float angle_z, unsigned int delay, int behavior_param);
void bgnd_place_weapon_at_position(
    int primary_object_id, int secondary_object_id, int primary_sobj_id,
    int secondary_sobj_id, int paired, float primary_x, float primary_y,
    float primary_z, float primary_angle_x, float primary_angle_y,
    float primary_angle_z, float secondary_x, float secondary_y,
    float secondary_z, float secondary_angle_x, float secondary_angle_y,
    float secondary_angle_z, int pickup_sobj_id, float radius, float height,
    float collision_x, float collision_y, float collision_z, int permanent);
void bgnd_set_sobj_uv_scroll_abs_values(float u1, float v1, float u2, float v2, unsigned int index);
void bgnd_set_sobj_uv_scroll_rate_values(
    float u1, float v1, float u2, float v2, unsigned int index);
int bgnd_start_sobj_uv_scroll_w_control(
    int sobj_id, float u1, float v1, float u2, float v2,
    unsigned int translucent, unsigned int index);

float p_bgnd_script_in_proc(void);
float p_sh_throw_plyr_in_grinder(void);
float r_beetle_lair_transition(void);
float bgnd_launch_chunk(MkSobj* object, const Vec* position, const Vec* velocity,
                        const Vec* angular_velocity, const Vec* angles, float vertical_accel,
                        unsigned int end_mode, const Vec* scale, int field_0C, int field_10);
float bgnd_npc_idle(void);
void bgnd_make_object_available_pickupable(int item_id);

extern int konquest_npc_bones[18];

extern unsigned long long default_bgnd_bits;
extern unsigned long long default_pz_bgnd_bits;

#ifdef __cplusplus
}
#endif

#endif
