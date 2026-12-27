"""Run independent, steady VLM benchmarks in fresh directories."""

import argparse
import csv
import hashlib
import itertools
import json
import math
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
AXES = "pqr"
LENGTH = (10, 1, 10)
SPEED = 34
STEP = 0.005
FIELDS = ("CL", "CFy", "CMl", "CMm", "CMn")
# MIT AVL 3.52 ST, stability axes = body axes at zero alpha and beta.
AVL = {
    "p": (0, -0.084798, -0.602995, 0, 0.033506),
    "q": (16.196755, 0, 0, -42.849473, 0),
    "r": (0, 0.463335, 0.064710, 0, -0.184942),
}


def run(folder, cmd, log):
    env = dict(os.environ, OMP_NUM_THREADS="2", PYTHONDONTWRITEBYTECODE="1")
    with (folder / log).open("w") as stream:
        subprocess.run(
            cmd,
            cwd=folder,
            stdout=stream,
            stderr=subprocess.STDOUT,
            check=True,
            timeout=360,
            env=env,
        )


def sweep(root, solver, label):
    physical = label == "physical"
    step = STEP / 2 if label == "half" else STEP
    folder = root / label
    folder.mkdir()
    for ext in ("vspaero", "vspgeom", "vkey", "csf"):
        shutil.copyfile(root / "rates" / ("rates." + ext), folder / ("rates." + ext))
    cmd = [solver, "-omp", "2", "-state-sweep"]
    for axis, length in zip(AXES, LENGTH):
        value = step * 2 * SPEED / length if physical else step
        cmd.extend(
            ["-state-" + axis + ("" if physical else "hat"), f"{-value},0,{value}"]
        )
    run(folder, cmd + ["rates"], "sweep.log")
    return read_grid(folder / "rates.state_sweep" / "part-000000.csv", step)


def read_grid(path, step):
    grid = {}
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            key = tuple(round(float(row[a + "_hat"]) / step) for a in AXES)
            expected = {
                "mach": 0.1,
                "alpha_deg": 0,
                "beta_deg": 0,
                "vinf_m_per_s": SPEED,
            }
            for axis, length, sign in zip(AXES, LENGTH, key):
                expected[axis + "_hat"] = sign * step
                expected[axis + "_rad_per_tunit"] = sign * step * 2 * SPEED / length
            for field, value in expected.items():
                if not math.isclose(
                    float(row[field]), value, abs_tol=1e-12, rel_tol=1e-12
                ):
                    raise ValueError(f"{path}: wrong {field} at {key}")
            loads = tuple(float(row[f]) for f in FIELDS)
            if key in grid or not all(map(math.isfinite, loads)):
                raise ValueError(f"{path}: duplicate or nonfinite row at {key}")
            grid[key] = loads
    if set(grid) != set(itertools.product((-1, 0, 1), repeat=3)):
        raise ValueError(f"{path}: incomplete grid")
    return grid


def gradient(grid, index, step):
    k = tuple(int(i == index) for i in range(3))
    return [(x - y) / (2 * step) for x, y in zip(grid[k], grid[tuple(-i for i in k)])]


def compare(grids):
    full, physical, half = grids
    delta = max(abs(a - b) for k in full for a, b in zip(full[k], physical[k]))
    symmetry = max(
        abs(a - sign * b)
        for p, q, r in full
        for a, b, sign in zip(full[p, q, r], full[-p, q, -r], (1, -1, -1, 1, -1))
    )
    baseline = full[0, 0, 0]
    coupling = max(
        abs(
            full[key][j]
            - baseline[j]
            - sum(
                full[tuple(v if k == i else 0 for k, v in enumerate(key))][j]
                - baseline[j]
                for i in range(3)
            )
        )
        for key in full
        for j in range(len(FIELDS))
    )
    results = {}
    for i, axis in enumerate(AXES):
        coarse = gradient(full, i, STEP)
        fine = gradient(half, i, STEP / 2)
        for f, x, y, ref in zip(FIELDS, coarse, fine, AVL[axis]):
            results[f + "_" + axis] = {
                "full": x,
                "half": y,
                "avl": ref,
                "step_delta": abs(x - y),
                "error": y - ref,
                "relative_error": abs(y / ref - 1) if ref else None,
            }
    return {
        "max_superposition_residual": coupling,
        "derivatives": results,
        "physical_max_delta": delta,
        "mirror_max_delta": symmetry,
    }


