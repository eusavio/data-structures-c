#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "avl.h"
#include "bst.h"
#include "red_black.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

enum { MAX_KEYS = 5000, DOMAIN = MAX_KEYS * 2, SEARCH_ROUNDS = 8,
       MAX_OPERATIONS = 2 * SEARCH_ROUNDS * MAX_KEYS, TREE_COUNT = 3, SIZE_POINTS = 3 };

typedef enum { INSERT, SEARCH, REMOVE, OP_KINDS } Kind;
typedef enum { NO, YES, ALLOCATION_FAILED } Outcome;
typedef void (*Visitor)(int, void *);

typedef struct {
    const char *name;
    void *(*create)(void);
    void (*destroy)(void *);
    Outcome (*insert)(void *, int);
    bool (*contains)(const void *, int);
    bool (*remove)(void *, int);
    void (*visit)(const void *, Visitor, void *);
    bool (*height)(const void *, size_t *);
    bool (*validate)(const void *);
} TreeOps;

/* Typed adapters keep the benchmark independent of each node representation. */
#define ADAPT(prefix, type, inserted, duplicate)                                \
    static void *prefix##_new(void) { return prefix##_create(); }               \
    static void prefix##_delete(void *tree) { prefix##_destroy(tree); }          \
    static Outcome prefix##_add(void *tree, int key)                            \
    {                                                                          \
        type##InsertResult result = prefix##_insert(tree, key);                \
        return result == inserted ? YES :                                      \
               result == duplicate ? NO : ALLOCATION_FAILED;                   \
    }                                                                          \
    static bool prefix##_find(const void *tree, int key)                        \
    {                                                                          \
        return prefix##_contains(tree, key);                                    \
    }                                                                          \
    static bool prefix##_erase(void *tree, int key)                             \
    {                                                                          \
        return prefix##_remove(tree, key);                                      \
    }                                                                          \
    static void prefix##_visit(const void *tree, Visitor visit, void *context)  \
    {                                                                          \
        prefix##_in_order(tree, visit, context);                                \
    }

ADAPT(bst, Bst, BST_INSERTED, BST_DUPLICATE)
ADAPT(avl, Avl, AVL_INSERTED, AVL_DUPLICATE)
ADAPT(red_black, RedBlack, RED_BLACK_INSERTED, RED_BLACK_DUPLICATE)

static bool bst_measure_height(const void *tree, size_t *height)
{
    return bst_height(tree, height);
}

static bool avl_measure_height(const void *tree, size_t *height)
{
    *height = avl_height(tree);
    return true;
}

static bool rb_measure_height(const void *tree, size_t *height)
{
    *height = red_black_height(tree);
    return true;
}

static bool avl_check(const void *tree)
{
    return avl_validate(tree);
}

static bool rb_check(const void *tree)
{
    return red_black_validate(tree);
}

static const TreeOps trees[TREE_COUNT] = {
    {"bst", bst_new, bst_delete, bst_add, bst_find, bst_erase, bst_visit,
     bst_measure_height, NULL},
    {"avl", avl_new, avl_delete, avl_add, avl_find, avl_erase, avl_visit,
     avl_measure_height, avl_check},
    {"red_black", red_black_new, red_black_delete, red_black_add, red_black_find,
     red_black_erase, red_black_visit, rb_measure_height, rb_check}
};

typedef struct {
    int key;
    Kind kind;
} Operation;

typedef struct {
    bool present[DOMAIN];
    size_t count;
} Model;

typedef struct {
    const char *name;
    size_t target;
    size_t offset;
    size_t attempts;
    size_t by_kind[OP_KINDS];
    size_t successes[OP_KINDS];
    Model final;
} Phase;

typedef struct {
    int setup[MAX_KEYS];
    size_t setup_count;
    Model initial;
    Operation operations[MAX_OPERATIONS];
    unsigned char expected[MAX_OPERATIONS];
    unsigned char observed[MAX_OPERATIONS];
    Phase phases[SIZE_POINTS];
    size_t phase_count;
} Plan;

typedef struct {
#ifdef _WIN32
    LARGE_INTEGER frequency;
#else
    struct timespec resolution;
#endif
} Clock;

