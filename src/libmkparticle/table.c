#include "libmkparticle/table.h"
#include "libmkparticle/vm.h"

void pfx_register_table(PfxVm* pfx, int index, void* table) {
    pfx->tables[index] = table;
}
