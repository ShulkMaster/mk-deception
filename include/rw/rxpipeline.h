#ifndef RW_RXPIPELINE_H
#define RW_RXPIPELINE_H

#include "rw/rwengine.h"
#include "gameware/bapipe.h"
#include "gameware/p2core.h"

typedef int RwBlendFunction;

static inline RWp2coreUnk00* rxPipelinePlatformData(void)
{
    return (RWp2coreUnk00*)((unsigned char*)RwEngineInstance +
                            _rxPipelineGlobalsOffset);
}

int _rxWorldDevicePluginAttach(void);

#endif
