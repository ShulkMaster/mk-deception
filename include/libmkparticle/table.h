#ifndef LIBMKPARTICLE_TABLE_H
#define LIBMKPARTICLE_TABLE_H

typedef struct PfxVm PfxVm;

typedef struct PfxSpawnTable {
    int type;
    int count;
    void* values;
} PfxSpawnTable;

void pfx_register_table(PfxVm* pfx, int index, void* table);

#endif