def hershey(folder):
    source = HERE.parents[1] / "examples/airfoil/Hershey_AR10_AVL.dat"
    raw = source.read_bytes().replace(b"\r\n", b"\n")
    if (
        hashlib.sha256(raw).hexdigest()
        != "ce889b4128592976e21c9ac7a4605dadfc11e9e782b472c72ed3ad6a5575c51a"
    ):
        raise ValueError("Unexpected Hershey AVL strip reference")
    strips = [
        line.split()
        for line in raw.decode().splitlines()
        if line.split() and line.split()[0].isdigit()
    ]
    reference = {float(row[1]): float(row[7]) for row in strips}
    lines = (folder / "rates.lod").read_text().splitlines()
    start = next(i for i, s in enumerate(lines) if "TrailVort" in s)
    fields = lines[start].split()
    actual = {}
    for line in lines[start + 1 :]:
        if not line.strip():
            break
        row = dict(zip(fields, line.split()))
        y = float(row["Yavg"])
        if y in actual:
            raise ValueError("Duplicate station")
        actual[y] = float(row["Cli"])
    if len(reference) != 20 or set(actual) != set(reference).union(
        -y for y in reference
    ):
        raise ValueError("Unexpected Hershey strip locations")
    delta = {y: actual[y] - reference[abs(y)] for y in actual}
    lines = (folder / "rates.polar").read_text().splitlines()
    header = next(i for i, s in enumerate(lines) if "CLtot" in s)
    polar = dict(zip(lines[header].split(), map(float, lines[header + 1].split())))
    if polar["AoA"] != 1 or polar["Mach"] != 0.1:
        raise ValueError("Wrong Hershey condition")
    # AVL CLsurf and CDisurf are half-wing contributions referenced to full area.
    return {
        "CL": polar["CLi"],
        "avl_CL": 2 * 0.04284,
        "CDi": polar["CDi"],
        "avl_CDi": 2 * 0.00012,
        "strip_deltas": delta,
        "max_strip_error": max(map(abs, delta.values())),
    }


def failures(stats):
    errors = []
    for metric, limit in [("physical_max_delta", 1e-10), ("mirror_max_delta", 1e-5)]:
        if not stats[metric] <= limit:
            errors.append(metric)
    for name, row in stats["derivatives"].items():
        ref = row["avl"]
        if abs(row["error"]) > max(1e-4, 0.10 * abs(ref)):
            errors.append(name + " vs AVL")
        if row["step_delta"] > max(1e-4, 0.01 * abs(ref)):
            errors.append(name + " step sensitivity")
    wing = stats["hershey"]
    for name in ("CL", "CDi"):
        if abs(wing[name] / wing["avl_" + name] - 1) > 0.10:
            errors.append("Hershey " + name)
    if wing["max_strip_error"] > 0.01:
        errors.append("Hershey strip lift")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("solver", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    root = args.output.resolve()
    solver = args.solver.resolve(strict=True)
    if (
        hashlib.sha256(
            (HERE / "rates.avl").read_bytes().replace(b"\r\n", b"\n")
        ).hexdigest()
        != "1c08518aa5d620fa83812e98d4b434711468a2e059afd8e4898bb164f9ea61d0"
    ):
        raise ValueError("Unexpected AVL geometry")
    root.mkdir(parents=True, exist_ok=False)
    for name in ("rates", "wing"):
        folder = root / name
        folder.mkdir()
        run(
            folder, [sys.executable, HERE / "geometry.py", solver, name], "geometry.log"
        )
    with ThreadPoolExecutor(3) as pool:
        stats = compare(
            list(
                pool.map(
                    lambda label: sweep(root, solver, label),
                    ("reduced", "physical", "half"),
                )
            )
        )
    stats["hershey"] = hershey(root / "wing")
    stats["failures"] = failures(stats)
    stats["solver_sha256"] = hashlib.sha256(solver.read_bytes()).hexdigest()
    data = json.dumps(stats, indent=2, allow_nan=False)
    (root / "report.json").write_text(data + "\n")
    print(data)
    if stats["failures"]:
        raise SystemExit("Independent comparison failed: " + str(stats["failures"]))


if __name__ == "__main__":
    main()
