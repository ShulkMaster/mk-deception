#ifndef MKD_GAME_PFXSCRIPT_H
#define MKD_GAME_PFXSCRIPT_H

#include "game/pfxscript_api.h"

struct PfxStepEffectDescription;
typedef struct MkSobj MkSobj;
typedef struct MkPfx MkPfx;
typedef struct LoadBgndCtx LoadBgndCtx;
typedef struct Vec Vec;
struct PfxScriptColorRow;
struct PfxLightArgs;
void create_step_fx(struct PfxStepEffectDescription* effect, char* name);
void create_multiemit_step_fx(struct PfxStepEffectDescription* effect,
                              char* name, int emitter_count);

struct PfxParametricEffectDescription;
void create_multiemit_parametric_fx(struct PfxParametricEffectDescription* effect,
                                    char* name, int emitter_count);
void create_parametric_fx(struct PfxParametricEffectDescription* effect, char* name);

struct MkObj;
void fx_bind_render_to_obj_bone(unsigned int handle, struct MkObj* object, int bone_index);
void fx_bind_emitter_to_obj_bone(unsigned int handle, struct MkObj* object, int bone_index);

unsigned int fx(const char* name);
unsigned int fx_by_owner(const char* name, unsigned int owner);
unsigned int fx_by_id(int effect_id, unsigned int owner);
void fx_reset(unsigned int handle);
void fx_reset_emit(unsigned int handle);
void resume_effect(const char* name);
void restart_effect(const char* name);
void spawn_random_size(float* table);

void fx_transfer(unsigned int handle, unsigned int owner);
void fx_hide(unsigned int handle, int hidden);
void update_fade_alpha(int color_field, int age_field, float start_time, float duration);
void change_on_y_less_than_field(int field, int source);
void enable_profiling(int enabled);
void emission_duration(float duration);
void initial_divert(int field, float minimum, float maximum);
void spawn_color(int field, int red, int green, int blue, int alpha);
void update_mul_scalar(int field, float x, float y, float z);
void emit_in_range(int field, float center, float width);
void emit_color(int field, int red, int green, int blue, int alpha);
void change_on_greater(int field, float value);
void texture_animation(float horizontal_scale, int vertical_frames, float speed);
void emit_uv(int field, float u, float v);
void emit_cuboid(int field, float x, float y, float z);
void emit_value_i(int field, int value);
void emit_from_pos(int field, int source, float x, float y, float z,
                   float minimum_length, float length_range);
void kill_on_y_less_than_field(int field, int reference_field);
void initial_multiply_float(int field, float minimum, float maximum);
void set_cycle_emission(int enabled);
void create_step_effect(struct PfxStepEffectDescription* effect);
void set_drag_coefficient(float coefficient);
void update_bounce(int field, int velocity_field, int bounce_count_field, float scale);
void set_rotation(float angle, float variance);
void create_y_mirror_effect(int priority);
unsigned int fx2(unsigned int bank_handle, const char* name);
void set_bounding_radius(float radius);
void initial_reflect(int field);
void set_growth_coefficient(float coefficient);
void emit_roundrobin_mechanism(int field, int source);
void bind_to_bone(int bone_index);
void kill_on_greater(int field, float value);
void udpate_roundrobin(int field);
void update_texanim_hold(int texture_field, int age_field, float frame_time,
                         int frame_count, int frame_offset);
void fxsys_set(int field, float value);
void fxsys_set_v3(int field, float x, float y, float z);
void texture_animation_with_vsize(
    float horizontal_scale, float vertical_scale, int vertical_frames,
    float speed);
void emit_constant_rate(void);
void initial_set_float(int field, float minimum, float maximum);
void change_on_less(int field, float value);
void update_wrapbox(int field, float scale, float x, float y, float z);
void particle_size(float size);
void emit_disc(int field, float x, float y, float z, float outer_radius);
void face_y(void);
void emit_value(int field, float value);
void fx_disable_ztest(unsigned int handle, int disabled);
void kill_at_plane(float plane);
void update_add_constant_v3(int field, float x, float y, float z);
void set_vertex_color(const struct PfxScriptColorRow* color);
void update_copy(int field);
void update_assign(int destination, int source);
void update_attract(int field, int target_field, float strength);
void set_aspect_ratio(float x, float y);
void emit_spherical(int field, float radius);
void initial_add_v3(int destination, int source);
void update_add_constant(int field, float value);
void update_texanim(int texture_field, int age_field, float frame_time,
                    int frame_count, int frame_offset);
void change_on_y_less(int field, float value);
void set_decal_plane(Vec* axes);
void z_bias(float bias);
void emit_disc2(int field, float x, float y, float z, float inner_radius, float outer_radius);
void kill_percent(float percent);
void kill_roundrobin(int field);
void set_cycle_length(float length, float position);
void set_light(struct PfxLightArgs* light);
void emit_spherical_from_boundary(int field, float radius);
void update_add(int destination, int source);
void emit_from_point(float x, float y, float z);
void reset_effect_ppfx(MkPfx* effect);
void pfxscript_initialize(void);
void load_effect_bank_with_context(char* name, LoadBgndCtx* context);

void fx_bind_render_to_sobj(unsigned int handle, MkSobj* object);
void fx_get_v3(unsigned int handle, int field, Vec* value);
void update_lerp_color(
    int color_field, int age_field, float duration, int color_count,
    int first_color, struct PfxScriptColorRow* table);
void update_fade_alpha2(
    int color_field, int age_field, float start_time, float duration,
    int start_alpha, int end_alpha);
void emit_from_pos_clamp_y(
    int field, int source, float x, float y, float z, float minimum_length,
    float length_range, float clamped_y);
void emit_spherical_section(
    int field, float x, float y, float z, float radius, float radius_spread,
    float angle, float angle_spread);
void emit_cylindrical(
    int field, float x, float y, float z, float radius, float height,
    float start, float end);
void emit_cartesian(int field, float x, float y, float z, float width, float height, float depth);
void parametric_update(struct PfxParametricEffectDescription* effect);
#endif
