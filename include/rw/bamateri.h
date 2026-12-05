#ifndef RW_BAMATERI_H
#define RW_BAMATERI_H

#include "rw/rpworld_types.h"

void _rpMaterialSetDefaultSurfaceProperties(
    const RpSurfaceProperties* surface);
int RpMaterialRegisterPlugin(
    int size, unsigned int pluginID,
    RWCBPluginDefaultConstructor constructCB,
    RWCBPluginDefaultDestructor destructCB,
    RwPluginObjectCopy copyCB);
int RpMaterialRegisterPluginStream(
    unsigned int pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);

#endif
