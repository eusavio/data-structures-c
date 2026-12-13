# Comparative tree experiments

[Português brasileiro](README.md)

## Reproduction

From the project root with GCC, GNU Make, Python 3.10 or later, and Valgrind on Ubuntu:

```sh
make clean
make all demo test CFLAGS='-std=c11 -Wall -Wextra -Wpedantic -Werror -g'
make sanitize
make memcheck benchmark-memcheck
make benchmark-check
python3 benchmarks/summarize.py --check benchmarks/results/raw.csv benchmarks/results/summary.csv
python3 benchmarks/plot_results.py
```

`make benchmark` builds the optimized executable. `make benchmark-check` uses 20, 40, and 80 keys with one repetition, checks 63 records, and preserves the official CSVs. `make benchmark-memcheck` uses the same reduced workload with a debug build. On Windows, `mingw32-make benchmark-check PYTHON=python` uses the monotonic QueryPerformanceCounter clock.

`summarize.py --check` verifies the existing CSVs without writing to them. `plot_results.py` reads the aggregate and regenerates only the two SVGs in `figures/`. To run a new full campaign, use `make benchmark-results`. This target replaces `results/raw.csv` and `results/summary.csv` after validating the run. The reduced check and memory-check targets preserve the CSVs.

The official results were obtained on Ubuntu 24.04.5 LTS under WSL 2 (kernel 6.18.58.1, x86-64, Intel Core i7-2600), with GCC 13.3.0 and GNU Make 4.3 from Ubuntu packages. The benchmark used `-std=c11 -Wall -Wextra -Wpedantic -Werror -O2` and `clock_gettime(CLOCK_MONOTONIC)`. The debug memory check used Valgrind 3.22.0. The benchmark reports nominal clock resolution at startup. The regular suites and demos were also validated on Windows with MinGW GCC 6.3.0. The official CSVs are from the Ubuntu campaign.

## Workloads and measurement

Each size (100, 1,000, and 5,000 keys) uses five repetitions with seeds 17, 101, 2027, 65537, and 104729. The xorshift32 generator applies XOR with shifts of 13, 17, and 5 bits to a 32-bit state. Bounded draws discard excess values before taking the modulus. Fisher–Yates shuffles key lists. All three trees use the same pre-generated sequence per repetition. Which tree runs first rotates by repetition, scenario, and size.

| Scenario | Timed batch |
| --- | --- |
| E01 | Insert distinct keys in increasing order. |
| E02 | Insert distinct keys in decreasing order. |
| E03 | Insert distinct keys in shuffled order. |
| E04 | Eight search passes, alternating one hit and one miss per initial key. |
| E05 | Remove every key present after setup, in shuffled order. |
| E06 | Set up N keys, then run 4N operations over 2N possible keys. Each group of four has one insertion, two searches, and one removal. Duplicate insertions and missing removals are counted. |
| E07 | Insert a permutation of 5,000 keys into the same tree in batches of 100, 900, and 4,000. |

Each record is measured over one continuous interval. Timing includes dispatch and storage of operation results. Input generation, setup, height queries, validation, output, and destruction are outside the interval. A key-indexed membership reference checks outcomes, counts, and the exact in-order traversal before and after each batch. The AVL and red-black validators run at batch boundaries. Comparing traversal with the reference set also verifies strict order in the BST.

## Files

- `results/raw.csv` has 315 records. The fields `scenario`, `tree`, `target`, `repetition`, `seed`, `phase`, and `order` identify a batch. Order and repetition start at 1. `target` is the workload size or cumulative point. `attempts` sums the three attempt types, and `effective` sums insertions, successful searches, and successful removals. The per-operation columns include duplicate insertions and missing removals. Unsuccessful searches are `search_attempts - found`. `initial_count` and `final_count` are sizes before and after the batch. `initial_height` and `final_height` count nodes on the longest path. `elapsed` is the integer batch time in nanoseconds as indicated by `unit`. `per_attempt` is average nanoseconds per attempt in the batch. Accepted runs have `validation` set to `ok`.
- `results/summary.csv` has 63 groups by scenario, phase, size, and tree, with five repetitions per group. It reports median, minimum, maximum, and median absolute deviation (MAD) of time per attempt, plus minimum, median, and maximum initial and final heights. Aggregation divides the raw integer time by attempts before rounding.

The campaign runner and aggregator require all expected combinations and reject incomplete or invalid runs before writing official results. Timing includes the effects of WSL scheduling, caches, and the allocator. Small workloads amplify dispatch overhead and variability. The measurements describe this environment and these workloads.
