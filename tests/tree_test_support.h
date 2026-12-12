#ifndef TREE_TEST_SUPPORT_H
#define TREE_TEST_SUPPORT_H

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define LENGTH(array) (sizeof(array) / sizeof((array)[0]))
#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);      \
            exit(EXIT_FAILURE);                                                \
        }                                                                      \
    } while (0)

/* Only the tree implementation in this executable uses these wrappers. */
static bool fail_next_allocation;
static size_t live_allocations;

void *tree_test_malloc(size_t size)
{
    if (fail_next_allocation) {
        fail_next_allocation = false;
        return NULL;
    }
    void *allocation = malloc(size);
    CHECK(allocation != NULL);
    ++live_allocations;
    return allocation;
}

void tree_test_free(void *allocation)
{
    CHECK(allocation != NULL && live_allocations > 0);
    --live_allocations;
    free(allocation);
}

enum { MODEL_CAPACITY = 128, MODEL_STEPS = 4096 };

typedef struct {
    int keys[MODEL_CAPACITY];
    size_t count;
} Model;

static size_t model_position(const Model *model, int key)
{
    size_t position = 0;
    while (position < model->count && model->keys[position] < key) {
        ++position;
    }
    return position;
}

typedef struct {
    const Model *model;
    size_t index;
} OrderCheck;

static void check_key(int key, void *context)
{
    OrderCheck *check = context;
    CHECK(check->index < check->model->count);
    CHECK(key == check->model->keys[check->index]);
    ++check->index;
}

static void check_state(const TestTree *tree, const Model *model)
{
    CHECK(TREE(validate)(tree));
    OrderCheck check = {model, 0};
    TREE(in_order)(tree, check_key, &check);
    CHECK(check.index == model->count);
    for (size_t i = 0; i < model->count; ++i) {
        CHECK(TREE(contains)(tree, model->keys[i]));
    }
}

static TestTree *create_tree(void)
{
    TestTree *tree = TREE(create)();
    CHECK(tree != NULL);
    check_state(tree, &(Model){0});
    return tree;
}

static void insert_key(TestTree *tree, Model *model, int key)
{
    size_t position = model_position(model, key);
    bool exists = position < model->count && model->keys[position] == key;
    CHECK(TREE(insert)(tree, key) == (exists ? DUPLICATE : INSERTED));
    if (!exists) {
        CHECK(model->count < LENGTH(model->keys));
        for (size_t i = model->count; i > position; --i) {
            model->keys[i] = model->keys[i - 1];
        }
        model->keys[position] = key;
        ++model->count;
    }
    check_state(tree, model);
}

static void remove_key(TestTree *tree, Model *model, int key)
{
    size_t position = model_position(model, key);
    bool exists = position < model->count && model->keys[position] == key;
    CHECK(TREE(remove)(tree, key) == exists);
    if (exists) {
        --model->count;
        for (size_t i = position; i < model->count; ++i) {
            model->keys[i] = model->keys[i + 1];
        }
    }
    CHECK(!TREE(contains)(tree, key));
    check_state(tree, model);
}

static void exercise(const int *keys, size_t count, const int *removals,
                     size_t removal_count)
{
    TestTree *tree = create_tree();
    Model model = {0};
    for (size_t i = 0; i < count; ++i) {
        insert_key(tree, &model, keys[i]);
    }
    for (size_t i = 0; i < removal_count; ++i) {
        remove_key(tree, &model, removals[i]);
    }
    TREE(destroy)(tree);
}

static void empty_tree(void)
{
    TestTree *tree = create_tree();
    CHECK(!TREE(contains)(tree, 0));
    remove_key(tree, &(Model){0}, 0);
    TREE(destroy)(tree);
    TREE(destroy)(NULL);
}

