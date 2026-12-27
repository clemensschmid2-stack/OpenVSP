"""Curved-flow benchmarks for NACA TN 1669 and TN 2483."""

import argparse
import hashlib
import json
import math
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import mean

from extended import setup
from run import HERE, run

# TN 1669 Fig. 2 and Table I. Wing, sweep, span, area, moment station
# (feet), Re/1000 and negative curvature magnitudes times 10000.
WINGS = [
    (1, 0, 2.21, 3.64, 0.41, 1580, 229, 486, 640),
    (2, 45, 2.20, 3.62, 0.96, 1560, 229, 485, 638),
    (3, 60, 2.21, 3.64, 1.36, 1560, 229, 485, 639),
    (4, 0, 3.08, 3.60, 0.30, 1100, 319, 677, 891),
    (5, 45, 3.05, 3.56, 1.05, 1100, 316, 670, 883),
    (6, 60, 3.05, 3.53, 1.60, 1080, 316, 670, 882),
    (7, 0, 4.26, 3.52, 0.21, 780, 442, 937, 1234),
    (8, 45, 4.26, 3.50, 1.26, 770, 442, 937, 1234),
    (9, 60, 4.28, 3.56, 2.06, 760, 444, 942, 1241),
]
# Fig. 11 first (CL, Cnr) and Fig. 13 low-lift dClr/dCL, by wing.
MEASURED = [
    (0.02, -0.030, 0.16),
    (0.03, -0.020, 0.35),
    (0.06, -0.020, 0.45),
    (0.05, -0.020, 0.26),
    (0.09, -0.010, 0.40),
    (0.08, -0.010, 0.55),
    (0.04, -0.010, 0.23),
    (0.09, -0.020, 0.48),
    (0.06, -0.015, 0.55),
]
# TN 2483 Fig. 8 curved flow. Alpha, W Cnr, W Clr, W+F Cnr,
# W+F+V Cnr and W+F+V+H Cnr. Approximate graph readings.
TAIL = [
    (0, -0.005, 0, -0.025, -0.14, -0.17),
    (2, -0.01, 0.025, -0.025, -0.14, -0.17),
    (4, -0.02, 0.06, -0.025, -0.145, -0.175),
    (8, -0.03, 0.135, -0.03, -0.15, -0.185),
]
AVL_SHA = "443520d255408491222a8df9060bd000f78da95a68845a2f6efdbc67e203f07a"


def models(fine):
    for i, s, b, area, x, reynolds, *k in WINGS:
        yield (
            f"wing{i}",
            {
                "b": b,
                "area": area,
                "x": x,
                "re": reynolds * 1000,
                "rates": [0] + [-v / 10000 for v in k],
                "angles": [0, 2, 4],
                "surfaces": [["Wing", 0, b / 2, area / b, s, False]],
                "fine": fine,
            },
        )
    b = 36.56 / 12
    area = b * b / 2.61
    x = 1.05
    # Figure 5. Idealized exposed surfaces, no fuselage.
    root = x + (21 - 8.09 / 2 - 6.24 / 4) / 12
    surfaces = [
        ["Wing", 0, b / 2, area / b, 45, False],
        ["Fin", root, 8.04 / 12, 6.24 / 12, 45, True],
        ["Tail", root, 8.09 / 12, 6.24 / 12, 45, False],
    ]
    for n, key in enumerate(["W", "WV", "WVH"], 1):
        yield (
            key,
            {
                "b": b,
                "area": area,
                "x": x,
                "re": 1070000,
                "rates": [0, -0.032, -0.067, -0.088],
                "angles": [t[0] for t in TAIL],
                "surfaces": surfaces[:n],
                "fine": fine,
            },
        )


def body_rates(alpha, k):
    a = math.radians(alpha)
    return (-k * math.sin(a), 0, k * math.cos(a))


def stability(alpha, cl, cn):
    a = math.radians(alpha)
    return cl * math.cos(a) + cn * math.sin(a), cn * math.cos(a) - cl * math.sin(a)


def states(m):
    return [(alpha, k) for alpha in m["angles"] for k in m["rates"]]


