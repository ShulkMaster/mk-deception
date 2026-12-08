#ifndef GAME_BGND_JTB_H
#define GAME_BGND_JTB_H

struct Vec;

void bgnd_jtb_debug_info(float arg0, float arg1, float arg2);
void rd_set_impact_vector(float scale);
void nb_place_slave_in_bgnd(
    int npc_id, int rope_model_index, const char* model_name, int model_id,
    float anchor_x, float anchor_y, float anchor_z, float rope_length,
    float local_angle_x, float local_angle_y, float local_angle_z,
    float object_angle_x, float object_angle_y, float object_angle_z,
    float acceleration_divisor, float acceleration_scale, float field_8C);
void nb_npc_slave_plyr_process_collision(unsigned int npc_id);
void lower_mines_ani_to_point(
    void* script, float start_frame, float animation_step, float end_frame,
    int landing_sound, float vertical_velocity, float gravity,
    float transition, struct Vec* target, unsigned int frame_offset);

#endif
