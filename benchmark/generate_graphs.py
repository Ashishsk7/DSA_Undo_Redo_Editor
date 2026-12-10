"""
generate_graphs.py
--------------------------------------------------------------
Reads results/results.csv (written by the C++ benchmark) and draws:
  results/runtime_comparison.png   - measured running time
  results/memory_comparison.png    - measured history memory
  results/two_stack_diagram.png    - analytical diagram of the two stacks
                                      (a drawing, not a measurement)

Run from the project root:   python3 benchmark/generate_graphs.py
Needs matplotlib:            pip3 install matplotlib
"""
import csv
import os
import sys

try:
    import matplotlib
    matplotlib.use("Agg")           # draw to files, no window needed
    import matplotlib.pyplot as plt
    from matplotlib.patches import FancyBboxPatch, FancyArrowPatch
except ImportError:
    print("ERROR: matplotlib is not installed. Run:  pip3 install matplotlib")
    sys.exit(1)

CSV_PATH = "results/results.csv"
SNAP_COLOR = "#992251"      # maroon  (snapshot)
INV_COLOR = "#0E7C86"       # teal    (inverse operation)
INK = "#172033"
GRID = "#D9DFEA"


def load_rows():
    if not os.path.exists(CSV_PATH):
        print("ERROR: %s not found. Run ./benchmark.sh from the project root." % CSV_PATH)
        sys.exit(1)
    rows = []
    with open(CSV_PATH, newline="") as f:
        for r in csv.DictReader(f):
            rows.append({
                "mode": r["mode"],
                "size": int(r["doc_size"]),
                "edits": int(r["num_edits"]),
                "total_ms": float(r["total_ms"]),
                "undo_bytes": int(r["undo_stack_bytes"]),
            })
    return rows


def pick(rows, mode, **where):
    """Rows of one mode that match e.g. edits=100, sorted by size/edits."""
    chosen = [r for r in rows
              if r["mode"] == mode and all(r[k] == v for k, v in where.items())]
    return chosen


def style_axis(ax, title, xlabel, ylabel):
    ax.set_title(title, fontsize=11, color=INK, loc="left", fontweight="bold")
    ax.set_xlabel(xlabel, color=INK)
    ax.set_ylabel(ylabel, color=INK)
    ax.grid(True, which="both", color=GRID, linewidth=0.7)
    ax.tick_params(colors=INK)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color("#9AA5B8")


def two_line_panel(ax, rows, x_key, fixed, y_key, title, xlabel, ylabel):
    for mode, color, label, marker in (("snapshot", SNAP_COLOR, "Snapshot", "o"),
                                       ("inverse", INV_COLOR, "Inverse operation", "s")):
        data = sorted(pick(rows, mode, **fixed), key=lambda r: r[x_key])
        ax.plot([r[x_key] for r in data], [r[y_key] for r in data],
                color=color, marker=marker, linewidth=2, markersize=6, label=label)
    ax.set_xscale("log")
    ax.set_yscale("log")
    style_axis(ax, title, xlabel, ylabel)
    ax.legend(frameon=False)


def runtime_graph(rows):
    fig, axes = plt.subplots(1, 2, figsize=(11, 4.4))
    two_line_panel(axes[0], rows, "size", {"edits": 100}, "total_ms",
                   "Runtime vs document size (100 edits)",
                   "Document size (characters)", "Time for edit + undo-all + redo-all (ms)")
    two_line_panel(axes[1], rows, "edits", {"size": 100000}, "total_ms",
                   "Runtime vs number of edits (100,000 characters)",
                   "Number of edits", "Time for edit + undo-all + redo-all (ms)")
    fig.suptitle("Measured runtime: snapshot vs inverse-operation (median of 5 runs)",
                 color=INK, fontsize=12, y=1.02)
    fig.tight_layout()
    fig.savefig("results/runtime_comparison.png", dpi=170, bbox_inches="tight", facecolor="white")
    plt.close(fig)


def memory_graph(rows):
    fig, axes = plt.subplots(1, 2, figsize=(11, 4.4))
    two_line_panel(axes[0], rows, "size", {"edits": 100}, "undo_bytes",
                   "History memory vs document size (100 edits)",
                   "Document size (characters)", "Undo-stack memory (bytes)")
    two_line_panel(axes[1], rows, "edits", {"size": 100000}, "undo_bytes",
                   "History memory vs number of edits (100,000 characters)",
                   "Number of edits", "Undo-stack memory (bytes)")
    fig.suptitle("Measured auxiliary memory held by the undo stack after all edits",
                 color=INK, fontsize=12, y=1.02)
    fig.tight_layout()
    fig.savefig("results/memory_comparison.png", dpi=170, bbox_inches="tight", facecolor="white")
    plt.close(fig)


