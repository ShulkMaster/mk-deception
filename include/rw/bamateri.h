#ifndef RW_BAMATERI_H
#define RW_BAMATERI_H

#include "rw/rpworld_types.h"

void _rpMaterialSetDefaultSurfaceProperties(
    const RpSurfaceProperties* surface);
int RpMaterialRegisterPlugin(
    int size, unsigned int pluginID,
    RWCBPluginDefaultConstructor constructCB,
    RWCBPluginDefaultDestructor destructCB,
    RWCBPluginDefaultCopy copyCB);
int RpMaterialRegisterPluginStream(
    unsigned int pluginID, RWCBStreamRead readCB,
    RWCBStreamWrite writeCB,
    RWCBStreamSize getSizeCB);

#endif
