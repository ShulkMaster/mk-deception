#ifndef MKD_RUNTIME_CAM_SHAKE_H
#define MKD_RUNTIME_CAM_SHAKE_H

#include "runtime/mk_struct.h"

typedef struct CameraShakePdata {
    MkHdr hdr;
    int count;
    float strength;
} CameraShakePdata;

#ifdef __cplusplus
extern "C" {
#endif

void shake_camera(int count, float strength);

#ifdef __cplusplus
}
#endif

#endif