# ---------------------------------------------------------------
#  Analytical diagram: the two stacks and how data moves
# ---------------------------------------------------------------
def box(ax, x, y, w, h, text, face, edge, size=9, color=INK, weight="normal"):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.02,rounding_size=0.08",
                                facecolor=face, edgecolor=edge, linewidth=1.4))
    ax.text(x + w / 2, y + h / 2, text, ha="center", va="center",
            fontsize=size, color=color, fontweight=weight)


def arrow(ax, start, end, color, text=None, text_pos=None, rad=0.0):
    ax.add_patch(FancyArrowPatch(start, end, arrowstyle="-|>", mutation_scale=16,
                                 color=color, linewidth=1.8,
                                 connectionstyle="arc3,rad=%s" % rad))
    if text:
        ax.text(text_pos[0], text_pos[1], text, ha="center", va="center", fontsize=8.5,
                color=color, fontweight="bold",
                bbox=dict(facecolor="white", edgecolor="none", pad=1.5))


def stack_drawing(ax, x, title, color, items, caption):
    ax.text(x + 1.3, 6.55, title, ha="center", fontsize=11, color=color, fontweight="bold")
    ax.add_patch(FancyBboxPatch((x - 0.15, 1.35), 2.9, 4.95, boxstyle="round,pad=0.02,rounding_size=0.1",
                                facecolor="#F6F8FB", edgecolor="#9AA5B8", linewidth=1.2))
    top_y = 4.95
    for i, text in enumerate(items):
        y = top_y - i * 1.05
        box(ax, x, y, 2.6, 0.85, text, "white", color, size=8.2,
            weight="bold" if i == 0 else "normal")
    ax.text(x + 1.3, 6.05, "TOP of the stack", ha="center", fontsize=8.5, color=color, fontweight="bold")
    ax.text(x + 1.3, 1.0, caption, ha="center", va="center", fontsize=8.2, color=INK)


def stack_diagram():
    fig, ax = plt.subplots(figsize=(11, 6.6))
    ax.set_xlim(0, 11)
    ax.set_ylim(0, 7.3)
    ax.axis("off")

    stack_drawing(ax, 0.6, "UNDO stack", SNAP_COLOR,
                  ["newest entry", "older entry", "oldest entry"],
                  "Snapshot: a full copy of the text\nInverse: the operation that reverses the edit")
    stack_drawing(ax, 7.8, "REDO stack", INV_COLOR,
                  ["entry undone last", "entry undone before"],
                  "Snapshot: full copy of the text before undo\nInverse: the operation that repeats the edit")

    # edit box
    box(ax, 4.0, 6.2, 3.0, 0.8, "New EDIT (insert / delete / replace)", "#FFF4D6", "#C99A06", size=8.8, weight="bold")
    arrow(ax, (4.0, 6.55), (3.4, 6.2), SNAP_COLOR, "1. push", (3.65, 6.78))
    arrow(ax, (5.5, 6.2), (5.5, 5.55), "#B3261E")
    ax.text(5.5, 5.35, "2. CLEAR the redo stack", ha="center", fontsize=8.8, color="#B3261E", fontweight="bold")
    arrow(ax, (7.0, 6.55), (7.8, 5.95), "#B3261E", None)

    # undo arrow (undo -> redo)
    arrow(ax, (3.4, 4.2), (7.75, 4.2), INV_COLOR, "UNDO: pop from undo, push to redo", (5.6, 4.55))
    # redo arrow (redo -> undo)
    arrow(ax, (7.75, 3.1), (3.4, 3.1), SNAP_COLOR, "REDO: pop from redo, push to undo", (5.6, 2.75))

    ax.text(5.5, 1.75, "Both stacks are LIFO: the newest item is on top\nand is the first one removed.",
            ha="center", va="center", fontsize=9, color=INK,
            bbox=dict(boxstyle="round,pad=0.4", facecolor="#F6F8FB", edgecolor=GRID))
    ax.text(5.5, 0.35,
            "Analytical diagram (not a measurement). A new edit clears redo because the old redo entries\n"
            "describe a future that no longer follows from the current text.",
            ha="center", va="center", fontsize=8.3, color="#5B667A")
    fig.savefig("results/two_stack_diagram.png", dpi=170, bbox_inches="tight", facecolor="white")
    plt.close(fig)


def main():
    rows = load_rows()
    runtime_graph(rows)
    memory_graph(rows)
    stack_diagram()
    print("Saved results/runtime_comparison.png")
    print("Saved results/memory_comparison.png")
    print("Saved results/two_stack_diagram.png")


if __name__ == "__main__":
    main()
