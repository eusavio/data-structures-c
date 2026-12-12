#include "avl.h"

#include <stdio.h>
#include <stdlib.h>

static void print_key(int key, void *context)
{
    FILE *out = context;
    fprintf(out, " %d", key);
}

int main(void)
{
    const int keys[] = {2, 1, 4, 3, 5};
    const int removals[] = {1, 4};
    Avl *tree = avl_create();
    if (tree == NULL) {
        fputs("Could not create the tree.\n", stderr);
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; ++i) {
        if (avl_insert(tree, keys[i]) != AVL_INSERTED) {
            fputs("Could not insert a demo key.\n", stderr);
            avl_destroy(tree);
            return EXIT_FAILURE;
        }
    }
    fputs("Before removals:", stdout);
    avl_in_order(tree, print_key, stdout);
    putchar('\n');

    for (size_t i = 0; i < sizeof removals / sizeof removals[0]; ++i) {
        if (!avl_remove(tree, removals[i]) || !avl_validate(tree)) {
            fputs("Removal or invariant check failed.\n", stderr);
            avl_destroy(tree);
            return EXIT_FAILURE;
        }
    }
    fputs("After removals:", stdout);
    avl_in_order(tree, print_key, stdout);
    putchar('\n');
    avl_destroy(tree);
    return EXIT_SUCCESS;
}
