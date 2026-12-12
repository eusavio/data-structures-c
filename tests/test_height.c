#include "avl.h"
#include "bst.h"
#include "red_black.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);      \
            exit(EXIT_FAILURE);                                                \
        }                                                                      \
    } while (0)

static size_t height_of(const Bst *tree)
{
    size_t height;
    CHECK(bst_height(tree, &height));
    return height;
}

static void shared_convention(void)
{
    Bst *bst = bst_create();
    Avl *avl = avl_create();
    RedBlack *rb = red_black_create();
    CHECK(bst != NULL && avl != NULL && rb != NULL);
    CHECK(height_of(bst) == 0 && avl_height(avl) == 0 && red_black_height(rb) == 0);
    CHECK(bst_insert(bst, 7) == BST_INSERTED);
    CHECK(avl_insert(avl, 7) == AVL_INSERTED);
    CHECK(red_black_insert(rb, 7) == RED_BLACK_INSERTED);
    CHECK(height_of(bst) == 1 && avl_height(avl) == 1 && red_black_height(rb) == 1);
    CHECK(bst_remove(bst, 7) && avl_remove(avl, 7) && red_black_remove(rb, 7));
    CHECK(height_of(bst) == 0 && avl_height(avl) == 0 && red_black_height(rb) == 0);
    bst_destroy(bst);
    avl_destroy(avl);
    red_black_destroy(rb);
}

static void known_bst_height(void)
{
    Bst *tree = bst_create();
    CHECK(tree != NULL);
    const int keys[] = {8, 4, 12, 2, 6, 14, 1};
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) {
        CHECK(bst_insert(tree, keys[i]) == BST_INSERTED);
    }
    CHECK(height_of(tree) == 4);
    CHECK(bst_remove(tree, 1));
    CHECK(height_of(tree) == 3);
    bst_destroy(tree);
}

static void degenerate_bst(void)
{
    Bst *tree = bst_create();
    CHECK(tree != NULL);
    for (int key = 0; key < 4096; ++key) {
        CHECK(bst_insert(tree, key) == BST_INSERTED);
    }
    CHECK(height_of(tree) == 4096);
    CHECK(bst_remove(tree, 0));
    CHECK(height_of(tree) == 4095);
    bst_destroy(tree);
}

static void branching_bst(void)
{
    Bst *tree = bst_create();
    CHECK(tree != NULL);
    /* A long left spine with deferred right branches grows the DFS stack. */
    for (int key = 64; key >= 0; key -= 2) {
        CHECK(bst_insert(tree, key) == BST_INSERTED);
        CHECK(bst_insert(tree, key + 1) == BST_INSERTED);
    }
    CHECK(height_of(tree) == 34);
    bst_destroy(tree);
}

static void balanced_heights(void)
{
    Avl *avl = avl_create();
    RedBlack *rb = red_black_create();
    CHECK(avl != NULL && rb != NULL);
    for (int key = 0; key < 3; ++key) {
        CHECK(avl_insert(avl, key) == AVL_INSERTED);
        CHECK(red_black_insert(rb, key) == RED_BLACK_INSERTED);
    }
    CHECK(avl_height(avl) == 2 && red_black_height(rb) == 2);
    for (int key = 3; key < 127; ++key) {
        CHECK(avl_insert(avl, key) == AVL_INSERTED);
        CHECK(red_black_insert(rb, key) == RED_BLACK_INSERTED);
    }
    CHECK(avl_validate(avl) && avl_height(avl) >= 7 && avl_height(avl) <= 10);
    CHECK(red_black_validate(rb) && red_black_height(rb) >= 7 && red_black_height(rb) <= 14);
    for (int key = 0; key < 124; ++key) {
        CHECK(avl_remove(avl, key));
        CHECK(red_black_remove(rb, key));
    }
    CHECK(avl_validate(avl) && avl_height(avl) == 2);
    CHECK(red_black_validate(rb) && red_black_height(rb) == 2);
    avl_destroy(avl);
    red_black_destroy(rb);
}

int main(void)
{
    shared_convention();
    known_bst_height();
    degenerate_bst();
    branching_bst();
    balanced_heights();
    puts("5 height tests passed.");
    return EXIT_SUCCESS;
}
