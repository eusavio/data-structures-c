/* Based on the academic Rubro-Negra.c rotations, recoloring and transplants. */
#include "red_black.h"

#include <stddef.h>
#include <stdlib.h>

typedef enum { BLACK, RED } Color;
typedef enum { LEFT, RIGHT } Side;

typedef struct RedBlackNode {
    int key;
    Color color;
    struct RedBlackNode *parent;
    struct RedBlackNode *child[2];
} RedBlackNode;

struct RedBlack {
    RedBlackNode *root;
    RedBlackNode nil;
};

static Side opposite(Side side)
{
    return side == LEFT ? RIGHT : LEFT;
}

static Side side_of(const RedBlackNode *node)
{
    return node == node->parent->child[LEFT] ? LEFT : RIGHT;
}

RedBlack *red_black_create(void)
{
    RedBlack *tree = malloc(sizeof *tree);
    if (tree != NULL) {
        RedBlackNode *nil = &tree->nil;
        *nil = (RedBlackNode){.color = BLACK, .parent = nil, .child = {nil, nil}};
        tree->root = nil;
    }
    return tree;
}

static void destroy_nodes(RedBlackNode *node, const RedBlackNode *nil)
{
    if (node != nil) {
        destroy_nodes(node->child[LEFT], nil);
        destroy_nodes(node->child[RIGHT], nil);
        free(node);
    }
}

void red_black_destroy(RedBlack *tree)
{
    if (tree != NULL) {
        destroy_nodes(tree->root, &tree->nil);
        free(tree);
    }
}

/* Replaces the incoming link. During deletion this may set nil.parent. */
static void transplant(RedBlack *tree, RedBlackNode *node, RedBlackNode *replacement)
{
    if (node->parent == &tree->nil) {
        tree->root = replacement;
    } else {
        node->parent->child[side_of(node)] = replacement;
    }
    replacement->parent = node->parent;
}

/* Promotes the child on the given side (RIGHT means a left rotation). */
static void rotate(RedBlack *tree, RedBlackNode *node, Side side)
{
    Side inner = opposite(side);
    RedBlackNode *pivot = node->child[side];
    node->child[side] = pivot->child[inner];
    if (node->child[side] != &tree->nil) {
        node->child[side]->parent = node;
    }
    transplant(tree, node, pivot);
    pivot->child[inner] = node;
    node->parent = pivot;
}

static void fix_insertion(RedBlack *tree, RedBlackNode *node)
{
    while (node->parent->color == RED) {
        RedBlackNode *parent = node->parent;
        RedBlackNode *grandparent = parent->parent;
        Side side = side_of(parent);
        Side other = opposite(side);
        RedBlackNode *uncle = grandparent->child[other];
        if (uncle->color == RED) {
            parent->color = BLACK;
            uncle->color = BLACK;
            grandparent->color = RED;
            node = grandparent;
        } else {
            if (node == parent->child[other]) {
                rotate(tree, parent, other);
                parent = node;
            }
            parent->color = BLACK;
            grandparent->color = RED;
            rotate(tree, grandparent, side);
            break;
        }
    }
    tree->root->color = BLACK;
}

RedBlackInsertResult red_black_insert(RedBlack *tree, int key)
{
    RedBlackNode *nil = &tree->nil;
    RedBlackNode *parent = nil;
    RedBlackNode **link = &tree->root;
    while (*link != nil) {
        parent = *link;
        if (key == parent->key) {
            return RED_BLACK_DUPLICATE;
        }
        link = &parent->child[key < parent->key ? LEFT : RIGHT];
    }
    RedBlackNode *node = malloc(sizeof *node);
    if (node == NULL) {
        return RED_BLACK_OUT_OF_MEMORY;
    }
    *node = (RedBlackNode){.key = key, .color = RED, .parent = parent,
                           .child = {nil, nil}};
    *link = node;
    fix_insertion(tree, node);
    return RED_BLACK_INSERTED;
}

static RedBlackNode *find_node(const RedBlack *tree, int key)
{
    RedBlackNode *node = tree->root;
    while (node != &tree->nil && node->key != key) {
        node = node->child[key < node->key ? LEFT : RIGHT];
    }
    return node;
}

bool red_black_contains(const RedBlack *tree, int key)
{
    return find_node(tree, key) != &tree->nil;
}

