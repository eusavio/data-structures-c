/* Based on the author's original Data Structures coursework. */
#include "bst.h"

#include <stdint.h>
#include <stdlib.h>

typedef struct BstNode {
    int key;
    struct BstNode *left;
    struct BstNode *right;
} BstNode;

struct Bst {
    BstNode *root;
};

Bst *bst_create(void)
{
    Bst *tree = malloc(sizeof *tree);
    if (tree != NULL) {
        tree->root = NULL;
    }
    return tree;
}

void bst_destroy(Bst *tree)
{
    if (tree == NULL) {
        return;
    }

    BstNode *node = tree->root;
    while (node != NULL) {
        if (node->left != NULL) {
            /* Rotate right to expose nodes for freeing without recursion. */
            BstNode *left = node->left;
            node->left = left->right;
            left->right = node;
            node = left;
        } else {
            BstNode *right = node->right;
            free(node);
            node = right;
        }
    }
    free(tree);
}

/* Finds either the matching node's link or the empty insertion link. */
static BstNode **find_link(Bst *tree, int key)
{
    BstNode **link = &tree->root;
    while (*link != NULL && (*link)->key != key) {
        BstNode *node = *link;
        link = key < node->key ? &node->left : &node->right;
    }
    return link;
}

BstInsertResult bst_insert(Bst *tree, int key)
{
    BstNode **link = find_link(tree, key);
    if (*link != NULL) {
        return BST_DUPLICATE;
    }

    BstNode *node = malloc(sizeof *node);
    if (node == NULL) {
        return BST_OUT_OF_MEMORY;
    }

    *node = (BstNode){.key = key, .left = NULL, .right = NULL};
    *link = node;
    return BST_INSERTED;
}

bool bst_contains(const Bst *tree, int key)
{
    const BstNode *node = tree->root;
    while (node != NULL && key != node->key) {
        node = key < node->key ? node->left : node->right;
    }
    return node != NULL;
}

bool bst_remove(Bst *tree, int key)
{
    BstNode **link = find_link(tree, key);
    BstNode *node = *link;
    if (node == NULL) {
        return false;
    }

    if (node->left != NULL && node->right != NULL) {
        /* Copy the smallest key in the right subtree and unlink its node. */
        link = &node->right;
        while ((*link)->left != NULL) {
            link = &(*link)->left;
        }
        node->key = (*link)->key;
        node = *link;
    }

    *link = node->left != NULL ? node->left : node->right;
    free(node);
    return true;
}

static void visit_subtree(const BstNode *node, BstVisitor visit, void *context)
{
    if (node == NULL) {
        return;
    }
    visit_subtree(node->left, visit, context);
    visit(node->key, context);
    visit_subtree(node->right, visit, context);
}

void bst_in_order(const Bst *tree, BstVisitor visit, void *context)
{
    visit_subtree(tree->root, visit, context);
}

typedef struct {
    const BstNode *node;
    size_t depth;
} HeightFrame;

bool bst_height(const Bst *tree, size_t *height)
{
    const BstNode *node = tree->root;
    HeightFrame *pending = NULL;
    size_t used = 0;
    size_t capacity = 0;
    size_t depth = 1;
    size_t maximum = 0;

    while (node != NULL) {
        if (depth > maximum) {
            maximum = depth;
        }
        if (node->left != NULL && node->right != NULL) {
            if (used == capacity) {
                if (capacity > SIZE_MAX / sizeof *pending / 2) {
                    free(pending);
                    return false;
                }
                capacity = capacity == 0 ? 8 : capacity * 2;
                HeightFrame *grown = realloc(pending, capacity * sizeof *grown);
                if (grown == NULL) {
                    free(pending);
                    return false;
                }
                pending = grown;
            }
            pending[used++] = (HeightFrame){node->right, depth + 1};
        }
        if (node->left != NULL || node->right != NULL) {
            node = node->left != NULL ? node->left : node->right;
            ++depth;
        } else if (used != 0) {
            HeightFrame frame = pending[--used];
            node = frame.node;
            depth = frame.depth;
        } else {
            break;
        }
    }
    free(pending);
    *height = maximum;
    return true;
}
