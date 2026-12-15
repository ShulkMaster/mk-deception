#include "libmkparticle/particle.h"
#include "fdlibm.h"
#include "libmkparticle/behavior.h"
#include "libmkparticle/config.h"
#include "libmkparticle/emitter.h"
#include "libmkparticle/fields.h"
#include "libmkparticle/metrics.h"
#include "libmkparticle/spawn.h"
#include "libmkparticle/texture_anim.h"
#include "libmkparticle/update.h"
#include "rw/rwengine.h"
#include "rw/rwcamera_internal.h"
#include "libmkparticle/streams.h"
#include "platform/fast_rw.h"
#include "runtime/cstring.h"
#include "runtime/cstdio.h"

static int crash_integer;
static int crash_pointer;
static int srcBlend;
static int dstBlend;
static int cullmode;
static int max_global_particle_count;
static int current_particle_count;
static int global_particle_count;
static signed char* volatile null_value;

int get_propfield_size(int type) {
    int index;

    index = 0;
    while (properties[index].flag != 0) {
        if (type == properties[index].description) {
            return get_size(properties[index].type);
        }
        index++;
    }
    return 0;
}

static int get_renderfield_size(int type) {
    int index;

    index = 0;
    while (render_fields[index].flag != 0) {
        if (type == render_fields[index].description) {
            return get_size(render_fields[index].type);
        }
        index++;
    }
    return 0;
}

int get_field_size(int type) {
    int size;

    size = get_propfield_size(type);
    if (size == 0) {
        size = get_renderfield_size(type);
    }
    return size;
}

int pfx_field_get_type(int field) {
    int index;

    index = 0;
    while (properties[index].flag != 0) {
        if (field == properties[index].description) {
            return properties[index].type;
        }
        index++;
    }
    index = 0;
    while (render_fields[index].flag != 0) {
        if (field == render_fields[index].description) {
            return render_fields[index].type;
        }
        index++;
    }
    index = 0;
    while (parametric_fields[index].type != 0) {
        if (field == parametric_fields[index].description) {
            return parametric_fields[index].type;
        }
        index++;
    }
    return field == 0x201;
}

void pfx_set_texture(PfxVm* pfx, RwTexture* texture) {
    pfx->render_texture = texture;
    if (pfx->render_texture == 0) {
        return;
    }
    pfx->flag150_20 = 1;
}

