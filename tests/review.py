"""Recompute the published R2 measurements. Python 3.9+, standard library only."""
import csv
import json
from pathlib import Path
from statistics import median

DATA = Path(__file__).resolve().parents[1] / "data"
PAIRS = ("off_repeat", "off_medium", "medium_high", "off_high")
VERSIONS = ("310.6.0", "310.9.1")


def read(name):
    with (DATA / name).open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def require_series(rows, name, start, end):
    if [int(row[name]) for row in rows] != list(range(start, end + 1)):
        raise ValueError(f"missing, reordered or duplicated {name}")


def paired(rows):
    """Difference of medians for the recorded SR stage, not time per game frame."""
    require_series(rows, "frame", 121, 720)

    def ms(row, key):
        ticks, frequency = int(row[key]), int(row["frequency_hz"])
        if ticks < 0 or frequency <= 0:
            raise ValueError("invalid timestamp interval")
        return ticks * 1000 / frequency

    off, on = (median(ms(r, key) for r in rows)
               for key in ("off_sr_ticks", "on_sr_ticks"))
    different = sum(r["off_crc32"] != r["on_crc32"] for r in rows)
    return {"pairs": len(rows), "different_crc32": different,
            "off_ms": off, "on_ms": on, "delta_ms": round(on - off, 6)}


def pixels(rows, threshold=3):
    """Percentage of pixels with at least one RGB channel differing by threshold."""
    require_series(rows, "max_abs_rgb", 0, 255)
    if not 0 <= threshold <= 255:
        raise ValueError("threshold outside byte range")
    result = {}
    for label in PAIRS:
        bins = [int(row[label]) for row in rows]
        if min(bins) < 0 or sum(bins) != 960 * 450:
            raise ValueError("expected 432000 nonnegative observations per pair")
        result[label] = round(100 * sum(bins[threshold:]) / sum(bins), 3)
    return result


def stability(rows):
    """Keep the initial warmup in totals but separate it from steady windows."""
    if set(r["sr"] for r in rows) != set(VERSIONS):
        raise ValueError("unexpected SR series")
    result = {}
    for version in VERSIONS:
        group = [r for r in rows if r["sr"] == version]
        require_series(group, "index", 0, 78)
        steady = group[1:]
        result[version] = {
            "complete_windows": len(group),
            "presents": sum(int(r["presents"]) for r in group),
            "evaluations": sum(int(r["evals"]) for r in group),
            "steady_count_matches": sum(int(r["presents"]) == int(r["evals"]) for r in steady),
            "max_faults": max(int(r["faults"]) for r in group),
            "max_bypassed": max(int(r["bypassed"]) for r in group),
            "steady_local_mib": sorted(set(int(r["local_mib"]) for r in steady)),
        }
    return result


if __name__ == "__main__":
    print(json.dumps({
        "standalone_sr": paired(read("paired.csv")),
        "pixel_change_pct": pixels(read("pixel-differences.csv")),
        "standalone_windows": stability(read("windows.csv")),
    }, indent=2))
