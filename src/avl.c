/* Based on the insertion, deletion and rotations in both academic AVL files. */
#include "avl.h"

#include <stdlib.h>

typedef struct AvlNode {
    int key;
    int height;
    struct AvlNode *left;
    struct AvlNode *right;
} AvlNode;

struct Avl {
    AvlNode *root;
};

Avl *avl_create(void)
{
    Avl *tree = malloc(sizeof *tree);
    if (tree != NULL) {
        tree->root = NULL;
    }
    return tree;
}

static void destroy_nodes(AvlNode *node)
{
    if (node != NULL) {
        destroy_nodes(node->left);
        destroy_nodes(node->right);
        free(node);
    }
}

void avl_destroy(Avl *tree)
{
    if (tree != NULL) {
        destroy_nodes(tree->root);
        free(tree);
    }
}

static int height(const AvlNode *node)
{
    return node == NULL ? 0 : node->height;
}

size_t avl_height(const Avl *tree)
{
    return (size_t)height(tree->root);
}

static int parent_height(int left, int right)
{
    return 1 + (left > right ? left : right);
}

static void update_height(AvlNode *node)
{
    node->height = parent_height(height(node->left), height(node->right));
}

static int balance(const AvlNode *node)
{
    return height(node->right) - height(node->left);
}

static AvlNode *rotate_left(AvlNode *node)
{
    AvlNode *pivot = node->right;
    node->right = pivot->left;
    pivot->left = node;
    update_height(node);
    update_height(pivot);
    return pivot;
}

static AvlNode *rotate_right(AvlNode *node)
{
    AvlNode *pivot = node->left;
    node->left = pivot->right;
    pivot->right = node;
    update_height(node);
    update_height(pivot);
    return pivot;
}

static AvlNode *rebalance(AvlNode *node)
{
    update_height(node);
    int factor = balance(node);
    if (factor < -1) {
        if (balance(node->left) > 0) {
            node->left = rotate_left(node->left);
        }
        return rotate_right(node);
    }
    if (factor > 1) {
        if (balance(node->right) < 0) {
            node->right = rotate_right(node->right);
        }
        return rotate_left(node);
    }
    return node;
}

static AvlInsertResult insert_node(AvlNode **link, int key)
{
    AvlNode *node = *link;
    if (node == NULL) {
        node = malloc(sizeof *node);
        if (node == NULL) {
            return AVL_OUT_OF_MEMORY;
        }
        *node = (AvlNode){.key = key, .height = 1, .left = NULL, .right = NULL};
        *link = node;
        return AVL_INSERTED;
    }
    if (key == node->key) {
        return AVL_DUPLICATE;
    }

    AvlNode **child = key < node->key ? &node->left : &node->right;
    AvlInsertResult result = insert_node(child, key);
    if (result == AVL_INSERTED) {
        *link = rebalance(node);
    }
    return result;
}

AvlInsertResult avl_insert(Avl *tree, int key)
{
    return insert_node(&tree->root, key);
}

bool avl_contains(const Avl *tree, int key)
{
    const AvlNode *node = tree->root;
    while (node != NULL && key != node->key) {
        node = key < node->key ? node->left : node->right;
    }
    return node != NULL;
}

static int remove_minimum(AvlNode **link)
{
    AvlNode *node = *link;
    if (node->left == NULL) {
        int key = node->key;
        *link = node->right;
        free(node);
        return key;
    }
    int key = remove_minimum(&node->left);
    *link = rebalance(node);
    return key;
}

static bool remove_node(AvlNode **link, int key)
{
    AvlNode *node = *link;
    if (node == NULL) {
        return false;
    }
    if (key != node->key) {
        AvlNode **child = key < node->key ? &node->left : &node->right;
        if (!remove_node(child, key)) {
            return false;
        }
    } else if (node->left == NULL || node->right == NULL) {
        *link = node->left != NULL ? node->left : node->right;
        free(node);
        return true;
    } else {
        node->key = remove_minimum(&node->right);
    }
    *link = rebalance(node);
    return true;
}

bool avl_remove(Avl *tree, int key)
{
    return remove_node(&tree->root, key);
}

static void visit_nodes(const AvlNode *node, AvlVisitor visit, void *context)
{
    if (node != NULL) {
        visit_nodes(node->left, visit, context);
        visit(node->key, context);
        visit_nodes(node->right, visit, context);
    }
}

void avl_in_order(const Avl *tree, AvlVisitor visit, void *context)
{
    visit_nodes(tree->root, visit, context);
}

/* Returns the independently calculated height, or -1 for an invalid subtree. */
static int validate_node(const AvlNode *node, const int *lower, const int *upper)
{
    if (node == NULL) {
        return 0;
    }
    if ((lower != NULL && node->key <= *lower) ||
        (upper != NULL && node->key >= *upper)) {
        return -1;
    }
    int left = validate_node(node->left, lower, &node->key);
    int right = validate_node(node->right, &node->key, upper);
    if (left < 0 || right < 0 || right - left < -1 || right - left > 1 ||
        node->height != parent_height(left, right)) {
        return -1;
    }
    return node->height;
}

bool avl_validate(const Avl *tree)
{
    return validate_node(tree->root, NULL, NULL) >= 0;
}
