#ifndef RW_RXPIPELINE_H
#define RW_RXPIPELINE_H

#include "rw/rwengine.h"
#include "gameware/bapipe.h"

typedef int RwTextureAddressMode;
typedef int RwTextureFilterMode;

#include "rw/rwcore_types.h"
#include "rw/rwplcore.h"

typedef struct RxHeap RxHeap;
typedef struct RxHeapBlock RxHeapBlock;
typedef struct RxHeapFreeBlock RxHeapFreeBlock;
typedef struct RxHeapSuperBlock RxHeapSuperBlock;
typedef struct RxPipeline RxPipeline;
typedef struct RxPipelineNode RxPipelineNode;
typedef struct RxNodeDefinition RxNodeDefinition;
typedef struct RxPipelineNodeTopSortData RxPipelineNodeTopSortData;
typedef struct RxPipelineNodeParam RxPipelineNodeParam;
typedef struct RxClusterDefinition RxClusterDefinition;
typedef struct RxClusterRef RxClusterRef;
typedef struct RxOutputSpec RxOutputSpec;
typedef struct rxReq rxReq;
typedef struct RwFreeList RwFreeList;
typedef struct RxPipelineCluster RxPipelineCluster;
typedef struct RxPipelineRequiresCluster RxPipelineRequiresCluster;
typedef RxPipeline RxLockedPipe;
typedef unsigned int* RxNodeOutput;
typedef RxPipelineNode* RxNodeInput;
typedef struct RxPacket RxPacket;

typedef int RwShadeMode;
typedef int RwBlendFunction;
typedef int RwFogType;

typedef struct RxRenderStateVector {
    unsigned int Flags;
    RwShadeMode ShadeMode;
    RwBlendFunction SrcBlend;
    RwBlendFunction DestBlend;
    RwRaster* TextureRaster;
    RwTextureAddressMode AddressModeU;
    RwTextureAddressMode AddressModeV;
    RwTextureFilterMode FilterMode;
    RwRGBA BorderColor;
    RwFogType FogType;
    RwRGBA FogColor;
} RxRenderStateVector;
RETAIL_LAYOUT_CHECK(RxRenderStateVectorSizeCheck,
    sizeof(RxRenderStateVector) == 0x2C);

typedef int RxEmbeddedPacketState;

typedef struct RxCluster {
    union {
        struct {
            unsigned short flags;
            unsigned short stride;
        };
        unsigned int flagsAndStride;
    };
    void* data;
    void* currentData;
    unsigned int numAlloced;
    unsigned int numUsed;
    RxPipelineCluster* clusterRef;
    unsigned int attributes;
} RxCluster;
RETAIL_LAYOUT_CHECK(RxClusterSizeCheck, sizeof(RxCluster) == 0x1C);

typedef struct RxPipeline {
    int locked;
    unsigned int numNodes;
    RxPipelineNode* nodes;
    unsigned int packetNumClusterSlots;
    RxEmbeddedPacketState embeddedPacketState;
    RxPacket* embeddedPacket;
    unsigned int numInputRequirements;
    RxPipelineRequiresCluster* inputRequirements;
    void* superBlock;
    unsigned int superBlockSize;
    unsigned int entryPoint;
    unsigned int pluginId;
    unsigned int pluginData;
} RxPipeline;
RETAIL_LAYOUT_CHECK(RxPipelineSizeCheck, sizeof(RxPipeline) == 0x34);

typedef int RxClusterValidityReq;
typedef int RxClusterValid;

struct RxClusterDefinition {
    char* name;
    unsigned int defaultStride;
    unsigned int defaultAttributes;
    const char* attributeSet;
};
RETAIL_LAYOUT_CHECK(RxClusterDefinitionSizeCheck,
    sizeof(RxClusterDefinition) == 0x10);

struct RxOutputSpec {
    char* name;
    RxClusterValid* outputClusters;
    RxClusterValid allOtherClusters;
};
RETAIL_LAYOUT_CHECK(RxOutputSpecSizeCheck, sizeof(RxOutputSpec) == 0x0C);

struct RxClusterRef {
    RxClusterDefinition* clusterDef;
    int forcePresent;
    unsigned int reserved;
};
RETAIL_LAYOUT_CHECK(RxClusterRefSizeCheck, sizeof(RxClusterRef) == 0x0C);

struct RxPipelineCluster {
    RxClusterDefinition* clusterRef;
    unsigned int creationAttributes;
};
RETAIL_LAYOUT_CHECK(RxPipelineClusterSizeCheck,
    sizeof(RxPipelineCluster) == 0x08);

struct RxPipelineRequiresCluster {
    RxClusterDefinition* clusterDef;
    RxClusterValidityReq rqdOrOpt;
    unsigned int slotIndex;
};
RETAIL_LAYOUT_CHECK(RxPipelineRequiresClusterSizeCheck,
    sizeof(RxPipelineRequiresCluster) == 0x0C);

