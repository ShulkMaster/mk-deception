#ifndef RW_RWSTREAM_INTERNAL_H
#define RW_RWSTREAM_INTERNAL_H

#include "gameware/babinary.h"
#include "rw/rwcore_types.h"
#include "rw/rwplcore.h"

typedef struct RpGeometry RpGeometry;
typedef struct RpMaterialList RpMaterialList;

typedef struct RwFrameList {
    RwFrame** frames;
    int numFrames;
} RwFrameList;

typedef struct RpGeometryList {
    RpGeometry** geometries;
    int numGeometries;
} RpGeometryList;

RwFrameList* _rwFrameListStreamRead(RWbastreamUnk02* stream, RwFrameList* frameList);
RwFrameList* _rwFrameListDeinitialize(RwFrameList* frameList);
RpGeometryList* GeometryListDeinitialize(RpGeometryList* geometryList);
RpMaterialList* _rpMaterialListStreamRead(RWbastreamUnk02* stream,
                                          RpMaterialList* materialList);
RpMaterialList* _rpMaterialListInitialize(RpMaterialList* materialList);
int _rwStringStreamGetSize(const char* string);
const char* _rwStringStreamWrite(const char* string, RWbastreamUnk02* stream);
char* _rwStringStreamFindAndRead(char* string, RWbastreamUnk02* stream);
#endif
