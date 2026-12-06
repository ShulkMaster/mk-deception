#include "platform/gcinstance.h"
#include "runtime/cstring.h"
#include "dolphin/gx.h"
#include "rw/dltextur.h"
#include "gameware/dltoken.h"
#include "rw/gamecube_globals.h"
#include "rw/gamecube_texture.h"
#include "rw/native_internal.h"
#include "rw/rpskin.h"
#include "gameware/baresour.h"
#include "rw/rwengine.h"
#include "rw/gamecube.h"
#include "rw/rwstream.h"
#include "gameware/baerr.h"
#include "rw/batextur.h"
#include "runtime/instance.h"
#include "dolphin/os/OSCache.h"

static unsigned char* AlignPointer4(const void* pointer) {
    return (unsigned char*)(((uptr)pointer + 3) & ~(uptr)3);
}

static void* _rpNativeRead(RWbastreamUnk02* stream, void* owner, RWbaresourUnk03** entry,
                           unsigned int mesh_count);

RWbastreamUnk02* inplaceSkinGeometryNativeRead(RWbastreamUnk02* stream, RpGeometry* geometry) {
    unsigned int version;
    unsigned int chunk_length;
    unsigned int packed_counts;
    int platform;
    unsigned int vertex_count;
    RpSkin* skin;

    if (!RwStreamFindChunk(stream, 1, &chunk_length, &version)) {
        return 0;
    }
    if (version < 0x34000 || version > 0x36003) {
        RWbaerrUnk01 error;

        error.unk00 = 0x116;
        error.unk04 = _rwerror(0x80000004);
        RwErrorSet(&error);
        return 0;
    }
    if (version < 0x34002) {
        RWbaerrUnk01 error;

        error.unk00 = 0x116;
        error.unk04 = _rwerror(0x80000004);
        RwErrorSet(&error);
        return 0;
    }
    if (!RwStreamReadInt32(stream, &platform, sizeof(platform))) {
        return 0;
    }
    if (platform != 6) {
        return 0;
    }

    skin = RwEngineInstance->fpFreeListAlloc(_rpSkinGlobals.skinFreeList,
                                                 0x30116);
    memset(skin, 0, sizeof(RpSkin));
    if (!RwStreamReadInt32(stream, &packed_counts, sizeof(packed_counts))) {
        return 0;
    }
    skin->numBones = (unsigned char)packed_counts;
    skin->numUsedBones = (unsigned char)(packed_counts >> 8);
    skin->maxNumWeights = (unsigned char)(packed_counts >> 16);
    vertex_count = geometry->numVertices;
    chunk_length -= 8;

    if (skin->maxNumWeights > 1) {
        skin->platformWeights =
            RwEngineInstance->fpMalloc(chunk_length + 5, 0x30116);
        skin->platformIndices =
            (unsigned char*)skin->platformWeights +
            skin->maxNumWeights * vertex_count;
        skin->platformIndices = AlignPointer4(skin->platformIndices);
        skin->skinToBoneMatrices =
            (RwMatrix*)((unsigned char*)skin->platformIndices +
                        skin->maxNumWeights * vertex_count);
        skin->skinToBoneMatrices =
            (RwMatrix*)AlignPointer4(skin->skinToBoneMatrices);
        skin->usedBoneList =
            (unsigned char*)skin->skinToBoneMatrices + skin->numBones * sizeof(*skin->skinToBoneMatrices);

        chunk_length = skin->numUsedBones;
        if (RwStreamRead(stream, skin->usedBoneList, chunk_length) != chunk_length) {
            return 0;
        }
        chunk_length = skin->maxNumWeights * vertex_count;
        if (RwStreamRead(stream, skin->platformIndices, chunk_length) !=
            chunk_length) {
            return 0;
        }
        chunk_length = skin->maxNumWeights * vertex_count;
        if (RwStreamRead(stream, skin->platformWeights, chunk_length) !=
            chunk_length) {
            return 0;
        }
        chunk_length = skin->numBones * sizeof(*skin->skinToBoneMatrices);
        if (RwStreamRead(stream, skin->skinToBoneMatrices, chunk_length) !=
            chunk_length) {
            return 0;
        }
    } else {
        skin->platformWeights =
            RwEngineInstance->fpMalloc(chunk_length + 3, 0x30116);
        skin->skinToBoneMatrices = skin->platformWeights;
        skin->skinToBoneMatrices =
            (RwMatrix*)AlignPointer4(skin->skinToBoneMatrices);
        skin->usedBoneList =
            (unsigned char*)skin->skinToBoneMatrices + skin->numBones * sizeof(*skin->skinToBoneMatrices);

        chunk_length = skin->numUsedBones;
        if (RwStreamRead(stream, skin->usedBoneList, chunk_length) != chunk_length) {
            return 0;
        }
        chunk_length = skin->numBones * sizeof(*skin->skinToBoneMatrices);
        if (RwStreamRead(stream, skin->skinToBoneMatrices, chunk_length) !=
            chunk_length) {
            return 0;
        }
    }
    RpSkinGeometrySetSkin(geometry, skin);
    return stream;
}

