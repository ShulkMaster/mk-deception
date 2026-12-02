#ifndef LIBMKPARTICLE_VM_H
#define LIBMKPARTICLE_VM_H

#include "dolphin/types.h"
#include "libmkparticle/color.h"
#include "libmkparticle/pfxmath.h"
#include "math/gxVect.h"

typedef struct PfxMetrics PfxMetrics;
typedef struct PfxBehavior PfxBehavior;
typedef struct PfxVm PfxVm;
typedef struct PfxParametricState PfxParametricState;
struct PfxSpawnTable;
struct PfxFieldDescription;

typedef struct PfxVec3 {
    float x;
    float y;
    float z;
} PFX_VECTOR_ALIGN PfxVec3;

typedef struct PfxParametricParticle {
    PfxVec3 position;
    PfxVec3 velocity;
    float birth_time;
    float size;
    float texture;
#ifdef VERSION_GQNE5D
    PfxColor color;
#endif
} PfxParametricParticle;

struct PfxParametricState {
    float texture_curve[64];
    int texture_curve_count;
    char pad104[0x0C];
    float size_curve[64];
    int size_curve_count;
    char pad214[0x0C];
    PfxColor color_curve[64];
    int color_curve_count;
    char pad324[0x0C];
    PfxVec3 acceleration;
    float vertical_acceleration;
    float damping;
    float texture_rate;
    int particle_capacity;
    int particle_cursor;
    float lifetime;
    float minimum_y;
    PfxParametricParticle particles[];
};

typedef struct PfxTransform {
    union {
        PfxMatrix matrix;
        struct {
            char pad00[0x30];
            Vec position;
            char pad3C[4];
        };
    };
    int live;
    int particle_field_stride;
} PfxTransform;

typedef struct PfxRuntimeBuffer {
    unsigned char* particle_data;
    int particle_stride;
    unsigned char* render_data;
    int render_stride;
    char pad10[0x10];
} PfxRuntimeBuffer;

typedef struct PfxTextureFrame {
    float u;
    float v;
} PfxTextureFrame;

typedef struct PfxEmitterFlags {
#ifdef VERSION_GQNE5D
    unsigned char cycle_paused : 1;
    unsigned char emission_enabled : 1;
    unsigned char flag_0x20 : 1;
    unsigned char constant_rate : 1;
    unsigned char flags_0x0F : 4;
#endif
#ifdef VERSION_SLUS_208_81
    int cycle_paused;
#endif
} PfxEmitterFlags;

typedef union PfxSpawnArguments {
    PfxColor color;
    PfxTextureFrame uv;
    PfxVec3 point;
    struct {
        PfxVec3 minimum;
        PfxVec3 extent;
    } box;
    struct {
        union {
            struct PfxSpawnTable* table;
            int table_index;
        };
        unsigned int field;
        unsigned int source_field;
    } table;
    struct {
        int minimum;
        int maximum;
    } integer_range;
    struct {
        float minimum;
        float maximum;
    } scalar_range;
    struct {
        PfxVec3 axis;
        float argument0;
        float argument1;
        float argument2;
        float argument3;
        int option;
    } shape;
    struct {
        PfxVec3 origin;
        float minimum_radius;
        float maximum_radius;
        int quadratic_radius;
    } sphere;
    struct {
        PfxVec3 offset;
        float minimum_length;
        float length_range;
        unsigned int source_field;
        int clamp_y;
        float y;
    } from_position;
    unsigned int words[8];
    float scalars[8];
} PfxSpawnArguments;

typedef struct PfxEmitterInstruction {
    int opcode;
    int field_description;
    int storage_type;
    int field_offset;
#ifdef VERSION_GQNE5D
    char pad10[0x24];
#endif
#ifdef VERSION_SLUS_208_81
    char pad10[0x20];
#endif
    union {
        PfxSpawnArguments spawn;
        union {
            struct {
                int start;
                int end;
            } integer;
            struct {
                float start;
                float end;
            } scalar;
        } value;
    };
} PfxEmitterInstruction;

typedef struct PfxVmEmitter {
    PfxVec3 position;
    float birth_rate;
    float partial_birth;
    float age;
    float lifetime;
    PfxEmitterFlags flags;
#ifdef VERSION_GQNE5D
    char pad01D[3];
#endif
    float cycle_length;
    float cycle_length_variation;
    int birth_limit;
    int cycle_limit;
    float current_cycle_length;
    float cycle_position;
    int birth_count;
    int cycle_index;
    int field_40;
#ifdef VERSION_SLUS_208_81
    char pad048[8];
    int instruction_count;
    int emission_enabled;
#endif
    PfxEmitterInstruction instructions[8];
#ifdef VERSION_GQNE5D
    int instruction_count;
#endif
#ifdef VERSION_SLUS_208_81
    int flag_0x20;
    char pad364[0xC];
#endif
    union {
        void* user_data;
        void* transform;
        PfxMatrix* pfx_transform;
    };
} PfxVmEmitter;

typedef struct PfxEmitterTransfer {
    int particle_count;
    unsigned char* source;
    int source_stride;
    struct PfxEmitterTransfer* next;
} PfxEmitterTransfer;