typedef struct RxIoSpec {
    unsigned int numClustersOfInterest;
    RxClusterRef* clustersOfInterest;
    RxClusterValidityReq* inputRequirements;
    unsigned int numOutputs;
    RxOutputSpec* outputs;
} RxIoSpec;
RETAIL_LAYOUT_CHECK(RxIoSpecSizeCheck, sizeof(RxIoSpec) == 0x14);

typedef int (*RxNodeBodyFn)(RxPipelineNode*, const RxPipelineNodeParam*);
typedef int (*RxNodeInitFn)(RxNodeDefinition*);
typedef void (*RxNodeTermFn)(RxNodeDefinition*);
typedef int (*RxPipelineNodeInitFn)(RxPipelineNode*);
typedef void (*RxPipelineNodeTermFn)(RxPipelineNode*);
typedef int (*RxPipelineNodeConfigFn)(RxPipelineNode*, RxPipeline*);
typedef unsigned int (*RxConfigMsgHandlerFn)(RxPipelineNode*, unsigned int,
                                         unsigned int, void*);

typedef struct RxNodeMethods {
    RxNodeBodyFn nodeBody;
    RxNodeInitFn nodeInit;
    RxNodeTermFn nodeTerm;
    RxPipelineNodeInitFn pipelineNodeInit;
    RxPipelineNodeTermFn pipelineNodeTerm;
    RxPipelineNodeConfigFn pipelineNodeConfig;
    RxConfigMsgHandlerFn configMsgHandler;
} RxNodeMethods;
RETAIL_LAYOUT_CHECK(RxNodeMethodsSizeCheck, sizeof(RxNodeMethods) == 0x1C);

struct RxNodeDefinition {
    char* name;
    RxNodeMethods nodeMethods;
    RxIoSpec io;
    unsigned int pipelineNodePrivateDataSize;
    int editable;
    int InputPipesCnt;
};
RETAIL_LAYOUT_CHECK(RxNodeDefinitionSizeCheck,
    sizeof(RxNodeDefinition) == 0x40);

struct RxPipelineNode {
    RxNodeDefinition* nodeDef;
    unsigned int numOutputs;
    unsigned int* outputs;
    RxPipelineCluster** slotClusterRefs;
    unsigned int* slotsContinue;
    void* privateData;
    unsigned int* inputToClusterSlot;
    RxPipelineNodeTopSortData* topSortData;
    void* initializationData;
    unsigned int initializationDataSize;
};
RETAIL_LAYOUT_CHECK(RxPipelineNodeSizeCheck, sizeof(RxPipelineNode) == 0x28);

struct RxPipelineNodeTopSortData {
    unsigned int numIns;
    unsigned int numInsVisited;
    rxReq* req;
};
RETAIL_LAYOUT_CHECK(RxPipelineNodeTopSortDataSizeCheck,
    sizeof(RxPipelineNodeTopSortData) == 0x0C);

struct RxPipelineNodeParam {
    void* dataParam;
    RxHeap* heap;
};
RETAIL_LAYOUT_CHECK(RxPipelineNodeParamSizeCheck,
    sizeof(RxPipelineNodeParam) == 0x08);

struct RxPacket {
    unsigned short flags;
    unsigned short numClusters;
    RxPipeline* pipeline;
    unsigned int* inputToClusterSlot;
    unsigned int* slotsContinue;
    RxPipelineCluster** slotClusterRefs;
    RxCluster clusters[1];
};
RETAIL_LAYOUT_CHECK(RxPacketSizeCheck, sizeof(RxPacket) == 0x30);

typedef struct RxPipelinePlatformGlobals {
    RwFreeList* pipesFreeList;
    RxRenderStateVector defaultRenderState;
    RwLinkList allPipelines;
    unsigned int maxNodesPerPipe;
    RxPipeline* currentAtomicPipeline;
    RxPipeline* currentWorldSectorPipeline;
    RxPipeline* currentMaterialPipeline;
    RxPipeline* genericAtomicPipeline;
    RxPipeline* genericWorldSectorPipeline;
    RxPipeline* genericMaterialPipeline;
    RxPipeline* platformAtomicPipeline;
    RxPipeline* platformWorldSectorPipeline;
    RxPipeline* platformMaterialPipeline;
} RxPipelinePlatformGlobals;
RETAIL_LAYOUT_CHECK(RxPipelinePlatformGlobalsSizeCheck,
    sizeof(RxPipelinePlatformGlobals) == 0x60);

typedef struct RxExecutionContext {
    RxPipeline* pipeline;
    RxPipelineNode* currentNode;
    int exitCode;
    unsigned int pad; /* +0x0C: canonical alignment padding. */
    RxPipelineNodeParam params;
} RxExecutionContext;
RETAIL_LAYOUT_CHECK(RxExecutionContextSizeCheck,
    sizeof(RxExecutionContext) == 0x18);

