# Data Structures in C

[Português (Brasil)](README.md) | English

Data Structures in C is an educational portfolio project by **Sávio Moreira**. It grew out of individual coursework for **Data Structures** and **Advanced Data Structures** in the Computer Science program at the **Federal University of Ceará (UFC)**. The later modernization separated the tree algorithms from their demonstrations, introduced consistent public APIs, and added automated tests and reproducible experiments.

## Implementations

| Structure | Characteristics |
|---|---|
| Binary search tree (BST) | Unbalanced tree with ordered lookup and successor-based removal. |
| AVL tree | Stores subtree heights and uses single or double rotations to maintain balance. |
| Red-black tree | Uses a per-tree black sentinel, rotations, and recoloring. |

Each API manages independent opaque trees of unique integer keys. It provides creation, destruction, insertion with distinct success, duplicate, and allocation-failure results, lookup, removal, in-order traversal with a callback, and structural height. AVL and red-black also provide invariant validators. Height counts nodes on the longest root-to-leaf path, so an empty tree has height zero and a leaf has height one. Red-black structural height excludes the sentinel and differs from the black height used in validation.

## Layout

```text
include/              Public C headers
src/                  Tree implementations
tests/                Operation, invariant, and height tests
examples/             One demonstration per tree
benchmarks/           Benchmark, analysis scripts, and methodology
benchmarks/results/   Official raw and aggregated CSV files
benchmarks/figures/   SVG figures generated from the aggregate
```

## Build and run

The project uses C11 and GNU Make. Use a C11 compiler such as GCC. Python 3.10 or later is needed for benchmark verification, aggregation, and figures. The memory checks require a compatible GCC sanitizer runtime and Valgrind on Linux.

```sh
make all
make demo
make test
make sanitize
make memcheck
make clean
```

`make sanitize` runs AddressSanitizer, UndefinedBehaviorSanitizer, and LeakSanitizer separately. `make memcheck` uses non-sanitized debug builds. On Windows with MinGW, use `mingw32-make` for the normal build, tests, and demos. The sanitizer and Valgrind results below are from Ubuntu.

### Example

Save as `example.c` and compile from the project root with `cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude example.c src/avl.c -o example`.

```c
#include "avl.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    Avl *tree = avl_create();
    if (tree == NULL) {
        return EXIT_FAILURE;
    }
    if (avl_insert(tree, 20) != AVL_INSERTED ||
        avl_insert(tree, 10) != AVL_INSERTED ||
        avl_insert(tree, 30) != AVL_INSERTED) {
        avl_destroy(tree);
        return EXIT_FAILURE;
    }
    printf("Height: %zu\n", avl_height(tree));
    avl_destroy(tree);
    return EXIT_SUCCESS;
}
```

## Complexity

Here `n` is the number of nodes and `h` is structural height. The table gives worst-case bounds for these implementations.

| Operation | BST | AVL | Red-black |
|---|---|---|---|
| Lookup, one insertion, or one removal | O(h), up to O(n) | O(log n) | O(log n) |
| Build by inserting n distinct keys | O(n²) | O(n log n) | O(n log n) |
| In-order traversal | O(n) time, O(h) stack | O(n) time, O(log n) stack | O(n) time, O(log n) stack |
| Query structural height | O(n) time, O(h) auxiliary memory | O(1) time and space | O(n) time, O(log n) stack |
| Destroy the tree | O(n) time, O(1) auxiliary space | O(n) time, O(log n) stack | O(n) time, O(log n) stack |

The BST height query uses an explicit stack for deferred branches and reports allocation failure. Its unbalanced shape makes insertion order significant. The AVL and red-black validators run in O(n) time with O(log n) stack space on valid trees.

## Tests and memory checks

The 36 automated tests cover empty trees, duplicate keys, removal cases, independent instances, structural heights, and deterministic workloads checked against reference models. The AVL and red-black suites also exercise rotations, invariant checks, and allocation failures. All 36 passed a strict C11 build with `-Wall -Wextra -Wpedantic -Werror` and separate ASan, UBSan, LeakSanitizer, and Valgrind runs on Ubuntu. The reduced benchmark also completed under Valgrind.

## Experiments

The official campaign used an optimized `-O2` build on Ubuntu 24.04.5 LTS via WSL 2 with GCC 13.3.0 and an Intel Core i7-2600. The benchmark pre-generates identical workloads for each tree, rotates execution order, and checks every operation against a reference model. It measures whole batches with a monotonic clock. Input generation, setup, invariant checks, height queries, and cleanup are outside the timed interval.

The campaign covers seven scenarios at 100, 1,000, and 5,000 keys, with five fixed-seed repetitions per combination. It produced 315 validated records in 63 groups, totaling 2,271,000 operation attempts. See the [methodology](benchmarks/README.md), [raw records](benchmarks/results/raw.csv), and [aggregated results](benchmarks/results/summary.csv).

### Results at the 5,000-key target

Each cell gives **median nanoseconds per attempt / median final height in nodes**.

| Scenario | BST | AVL | Red-black |
|---|---:|---:|---:|
| E01 · Increasing insertion | 9,048.757 / 5,000 | 116.184 / 13 | 132.082 / 22 |
| E02 · Decreasing insertion | 8,954.930 / 5,000 | 101.246 / 13 | 115.724 / 22 |
| E03 · Shuffled insertion | 99.008 / 28 | 122.985 / 15 | 112.326 / 15 |
| E04 · Successful and unsuccessful searches | 40.205 / 28 | 36.555 / 15 | 37.167 / 15 |
| E05 · Removal of present keys | 77.410 / 0 | 104.867 / 0 | 95.148 / 0 |
| E06 · Mixed operations | 86.394 / 33 | 77.150 / 15 | 69.056 / 16 |
| E07 · Accumulated insertion | 84.964 / 28 | 125.484 / 15 | 121.510 / 15 |

E05 removes every key and ends with empty trees. E07 measures the final batch of 4,000 insertions into trees already holding 1,000 keys. Increasing input produced a BST of height 5,000, while the shuffled input produced a median height of 28 and a lower median insertion time than the balanced trees for that workload.

![Final height after increasing insertions at 100, 1,000, and 5,000 keys, on a logarithmic vertical axis](benchmarks/figures/ascending-height.svg)

![Median nanoseconds per insertion attempt for increasing keys at the same sizes, on a logarithmic vertical axis](benchmarks/figures/ascending-time.svg)

### Reproduce and verify

```sh
make benchmark
make benchmark-check
make benchmark-memcheck
python3 benchmarks/summarize.py --check benchmarks/results/raw.csv benchmarks/results/summary.csv
python3 benchmarks/plot_results.py
```

The check commands preserve the official CSV files. The plotting script regenerates only the SVGs. `make benchmark-results` runs a new official-sized campaign and replaces both result CSVs after validation.

## Limitations and next steps

The measurements describe this hardware, WSL environment, workloads, and session. Allocator behavior, caching, scheduling, and batch size affect timing. Small differences between medians warrant further measurement before drawing conclusions. The BST still has linear worst-case height, and its recursive traversal uses stack space proportional to that height. Useful extensions for an educational follow-up include an iterative BST traversal and repeating the benchmark on native Linux with additional workload distributions.
