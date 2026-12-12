"""Render the increasing-insertion figures from the official summary CSV."""

import csv
import math
from pathlib import Path


ROOT = Path(__file__).resolve().parent
SIZES = (100, 1000, 5000)
SERIES = (
    ("bst", "BST", "#1d4ed8", ""),
    ("avl", "AVL", "#b45309", "7 4"),
    ("red_black", "Red-black", "#087b64", "2 4"),
)


def render(filename, title, label, column, rows):
    left, top, right, bottom = 110, 90, 742, 360
    values = {(tree, n): float(rows[tree, n][column])
              for tree, *_ in SERIES for n in SIZES}
    low = math.floor(math.log10(min(values.values())))
    high = max(low + 1, math.ceil(math.log10(max(values.values()))))
    xs = {n: left + 38 + i * (right - left - 76) / (len(SIZES) - 1)
          for i, n in enumerate(SIZES)}

    def y(value):
        return bottom - (math.log10(value) - low) * (bottom - top) / (high - low)

    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 780 465" role="img" aria-labelledby="title desc">',
        f'<title id="title">{title}</title>',
        '<desc id="desc">BST, AVL and red-black tree at 100, 1,000 and 5,000 keys. '
        'The vertical axis is logarithmic.</desc>',
        '<rect width="780" height="465" fill="#ffffff"/>',
        '<g font-family="system-ui, sans-serif" fill="#172334" font-size="14">',
        f'<text x="52" y="41" font-size="22" font-weight="700">{title}</text>',
        f'<text x="52" y="66" fill="#425570">{label} (log scale)</text>',
    ]
    for exponent in range(low, high + 1):
        tick = 10 ** exponent
        line_y = y(tick)
        parts.extend([
            f'<path d="M{left} {line_y:.2f}H{right}" stroke="#dce3ec"/>',
            f'<text x="{left - 12}" y="{line_y + 5:.2f}" text-anchor="end">{tick:,g}</text>',
        ])
    parts.append(f'<path d="M{left} {top}V{bottom}H{right}" fill="none" stroke="#64748b"/>')
    for n, x in xs.items():
        parts.append(f'<text x="{x:.2f}" y="384" text-anchor="middle">{n:,}</text>')
    parts.append('<text x="426" y="406" text-anchor="middle">Keys inserted</text>')
    for i, (tree, name, color, dash) in enumerate(SERIES):
        points = [(xs[n], y(values[tree, n])) for n in SIZES]
        coordinates = " ".join(f"{x:.2f},{v:.2f}" for x, v in points)
        stroke = f'stroke="{color}" stroke-width="3"'
        if dash:
            stroke += f' stroke-dasharray="{dash}"'
        parts.append(f'<polyline points="{coordinates}" fill="none" {stroke}/>')
        for n, (x, v) in zip(SIZES, points):
            value = values[tree, n]
            parts.append(f'<circle cx="{x:.2f}" cy="{v:.2f}" r="4" fill="{color}">'
                         f'<title>{name}, {n:,} keys: {value:,.3f}</title></circle>')
        legend = 225 + i * 123
        parts.extend([
            f'<path d="M{legend} 436h28" {stroke}/>',
            f'<text x="{legend + 36}" y="441">{name}</text>',
        ])
    parts.extend(["</g>", "</svg>", ""])
    (ROOT / "figures" / filename).write_text("\n".join(parts), encoding="utf-8", newline="\n")


def main():
    with (ROOT / "results" / "summary.csv").open(encoding="utf-8", newline="") as csv_file:
        rows = {(row["tree"], int(row["target"])): row for row in csv.DictReader(csv_file)
                if row["scenario"] == "E01" and row["phase"] == "insert"}
    (ROOT / "figures").mkdir(exist_ok=True)
    render("ascending-height.svg", "Final height after increasing insertions",
           "Height in nodes", "final_height_median", rows)
    render("ascending-time.svg", "Insertion time for increasing keys",
           "Median ns per attempt", "median_ns_per_attempt", rows)


if __name__ == "__main__":
    main()