struct RxHeapFreeBlock {
    unsigned int size;
    RxHeapBlock* block;
};
RETAIL_LAYOUT_CHECK(RxHeapFreeBlockSizeCheck, sizeof(RxHeapFreeBlock) == 0x08);

struct RxHeapBlock {
    RxHeapBlock* prev;
    RxHeapBlock* next;
    unsigned int size;
    RxHeapFreeBlock* freeEntry;
    /* +0x10..+0x1F: unused header extent; keeps payload 0x20-byte aligned. */
    unsigned int padding[4];
};
RETAIL_LAYOUT_CHECK(RxHeapBlockSizeCheck, sizeof(RxHeapBlock) == 0x20);

struct RxHeapSuperBlock {
    RxHeapBlock* start;
    unsigned int size;
    RxHeapSuperBlock* next;
};
RETAIL_LAYOUT_CHECK(RxHeapSuperBlockSizeCheck,
    sizeof(RxHeapSuperBlock) == 0x0C);

struct RxHeap {
    unsigned int superBlockSize;
    RxHeapSuperBlock* firstSuperBlock;
    RxHeapBlock* firstBlock;
    RxHeapFreeBlock* freeBlocks;
    unsigned int freeBlocksAllocated;
    unsigned int freeBlocksUsed;
    int dirty;
};
RETAIL_LAYOUT_CHECK(RxHeapSizeCheck, sizeof(RxHeap) == 0x1C);

extern RxExecutionContext _rxExecCtxGlobal;
extern RxHeap* _rxHeapGlobal;

#define rxPipelineGlobalField(field)                                           \
    (((RxPipelinePlatformGlobals*)((unsigned char*)RwEngineInstance +          \
                                   _rxPipelineGlobalsOffset))->field)

static inline RxPipelinePlatformGlobals* rxPipelinePlatformData(void)
{
    return (RxPipelinePlatformGlobals*)((unsigned char*)RwEngineInstance +
                                        _rxPipelineGlobalsOffset);
}

void _rxPacketDestroy(RxPacket* packet);
RxPipeline* RpWorldSetDefaultSectorPipeline(RxPipeline* pipeline);
RxPipeline* RpAtomicSetDefaultPipeline(RxPipeline* pipeline);
#define rpAtomicAssignPipeline(atomic, pipeline) \
    (((atomic)->pipeline = (pipeline)), (atomic))
int _rpWorldPipelineOpen(void);
void _rpWorldPipelineClose(void);
int _rpWorldPipeAttach(void);
RxPipeline* RxPipelineExecute(RxPipeline* pipeline, void* data,
                              int heapReset);
RxHeap* RxHeapGetGlobalHeap(void);
RxPipeline* RxPipelineCreate(void);
void _rxPipelineDestroy(RxPipeline* pipeline);
#define rxPipelineDestroyResult(pipeline) (_rxPipelineDestroy(pipeline), 1)
RxPipeline* RxLockedPipeUnlock(RxLockedPipe* pipeline);
RxLockedPipe* RxPipelineLock(RxPipeline* pipeline);
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline* pipeline,
                                         const char* name,
                                         RxPipelineNode* start,
                                         int* nodeIndex);
RxLockedPipe* RxLockedPipeAddFragment(RxLockedPipe* pipeline,
                                      unsigned int* firstIndex,
                                      RxNodeDefinition* nodeDef0, ...);
RxPipeline* RxLockedPipeAddPath(RxLockedPipe* pipeline, RxNodeOutput output,
                                RxNodeInput input);
RxNodeOutput RxPipelineNodeFindOutputByIndex(RxPipelineNode* node,
                                             unsigned int outputIndex);
RxNodeInput RxPipelineNodeFindInput(RxPipelineNode* node);
void* StalacTiteAlloc(int size);
void* StalacMiteAlloc(int size);
unsigned int PipelineCalcNumUniqueClusters(RxPipeline* pipeline);
void RxHeapFree(RxHeap* heap, void* block);
int _rxHeapReset(RxHeap* heap);
#define rxHeapResetIfDirty(heap) ((!(heap)->dirty) ? 1 : _rxHeapReset(heap))
void RxHeapDestroy(RxHeap* heap);
RxHeap* RxHeapCreate(unsigned int size);
RxRenderStateVector* RxRenderStateVectorSetDefaultRenderStateVector(
    RxRenderStateVector* renderState);
void _rx_rxRadixExchangeSort(unsigned char* base, unsigned int numEntries,
                             unsigned int entrySize, unsigned int keyOffset,
                             unsigned int keyLowerBound,
                             unsigned int keyUpperBound);
int _rxWorldDevicePluginAttach(void);

#endif