static void insertion_and_limits(void)
{
    TestTree *tree = create_tree();
    Model model = {0};
    const int keys[] = {0, INT_MIN, INT_MAX, -7, 12, INT_MAX, INT_MIN, 0};
    for (size_t i = 0; i < LENGTH(keys); ++i) {
        insert_key(tree, &model, keys[i]);
    }
    CHECK(!TREE(contains)(tree, 9));
    remove_key(tree, &model, INT_MIN);
    remove_key(tree, &model, INT_MAX);
    TREE(destroy)(tree);
}

static void removal_shapes(void)
{
    exercise((int[]){2}, 1, (int[]){2, 2}, 2);
    exercise((int[]){2, 1}, 2, (int[]){2}, 1);
    exercise((int[]){2, 3}, 2, (int[]){2}, 1);
    exercise((int[]){2, 1, 3, 4}, 4, (int[]){1, 3, 2, 99}, 4);
    exercise((int[]){20, 10, 30, 5, 15, 25, 35, 27}, 8,
             (int[]){20, 10, 30}, 3);
}

static void drain_and_reuse(void)
{
    TestTree *tree = create_tree();
    Model model = {0};
    for (int key = 0; key < 64; ++key) {
        insert_key(tree, &model, key);
    }
    for (int key = 63; key >= 0; --key) {
        remove_key(tree, &model, key);
    }
    CHECK(model.count == 0);
    insert_key(tree, &model, 31);
    remove_key(tree, &model, 31);
    TREE(destroy)(tree);
}

static void independent_trees(void)
{
    TestTree *first = create_tree();
    TestTree *second = create_tree();
    Model a = {0}, b = {0};
    insert_key(first, &a, 2);
    insert_key(second, &b, 2);
    insert_key(second, &b, 3);
    insert_key(first, &a, 1);
    CHECK(!TREE(contains)(second, 1));
    remove_key(first, &a, 2);
    check_state(second, &b);
    TREE(destroy)(first);
    remove_key(second, &b, 2);
    remove_key(second, &b, 3);
    insert_key(second, &b, 5);
    TREE(destroy)(second);
}

static void allocation_failures(void)
{
    fail_next_allocation = true;
    CHECK(TREE(create)() == NULL);
    CHECK(!fail_next_allocation && live_allocations == 0);

    TestTree *tree = create_tree();
    Model model = {0};
    fail_next_allocation = true;
    CHECK(TREE(insert)(tree, 2) == OUT_OF_MEMORY);
    check_state(tree, &model);
    insert_key(tree, &model, 2);
    insert_key(tree, &model, 1);
    insert_key(tree, &model, 3);
    size_t before = live_allocations;
    fail_next_allocation = true;
    insert_key(tree, &model, 2);
    CHECK(fail_next_allocation);
    CHECK(TREE(insert)(tree, 4) == OUT_OF_MEMORY);
    CHECK(!fail_next_allocation && live_allocations == before);
    CHECK(!TREE(contains)(tree, 4));
    check_state(tree, &model);
    insert_key(tree, &model, 4);
    TREE(destroy)(tree);
}

static void operations_against_model(void)
{
    TestTree *tree = create_tree();
    Model model = {0};
    uint32_t state = UINT32_C(42);
    for (int step = 0; step < MODEL_STEPS; ++step) {
        state = state * UINT32_C(1664525) + UINT32_C(1013904223);
        int key = (int)((state >> 16) % 127) - 63;
        if ((state >> 31) != 0) {
            insert_key(tree, &model, key);
        } else {
            remove_key(tree, &model, key);
        }
        for (int candidate = -63; candidate <= 63; ++candidate) {
            size_t i = model_position(&model, candidate);
            bool exists = i < model.count && model.keys[i] == candidate;
            CHECK(TREE(contains)(tree, candidate) == exists);
        }
    }
    TREE(destroy)(tree);
}

static void run_tests(const char *name, void (*const *tests)(void), size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        tests[i]();
        CHECK(live_allocations == 0);
    }
    printf("%zu %s tests passed.\n", count, name);
}

#endif
