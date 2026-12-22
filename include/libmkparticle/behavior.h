#ifndef LIBMKPARTICLE_BEHAVIOR_H
#define LIBMKPARTICLE_BEHAVIOR_H

#include "dolphin/types.h"
#include "libmkparticle/fields.h"
#include "libmkparticle/pfxmath.h"
#include "libmkparticle/range.h"
#include "libmkparticle/vm.h"

static inline int pfx_field_get_offset(PfxFieldDescription* const field) {
    return field->offset;
}

typedef union PfxUpdateArguments {
    PfxFieldDescription field;
    struct {
        float x;
        float y;
        float z;
        float scale;
    } PFX_VECTOR_ALIGN vector;
    struct {
        void* table;
        PfxFieldDescription index_field;
    } table;
    struct {
        PfxFieldDescription age_field;
        float start_time;
        float duration;
        int start_alpha;
        int end_alpha;
    } fade;
    struct {
        PfxFieldDescription age_field;
        float duration;
        int last_color;
        int first_color;
        void* colors;
    } color_lerp;
    struct {
        PfxFieldDescription age_field;
        float frame_time;
        short frame_count;
        short frame_offset;
        int mode;
        PfxTextureAnim* frame_source;
    } texture_anim;
} PfxUpdateArguments;

typedef struct PfxKillInstruction {
    int opcode;
    PfxFieldDescription field;
    int component_offset;
    struct PfxBehavior* target;
    int use_reference_field;
    union {
        float scalar;
        unsigned int reference_field;
    };
} PfxKillInstruction;

typedef struct PfxUpdateInstruction {
    int opcode;
    float scalar_04;
    PfxFieldDescription field;
    PfxUpdateArguments arguments;
} PfxUpdateInstruction;

typedef struct PfxInitInstruction {
    int opcode;
    PfxFieldDescription field;
    union {
        PfxFloatRange range;
        unsigned int source_field;
    } argument;
} PfxInitInstruction;

typedef struct PfxBehavior {
    int particle_count;
    int active_particle_count;
    PfxFieldBuffer previous_streams[2];
    void* auxiliary_stream_100;
    int auxiliary_stream_100_stride;
    char pad020[8];
    PfxFieldBuffer current_streams[2];
    void* auxiliary_stream_300;
    int auxiliary_stream_300_stride;
    char pad040[8];
    PfxVm* effect;
    unsigned int age_field;
    int has_age_field;
    int age_field_offset;
    struct {
        int count;
        PfxKillInstruction instructions[4];
    } kill;
    struct {
        int count;
        PfxUpdateInstruction instructions[12];
    } update;
    struct {
        int count;
        PfxInitInstruction instructions[4];
    } init;
    void* link_0x384;
} PfxBehavior;

RETAIL_LAYOUT_CHECK(PfxFieldDescriptionSizeCheck, (sizeof(PfxFieldDescription) == 0xC));
RETAIL_LAYOUT_CHECK(PfxKillInstructionSizeCheck,
    (sizeof(PfxKillInstruction) == 0x20));
RETAIL_LAYOUT_CHECK(PfxInitInstructionSizeCheck,
    (sizeof(PfxInitInstruction) == 0x18));
#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(PfxUpdateInstructionSizeCheck,
    (sizeof(PfxUpdateInstruction) == 0x30));
RETAIL_LAYOUT_CHECK(PfxUpdateArgumentsSizeCheck,
    (sizeof(PfxUpdateArguments) == 0x1C));
RETAIL_LAYOUT_CHECK(PfxBehaviorSizeCheck, (sizeof(PfxBehavior) == 0x388));
#endif
#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
RETAIL_LAYOUT_CHECK(PfxUpdateInstructionSizeCheck,
    (sizeof(PfxUpdateInstruction) == 0x40));
RETAIL_LAYOUT_CHECK(PfxUpdateArgumentsSizeCheck,
    (sizeof(PfxUpdateArguments) == 0x20));
RETAIL_LAYOUT_CHECK(PfxBehaviorSizeCheck, (sizeof(PfxBehavior) == 0x460));
#endif

int pfx_num_behaviors(PfxVm* pfx);
PfxBehavior* pfx_behavior(PfxVm* pfx, int index);
void bind_behavior_to_effect(PfxBehavior* behavior, PfxVm* pfx);
void behavior_adjust_streams(PfxBehavior* source, PfxBehavior* destination);
PfxKillInstruction* add_kill_insn(PfxBehavior* behavior, int opcode,
                                  unsigned int field);
void pfx_behaviors_frame_begin(PfxVm* pfx);
void pfx_behaviors_frame_end(PfxVm* pfx);
void behavior_fixup_targets(PfxBehavior* behavior,
                            PfxBehavior* const* old_targets,
                            PfxBehavior* const* new_targets, int target_count);
void pfx_behaviors_fixup_targets(PfxBehavior** behaviors,
                                 PfxBehavior** old_targets, int count);
PfxInitInstruction* add_init_insn(PfxBehavior* behavior, int opcode,
                                  unsigned int field);
void pfx_behavior_scan_fields(PfxBehavior* behavior,
                              PfxFieldSet* particle_fields,
                              PfxFieldSet* render_fields);
void pfxvm_update_make_last_insn_first(PfxBehavior* behavior);
void _pfxvm_execute_initial_behavior(PfxBehavior* behavior, float frame_time);
void pfxvm_initial_reflect(PfxBehavior* behavior, unsigned int field);
void pfxvm_initial_set_float_range(PfxBehavior* behavior, unsigned int field,
                                   PfxFloatRange* range);
void pfxvm_initial_multiply_float_range(PfxBehavior* behavior,
                                        unsigned int field,
                                        PfxFloatRange* range);
void pfxvm_initial_add_v3(PfxBehavior* behavior, unsigned int field,
                          unsigned int source_field);
void pfxvm_initial_divert(PfxBehavior* behavior, unsigned int field,
                          PfxFloatRange* range);

void move_particle_to_behavior(PfxBehavior* source, int particle,
                               PfxBehavior* destination);
void kill_behavior_particle(PfxBehavior* behavior, int particle);
void pfxvm_kill_on_y_less_than_field(PfxBehavior* behavior,
                                      unsigned int field,
                                      unsigned int reference_field);
void pfxvm_kill_on_intersect_plane_y(PfxBehavior* behavior, float plane);
void pfxvm_kill_on_intersect_plane_z(PfxBehavior* behavior, float plane);
void pfxvm_kill_on_intersect_plane_x(PfxBehavior* behavior, float plane);
void pfxvm_kill_on_greater(PfxBehavior* behavior, unsigned int field,
                           float value);
void pfxvm_kill_percent(PfxBehavior* behavior, float percent);
void pfxvm_kill_roundrobin(PfxBehavior* behavior, unsigned int field);
void pfxvm_change_on_greater(PfxBehavior* behavior, unsigned int field,
                             float value, PfxBehavior* target);
void pfxvm_change_on_less(PfxBehavior* behavior, unsigned int field,
                          float value, PfxBehavior* target);
void pfxvm_change_on_y_less(PfxBehavior* behavior, unsigned int field,
                            float value, PfxBehavior* target);
void pfxvm_change_on_y_less_than_field(PfxBehavior* behavior,
                                       unsigned int field,
                                       unsigned int reference_field,
                                       PfxBehavior* target);
void pfxvm_execute_behavior_kill(PfxBehavior* behavior);

#endif