static void fix_removal(RedBlack *tree, RedBlackNode *node)
{
    while (node != tree->root && node->color == BLACK) {
        RedBlackNode *parent = node->parent;
        Side near = side_of(node);
        Side far = opposite(near);
        RedBlackNode *sibling = parent->child[far];

        if (sibling->color == RED) {
            sibling->color = BLACK;
            parent->color = RED;
            rotate(tree, parent, far);
            sibling = parent->child[far];
        }
        if (sibling->child[near]->color == BLACK &&
            sibling->child[far]->color == BLACK) {
            sibling->color = RED;
            node = parent;
        } else {
            if (sibling->child[far]->color == BLACK) {
                sibling->child[near]->color = BLACK;
                sibling->color = RED;
                rotate(tree, sibling, near);
                sibling = parent->child[far];
            }
            sibling->color = parent->color;
            parent->color = BLACK;
            sibling->child[far]->color = BLACK;
            rotate(tree, parent, far);
            node = tree->root;
        }
    }
    node->color = BLACK;
}

bool red_black_remove(RedBlack *tree, int key)
{
    RedBlackNode *nil = &tree->nil;
    RedBlackNode *node = find_node(tree, key);
    if (node == nil) {
        return false;
    }

    Color removed_color = node->color;
    RedBlackNode *replacement;
    if (node->child[LEFT] == nil || node->child[RIGHT] == nil) {
        replacement = node->child[node->child[LEFT] == nil ? RIGHT : LEFT];
        transplant(tree, node, replacement);
    } else {
        RedBlackNode *successor = node->child[RIGHT];
        while (successor->child[LEFT] != nil) {
            successor = successor->child[LEFT];
        }
        removed_color = successor->color;
        replacement = successor->child[RIGHT];
        if (successor->parent == node) {
            replacement->parent = successor;
        } else {
            transplant(tree, successor, replacement);
            successor->child[RIGHT] = node->child[RIGHT];
            successor->child[RIGHT]->parent = successor;
        }
        transplant(tree, node, successor);
        successor->child[LEFT] = node->child[LEFT];
        successor->child[LEFT]->parent = successor;
        successor->color = node->color;
    }

    if (removed_color == BLACK) {
        fix_removal(tree, replacement);
    }
    nil->parent = nil;
    free(node);
    return true;
}

static void visit_nodes(const RedBlackNode *node, const RedBlackNode *nil,
                        RedBlackVisitor visit, void *context)
{
    if (node != nil) {
        visit_nodes(node->child[LEFT], nil, visit, context);
        visit(node->key, context);
        visit_nodes(node->child[RIGHT], nil, visit, context);
    }
}

void red_black_in_order(const RedBlack *tree, RedBlackVisitor visit, void *context)
{
    visit_nodes(tree->root, &tree->nil, visit, context);
}

/* Zero signals an invalid subtree. A terminal sentinel contributes one. */
static size_t black_height(const RedBlackNode *node, const RedBlackNode *nil,
                           const RedBlackNode *parent, const int *lower,
                           const int *upper)
{
    if (node == nil) {
        return 1;
    }
    if (node == NULL || node->parent != parent ||
        (lower != NULL && node->key <= *lower) ||
        (upper != NULL && node->key >= *upper) ||
        (node->color != BLACK && node->color != RED) ||
        (node->color == RED && parent->color == RED)) {
        return 0;
    }
    size_t left = black_height(node->child[LEFT], nil, node, lower, &node->key);
    size_t right = black_height(node->child[RIGHT], nil, node, &node->key, upper);
    if (left == 0 || left != right) {
        return 0;
    }
    return left + (node->color == BLACK);
}

bool red_black_validate(const RedBlack *tree)
{
    const RedBlackNode *nil = &tree->nil;
    return nil->color == BLACK && nil->parent == nil &&
           nil->child[LEFT] == nil && nil->child[RIGHT] == nil &&
           tree->root != NULL && tree->root->color == BLACK &&
           black_height(tree->root, nil, nil, NULL, NULL) != 0;
}

static size_t structural_height(const RedBlackNode *node, const RedBlackNode *nil)
{
    if (node == nil) {
        return 0;
    }
    size_t left = structural_height(node->child[LEFT], nil);
    size_t right = structural_height(node->child[RIGHT], nil);
    return 1 + (left > right ? left : right);
}

size_t red_black_height(const RedBlack *tree)
{
    return structural_height(tree->root, &tree->nil);
}