typedef void (*PfxSpawnCallback)(PfxVm* pfx, int first_particle,
                                 int particle_count);

struct PfxVm {
    union {
        PfxMatrix matrix;
        struct {
            Vec basis0;
            char pad00C[4];
            Vec basis1;
            char pad01C[0x24];
        };
    };
    struct {
        unsigned int disabled : 1;
        unsigned int cull_enabled : 1;
        unsigned int visible : 1;
        unsigned int bit4 : 1;
        unsigned int frame_end_pending : 1;
        unsigned int low_bits : 3;
    } frame_flag_bits;
    union {
        void* runtime_buffer_a;
        PfxRuntimeBuffer* typed_runtime_buffer_a;
    };
    union {
        void* runtime_buffer_b;
        PfxRuntimeBuffer* typed_runtime_buffer_b;
    };
    float elapsed_time;
    int particle_capacity;
    int particle_cursor;
    int active_transform;
    int previous_transform;
    int flags_0x60;
    int particle_user_data_size;
    void* particle_data;
    int particle_vector_stride;
    PfxTransform transforms[3];
    union {
        PfxParametricState* parametric;
        void* name_obj;
    };
    char pad14C[4];
#ifdef VERSION_SLUS_208_81
    char pad150[4];
#endif
    unsigned int flag150_80 : 1;
    unsigned int flag150_40 : 1;
    unsigned int flag150_20 : 1;
    unsigned int flag150_10 : 1;
    unsigned int flag150_08 : 1;
    unsigned int flag150_04 : 1;
    unsigned int flag150_02 : 1;
    unsigned int flag150_01 : 1;
    unsigned int flag151_80 : 1;
    unsigned int flag151_40 : 1;
    unsigned int flag151_20 : 1;
    unsigned int flag151_10 : 1;
    unsigned int : 2;
    unsigned int flag151_02 : 1;
    unsigned int : 1;
    float light_attenuation[3] PFX_VECTOR_ALIGN;
    PfxColor light_color;
    PfxVec3 light_position;
    float z_bias;
    struct RwTexture* render_texture;
#ifdef VERSION_GQNE5D
    struct RwTexture* alpha_texture;
#endif
    int render_blend_mode;
    short texture_frame_count;
    short texture_mode;
    float texture_frame_time;
    float texture_u_step;
    float texture_v_step;
    PfxTextureFrame* texture_frames;
    PfxVec3 geometry_axis0;
    PfxVec3 geometry_axis1;
    float geometry_scale0;
    float geometry_scale1;
    PfxColor color1B4;
    float billboard_size;
    float cull_radius;
#ifdef VERSION_SLUS_208_81
    char pad1F8[8];
#endif
    int emitter_count;
    PfxVmEmitter* emitters;
    PfxEmitterTransfer* emitter_transfers;
    int behavior_count;
    union {
        void** behaviors;
        PfxBehavior** behavior_list;
    };
    int flags_0x1D4;
    int field_count;
    union {
        void* field_descriptions;
        struct PfxFieldDescription* typed_field_descriptions;
    };
    int field_0x1E0;
    union {
        PfxVec3 field_0x1E4;
        struct {
            float field1E4;
            float field1E8;
            float field1EC;
        };
    };
    PfxVec3 world_position;
    PfxVec3 field_0x1FC;
    float field_0x208;
    void* tables[2];
#ifdef VERSION_SLUS_208_81
    char pad26C[4];
#endif
    void (*transform_callback)(void);
    PfxSpawnCallback spawn_callback;
    char* name;
    int effect_id;
    PfxMetrics* metrics;
    float effect_scale;
    int field_0x22C;
    void* emitter_user_data;
    void* effect_allocations;
    float field238;
    int total_birth_count;
};

RETAIL_LAYOUT_CHECK(PfxEmitterTransferSizeCheck,
    (sizeof(PfxEmitterTransfer) == 0x10));
#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(PfxEmitterInstructionSizeCheck,
    (sizeof(PfxEmitterInstruction) == 0x54));
RETAIL_LAYOUT_CHECK(PfxSpawnArgumentsSizeCheck,
    (sizeof(PfxSpawnArguments) == 0x20));
RETAIL_LAYOUT_CHECK(PfxVmEmitterSizeCheck, (sizeof(PfxVmEmitter) == 0x2EC));
RETAIL_LAYOUT_CHECK(PfxVmSizeCheck, (sizeof(PfxVm) == 0x240));
#endif
#ifdef VERSION_SLUS_208_81
RETAIL_LAYOUT_CHECK(PfxEmitterInstructionSizeCheck,
    (sizeof(PfxEmitterInstruction) == 0x60));
RETAIL_LAYOUT_CHECK(PfxVmEmitterSizeCheck, (sizeof(PfxVmEmitter) == 0x380));
RETAIL_LAYOUT_CHECK(PfxVmSizeCheck, (sizeof(PfxVm) == 0x2A0));
RETAIL_LAYOUT_CHECK(PfxParametricParticleSizeCheck,
    (sizeof(PfxParametricParticle) == 0x30));
RETAIL_LAYOUT_CHECK(PfxParametricStateSizeCheck,
    (sizeof(PfxParametricState) == 0x660));
#endif

#endif
