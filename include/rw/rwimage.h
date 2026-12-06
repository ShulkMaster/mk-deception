#ifndef RW_RWIMAGE_H
#define RW_RWIMAGE_H

#include "rw/rwcore_types.h"
#include "gameware/baimage.h"

RWbaimageUnk00* RwImageResample(RWbaimageUnk00* destination, const RWbaimageUnk00* source);
RWbaimageUnk00* RwImageCreateResample(const RWbaimageUnk00* source, int width, int height);
RWbaimageUnk00* RwImageSetFromRaster(RWbaimageUnk00* image, RwRaster* raster);
RwRaster* RwRasterSetFromImage(RwRaster* raster, RWbaimageUnk00* image);
RWbaimageUnk00* RwImageFindRasterFormat(RWbaimageUnk00* image, int rasterType,
                                        int* width, int* height, int* depth,
                                        int* format);

#endif
