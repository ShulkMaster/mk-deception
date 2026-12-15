#include "mwScreenEngine/ScreenNode.h"
#include "mwScreenEngine/ScreenObject.h"
#include "mwScreenEngine/ScreenUtil.h"

ScreenNode::ScreenNode() {
    typeTag = kScreenTagBASE;
    next = 0;
}

ScreenNode::~ScreenNode() {}

void ScreenNode::Init() {}
void ScreenNode::Dispose() {}
void ScreenNode::Render(ScreenRenderInfo*) {}
void ScreenNode::SetComponent(ScreenAnimControl*, float*,
                              int) {}

void* ScreenNode::operator new(size_t size) {
    return ScreenUtil::Malloc(size, kMallocTagInit, "SS-Node");
}

void ScreenNode::operator delete(void* p) {
    ScreenUtil::Free(p);
}