static bool clock_init(Clock *clock)
{
#ifdef _WIN32
    return QueryPerformanceFrequency(&clock->frequency) != 0;
#else
    return clock_getres(CLOCK_MONOTONIC, &clock->resolution) == 0;
#endif
}

static bool clock_now(const Clock *clock, uint64_t *time_ns)
{
#ifdef _WIN32
    LARGE_INTEGER ticks;
    if (!QueryPerformanceCounter(&ticks)) {
        return false;
    }
    *time_ns = (uint64_t)((long double)ticks.QuadPart * 1000000000.0L /
                          clock->frequency.QuadPart);
#else
    (void)clock;
    struct timespec stamp;
    if (clock_gettime(CLOCK_MONOTONIC, &stamp) != 0) {
        return false;
    }
    *time_ns = (uint64_t)stamp.tv_sec * UINT64_C(1000000000) + (uint64_t)stamp.tv_nsec;
#endif
    return true;
}

/* xorshift32 (13, 17, 5). All configured seeds are nonzero. */
static uint32_t random_word(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static uint32_t random_below(uint32_t *state, uint32_t bound)
{
    /* xorshift32 visits 1..UINT32_MAX. Shift to a zero-based domain. */
    uint32_t limit = UINT32_MAX - UINT32_MAX % bound;
    uint32_t value;
    do {
        value = random_word(state) - 1;
    } while (value >= limit);
    return value % bound;
}

static void shuffled_keys(int *keys, size_t count, uint32_t *state)
{
    for (size_t i = 0; i < count; ++i) {
        keys[i] = (int)i;
    }
    for (size_t i = count; i > 1; --i) {
        size_t j = random_below(state, (uint32_t)i);
        int tmp = keys[i - 1];
        keys[i - 1] = keys[j];
        keys[j] = tmp;
    }
}

static Outcome apply_model(Model *model, Operation operation)
{
    bool *present = &model->present[operation.key];
    if (operation.kind == INSERT && !*present) {
        *present = true;
        ++model->count;
        return YES;
    }
    if (operation.kind == REMOVE && *present) {
        *present = false;
        --model->count;
        return YES;
    }
    return operation.kind == SEARCH && *present ? YES : NO;
}

static void prepare_plan(Plan *plan, unsigned scenario, const size_t *sizes,
                         size_t size_index, uint32_t seed)
{
    const size_t n = sizes[size_index];
    plan->setup_count = 0;
    plan->initial = (Model){0};
    plan->phase_count = scenario == 7 ? SIZE_POINTS : 1;
    plan->phases[0] = (Phase){.target = n, .name = "insert", .attempts = n};
    int keys[MAX_KEYS];

    if (scenario == 7) {
        shuffled_keys(keys, sizes[SIZE_POINTS - 1], &seed);
        size_t begin = 0;
        for (size_t point = 0; point < SIZE_POINTS; ++point) {
            plan->phases[point] = (Phase){.name = "batch_insert", .target = sizes[point],
                                         .offset = begin, .attempts = sizes[point] - begin};
            for (size_t i = begin; i < sizes[point]; ++i) {
                plan->operations[i] = (Operation){keys[i], INSERT};
            }
            begin = sizes[point];
        }
    } else if (scenario <= 3) {
        if (scenario == 3) {
            shuffled_keys(keys, n, &seed);
        }
        for (size_t i = 0; i < n; ++i) {
            int key = scenario == 3 ? keys[i] : (int)(scenario == 1 ? i : n - 1 - i);
            plan->operations[i] = (Operation){key, INSERT};
        }
    } else {
        plan->setup_count = n;
        shuffled_keys(plan->setup, n, &seed);
        for (size_t i = 0; i < n; ++i) {
            apply_model(&plan->initial, (Operation){plan->setup[i], INSERT});
        }
        Phase *phase = &plan->phases[0];
        if (scenario == 4) {
            phase->name = "search";
            phase->attempts = 2 * SEARCH_ROUNDS * n;
            for (size_t round = 0; round < SEARCH_ROUNDS; ++round) {
                shuffled_keys(keys, n, &seed);
                for (size_t i = 0; i < n; ++i) {
                    size_t offset = 2 * (round * n + i);
                    plan->operations[offset] = (Operation){keys[i], SEARCH};
                    plan->operations[offset + 1] = (Operation){keys[i] + (int)n, SEARCH};
                }
            }
        } else if (scenario == 5) {
            phase->name = "remove";
            shuffled_keys(keys, n, &seed);
            for (size_t i = 0; i < n; ++i) {
                plan->operations[i] = (Operation){keys[i], REMOVE};
            }
        } else {
            const Kind order[] = {INSERT, SEARCH, REMOVE, SEARCH};
            phase->name = "mixed";
            phase->attempts = 4 * n;
            for (size_t i = 0; i < phase->attempts; ++i) {
                int key = (int)random_below(&seed, (uint32_t)(2 * n));
                plan->operations[i] = (Operation){key, order[i % 4]};
            }
        }
    }

    Model model = plan->initial;
    for (size_t p = 0; p < plan->phase_count; ++p) {
        Phase *phase = &plan->phases[p];
        for (size_t i = phase->offset; i < phase->offset + phase->attempts; ++i) {
            Operation operation = plan->operations[i];
            Outcome outcome = apply_model(&model, operation);
            plan->expected[i] = (unsigned char)outcome;
            ++phase->by_kind[operation.kind];
            phase->successes[operation.kind] += (size_t)(outcome == YES);
        }
        phase->final = model;
    }
}

typedef struct {
    const Model *model;
    int next;
    size_t visited;
    bool valid;
} OrderCheck;

static void check_key(int key, void *context)
{
    OrderCheck *check = context;
    while (check->next < DOMAIN && !check->model->present[check->next]) {
        ++check->next;
    }
    if (check->next == DOMAIN || key != check->next) {
        check->valid = false;
    } else {
        ++check->next;
    }
    ++check->visited;
}

static bool check_state(const TreeOps *ops, const void *tree, const Model *model)
{
    if (ops->validate != NULL && !ops->validate(tree)) {
        return false;
    }
    OrderCheck check = {.model = model, .valid = true};
    ops->visit(tree, check_key, &check);
    return check.valid && check.visited == model->count;
}

static Outcome apply_tree(const TreeOps *ops, void *tree, Operation operation)
{
    switch (operation.kind) {
    case INSERT:
        return ops->insert(tree, operation.key);
    case SEARCH:
        return ops->contains(tree, operation.key) ? YES : NO;
    case REMOVE:
        return ops->remove(tree, operation.key) ? YES : NO;
    default:
        return ALLOCATION_FAILED;
    }
}

static bool measure(const Clock *clock, const TreeOps *ops, void *tree, Plan *plan,
                    const Phase *phase, uint64_t *elapsed)
{
    uint64_t start, stop;
    if (!clock_now(clock, &start)) {
        return false;
    }
    for (size_t i = phase->offset; i < phase->offset + phase->attempts; ++i) {
        plan->observed[i] = (unsigned char)apply_tree(ops, tree, plan->operations[i]);
    }
    if (!clock_now(clock, &stop) || stop <= start) {
        return false;
    }
    *elapsed = stop - start;
    return memcmp(plan->observed + phase->offset, plan->expected + phase->offset,
                  phase->attempts) == 0;
}

static bool emit_row(unsigned scenario, const TreeOps *ops, size_t repetition,
                     uint32_t seed, size_t order, const Phase *phase, size_t initial_count,
                     size_t height_before, size_t height_after, uint64_t elapsed)
{
    size_t inserted = phase->successes[INSERT];
    size_t found = phase->successes[SEARCH];
    size_t removed = phase->successes[REMOVE];
    return printf("E%02u,%s,%zu,%zu,%" PRIu32 ",%s,%zu,%zu,%zu,"
                  "%zu,%zu,%zu,"  /* insert attempts, successes, duplicates */
                  "%zu,%zu,"      /* search attempts, successes */
                  "%zu,%zu,%zu,"  /* remove attempts, successes, misses */
                  "%zu,%zu,%zu,%zu,"
                  "%" PRIu64 ",ns,%.3f,ok\n",
                  scenario, ops->name, phase->target, repetition + 1, seed, phase->name,
                  order + 1, phase->attempts, inserted + found + removed,
                  phase->by_kind[INSERT], inserted, phase->by_kind[INSERT] - inserted,
                  phase->by_kind[SEARCH], found, phase->by_kind[REMOVE], removed,
                  phase->by_kind[REMOVE] - removed, initial_count, phase->final.count,
                  height_before, height_after, elapsed, (double)elapsed / phase->attempts) >= 0;
}

static bool run_tree(const Clock *clock, const TreeOps *ops, Plan *plan,
                     unsigned scenario, size_t repetition, uint32_t seed, size_t order)
{
    void *tree = ops->create();
    if (tree == NULL) {
        return false;
    }
    bool valid = true;
    for (size_t i = 0; i < plan->setup_count && valid; ++i) {
        valid = ops->insert(tree, plan->setup[i]) == YES;
    }
    valid = valid && check_state(ops, tree, &plan->initial);
    const Model *before = &plan->initial;
    for (size_t p = 0; p < plan->phase_count && valid; ++p) {
        const Phase *phase = &plan->phases[p];
        size_t height_before, height_after;
        uint64_t elapsed;
        valid = ops->height(tree, &height_before) &&
                measure(clock, ops, tree, plan, phase, &elapsed) &&
                check_state(ops, tree, &phase->final) &&
                ops->height(tree, &height_after) &&
                emit_row(scenario, ops, repetition, seed, order, phase, before->count,
                         height_before, height_after, elapsed);
        before = &phase->final;
    }
    ops->destroy(tree);
    return valid;
}

int main(int argc, char **argv)
{
    bool quick = argc == 2 && strcmp(argv[1], "--quick") == 0;
    if (argc != 1 && !quick) {
        fputs("Usage: tree_benchmark [--quick]\n", stderr);
        return EXIT_FAILURE;
    }
    const size_t official[SIZE_POINTS] = {100, 1000, 5000};
    const size_t reduced[SIZE_POINTS] = {20, 40, 80};
    const size_t *sizes = quick ? reduced : official;
    const uint32_t seeds[] = {17, 101, 2027, 65537, 104729};
    size_t repetitions = quick ? 1 : sizeof seeds / sizeof seeds[0];
    Clock clock;
    Plan *plan = malloc(sizeof *plan);
    if (plan == NULL || !clock_init(&clock)) {
        free(plan);
        fputs("Unable to allocate the plan or initialize the monotonic clock.\n", stderr);
        return EXIT_FAILURE;
    }
#ifdef _WIN32
    fprintf(stderr, "Clock: QueryPerformanceCounter, %" PRId64 " ticks/s.\n",
            (int64_t)clock.frequency.QuadPart);
#else
    fprintf(stderr, "Clock: CLOCK_MONOTONIC, nominal resolution %jd ns.\n",
            (intmax_t)clock.resolution.tv_sec * INTMAX_C(1000000000) +
            (intmax_t)clock.resolution.tv_nsec);
#endif
    puts("scenario,tree,target,repetition,seed,phase,order,attempts,effective,"
         "insert_attempts,inserted,duplicates,search_attempts,found,remove_attempts,"
         "removed,missing_removals,initial_count,final_count,initial_height,final_height,"
         "elapsed,unit,per_attempt,validation");

    bool valid = true;
    for (unsigned scenario = 1; scenario <= 7 && valid; ++scenario) {
        size_t runs = scenario == 7 ? 1 : SIZE_POINTS;
        for (size_t size = 0; size < runs && valid; ++size) {
            for (size_t rep = 0; rep < repetitions && valid; ++rep) {
                prepare_plan(plan, scenario, sizes, size, seeds[rep]);
                for (size_t order = 0; order < TREE_COUNT && valid; ++order) {
                    const TreeOps *ops = &trees[(order + rep + size + scenario - 1) % TREE_COUNT];
                    valid = run_tree(&clock, ops, plan, scenario, rep, seeds[rep], order);
                    if (!valid) {
                        fprintf(stderr, "E%02u %s target %zu repetition %zu failed "
                                "(allocation, clock, model, invariants or output).\n",
                                scenario, ops->name, plan->phases[0].target, rep + 1);
                    }
                }
            }
        }
    }
    free(plan);
    return valid && fflush(stdout) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
