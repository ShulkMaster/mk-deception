#include "game/gcspecskin.h"
#include "math/gxMath.h"
#include "game/specular.h"
#include "math/mk_math.h"
#include "platform/display.h"
#include "platform/gcdisplay.h"
#include "runtime/light.h"
#include "runtime/mk_plugins.h"
#include "rw/rplight.h"
#include "rw/rpworld_types.h"
#include "rw/rtquat.h"
#include "rw/rwcamera_internal.h"
#include "rw/rwengine.h"
#include "rw/rwframe.h"
#include "rw/rpskin.h"
#include "rw/rpmatfx.h"
#include "gameware/baimage.h"


RwMatrix SpecularMatrix;
unsigned char* ImagePixels = loading_image;
static RWbaimageUnk00* Image;
static int MKSpecularInstances;

static RpMaterial* restore_specular_texture_material_callback(RpMaterial* material, void* data);
static RpMaterial* swap_specular_texture_material_callback(RpMaterial* material, void* texture);
static RpAtomic* specskin_atomic_setup(RpAtomic* atomic, void* data);
static void* MKSpecularOpen(void* instance, int offset, int size);
static void* MKSpecularClose(void* instance, int offset, int size);

static inline MkSobj* atomic_mksobj(RpAtomic* atomic) {
    return MK_ATOMIC_PLUGIN(atomic)->sobj;
}

static inline void specular_normalize(RwV3d* vector) {
    float x = vector->x;
    float x_squared = x * x;
    float y_squared = vector->y * vector->y;
    float z_squared = vector->z * vector->z;
    float inverse_length =
        gxMathFastInvSqrt(z_squared + (x_squared + y_squared));

    vector->x = x * inverse_length;
    vector->y *= inverse_length;
    vector->z *= inverse_length;
}

static inline void specular_normalize_in_place(RwV3d* vector) {
    float inverse_length = gxMathFastInvSqrt(
        vector->z * vector->z +
        (vector->x * vector->x + vector->y * vector->y));

    vector->x *= inverse_length;
    vector->y *= inverse_length;
    vector->z *= inverse_length;
}

static RpMaterial* restore_specular_texture_material_callback(RpMaterial* material, void* data) {
    SpecularMaterialPluginData* spec;

    spec = mk_get_specular_material_plugin(material);
    if (spec->light != 0 && spec->saved_texture != 0) {
        material_restore_reflection_texture(material);
        material->surface = spec->savedSurface;
    }
    return material;
}

static RpMaterial* swap_specular_texture_material_callback(RpMaterial* material, void* texture) {
    SpecularMaterialPluginData* spec;
    void* reflection_texture;
    RpSurfaceProperties surface;

    reflection_texture = texture;
    spec = mk_get_specular_material_plugin(material);
    if (spec->light != 0) {
        material_cache_reflection_texture(material);
        material_set_reflection_texture(material, reflection_texture);
        surface = material->surface;
        spec->savedSurface = surface;
        surface.specular = 1.0f;
        material->surface = surface;
    }
    return material;
}

RpAtomic* force_specular_texture_atomic_callback(RpAtomic* atomic,
                                                 void* texture) {
    RpAtomic* atom;
    void* reflection_texture;
    RpGeometry* geometry;
    int index;
    int material_count;

    atom = atomic;
    reflection_texture = texture;
    geometry = atom->geometry;
    material_count = geometry->matList.numMaterials;
    index = 0;
    while (index < material_count) {
        if (mk_get_specular_material_plugin(
                geometry->matList.materials[index])->light != 0) {
            material_set_reflection_texture(
                geometry->matList.materials[index],
                reflection_texture);
        }
        index++;
    }
    return atomic;
}

RpAtomic* restore_specular_texture_atomic_callback(RpAtomic* atomic,
                                                   void* data) {
    RpGeometryForAllMaterials(atomic->geometry,
                              restore_specular_texture_material_callback,
                              data);
    return atomic;
}

RpAtomic* swap_specular_texture_atomic_callback(RpAtomic* atomic,
                                                void* texture) {
    RpGeometryForAllMaterials(atomic->geometry,
                              swap_specular_texture_material_callback,
                              texture);
    return atomic;
}