int pfx_frame_begin(PfxVm* pfx) {
    PfxVmEmitter* emitter;
    PfxRuntimeBuffer* buffer;
    PfxRuntimeBuffer* old_buffer;
    RwSphere sphere;
    int particle_stride;
    int render_stride;
    int index;

    pfx->previous_transform = pfx->active_transform;
    pfx->active_transform = (pfx->active_transform + 1) % 3;
    pfx->transforms[pfx->active_transform].live = 0;
    pfxmetrics_event(pfx->metrics, 0x1000);

    if (pfx->emitter_count != 0) {
        emitter = pfx_get_emitter(pfx, 0);
    } else {
        emitter = 0;
    }
    if (emitter != 0) {
        if (emitter->transform != 0) {
            float (*matrix)[4];

            matrix = emitter->transform->elements;
            pfx->world_position.x =
                matrix[3][0] +
                (emitter->position.z * matrix[2][0] +
                 (emitter->position.x * matrix[0][0] +
                  emitter->position.y * matrix[1][0]));
            matrix = emitter->transform->elements;
            pfx->world_position.y =
                matrix[3][1] +
                (emitter->position.z * matrix[2][1] +
                 (emitter->position.x * matrix[0][1] +
                  emitter->position.y * matrix[1][1]));
            matrix = emitter->transform->elements;
            pfx->world_position.z =
                matrix[3][2] +
                (emitter->position.z * matrix[2][2] +
                 (emitter->position.x * matrix[0][2] +
                  emitter->position.y * matrix[1][2]));
        } else {
            pfx->world_position.x = emitter->position.x;
            pfx->world_position.y = emitter->position.y;
            pfx->world_position.z = emitter->position.z;
        }
    }

    pfx->frame_flag_bits.visible = 1;
    if (pfx->frame_flag_bits.disabled != 0) {
        pfx->frame_flag_bits.visible = 0;
    }
    if (pfx->frame_flag_bits.cull_enabled != 0) {
        sphere.center.x = pfx->world_position.x;
        sphere.center.y = pfx->world_position.y;
        sphere.center.z = pfx->world_position.z;
        sphere.radius = pfx->cull_radius;
        if (RwCameraFrustumTestSphere(pfxsystem_globals.camera, &sphere) == 0) {
            pfx->frame_flag_bits.visible = 0;
        }
    }

    if (pfx->runtime_buffer_a->streams[0].stride == 0) {
        particle_stride = pfx_get_struct_size(pfx, 0x100);
        render_stride = pfx_get_struct_size(pfx, 0x300);
        pfx->runtime_buffer_a->streams[0].stride = particle_stride;
        pfx->runtime_buffer_b->streams[0].stride = particle_stride;
        pfx->runtime_buffer_a->streams[1].stride = render_stride;
        pfx->runtime_buffer_b->streams[1].stride = render_stride;
    }

    old_buffer = pfx->runtime_buffer_a;
    pfx->runtime_buffer_a = pfx->runtime_buffer_b;
    pfx->runtime_buffer_b = old_buffer;
    pfx->runtime_buffer_b->streams[1].data =
        streampool_lock(1, pfx->particle_capacity * pfx->runtime_buffer_b->streams[1].stride);
    pfx->runtime_buffer_b->streams[0].data =
        streampool_lock(0, pfx->particle_capacity * pfx->runtime_buffer_b->streams[0].stride);

    if (pfx->frame_flag_bits.frame_end_pending != 0) {
        pfx->frame_flag_bits.frame_end_pending = 0;
        pfx_frame_end(pfx);
        pfx->frame_flag_bits.frame_end_pending = 1;
    }

    buffer = pfx->runtime_buffer_b;
    if (buffer->streams[0].data == 0 || buffer->streams[1].data == 0) {
        pfx->particle_cursor = 0;
        for (index = 0; index < pfx->behavior_count; index++) {
            pfx->behavior_list[index]->particle_count = 0;
        }
        return 1;
    }
    return 0;
}

void pfx_frame_end(PfxVm* pfx) {
    int particle_bytes;
    int render_bytes;
    int count;

    pfx->transforms[pfx->active_transform].live = pfx->particle_cursor;
    if (pfx->frame_flag_bits.frame_end_pending != 0) {
        return;
    }
    if (pfx->frame_flag_bits.bit4 != 0) {
        count = pfx->particle_capacity;
        particle_bytes = count * pfx->runtime_buffer_b->streams[0].stride;
        render_bytes = count * pfx->runtime_buffer_b->streams[1].stride;
    } else {
        count = pfx->particle_cursor;
        particle_bytes = count * pfx->runtime_buffer_b->streams[0].stride;
        render_bytes = count * pfx->runtime_buffer_b->streams[1].stride;
    }
    if (pfx->runtime_buffer_b->streams[0].data != 0) {
        streampool_unlock(0, particle_bytes);
    }
    if (pfx->runtime_buffer_b->streams[1].data != 0) {
        streampool_unlock(1, render_bytes);
    }
}

void pfx_frame_end_check(PfxVm* pfx) {
}

void update_live_particles(PfxVm* pfx) {
    pfx->transforms[pfx->active_transform].live = pfx->particle_cursor;
}

