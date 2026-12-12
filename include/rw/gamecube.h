#ifndef RW_GAMECUBE_H
#define RW_GAMECUBE_H

#include "dolphin/gx.h"
#include "rw/gamecube_globals.h"
#include "rw/rpworld_types.h"
#include "gameware/dlrendst.h"
#include "gameware/setup.h"

extern unsigned int _RwDlFifoSize;
extern void* _RwDl_FIFO_XFB;
extern void* _RwDlDefaultFifo;
extern void* _RwGCXFB1;
extern void* _RwGCXFB2;
extern void* volatile _RwGCXFBCopy;
extern void* volatile _RwGCXFBDisp;
void RwGameCubeGetXFBs(void** displayed, void** copying);

extern int _RwDlPixelFormat;
extern GXRenderModeObj* _RwDlRenderMode;

typedef struct RwMatrix RwMatrix;

typedef struct RwGameCubeVtxFmt {
    unsigned int reserved_0x00;
    unsigned int vatA;
    unsigned int reserved_0x08[2];
    unsigned int vcdLo;
    unsigned int vcdHi;
} RwGameCubeVtxFmt;

typedef struct RpGameCubeVtxFmt {
    unsigned char positionType;
    unsigned char normalType;
    unsigned char texCoordType[8];
    unsigned char colorType;
    unsigned char field_0x0B;
    unsigned char positionFraction;
    unsigned char normalMode;
    unsigned char texCoordFraction[8];
    unsigned short refCount;
} RpGameCubeVtxFmt;

typedef struct RxGameCubeAtomicAllInOneInstanceData
    RxGameCubeAtomicAllInOneInstanceData;

typedef struct RwGameCubeVertexArray {
    void* data;
    unsigned char attribute;
    unsigned char stride;
    unsigned char descriptor;
    unsigned char reserved_0x07;
} RwGameCubeVertexArray;

typedef struct RwGameCubeVertexBuffer {
    unsigned short displayListToken;
    unsigned short meshSerialNum;
    unsigned int flags; /* Bit 0: vertex colors contain alpha. */
    unsigned int numArrays;
    RwGameCubeVertexArray arrays[1];
} RwGameCubeVertexBuffer;

RETAIL_LAYOUT_CHECK(RwGameCubeVtxFmtSizeCheck,
    sizeof(RwGameCubeVtxFmt) == 0x18);
RETAIL_LAYOUT_CHECK(RpGameCubeVtxFmtSizeCheck,
    sizeof(RpGameCubeVtxFmt) == 0x18);
RETAIL_LAYOUT_CHECK(RwGameCubeVertexArraySizeCheck,
    sizeof(RwGameCubeVertexArray) == 8);
RETAIL_LAYOUT_CHECK(RwGameCubeVertexBufferSizeCheck,
    sizeof(RwGameCubeVertexBuffer) == 0x14);

void _rxGCResEntryWaitDone(RWbaresourUnk03* entry);
void RwGameCubeCameraTextureFlush(RwRaster* raster, int generateMipmaps);
void _rwDlVtxFmtSetup(RpGameCubeVtxFmt* format,
                      RxGameCubeAtomicAllInOneInstanceData* instanceData);
void _rwDlTransformSetup(RwMatrix* matrix, int normalize);
void RpGameCubeVtxFmtSetPosition(RpGameCubeVtxFmt* format, int type,
                                 unsigned char fraction);
void RpGameCubeVtxFmtSetNormal(RpGameCubeVtxFmt* format, int type, int mode);
void RpGameCubeVtxFmtSetTexCoord(RpGameCubeVtxFmt* format, int index,
                                 int type, unsigned char fraction);
void RpGameCubeVtxFmtInit(RpGameCubeVtxFmt* format);
void RpGameCubeGeometrySetVtxFmt(RpGeometry* geometry,
                                 RpGameCubeVtxFmt* format);

#endif
