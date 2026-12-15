#ifndef LIBMKPARTICLE_FIELDS_H
#define LIBMKPARTICLE_FIELDS_H

#include "dolphin/types.h"
#include "libmkparticle/table.h"

typedef struct PfxVm PfxVm;

typedef struct PfxFieldDefinition {
    int description;
    int flag;
    int type;
} PfxFieldDefinition;

typedef struct PfxFieldSet {
    int render_flags;
    int particle_flags;
} PfxFieldSet;

typedef struct PfxFieldBuffer {
    unsigned char* data;
    int stride;
} PfxFieldBuffer;

typedef struct PfxFieldDescription {
    int description;
    int stream;
    int offset;
} PfxFieldDescription;

RETAIL_LAYOUT_CHECK(PfxFieldDescriptionSizeCheck,
    (sizeof(PfxFieldDescription) == 0xC));

extern PfxFieldDefinition properties[];
extern PfxFieldDefinition render_fields[6];
extern PfxFieldDefinition parametric_fields[4];
extern const int _num_render_fields;

int get_size(int type);
unsigned int map_field_to_propertyflag(int description);
unsigned int map_field_to_renderflag(int description);
void add_field(PfxFieldSet* fields, unsigned int description);
int map_field_to_stream(int description);
int get_field_count(PfxFieldSet* fields);
void field_copy(PfxFieldBuffer* destination, PfxFieldBuffer* source,
                unsigned int field_size, int count);
void fill_field_description(PfxFieldDescription* descriptions,
                            PfxFieldSet fields, int parametric);

int get_field_offset(PfxVm* pfx, int description);
int has_field_description(PfxVm* pfx, int description);
void* pfx_get_field(PfxVm* pfx, int index, int description);

#define PFX_FIELD_AT(field, byte_offset)                                  \
    ((void*)((unsigned char*)(field) + (byte_offset)))

#endif
