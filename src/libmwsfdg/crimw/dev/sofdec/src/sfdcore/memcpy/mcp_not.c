#include "sofdec/uty_mem.h"
#include "runtime/cstring.h"

void* MEM_Copy(void* destination, const void* source, u32 size) {
    return memcpy(destination, source, size);
}
