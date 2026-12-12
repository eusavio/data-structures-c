#include "bst.h"

#include <stdio.h>
#include <stdlib.h>

static void print_key(int key, void *context)
{
    FILE *out = context;
    fprintf(out, " %d", key);
}

int main(void)
{
    const int keys[] = {20, 15, 21, 13, 16, 18, 30, 10, 11, 17,
                        28, 65, 6, 25, 29, 45, 75, 4, 8, 80};
    const int removals[] = {4, 8, 16, 10, 21, 15, 20};
    Bst *tree = bst_create();
    if (tree == NULL) {
        fputs("Could not create the tree.\n", stderr);
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) {
        if (bst_insert(tree, keys[i]) != BST_INSERTED) {
            fputs("Could not insert a demo key.\n", stderr);
            bst_destroy(tree);
            return EXIT_FAILURE;
        }
    }

    fputs("Before removals:", stdout);
    bst_in_order(tree, print_key, stdout);
    putchar('\n');

    for (size_t i = 0; i < sizeof removals / sizeof removals[0]; ++i) {
        if (!bst_remove(tree, removals[i])) {
            fputs("Could not remove a demo key.\n", stderr);
            bst_destroy(tree);
            return EXIT_FAILURE;
        }
    }

    fputs("After removals:", stdout);
    bst_in_order(tree, print_key, stdout);
    putchar('\n');
    bst_destroy(tree);
    return EXIT_SUCCESS;
}
