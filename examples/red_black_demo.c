#include "red_black.h"

#include <stdio.h>
#include <stdlib.h>

static void print_key(int key, void *context)
{
    FILE *out = context;
    fprintf(out, " %d", key);
}

int main(void)
{
    const int keys[] = {4, 2, 6, 1, 3, 5, 7, 0};
    const int removals[] = {4, 0};
    RedBlack *tree = red_black_create();
    if (tree == NULL) {
        fputs("Could not create the tree.\n", stderr);
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) {
        if (red_black_insert(tree, keys[i]) != RED_BLACK_INSERTED) {
            fputs("Could not insert a demo key.\n", stderr);
            red_black_destroy(tree);
            return EXIT_FAILURE;
        }
    }
    fputs("Before removals:", stdout);
    red_black_in_order(tree, print_key, stdout);
    putchar('\n');

    for (size_t i = 0; i < sizeof removals / sizeof removals[0]; ++i) {
        if (!red_black_remove(tree, removals[i]) || !red_black_validate(tree)) {
            fputs("Removal or invariant check failed.\n", stderr);
            red_black_destroy(tree);
            return EXIT_FAILURE;
        }
    }
    fputs("After removals:", stdout);
    red_black_in_order(tree, print_key, stdout);
    putchar('\n');
    red_black_destroy(tree);
    return EXIT_SUCCESS;
}