void SpecularMaterialCalcMatrix(RpMaterial* material) {
    SpecularMaterialPluginData* spec;
    RwMatrix* light_matrix;
    RwMatrix* frame_matrix;
    RwV3d reflected;
    RwMatrix matrix;
    float dot;
    float reflection_scale;
    float scaled_x;
    float scaled_y;
    float scaled_z;

    spec = mk_get_specular_material_plugin(material);
    if (spec->light != 0 && rpLightParentFrame(spec->light) != 0) {
        light_matrix = RwFrameGetLTM(rpLightParentFrame(spec->light));
        frame_matrix = RwFrameGetLTM(spec->frame);
        reflected = frame_matrix->at;

        dot = reflected.z * light_matrix->at.z +
              (reflected.x * light_matrix->at.x + reflected.y * light_matrix->at.y);
        if (dot < 0.0f) {
            reflection_scale = -2.0f * dot;
            scaled_x = light_matrix->at.x * reflection_scale;
            scaled_y = light_matrix->at.y * reflection_scale;
            scaled_z = light_matrix->at.z * reflection_scale;
            reflected.x += scaled_x;
            reflected.y += scaled_y;
            reflected.z += scaled_z;
        }

        matrix.at.x = reflected.x + light_matrix->at.x;
        matrix.at.y = reflected.y + light_matrix->at.y;
        matrix.at.z = reflected.z + light_matrix->at.z;
        specular_normalize(&matrix.at);

        matrix.right.x = Yaxis.y * matrix.at.z - Yaxis.z * matrix.at.y;
        matrix.right.y = Yaxis.z * matrix.at.x - Yaxis.x * matrix.at.z;
        matrix.right.z = Yaxis.x * matrix.at.y - Yaxis.y * matrix.at.x;
        specular_normalize_in_place(&matrix.right);

        matrix.up.x = matrix.at.y * matrix.right.z - matrix.at.z * matrix.right.y;
        matrix.up.y = matrix.at.z * matrix.right.x - matrix.at.x * matrix.right.z;
        matrix.up.z = matrix.at.x * matrix.right.y - matrix.at.y * matrix.right.x;
        RwMatrixUpdate(&matrix);
        SpecularMatrix = matrix;
    }
}

void SpecularMaterialSetup(RpMaterial* material, RpLight* light, RwFrame* frame,
                           RwTexture* phong_texture) {
    SpecularMaterialPluginData* spec;

    spec = mk_get_specular_material_plugin(material);
    if (material->surface.specular > 1.0f) {
        material->surface.specular = 1.0f;
    }
    if (material->surface.ambient > 1.0f) {
        material->surface.ambient = 1.0f;
    }
    if (material->surface.diffuse > 1.0f) {
        material->surface.diffuse = 1.0f;
    }
    spec->light = light;
    spec->frame = frame;
    spec->texture = phong_texture;
    if (spec->tint.red < 0x40) {
        spec->tint.red = 0x40;
    }
    if (spec->tint.green < 0x40) {
        spec->tint.green = 0x40;
    }
    if (spec->tint.blue < 0x40) {
        spec->tint.blue = 0x40;
    }
    material->pipeline = SpecSkinMaterialPipeline;
}

void specskin_initialize_clump(RpClump* clump) {
    RpClumpForAllAtomics(clump, specskin_atomic_setup, 0);
}

void specskin_turn_off_specularity_on_clump(RpClump* clump) {
    RwLLLink* end = &clump->atomicList;
    RwLLLink* link;

    link = clump->atomicList.next;
    while (link != end) {
        RwLLLink* next;
        RpGeometry* geometry;
        RpMaterialList* material_list;
        unsigned int material_count;
        unsigned int index;
        RpMaterial* material;
        RpSurfaceProperties surface;

        geometry = rpAtomicFromClumpNode(link)->geometry;
        next = link->next;
        geometry->flags &= ~0x20;
        material_list = &geometry->matList;
        material_count = material_list->numMaterials;
        index = 0;
        while (index < material_count) {
            material = _rpMaterialListGetMaterial(material_list, index);
            surface = material->surface;
            surface.specular = 0.0f;
            material->surface = surface;
            index++;
        }
        link = next;
    }
}

void specskin_force_clipping_clump(RpClump* clump, int value) {
    RwLLLink* end = &clump->atomicList;
    RwLLLink* link;

    link = clump->atomicList.next;
    while (link != end) {
        RwLLLink* next;
        RpGeometry* geometry;
        RpMaterialList* material_list;
        unsigned int material_count;
        unsigned int index;

        geometry = rpAtomicFromClumpNode(link)->geometry;
        next = link->next;
        material_list = &geometry->matList;
        material_count = material_list->numMaterials;
        index = 0;
        while (index < material_count) {
            mk_get_specular_material_plugin(
                _rpMaterialListGetMaterial(material_list, index))->clipValue = value;
            index++;
        }
        link = next;
    }
}

