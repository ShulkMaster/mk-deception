#ifndef LIBMKPARTICLE_TABLE_H
#define LIBMKPARTICLE_TABLE_H

typedef struct PfxFieldDescription PfxFieldDescription;

typedef struct PfxSpawnTable {
    int type;
    int count;
    void* values;
} PfxSpawnTable;

typedef struct PfxTableRegistry {
    char pad00[0x1D8];
    int field_count;
    PfxFieldDescription* field_descriptions;
    char pad1E0[0x1C];
    unsigned char field_0x1FC[0x10];
    void* tables[1];
} PfxTableRegistry;

void pfx_register_table(PfxTableRegistry* registry, int index, void* table);

#endif