void* pfx_get_field(PfxVm* pfx, int index, int field) {
    PfxRuntimeBuffer* buffer;
    PfxFieldDescription* descriptions;
    int i;

    switch (field) {
    case 0x500:
        return &pfxsystem_globals.field_0x500;
    case 0x501:
        return &pfxsystem_globals.field_0x501;
    case 0x502:
        return &pfxsystem_globals.field_0x502;
    }
    if (pfx == 0) {
        return 0;
    }
    switch (field) {
    case 0x200:
        return &pfx->field_0x1E4;
    case 0x203:
        return &pfx->world_position;
    case 0x202:
        return pfx_get_emitter(pfx, 0);
    case 0x201:
        return &pfx->field_0x1FC;
    case 0x204:
        return &pfx->field_0x208;
    case 0x600:
        return pfx->particle_data;
    }

    if (pfx->is_parametric != 0 && (field & 0xF00) == 0x300) {
        switch (field) {
        case 0x300:
            if ((pfx->particle_flags & 1) != 0) {
                return &pfx->parametric->particles[0].velocity;
            }
            return 0;
        default:
            return 0;
        }
    }
    if (pfx->is_parametric != 0) {
        switch (field) {
        case 0x400:
            return &pfx->parametric->particles[0].position;
        case 0x403:
            return &pfx->parametric->particles[0].size;
        case 0x402:
            return &pfx->parametric->particles[0].texture;
        }
    }

    if (pfx->field_descriptions == 0) {
        return 0;
    }
    switch (index) {
    case -1:
        buffer = pfx->runtime_buffer_a;
        break;
    case -2:
        buffer = pfx->runtime_buffer_b;
        break;
    default:
        return 0;
    }
    descriptions = pfx->field_descriptions;
    for (i = 0; i < pfx->field_count; i++) {
        if (field == descriptions[i].description) {
            unsigned char* data;

            data = buffer->streams[descriptions[i].stream].data;
            if (data != 0) {
                data += descriptions[i].offset;
            }
            if (descriptions[i].stream == 2) {
                return 0;
            }
            return data;
        }
    }
    return 0;
}

static int pfx_memory_is_set(PfxVm* pfx) {
    return pfx->runtime_buffer_a != 0;
}

void pfxvm_require_field(PfxVm* pfx, int field) {
    PfxFieldSet fields;
    int changed;

    changed = 0;
    fields.render_flags = pfx->render_flags;
    fields.particle_flags = pfx->particle_flags;
    add_field(&fields, field);
    if (field == 0x403) {
        pfx->flag151_40 = 1;
    }
    if (field == 0x402) {
        pfx->flag151_20 = 1;
    }
    if (fields.render_flags != pfx->render_flags) {
        changed = 1;
    }
    if (fields.particle_flags != pfx->particle_flags) {
        changed = 1;
    }
    if (!pfx_memory_is_set(pfx) || !changed) {
        pfx->render_flags = fields.render_flags;
        pfx->particle_flags = fields.particle_flags;
    }
}

