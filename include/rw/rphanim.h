#ifndef RW_RPHANIM_H
#define RW_RPHANIM_H

#include "rw/rwcore_types.h"
#include "gameware/rtanim.h"

typedef struct RpHAnimNodeInfo {
    int nodeID;
    int nodeIndex;
    int flags;
    RwFrame *pFrame;
} RpHAnimNodeInfo;

typedef struct RpHAnimHierarchy {
    int flags;
    int numNodes;
    RwMatrix *pMatrixArray;
    void *pMatrixArrayUnaligned;
    RpHAnimNodeInfo *pNodeInfo;
    RwFrame *parentFrame;
    struct RpHAnimHierarchy *parentHierarchy;
    int rootParentOffset;
    RWrtanimUnk02 *currentAnim;
} RpHAnimHierarchy;

int RpHAnimPluginAttach(void);
RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame);

#endif