static RpAtomic* specskin_atomic_setup(RpAtomic* atomic, void* data) {
    MkSobj* mksobj;
    RpGeometry* geometry;
    RpAtomic* atom;
    struct SpecMatrixPalette* palette;
    int count;
    RwMatrix* slot0;
    RwMatrix* slot1;

    mksobj = atomic_mksobj(atomic);
    geometry = atomic->geometry;
    RpMatFXAtomicEnableEffects(atomic);
    atom = atomic;
    atom->pipeline = SpecSkinAtomicPipeline;
    RpGeometryForAllMaterials(geometry, specskin_material_setup, 0);
    if (mksobj != 0 && mksobj->matrices == 0) {
        palette = RwEngineInstance->fpMalloc(0x790, 0x30000);
        mksobj->matrices = (RwMatrix*)palette;
        palette->valid_bits = 0;
        for (count = 0; count < 0xF; count++) {
            slot0 = &palette->matrix[count];
            slot1 = slot0 + 15;
            RwMatrixSetIdentityMacro(slot0);
            RwMatrixSetIdentityMacro(slot1);
        }
    }
    return atom;
}

RpMaterial* specskin_material_setup(RpMaterial* material,
                                    void* is_player) {
    int phong_index;
    RpMaterial* mat;
    RpLight* light;
    int coeff_count;
    float threshold;
    float shininess;
    int use_player;
    float* coeff_pair;
    void* camera_frame;
    void* selected_texture;
    RpSurfaceProperties surface;

    phong_index = 0;
    mat = material;
    use_player = 1;
    if (is_player != 0) {
        use_player = 0;
    }
    if (use_player != 0) {
        RpMatFXMaterialSetEffects(material, 5);
        light = get_specular_light();
        if (light == 0) {
            light = create_default_specular_light();
        }
    } else {
        light = get_bgnd_specular_light();
        if (light == 0) {
            light = create_default_bgnd_specular_light();
        }
    }
    if (light == 0) {
        return 0;
    }
    shininess = mk_get_specular_material_plugin(mat)->shininess;
    if (shininess != 0.0f) {
        for (coeff_count = 0; coeff_count < 2; coeff_count++) {
            coeff_pair = &PhongCoefficients[coeff_count];
            threshold = 0.5f * (coeff_pair[0] + coeff_pair[1]);
            if (!(shininess >= threshold)) {
                break;
            }
            phong_index++;
        }
    } else {
        surface = mat->surface;
        surface.specular = 0.0f;
        mat->surface = surface;
    }
    selected_texture = PhongTextures[phong_index];
    camera_frame = Camera->object.object.parent;
    SpecularMaterialSetup(mat, light, camera_frame, selected_texture);
    return material;
}

void specular_condition_clump(RpClump* clump) {
    RwLLLink* link;
    RpGeometry* geometry;
    RwLLLink* end;
    RwLLLink* next;
    RpSkin* skin;
    unsigned int material_count;
    unsigned int material_index;
    MkmaterialPluginData* mkmat;
    SpecularMaterialPluginData* spec;
    RpMaterial* material;
    unsigned int flags;
    float material_shininess;
    RwRGBA material_tint;
    float material_gloss;

    link = clump->atomicList.next;
    end = &clump->atomicList;
    while (link != end) {
        geometry = rpAtomicFromClumpNode(link)->geometry;
        next = link->next;
        skin = RpSkinGeometryGetSkin(geometry);
        material_count = geometry->matList.numMaterials;
        material_index = 0;
        while (material_index < material_count) {
            material = geometry->matList.materials[material_index];
            spec = mk_get_specular_material_plugin(material);
            mkmat = MK_MATERIAL_PLUGIN(material);
            flags = mkmat->flags;
            material_shininess = mkmat->field_04;
            material_tint = mkmat->tint;
            material_gloss = mkmat->z_bias;
            spec->shininess = material_shininess;
            spec->tint = material_tint;
            spec->gloss = material_gloss;
            spec->flags.bits.reflectionPass = (flags & 0x80000000) == 0x80000000;
            spec->flags.bits.cullFront = (flags & 0x08000000) == 0x08000000;
            spec->flags.bits.swapMode = (flags & 0x20000000) == 0x20000000;
            spec->flags.skinRender.deferred = (flags & 0x40000000) == 0x40000000;
            if (material_shininess > 0.0f) {
                MK_SPECULAR_GEOMETRY_PLUGIN(geometry)->material_index =
                    material_index;
                if (skin == 0) {
                    specskin_material_setup(material, (void*)1);
                }
            }
            material_index++;
        }
        link = next;
    }
}

int specskin_plugin_attach(void) {
    unsigned int result;

    result = RwEngineRegisterPlugin(0, 0xDC, MKSpecularOpen, MKSpecularClose);
    return (result >> 31) ^ 1;
}

static void* MKSpecularOpen(void* instance, int offset, int size) {
    void* saved;
    int count;

    saved = instance;
    count = MKSpecularInstances;
    MKSpecularInstances = count + 1;
    if (count == 0) {
        SpecularCreatePipelines();
    }
    return saved;
}

static void* MKSpecularClose(void* instance, int offset, int size) {
    MKSpecularInstances = MKSpecularInstances - 1;
    return instance;
}
