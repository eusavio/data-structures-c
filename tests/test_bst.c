#include "bst.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);      \
            exit(EXIT_FAILURE);                                                \
        }                                                                      \
    } while (0)

#define LENGTH(array) (sizeof(array) / sizeof((array)[0]))

typedef struct {
    const int *keys;
    size_t count;
    size_t index;
} ExpectedOrder;

static void check_key(int key, void *context)
{
    ExpectedOrder *expected = context;
    CHECK(expected->index < expected->count);
    CHECK(key == expected->keys[expected->index]);
    ++expected->index;
}

static void check_order(const Bst *tree, const int *keys, size_t count)
{
    ExpectedOrder expected = {keys, count, 0};
    bst_in_order(tree, check_key, &expected);
    CHECK(expected.index == count);
}

static Bst *create_tree(const int *keys, size_t count)
{
    Bst *tree = bst_create();
    CHECK(tree != NULL);
    for (size_t i = 0; i < count; ++i) {
        CHECK(bst_insert(tree, keys[i]) == BST_INSERTED);
    }
    return tree;
}

static void empty_tree(void)
{
    Bst *tree = create_tree(NULL, 0);
    CHECK(!bst_contains(tree, 42));
    CHECK(!bst_remove(tree, 42));
    check_order(tree, NULL, 0);
    bst_destroy(tree);
    bst_destroy(NULL);
}

static void insert_search_and_traverse(void)
{
    const int keys[] = {0, INT_MAX, -8, 6, INT_MIN};
    const int sorted[] = {INT_MIN, -8, 0, 6, INT_MAX};
    Bst *tree = create_tree(keys, LENGTH(keys));
    for (size_t i = 0; i < LENGTH(keys); ++i) {
        CHECK(bst_contains(tree, keys[i]));
    }
    CHECK(!bst_contains(tree, -7));
    CHECK(!bst_contains(tree, 7));
    check_order(tree, sorted, LENGTH(sorted));
    bst_destroy(tree);
}

static void duplicate_keys(void)
{
    const int keys[] = {4, 2, 6};
    const int sorted[] = {2, 4, 6};
    Bst *tree = create_tree(keys, LENGTH(keys));
    for (size_t i = 0; i < LENGTH(keys); ++i) {
        CHECK(bst_insert(tree, keys[i]) == BST_DUPLICATE);
    }
    check_order(tree, sorted, LENGTH(sorted));
    bst_destroy(tree);
}

static void check_removal(const int *keys, size_t count, int removed,
                          const int *remaining, size_t remaining_count)
{
    Bst *tree = create_tree(keys, count);
    CHECK(bst_remove(tree, removed));
    CHECK(!bst_contains(tree, removed));
    CHECK(!bst_remove(tree, removed));
    check_order(tree, remaining, remaining_count);
    bst_destroy(tree);
}

static void remove_leaf(void)
{
    check_removal((int[]){20, 10, 30}, 3, 10, (int[]){20, 30}, 2);
}

static void remove_one_child(void)
{
    check_removal((int[]){20, 10, 5, 30}, 4, 10, (int[]){5, 20, 30}, 3);
    check_removal((int[]){20, 10, 30, 35}, 4, 30, (int[]){10, 20, 35}, 3);
}

static void remove_two_children(void)
{
    check_removal((int[]){20, 10, 5, 15, 17}, 5, 10,
                  (int[]){5, 15, 17, 20}, 4);
    check_removal((int[]){20, 10, 5, 18, 12, 14}, 6, 10,
                  (int[]){5, 12, 14, 18, 20}, 5);
}

static void remove_root(void)
{
    check_removal((int[]){20}, 1, 20, NULL, 0);
    check_removal((int[]){20, 10}, 2, 20, (int[]){10}, 1);
    check_removal((int[]){20, 30}, 2, 20, (int[]){30}, 1);
    check_removal((int[]){20, 10, 30}, 3, 20, (int[]){10, 30}, 2);
}

static void remove_missing(void)
{
    Bst *tree = create_tree((int[]){20, 10}, 2);
    CHECK(!bst_remove(tree, 99));
    CHECK(!bst_remove(tree, 5));
    CHECK(!bst_remove(tree, 15));
    check_order(tree, (int[]){10, 20}, 2);
    bst_destroy(tree);
}

static void drain_and_reuse(void)
{
    Bst *tree = create_tree((int[]){4, 2, 6, 5}, 4);
    CHECK(bst_remove(tree, 4));
    check_order(tree, (int[]){2, 5, 6}, 3);
    CHECK(bst_remove(tree, 6));
    check_order(tree, (int[]){2, 5}, 2);
    CHECK(bst_remove(tree, 2));
    check_order(tree, (int[]){5}, 1);
    CHECK(bst_remove(tree, 5));
    check_order(tree, NULL, 0);
    CHECK(bst_insert(tree, 4) == BST_INSERTED);
    check_order(tree, (int[]){4}, 1);
    bst_destroy(tree);
}

static void independent_trees(void)
{
    Bst *first = create_tree((int[]){3, 1}, 2);
    Bst *second = create_tree((int[]){3, 7}, 2);
    CHECK(bst_remove(first, 3));
    check_order(first, (int[]){1}, 1);
    bst_destroy(first);
    CHECK(bst_contains(second, 3));
    check_order(second, (int[]){3, 7}, 2);
    bst_destroy(second);
}

static void operations_against_model(void)
{
    enum { DOMAIN = 63, STEPS = 2048 };
    bool present[DOMAIN] = {false};
    uint32_t state = 42;
    Bst *tree = create_tree(NULL, 0);
    for (int step = 0; step < STEPS; ++step) {
        state = state * UINT32_C(1664525) + UINT32_C(1013904223);
        unsigned index = (state >> 16) % DOMAIN;
        int key = (int)index - DOMAIN / 2;
        if ((state >> 31) != 0) {
            CHECK(bst_insert(tree, key) ==
                  (present[index] ? BST_DUPLICATE : BST_INSERTED));
            present[index] = true;
        } else {
            CHECK(bst_remove(tree, key) == present[index]);
            present[index] = false;
        }
        int sorted[DOMAIN];
        size_t count = 0;
        for (int i = 0; i < DOMAIN; ++i) {
            int candidate = i - DOMAIN / 2;
            CHECK(bst_contains(tree, candidate) == present[i]);
            if (present[i]) {
                sorted[count++] = candidate;
            }
        }
        check_order(tree, sorted, count);
    }
    bst_destroy(tree);
}

int main(void)
{
    void (*const tests[])(void) = {
        empty_tree, insert_search_and_traverse, duplicate_keys, remove_leaf,
        remove_one_child, remove_two_children, remove_root, remove_missing,
        drain_and_reuse, independent_trees, operations_against_model
    };
    for (size_t i = 0; i < LENGTH(tests); ++i) {
        tests[i]();
    }
    printf("%zu BST tests passed.\n", LENGTH(tests));
    return EXIT_SUCCESS;
}