def candidate(folder, m, solver):
    (folder / "model.json").write_text(json.dumps(m))
    run(folder, [sys.executable, HERE / "geometry.py", solver, "naca"], "geometry.log")
    data = []
    for i, (alpha, k) in enumerate(states(m)):
        rate = body_rates(alpha, k)
        opts = {
            "AoA": alpha,
            "Beta": 0,
            "X_cg": m["x"],
            "ReCref": m["re"],
            "Mach": 0.13,
            "Sref": m["area"],
            "Bref": m["b"],
            "Cref": m["area"] / m["b"],
            "WakeIters": 6,
            "NumWakeNodes": 16,
        }
        row = setup(folder / str(i), folder, solver, opts, tuple((x,) for x in rate))[
            rate
        ]
        data.append([row[0], *stability(alpha, row[2], row[4])])
    return data


def avl(folder, m, exe):
    lines = [
        "NACA curved flow",
        "0.13",
        "0 0 0",
        f"{m['area']} {m['area'] / m['b']} {m['b']}",
        f"{m['x']} 0 0",
        "0",
    ]
    for name, x, span, c, sweep, vert in m["surfaces"]:
        tip = x + span * math.tan(math.radians(sweep))
        lines += ["SURFACE", name, "16 1 36 1" if m["fine"] else "12 1 24 1"]
        if not vert:
            lines += ["YDUPLICATE", "0"]
        lines += [
            "SECTION",
            f"{x} 0 0 {c} 0",
            "SECTION",
            f"{tip} {0 if vert else span} {span if vert else 0} {c} 0",
        ]
    (folder / "case.avl").write_text("\n".join(lines) + "\n")
    # Default OPER rates are stability-axis rates.
    cmd = ["load case.avl", "oper"]
    for i, (alpha, k) in enumerate(states(m)):
        cmd.extend([f"a a {alpha}", f"y y {k}", "x", "ft", f"{i}.txt"])
    subprocess.run(
        [exe],
        cwd=folder,
        input="\n".join(cmd + ["", "quit", ""]),
        text=True,
        stdout=subprocess.DEVNULL,
        timeout=180,
        check=True,
    )
    data = []
    for i, (alpha, k) in enumerate(states(m)):
        text = (folder / f"{i}.txt").read_text()

        def get(label, text=text):
            return float(
                re.search(r"\b" + re.escape(label) + r"\s*=\s*([-0-9.]+)", text)[1]
            )

        p, _, r = body_rates(alpha, k)
        for label, target in {
            "Alpha": alpha,
            "Beta": 0,
            "Mach": 0.13,
            "pb/2V": p,
            "rb/2V": r,
            "p'b/2V": 0,
            "r'b/2V": k,
            "qc/2V": 0,
            "Xref": m["x"],
        }.items():
            if abs(get(label) - target) > 1e-5:
                raise ValueError((label, target, get(label)))
        cl, cn = stability(alpha, get("Cltot"), get("Cntot"))
        if max(abs(cl - get("Cl'tot")), abs(cn - get("Cn'tot"))) > 2e-5:
            raise ValueError("Axis mismatch")
        data.append([get("CLtot"), get("Cl'tot"), get("Cn'tot")])
    return data


def solve(root, exe, fine, reference=False):
    root.mkdir(parents=True, exist_ok=False)

    def task(item):
        name, m = item
        folder = root / name
        folder.mkdir()
        return name, (avl if reference else candidate)(folder, m, exe)

    with ThreadPoolExecutor(3) as pool:
        result = dict(pool.map(task, models(fine)))
    (root / "loads.json").write_text(
        json.dumps(result, allow_nan=False, indent=1) + "\n"
    )
    return result


def slope(x, y):
    if len(x) != len(y) or len(set(x)) < 2:
        raise ValueError("Insufficient independent samples")
    xm, ym = mean(x), mean(y)
    return sum((a - xm) * (b - ym) for a, b in zip(x, y, strict=True)) / sum(
        (a - xm) ** 2 for a in x
    )


def derivatives(m, data):
    if len(data) != len(states(m)) or any(
        len(row) != 3 or not all(map(math.isfinite, row)) for row in data
    ):
        raise ValueError("Invalid load series")
    k = m["rates"]
    result = []
    for i in range(0, len(data), len(k)):
        block = data[i : i + len(k)]
        result.append((block[0][0], *[slope(k, [r[j] for r in block]) for j in (1, 2)]))
    return result


