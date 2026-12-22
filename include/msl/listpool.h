#ifndef MSL_LISTPOOL_H
#define MSL_LISTPOOL_H

#include "dolphin/types.h"

typedef struct _ListNode _ListNode;
typedef struct ListPool ListPool;

struct _ListNode {
    void* data;
    _ListNode* next;
    _ListNode** previous_link;
    u16 state : 2;
    u16 index : 14;
    u16 generation;
};

struct ListPool {
    u32 element_size;
    u32 element_count;
    char* elements;
    _ListNode* nodes;
    _ListNode* free_list;
    u32 allocated_count;
    u32 peak_allocated;
};

typedef union ListNodeId {
    u32 value;
    struct {
        u16 index;
        u16 generation;
    } parts;
} ListNodeId;

RETAIL_LAYOUT_CHECK(ListNodeSizeCheck, sizeof(_ListNode) == 0x10);
RETAIL_LAYOUT_CHECK(ListPoolSizeCheck, sizeof(ListPool) == 0x1C);

extern ListPool g_listPoolSound;
extern ListPool g_listPoolAdjust;

#ifdef __cplusplus
extern "C" {
#endif

void ListInsertAtTail(_ListNode** list, _ListNode* node);
_ListNode* ListGetTailFromHead(_ListNode** list);
void ListNext(_ListNode** node);
_ListNode* ListRemove(_ListNode** list);
void ListInsert(_ListNode** list, _ListNode* node);

u32 ListNodeID(ListPool* pool, _ListNode* node);
_ListNode* ListNodeFind(ListPool* pool, u32 id);
void* ListNodeData(ListPool* pool, _ListNode* node);
void ListNodeFree(ListPool* pool, _ListNode* node);
_ListNode* ListNodeAlloc(ListPool* pool);
void ListPoolReset(ListPool* pool);
void ListPoolClearWatermark(ListPool* pool);
int ListPoolAttach(
    ListPool* pool, void* memory, u32 element_count,
    u32 element_size);

#ifdef __cplusplus
}
#endif

#endif
