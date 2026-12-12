"""Validate complete benchmark runs and summarize independent repetitions."""

import argparse
import csv
import io
import math
import statistics
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path


TREES = ("bst", "avl", "red_black")
SCENARIOS = {
    "E01": "insert",
    "E02": "insert",
    "E03": "insert",
    "E04": "search",
    "E05": "remove",
    "E06": "mixed",
    "E07": "batch_insert",
}
SEEDS = (17, 101, 2027, 65537, 104729)
SIZES = (100, 1000, 5000)
QUICK_SIZES = (20, 40, 80)
COUNTS = (
    "attempts", "effective", "insert_attempts", "inserted", "duplicates",
    "search_attempts", "found", "remove_attempts", "removed", "missing_removals",
    "initial_count", "final_count",
)
RAW_FIELDS = (
    "scenario", "tree", "target", "repetition", "seed", "phase", "order",
    *COUNTS, "initial_height", "final_height", "elapsed", "unit", "per_attempt",
    "validation",
)
RESULTS = Path(__file__).resolve().parent / "results"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def workloads(scenario, target, previous):
    """Expected insertion/search/removal attempts and initial count."""
    if scenario == "E07":
        return target - previous, 0, 0, previous
    if scenario in ("E01", "E02", "E03"):
        return target, 0, 0, 0
    if scenario == "E04":
        return 0, 16 * target, 0, target
    if scenario == "E05":
        return 0, 0, target, target
    return target, 2 * target, target, target


def validate(raw, sizes, seeds):
    reader = csv.DictReader(io.StringIO(raw))
    require(tuple(reader.fieldnames or ()) == RAW_FIELDS, "Unexpected raw CSV header")
    indexed = {}
    for row in reader:
        require(None not in row and all(value is not None for value in row.values()),
                f"Malformed CSV row at line {reader.line_num}")
        key = (row["scenario"], int(row["target"]), int(row["repetition"]), row["tree"])
        require(key not in indexed, f"Duplicate row {key}")
        indexed[key] = row

    expected_count = len(SCENARIOS) * len(TREES) * len(sizes) * len(seeds)
    require(len(indexed) == expected_count,
            f"Expected {expected_count} raw rows, got {len(indexed)}")
    groups = defaultdict(list)
    for scenario, phase in SCENARIOS.items():
        for size_index, target in enumerate(sizes):
            previous = sizes[size_index - 1] if size_index else 0
            expected = workloads(scenario, target, previous)
            for rep, seed in enumerate(seeds, 1):
                reference = None
                for tree_index, tree in enumerate(TREES):
                    key = (scenario, target, rep, tree)
                    require(key in indexed, f"Missing row {key}")
                    row = indexed[key]
                    order_offset = rep - 1 + int(scenario[1:]) - 1
                    if scenario != "E07":
                        order_offset += size_index
                    require(int(row["order"]) == (tree_index - order_offset) % len(TREES) + 1,
                            f"Unexpected execution order in {key}")
                    require(row["phase"] == phase and int(row["seed"]) == seed and
                            row["unit"] == "ns" and row["validation"] == "ok",
                            f"Inconsistent metadata in {key}")
                    counts = tuple(int(row[name]) for name in COUNTS)
                    (attempts, effective, inserts, inserted, duplicates, searches, found,
                     removals, removed, missing, initial, final) = counts
                    require((inserts, searches, removals, initial) == expected,
                            f"Unexpected workload in {key}")
                    require(min(counts) >= 0 and attempts == inserts + searches + removals and
                            effective == inserted + found + removed and found <= searches and
                            inserted + duplicates == inserts and removed + missing == removals and
                            final == initial + inserted - removed,
                            f"Inconsistent counts in {key}")
                    if scenario in ("E01", "E02", "E03", "E07"):
                        require(inserted == inserts, f"Unexpected duplicate in {key}")
                    elif scenario == "E04":
                        require(2 * found == searches, f"Unbalanced search outcomes in {key}")
                    elif scenario == "E05":
                        require(removed == removals, f"Unexpected missing removal in {key}")
                    require(reference is None or counts == reference, f"Tree results differ in {key}")
                    reference = counts

                    height_before, height_after = (int(row[name]) for name in
                                                    ("initial_height", "final_height"))
                    require((0 < height_before <= initial if initial else height_before == 0) and
                            (0 < height_after <= final if final else height_after == 0),
                            f"Invalid structural height in {key}")
                    if scenario in ("E01", "E02") and tree == "bst":
                        require(height_after == target, f"Unexpected ordered ABB height in {key}")
                    if scenario == "E07" and previous:
                        prior = indexed[(scenario, previous, rep, tree)]
                        require(height_before == int(prior["final_height"]),
                                f"Discontinuous accumulated tree in {key}")
                    elapsed = int(row["elapsed"])
                    require(elapsed > 0 and math.isclose(float(row["per_attempt"]),
                                                        elapsed / attempts, rel_tol=0,
                                                        abs_tol=0.00050001),
                            f"Invalid timing in {key}")
                    groups[(scenario, phase, target, tree)].append(
                        (elapsed / attempts, height_before, height_after))
    return groups


def summarize(groups):
    result = io.StringIO()
    writer = csv.writer(result, lineterminator="\n")
    writer.writerow(("scenario", "phase", "target", "tree", "repetitions",
                     "median_ns_per_attempt", "min_ns_per_attempt", "max_ns_per_attempt",
                     "mad_ns_per_attempt", "initial_height_min", "initial_height_median",
                     "initial_height_max", "final_height_min", "final_height_median",
                     "final_height_max"))
    for key, observations in sorted(groups.items()):
        times, initial, final = zip(*observations)
        median = statistics.median(times)
        mad = statistics.median(abs(value - median) for value in times)
        writer.writerow((*key, len(times), *(f"{v:.3f}" for v in
                        (median, min(times), max(times), mad)),
                        min(initial), statistics.median(initial), max(initial),
                        min(final), statistics.median(final), max(final)))
    return result.getvalue()


def publish(raw, summary):
    RESULTS.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=RESULTS) as temporary:
        for name, content in (("raw.csv", raw), ("summary.csv", summary)):
            (Path(temporary) / name).write_text(content, encoding="utf-8", newline="\n")
        for name in ("raw.csv", "summary.csv"):
            (Path(temporary) / name).replace(RESULTS / name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--run", type=Path, metavar="EXECUTABLE")
    modes.add_argument("--quick", type=Path, metavar="EXECUTABLE")
    modes.add_argument("--check", type=Path, nargs=2, metavar=("RAW", "SUMMARY"))
    args = parser.parse_args()

    if args.check:
        raw = args.check[0].read_text(encoding="utf-8")
    else:
        executable = args.quick or args.run
        command = [str(executable.resolve())]
        if args.quick:
            command.append("--quick")
        raw = subprocess.run(command, check=True, capture_output=False,
                             stdout=subprocess.PIPE, text=True, encoding="utf-8").stdout

    groups = validate(raw, QUICK_SIZES if args.quick else SIZES,
                      SEEDS[:1] if args.quick else SEEDS)
    summary = summarize(groups)
    if args.run:
        publish(raw, summary)
    if args.check:
        require(summary == args.check[1].read_text(encoding="utf-8"),
                "Stored aggregate differs from the validated raw records")
    print(f"{sum(map(len, groups.values()))} validated records, {len(groups)} groups.")


if __name__ == "__main__":
    main()