int pfx_get_struct_size(PfxVm* pfx, int field) {
    switch (field & 0xF00) {
    case 0x100:
        return pfx->transforms[0].particle_field_stride;
    case 0x300:
        if (pfx->is_parametric != 0 && field == 0x300) {
            return sizeof(PfxParametricParticle);
        }
        return pfx->particle_vector_stride;
    case 0x400:
        return sizeof(PfxParametricParticle);
    case 0x200:
    case 0x500:
        return 0;
    case 0x600:
        return pfx->particle_user_data_size;
    default:
        pfx_halt("Invalid field ID for get_struct_size");
        return 0;
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x54); pfx_halt shape, warn slot inferred. */
void pfx_warn(const char* message) {
    if (_pfx_config.warn != 0) {
        _pfx_config.warn(message);
    } else {
        printf("PFX WARNING:%s\n", message);
    }
}

void pfx_halt(const char* message) {
    if (_pfx_config.halt != 0) {
        _pfx_config.halt(message);
    } else {
        printf("PFX HALT:%s\n", message);
    }
    crash_integer = *null_value;
    crash_pointer = 1 / (int)null_value;
}

void pfx_count_begin(void) {
    current_particle_count = 0;
}

void pfx_count_end(void) {
    global_particle_count = current_particle_count;
    if (current_particle_count > max_global_particle_count) {
        max_global_particle_count = current_particle_count;
    }
}

void pfx_count_add(PfxVm* pfx) {
    current_particle_count += pfx->transforms[pfx->active_transform].live;
}

static void v3_x_mat_4(PfxVec3* output, PfxVec3* vector,
                       const PfxMatrix* matrix) {
    output->x = matrix->elements[3][0] +
        (vector->z * matrix->elements[2][0] +
         (vector->x * matrix->elements[0][0] + vector->y * matrix->elements[1][0]));
    output->y = matrix->elements[3][1] +
        (vector->z * matrix->elements[2][1] +
         (vector->x * matrix->elements[0][1] + vector->y * matrix->elements[1][1]));
    output->z = matrix->elements[3][2] +
        (vector->z * matrix->elements[2][2] +
         (vector->x * matrix->elements[0][2] + vector->y * matrix->elements[1][2]));
}

void pfx_parametric_spawn(PfxVm* pfx, float frame_time) {
    PfxParametricState* state;
    int cursor;
    int capacity;
    PfxParametricParticle* particle;
    int old_count;
    PfxVmEmitter* emitter;
    PfxVec3 transformed;
    int emitter_index;
    int birth_count;
    int birth;

    pfxmetrics_event(pfx->metrics, 0x1001);
    state = pfx->parametric;
    cursor = state->particle_cursor;
    capacity = state->particle_capacity;
    particle = &state->particles[cursor];
    old_count = pfx->particle_cursor;

    for (emitter_index = 0; emitter_index < pfx->emitter_count;
         emitter_index++) {
        emitter = pfx_get_emitter(pfx, emitter_index);
        birth_count = _pfx_emitter_get_birthcount(emitter, frame_time, pfx);
        if (birth_count != 0) {
            for (birth = 0; birth < birth_count; birth++) {
                particle->birth_time = pfx->elapsed_time;
                particle->position = emitter->position;
                if (emitter->transform != 0) {
                    v3_x_mat_4(&transformed, &particle->position,
                               emitter->transform);
                    memcpy(&particle->position, &transformed, sizeof(transformed));
                }
                pfx->particle_cursor = cursor;
                if (emitter->flags.emission_enabled) {
                    __pfxvm_execute_spawn(pfx, emitter);
                }
                particle++;
                cursor++;
                if (cursor >= capacity) {
                    cursor = 0;
                    particle = pfx->parametric->particles;
                }
                pfx->particle_cursor = cursor;
            }
            pfx->parametric->particle_cursor = cursor;
            pfx->particle_cursor = old_count + birth_count;
            emitter->birth_count += birth_count;
        }
    }
    pfxmetrics_event(pfx->metrics, 0x2001);
}

void pfx_parametric_update(PfxVm* pfx, float frame_time) {
    PfxParametricState* state;
    float damping;
    float inverse_lifetime;
    float age;
    float normalized_age;
    float curve_position;
    float fraction;
    float inverse_fraction;
    float red[2];
    float green[2];
    float blue[2];
    float alpha[2];
    PfxColor blended_color;
    int index;
    int texture_curve;
    int valid_count;
    int size_curve;
    int color_curve;
    int texture_frames;
    int has_damping;
    int age_scaled_size;
    int curve_index;
    int stride;
    PfxVec3* position;
    float* texture;
    float* size;
    PfxColor* color;
    PfxTextureFrame* uv;

    damping = 1.0f;
    inverse_lifetime = 1.0f / pfx->parametric->lifetime;
    state = pfx->parametric;
    position = pfx_get_field(pfx, -2, 0x100);
    texture = pfx_get_field(pfx, -2, 0x102);
    size = pfx_get_field(pfx, -2, 0x103);
    color = pfx_get_field(pfx, -2, 0x101);
    uv = pfx_get_field(pfx, -2, 0x104);

    if (pfx->elapsed_time != 0.0f && pfx->particle_cursor != 0) {
        pfxmetrics_event(pfx->metrics, 0x1003);
        if (pfx->flag151_40 != 0 && size == 0) {
            return;
        }
        if (pfx->flag151_20 != 0 && texture == 0) {
            return;
        }

        texture_curve = pfx->render_flags & 0x20;
        size_curve = pfx->render_flags & 0x40;
        color_curve = pfx->render_flags & 0x10;
        texture_frames = pfx->texture_anim.frame_count;
        has_damping = state->damping != 0.0f;
        age_scaled_size = pfx->flag151_10;
        if (age_scaled_size) {
            size_curve = 0;
        }

        valid_count = 0;
        for (index = 0; index < state->particle_capacity; index++) {
            age = pfx->elapsed_time - state->particles[index].birth_time;
            normalized_age = age * inverse_lifetime;
            if (!(age > state->lifetime) && !(state->particles[index].birth_time <= 0.0f)) {
                *position = state->particles[index].position;
                if (has_damping) {
                    damping = pow(state->damping, age);
                }
                position->x += damping * (state->particles[index].velocity.x * age);
                position->y += damping * (state->particles[index].velocity.y * age);
                position->z += damping * (state->particles[index].velocity.z * age);
                position->x += damping * (state->acceleration.x * age);
                position->y += damping * (state->acceleration.y * age);
                position->z += damping * (state->acceleration.z * age);
                position->y += damping *
                               (age * (state->vertical_acceleration * age));

                if (!(position->y <= state->minimum_y)) {
                    valid_count++;
                    if (texture_curve != 0 && pfx->flag151_20 == 0) {
                        curve_position = normalized_age *
                                         (float)(state->texture_curve_count - 1);
                        curve_index = curve_position;
                        if (curve_index >= state->texture_curve_count) {
                            curve_index = state->texture_curve_count - 1;
                        }
                        fraction = curve_position - (float)curve_index;
                        *texture = (1.0f - fraction) *
                                       state->texture_curve[curve_index] +
                                   fraction * state->texture_curve[curve_index + 1];
                        *texture += state->texture_rate * age;
                    }
                    if (pfx->flag151_20 != 0) {
                        *texture = state->particles[index].texture + state->texture_rate * age;
                    }
                    if (size_curve != 0) {
                        curve_position = normalized_age *
                                         (float)(state->size_curve_count - 1);
                        curve_index = curve_position;
                        if (curve_index >= state->size_curve_count) {
                            curve_index = state->size_curve_count - 1;
                        }
                        fraction = curve_position - (float)curve_index;
                        *size = state->size_curve[curve_index] * (1.0f - fraction) +
                                state->size_curve[curve_index + 1] * fraction;
                    }
                    if (pfx->flag151_40 != 0) {
                        *size = state->particles[index].size;
                    }
                    if (age_scaled_size) {
                        *size = age * state->particles[index].size;
                    }
                    if (color_curve != 0) {
                        float color_fraction;
                        int color_index;
                        curve_position = normalized_age *
                                         (float)(state->color_curve_count - 1);
                        color_index = curve_position;
                        if (color_index >= state->color_curve_count) {
                            color_index = state->color_curve_count - 1;
                        }
                        color_fraction = curve_position - (float)color_index;
                        pfx_native_get_rgba(&state->color_curve[color_index],
                                            &red[0], &green[0], &blue[0], &alpha[0]);
                        pfx_native_get_rgba(&state->color_curve[color_index + 1],
                                            &red[1], &green[1], &blue[1], &alpha[1]);
                        inverse_fraction = 1.0f - color_fraction;
                        blended_color.r = inverse_fraction * red[0] +
                                          color_fraction * red[1];
                        blended_color.g = inverse_fraction * green[0] +
                                          color_fraction * green[1];
                        blended_color.b = inverse_fraction * blue[0] +
                                          color_fraction * blue[1];
                        blended_color.a = inverse_fraction * alpha[0] +
                                          color_fraction * alpha[1];
                        *color = blended_color;
                    }
                    if (texture_frames != 0) {
                        int frame;

                        frame = pfx_texture_getframe(
                            &pfx->texture_anim, age);
                        uv->u = pfx->texture_anim.frames[frame].u;
                        uv->v = pfx->texture_anim.frames[frame].v;
                    }
                    stride = pfx->transforms[0].particle_field_stride;
                    position = PFX_FIELD_AT(position, stride);
                    texture = PFX_FIELD_AT(texture, stride);
                    size = PFX_FIELD_AT(size, stride);
                    color = PFX_FIELD_AT(color, stride);
                    uv = PFX_FIELD_AT(uv, stride);
                }
            }
        }
        pfx->particle_cursor = valid_count;
        pfxmetrics_event(pfx->metrics, 0x2003);
    }
}

void pfx_run(PfxVm* pfx, float frame_time) {
    PfxBehavior* next_behavior;
    int index;
    int total_particles;
    PfxBehavior* behavior;

    pfx->elapsed_time += frame_time;
    if (pfx_frame_begin(pfx) != 0) {
        g_current_effect = 0;
        pfx->particle_cursor = 0;
        pfx_frame_end(pfx);
        return;
    }
    pfx_behaviors_frame_begin(pfx);
    for (index = 0; index < pfx->emitter_count; index++) {
        pfx_emitter_run_frame(pfx, index, frame_time);
    }

    total_particles = 0;
    pfxmetrics_event(pfx->metrics, 0x1003);
    g_current_effect = pfx;
    for (index = 0; index < pfx->behavior_count; index++) {
        behavior = pfx_behavior(pfx, index);
        if (index + 1 < pfx->behavior_count) {
            next_behavior = pfx_behavior(pfx, index + 1);
        } else {
            next_behavior = 0;
        }
        _pfxvm_execute_initial_behavior(behavior, frame_time);
        pfxvm_execute_behavior_update(behavior, frame_time);
        behavior->particle_count += behavior->active_particle_count;
        behavior->active_particle_count = 0;
        pfxvm_execute_behavior_kill(behavior);
        if (next_behavior != 0) {
            behavior_adjust_streams(behavior, next_behavior);
        }
        total_particles += behavior->particle_count;
    }
    g_current_effect = 0;
    pfx->particle_cursor = total_particles;
    pfxmetrics_event(pfx->metrics, 0x2003);
    pfx_behaviors_frame_end(pfx);
    pfx_frame_end(pfx);
}

void pfxsystem_frame_begin(void) {
    pfxmetrics_begin_frame();
    streampool_nextframe();
}

void pfxsystem_skip_render_frame(void) {
    streampool_skiprenderstream();
}

void pfxsystem_set_frame_info(int unused0, int unused1, const float* matrix,
                              RwCamera* camera) {
    int i;

    memcpy(&pfxsystem_globals.camera_facing, matrix,
           sizeof(pfxsystem_globals.camera_facing));
    for (i = 0; i < 4; i++) {
        pfxsystem_globals.camera_facing.elements[i][3] = 0.0f;
    }
    pfxsystem_globals.camera = camera;
}

void pfxsystem_widescreen_offset(int x, int y) {
    pfxsystem_globals.widescreen_x = x;
    pfxsystem_globals.widescreen_y = y;
}

void get_pfxsystem_widescreen_offset(int* out_x, int* out_y) {
    *out_x = pfxsystem_globals.widescreen_x;
    *out_y = pfxsystem_globals.widescreen_y;
}

void pfxsystem_init(void) {
    streampool_init();
}

void pfxsystem_set_global(int id, float value) {
    float* slot;

    if ((id & 0xF00) == 0x500) {
        slot = pfx_get_field(0, -2, id);
        if (slot != 0) {
            *slot = value;
        }
    }
}

void pfx_set_renderstate(PfxVm* pfx) {
    if (pfx->flag150_08 != 0 && pfx->flag150_04 != 0) {
        pfx->light_position.x = pfx->matrix.elements[3][0];
        pfx->light_position.y = pfx->matrix.elements[3][1];
        pfx->light_position.z = pfx->matrix.elements[3][2];
    }

    RwEngineInstance->dOpenDevice.fpRenderStateGet(0x14, &cullmode);
    RwRenderStateSet_rwRENDERSTATECULLMODE(1);
    RwEngineInstance->dOpenDevice.fpRenderStateGet(0xA, &srcBlend);
    RwEngineInstance->dOpenDevice.fpRenderStateGet(0xB, &dstBlend);

    switch (pfx->render_blend_mode) {
    case 0:
    default:
        RwRenderStateSet_SRCBLEND_DESTBLEND(5, 6);
        break;
    case 1:
        RwRenderStateSet_SRCBLEND_DESTBLEND(5, 2);
        break;
    }
}

void pfx_reset_renderstate(PfxVm* pfx) {
    RwRenderStateSet_SRCBLEND_DESTBLEND(srcBlend, dstBlend);
    RwRenderStateSet_rwRENDERSTATECULLMODE(cullmode);
}

void pfx_render_set_blendmode(PfxVm* pfx, int mode) {
    pfx->render_blend_mode = mode;
}

PfxVmEmitter* pfx_get_emitter(PfxVm* pfx, int index) {
    if (index < 0 || index >= pfx->emitter_count) {
        return 0;
    }
    return &pfx->emitters[index];
}

int pfx_verify(PfxVm* pfx) {
    int flags;

    flags = pfx->render_flags;
    if ((flags & 0x100) != 0 && (flags & 0x200) != 0) {
        return 0;
    }
    if (pfx->flag150_20 == 0) {
        return 0;
    }
    return 1;
}
