#ifndef RED_BLACK_H
#define RED_BLACK_H

#include <stdbool.h>
#include <stddef.h>

typedef struct RedBlack RedBlack;

typedef enum {
    RED_BLACK_INSERTED,
    RED_BLACK_DUPLICATE,
    RED_BLACK_OUT_OF_MEMORY
} RedBlackInsertResult;

typedef void (*RedBlackVisitor)(int key, void *context);

/* Creates an independent empty tree, or returns NULL on allocation failure.
 * Its embedded black sentinel represents every missing child. The sentinel
 * points to itself, except that deletion may temporarily use its parent link
 * to locate the replacement's parent during fixup. */
RedBlack *red_black_create(void);

/* Releases every allocation owned by the tree. Accepts NULL. */
void red_black_destroy(RedBlack *tree);

/* The operations below require a live, non-NULL tree. */

/* Duplicate keys and allocation failures leave the tree unchanged. */
RedBlackInsertResult red_black_insert(RedBlack *tree, int key);

/* Returns false if the key is absent, including in an empty tree. */
bool red_black_contains(const RedBlack *tree, int key);

/* Removes the key and returns true, or returns false if absent. */
bool red_black_remove(RedBlack *tree, int key);

/* Calls a non-NULL visitor in ascending order, with no calls for an empty
 * tree. The visitor must not modify or destroy the tree. */
void red_black_in_order(const RedBlack *tree, RedBlackVisitor visit, void *context);

/* Checks ordering, links, colors and black heights without changing the tree.
 * Black height counts the terminal sentinel and every black node on a path. */
bool red_black_validate(const RedBlack *tree);

/* Returns structural height (empty = 0, leaf = 1), excluding the sentinel.
 * O(n) time and O(h) stack space, where h = O(log n) for a valid tree. */
size_t red_black_height(const RedBlack *tree);

#endif
