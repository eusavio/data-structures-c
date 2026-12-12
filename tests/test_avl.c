#include "avl.h"

typedef Avl TestTree;
#define TREE(operation) avl_##operation
#define INSERTED AVL_INSERTED
#define DUPLICATE AVL_DUPLICATE
#define OUT_OF_MEMORY AVL_OUT_OF_MEMORY
#include "tree_test_support.h"

static void insertion_rotations(void)
{
    exercise((int[]){3, 2, 1}, 3, NULL, 0); /* LL */
    exercise((int[]){1, 2, 3}, 3, NULL, 0); /* RR */
    exercise((int[]){3, 1, 2}, 3, NULL, 0); /* LR */
    exercise((int[]){1, 3, 2}, 3, NULL, 0); /* RL */
}

static void removal_rotations(void)
{
    exercise((int[]){2, 1, 4, 5}, 4, (int[]){1}, 1);
    exercise((int[]){4, 5, 2, 1}, 4, (int[]){5}, 1);
    exercise((int[]){2, 1, 4, 3}, 4, (int[]){1}, 1);
    exercise((int[]){4, 5, 2, 3}, 4, (int[]){5}, 1);
}

static void removal_with_balanced_heavy_child(void)
{
    /* Academic regression and its mirror. */
    exercise((int[]){2, 1, 4, 3, 5}, 5, (int[]){1}, 1);
    exercise((int[]){4, 5, 2, 3, 1}, 5, (int[]){5}, 1);
}

int main(void)
{
    void (*const tests[])(void) = {
        empty_tree, insertion_and_limits, insertion_rotations, removal_shapes,
        removal_rotations, removal_with_balanced_heavy_child, drain_and_reuse,
        independent_trees, allocation_failures, operations_against_model
    };
    run_tests("AVL", tests, LENGTH(tests));
    return EXIT_SUCCESS;
}
