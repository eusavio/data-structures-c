#ifndef AVL_H
#define AVL_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Avl Avl;

typedef enum {
    AVL_INSERTED,
    AVL_DUPLICATE,
    AVL_OUT_OF_MEMORY
} AvlInsertResult;

typedef void (*AvlVisitor)(int key, void *context);

/* Creates an independent empty tree, or returns NULL on allocation failure. */
Avl *avl_create(void);

/* Releases every allocation owned by the tree. Accepts NULL. */
void avl_destroy(Avl *tree);

/* The operations below require a live, non-NULL tree. */

/* Duplicate keys and allocation failures leave the tree unchanged. */
AvlInsertResult avl_insert(Avl *tree, int key);

/* Returns false if the key is absent, including in an empty tree. */
bool avl_contains(const Avl *tree, int key);

/* Removes the key and returns true, or returns false if absent. */
bool avl_remove(Avl *tree, int key);

/* Calls a non-NULL visitor in ascending order, with no calls for an empty
 * tree. The visitor must not modify or destroy the tree. */
void avl_in_order(const Avl *tree, AvlVisitor visit, void *context);

/* Checks strict ordering, stored heights and AVL balance without changing the tree. */
bool avl_validate(const Avl *tree);

/* Returns the stored structural height (empty = 0, leaf = 1) in O(1). */
size_t avl_height(const Avl *tree);

#endif
