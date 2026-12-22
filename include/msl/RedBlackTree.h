#ifndef MSL_RED_BLACK_TREE_H
#define MSL_RED_BLACK_TREE_H

#include "dolphin/types.h"

typedef struct RedBlackNode {
    struct RedBlackNode* parent;
    struct RedBlackNode* left;
    struct RedBlackNode* right;
    unsigned char black;
    unsigned char user_flag;
} RedBlackNode;

RETAIL_LAYOUT_CHECK(RedBlackNodeSize, sizeof(RedBlackNode) == 0x10);

typedef int (*RedBlackNodeCompare)(
    const RedBlackNode* node, const RedBlackNode* existing);
typedef int (*RedBlackKeyCompare)(
    const void* key, const RedBlackNode* node);

typedef struct RedBlackTree {
    RedBlackNode* root;
    RedBlackNodeCompare compare_nodes;
    RedBlackKeyCompare compare_key;
} RedBlackTree;

RETAIL_LAYOUT_CHECK(RedBlackTreeSize, sizeof(RedBlackTree) == 0x0C);

int RBTK_GetPrevNextToKey(
    RedBlackTree* tree, const void* key,
    RedBlackNode** previous, RedBlackNode** next);
RedBlackNode* RBTK_FindQuickNodeEqualToKey(
    RedBlackTree* tree, const void* key);
RedBlackNode* RBT_RemoveNode(
    RedBlackTree* tree, RedBlackNode* node);
void RBT_InsertNode(RedBlackTree* tree, RedBlackNode* node);
void _RBT_InsertFixup(RedBlackTree* tree, RedBlackNode* node);
void _RBT_RightRotate(RedBlackTree* tree, RedBlackNode* node);
void _RBT_LeftRotate(RedBlackTree* tree, RedBlackNode* node);
RedBlackNode* RBN_GetNextNode(RedBlackNode* node);
RedBlackNode* RBN_GetPreviousNode(RedBlackNode* node);

#endif