def metrics(data, fine):
    models_by_name = dict(models(fine))
    if data.keys() != models_by_name.keys():
        raise ValueError("Model list changed")
    d = {key: derivatives(m, data[key]) for key, m in models_by_name.items()}
    for i, (target, cn, roll) in enumerate(MEASURED, 1):
        key = f"wing{i}"
        lift, clr, cnr = zip(*d[key])
        if not lift[0] <= target <= lift[-1] or not lift[0] < lift[1] < lift[2]:
            raise ValueError((key, lift, target))
        j = 0 if target <= lift[1] else 1
        value = cnr[j] + (target - lift[j]) * (cnr[j + 1] - cnr[j]) / (
            lift[j + 1] - lift[j]
        )
        yield "1669 Cnr", key, cn, value
        yield "1669 dClr/dCL", key, roll, slope(lift, clr)
    for i, (alpha, cn, cl, wf, wfv, wfvh) in enumerate(TAIL):
        key = f"{alpha} deg"
        yield "2483 W Cnr", key, cn, d["W"][i][2]
        yield "2483 W Clr", key, cl, d["W"][i][1]
        yield "2483 fin proxy", key, wfv - wf, d["WV"][i][2] - d["W"][i][2]
        yield "2483 tail proxy", key, wfvh - wfv, d["WVH"][i][2] - d["WV"][i][2]


def report(loads, refs):
    series = [
        metrics(data, fine)
        for fine in (False, True)
        for data in (loads[int(fine)], refs[int(fine)])
    ]
    results = []
    for row in zip(*series, strict=True):
        name, point, obs = row[0][:3]
        if any(s[:3] != row[0][:3] for s in row):
            raise ValueError("Misaligned cases")
        v, a, vf, af = [s[-1] for s in row]
        results.append(
            {
                "metric": name,
                "point": point,
                "experiment": obs,
                "vsp": v,
                "avl": a,
                "vsp_fine": vf,
                "avl_fine": af,
                "vsp_error": vf - obs,
                "avl_error": af - obs,
                "vsp_change": vf - v,
                "avl_change": af - a,
            }
        )
    summary = {}
    for name in sorted({r["metric"] for r in results}):
        rows = [r for r in results if r["metric"] == name]
        summary[name] = {
            key: mean(abs(r[key]) for r in rows)
            for key in ("vsp_error", "avl_error", "vsp_change", "avl_change")
        }
    return {"mean_absolute": summary, "comparisons": results}


def cache_text(refs):
    # Bind every saved row to the model, rate and angle ordering.
    obj = [
        {"models": dict(models(fine)), "loads": data}
        for fine, data in zip((False, True), refs, strict=True)
    ]
    return json.dumps(obj, allow_nan=False, sort_keys=True, indent=1) + "\n"


def cached():
    raw = (HERE / "naca_avl.json").read_text()
    if (
        hashlib.sha256(raw.encode()).hexdigest()
        != "a7835b2c32c9948fbc2dfb90c6e1b0003e82c1460f0dfef3d61ef5aafaef833e"
    ):
        raise ValueError("Unexpected AVL cache")
    refs = [item["loads"] for item in json.loads(raw)]
    if raw != cache_text(refs):
        raise ValueError("AVL inputs have changed")
    return refs


def save_report(root, solver, loads):
    results = report(loads, cached())
    results["solver_sha256"] = hashlib.sha256(solver.read_bytes()).hexdigest()
    results["status"] = (
        "Diagnostic only. Graph estimates. Tail increments omit the body in both models."
    )
    (root / "report.json").write_text(
        json.dumps(results, indent=2, allow_nan=False) + "\n"
    )
    print(json.dumps(results["mean_absolute"], indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument(
        "--generate-avl",
        action="store_true",
        help="Maintainers only: use MIT AVL 3.52 instead of VSPAERO",
    )
    args = parser.parse_args()
    exe = args.executable.resolve(strict=True)
    root = args.output.resolve()
    if args.generate_avl:
        if hashlib.sha256(exe.read_bytes()).hexdigest() != AVL_SHA:
            raise ValueError("Expected MIT AVL 3.52 Windows")
    else:
        cached()
    root.mkdir(exist_ok=False, parents=True)
    loads = [
        solve(root / name, exe, fine, args.generate_avl)
        for fine, name in ((False, "base"), (True, "fine"))
    ]
    if args.generate_avl:
        (root / "naca_avl.json").write_text(cache_text(loads), newline="\n")
    else:
        save_report(root, exe, loads)


if __name__ == "__main__":
    main()
