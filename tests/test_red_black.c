#include "red_black.h"

typedef RedBlack TestTree;
#define TREE(operation) red_black_##operation
#define INSERTED RED_BLACK_INSERTED
#define DUPLICATE RED_BLACK_DUPLICATE
#define OUT_OF_MEMORY RED_BLACK_OUT_OF_MEMORY
#include "tree_test_support.h"

static void insertion_rotations(void)
{
    exercise((int[]){3, 2, 1}, 3, NULL, 0);
    exercise((int[]){1, 2, 3}, 3, NULL, 0);
    exercise((int[]){3, 1, 2}, 3, NULL, 0);
    exercise((int[]){1, 3, 2}, 3, NULL, 0);
}

static void recoloring_and_validator_regression(void)
{
    exercise((int[]){4, 2, 6, 1, 3, 5, 7, 0}, 8, NULL, 0);
}

static void removal_fixups(void)
{
    /* Exercise both sides: far red, near red, red sibling, two black nephews. */
    for (int sign = 1; sign >= -1; sign -= 2) {
        exercise((int[]){2 * sign, sign, 4 * sign, 3 * sign, 5 * sign}, 5,
                 (int[]){sign}, 1);
        exercise((int[]){2 * sign, sign, 4 * sign, 3 * sign}, 4,
                 (int[]){sign}, 1);
        exercise((int[]){2 * sign, sign, 4 * sign, 3 * sign, 5 * sign, 6 * sign},
                 6, (int[]){sign}, 1);
        exercise((int[]){2 * sign, sign, 3 * sign, 4 * sign}, 4,
                 (int[]){4 * sign, sign}, 2);
    }
}

int main(void)
{
    void (*const tests[])(void) = {
        empty_tree, insertion_and_limits, insertion_rotations,
        recoloring_and_validator_regression, removal_shapes, removal_fixups,
        drain_and_reuse, independent_trees, allocation_failures,
        operations_against_model
    };
    run_tests("red-black", tests, LENGTH(tests));
    return EXIT_SUCCESS;
}
