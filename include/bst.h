#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Bst Bst;

typedef enum {
    BST_INSERTED,
    BST_DUPLICATE,
    BST_OUT_OF_MEMORY
} BstInsertResult;

typedef void (*BstVisitor)(int key, void *context);

/* Creates an independent empty tree, or returns NULL on allocation failure. */
Bst *bst_create(void);

/* Releases the tree and all nodes. Accepts NULL. */
void bst_destroy(Bst *tree);

/* The operations below require a live, non-NULL tree. */

/* Duplicate keys and allocation failures leave the tree unchanged. */
BstInsertResult bst_insert(Bst *tree, int key);

/* Returns false when the key is absent, including in an empty tree. */
bool bst_contains(const Bst *tree, int key);

/* Removes a key and returns true, or returns false if absent. */
bool bst_remove(Bst *tree, int key);

/* Calls a non-NULL visitor in ascending order, with no calls for an empty
 * tree. The visitor must not modify or destroy the tree. Uses O(h) stack. */
void bst_in_order(const Bst *tree, BstVisitor visit, void *context);

/* Writes the structural height to a non-NULL output (empty = 0, leaf = 1).
 * O(n) time and O(h) auxiliary memory. Returns false if auxiliary allocation
 * fails, leaving the output unchanged. Does not modify the tree. */
bool bst_height(const Bst *tree, size_t *height);

#endif
