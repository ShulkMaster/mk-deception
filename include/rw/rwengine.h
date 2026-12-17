#ifndef RW_RWENGINE_H
#define RW_RWENGINE_H

#include "rw/rwcore_types.h"
#include "gameware/bamemory.h"
#include "gameware/bafsys.h"
#include "gameware/rwstring.h"
#include "gameware/badevice.h"

RETAIL_LAYOUT_CHECK(RWbafsysUnk00SizeCheck, sizeof(RWbafsysUnk00) == 0x2C);
RETAIL_LAYOUT_CHECK(RWrwstringUnk00SizeCheck, sizeof(RWrwstringUnk00) == 0x44);
RETAIL_LAYOUT_CHECK(RWbadeviceUnk07SizeCheck, sizeof(RWbadeviceUnk07) == 0x38);
RETAIL_LAYOUT_CHECK(RWbadeviceUnk05SizeCheck, sizeof(RWbadeviceUnk05) == 0x158);

static inline RWbadeviceUnk05* rwEngineRecord(void)
{
    return (RWbadeviceUnk05*)RwEngineInstance;
}

#endif