RpGeometry* inplaceGeometryNativeRead(RWbastreamUnk02* stream, RpGeometry* geometry) {
    return _rpNativeRead(stream, geometry, &geometry->repEntry,
                         geometry->meshHeader->numMeshes);
}

static void _inplaceNativeOffset2Pointer(GameCubeNativeMeshHeader* native,
                                        GameCubeNativeMesh* meshes,
                                        unsigned int numMeshes,
                                        unsigned char* vertexData) {
    unsigned int i;

    for (i = 0; i < native->numMeshes; i++) {
        native->meshes[i].displayList.pointer =
            vertexData + native->meshes[i].displayList.offset;
    }
    for (i = 0; i < numMeshes; i++) {
        meshes[i].displayList.pointer =
            vertexData + meshes[i].displayList.offset;
    }
}

static void* _rpNativeRead(RWbastreamUnk02* stream, void* owner, RWbaresourUnk03** entry,
                           unsigned int mesh_count) {
    unsigned int version;
    unsigned int chunk_length;
    int resource_size;
    int display_list_size;
    int platform;
    GameCubeNativeMeshHeader* native_header;
    unsigned int padding;
    GameCubeNativeMesh* extra_meshes;
    unsigned char* stream_data;

    if (!RwStreamFindChunk(stream, 1, &chunk_length, &version)) {
        return 0;
    }
    if (version < 0x34000 || version > 0x36003) {
        RWbaerrUnk01 error;

        error.unk00 = 0x116;
        error.unk04 = _rwerror(0x80000004);
        RwErrorSet(&error);
        return 0;
    }
    if (version <= 0x34004) {
        RWbaerrUnk01 error;

        error.unk00 = 0x116;
        error.unk04 = _rwerror(0x80000004);
        RwErrorSet(&error);
        return 0;
    }
    if (!RwStreamReadInt32(stream, &platform, sizeof(platform))) {
        return 0;
    }
    if (platform != 6) {
        return 0;
    }
    if (!RwStreamReadInt32(stream, &resource_size, sizeof(resource_size))) {
        return 0;
    }
    if (!RwStreamReadInt32(stream, &display_list_size, sizeof(display_list_size))) {
        return 0;
    }

    *entry = RwEngineInstance->fpMalloc(resource_size + sizeof(RWbaresourUnk03),
                                         0x3050d);
    native_header = (GameCubeNativeMeshHeader*)((*entry) + 1);
    if (RwStreamRead(stream, native_header, resource_size) != resource_size) {
        return 0;
    }

    padding = PadSize32(stream->unk0C.span.unk00);
    RwStreamSkip(stream, padding);
    stream_data = stream->unk0C.span.unk08 + stream->unk0C.span.unk00;
    RwStreamSkip(stream, display_list_size - padding);

    extra_meshes = (GameCubeNativeMesh*)(native_header + 1) +
                   (native_header->numMeshes - 1);
    _inplaceNativeOffset2Pointer(native_header, extra_meshes, mesh_count,
                                 stream_data);

    (*entry)->unk00.unk00 = 0;
    (*entry)->unk00.unk04 = 0;
    (*entry)->unk0C = owner;
    (*entry)->unk08 = chunk_length;
    (*entry)->unk10 = entry;
    (*entry)->unk14 = _rxGCResEntryWaitDone;
    native_header->token = _RwDlTokenCurrent;
    DCFlushRange((*entry) + 1, (*entry)->unk08);
    GXInvalidateVtxCache();
    return owner;
}

int _inplaceNativeTextureRead(RWbastreamUnk02* stream, RwTexture** texture) {
    RwTexture* result;
    unsigned int chunk_length;
    unsigned int version;
    GameCubeNativeTextureHeader texture_header;
    GameCubeNativeRasterHeader raster_header;
    unsigned int image_size;
    unsigned int padding;
    unsigned int raster_format_bit;
    unsigned char* stream_data;
    RwRaster* raster;
    RwGameCubeRasterExt* extension;

    if (!RwStreamFindChunk(stream, 1, &chunk_length, &version)) {
        return 0;
    }
    if (version < 0x34000 || version > 0x36003) {
        return 0;
    }
    if (RwStreamRead(stream, &texture_header, sizeof(texture_header)) !=
        sizeof(texture_header)) {
        return 0;
    }
    if (texture_header.platform != 6) {
        return 0;
    }
    if (RwStreamRead(stream, &raster_header, sizeof(raster_header)) !=
        sizeof(raster_header)) {
        return 0;
    }

    raster = RwRasterCreate(raster_header.width, raster_header.height,
                            raster_header.depth, raster_header.format | 0x80);
    if (raster == 0) {
        return 0;
    }
    extension = RW_RASTER_PLATFORM_DATA(raster);
    extension->format = raster_header.tileMode;
    extension->paletteFormat = raster_header.paletteFormat;
    extension->hasAlpha = raster_header.hasAlpha != 0;

    raster_format_bit = raster->format & 0x10;
    raster->format &= ~raster_format_bit;
    if (RwStreamRead(stream, &image_size, sizeof(image_size)) !=
        sizeof(image_size)) {
        return 0;
    }
    padding = PadSize32(stream->unk0C.span.unk00);
    RwStreamSkip(stream, padding);
    image_size -= padding;
    stream_data = stream->unk0C.span.unk08 + stream->unk0C.span.unk00;
    RwStreamSkip(stream, image_size);
    extension->imageData = stream_data;
    DCFlushRange(extension->imageData, image_size);

    if ((raster->format << 8) & 0x6000) {
        stream_data = stream->unk0C.span.unk08 + stream->unk0C.span.unk00;
        RwStreamSkip(stream, (1 << raster->depth) * 2);
        extension->paletteData = stream_data;
        DCFlushRange(extension->paletteData, (1 << raster->depth) * 2);
        GXInitTlutObj(&extension->tlut, extension->paletteData,
                      extension->paletteFormat,
                      (1 << raster->depth));
    }
    GXInvalidateTexAll();
    raster->format |= raster_format_bit;

    result = RwTextureCreate(raster);
    if (result == 0) {
        RwRasterDestroy(raster);
        return 0;
    }
    result->filter_flags = (result->filter_flags & ~0xff) |
                           ((unsigned char)texture_header.filterAddressing & 0xff);
    result->filter_flags = (result->filter_flags & ~0xf00) |
                           (texture_header.filterAddressing & 0xf00);
    result->filter_flags = (result->filter_flags & ~0xf000) |
                           (texture_header.filterAddressing & 0xf000);
    RwTextureSetName(result, texture_header.name);
    RwTextureSetMaskName(result, texture_header.mask);
    RwGameCubeTextureSetLOD(result, texture_header.lodBias,
                            texture_header.biasClamp,
                            texture_header.edgeLod,
                            texture_header.maxAnisotropy);
    *texture = result;
    return 1;
}
