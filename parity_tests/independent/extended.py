"""Independent finite-rate comparisons. All angles and deflections in degrees."""

import argparse
import csv
import hashlib
import itertools
import json
import math
import re
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from run import HERE, run

# name: geometry, alpha, beta, x/c rotation origin, elevator
CASES = {
    "large": ("rates", 0, 0, 0.25, 0),
    "incidence": ("rates", 5, 0, 0.25, 0),
    "slip": ("rates", 5, 3, 0.25, 0),
    "mirror": ("rates", 5, -3, 0.25, 0),
    "aft": ("rates", 5, 3, 0.60, 0),
    "taper": ("swept", 5, 3, 0.25, 0),
    "up": ("control", 5, 3, 0.25, -5),
    "down": ("control", 5, 3, 0.25, 5),
    "neutral": ("control", 5, 3, 0.25, 0),
}
RATES = ((-0.03, 0, 0.03), (-0.01, 0, 0.01), (-0.03, 0, 0.03))
FIELDS = ("CL", "CFy", "CMl", "CMm", "CMn")
POINTS = list(itertools.product(*RATES))


def setup(folder, template, solver, settings, axes, elevator=None):
    folder.mkdir()
    for ext in ("vkey", "vspgeom", "csf"):
        shutil.copyfile(template / ("rates." + ext), folder / ("rates." + ext))
    for path in template.glob("rates.*tag*"):
        shutil.copyfile(path, folder / path.name)
    text = (template / "rates.vspaero").read_text()
    if elevator is not None:
        # Mirrored hinge axes require opposite gains for symmetric pitch.
        text, n = re.subn(
            r"(?m)^(Tail_Surf0_SS_CONT_0,Tail_Surf1_SS_CONT_0\n)1, 1 *$",
            r"\g<1>1, -1",
            text,
        )
        if n != 1:
            raise ValueError("Unexpected tail group")
    for key, value in settings.items():
        text, count = re.subn(
            r"^" + key + r" = .*$", f"{key} = {value}", text, flags=re.MULTILINE
        )
        if count != 1:
            raise ValueError(key)
    (folder / "rates.vspaero").write_text(text)
    cmd = [solver, "-omp", "2", "-state-sweep"]
    for axis, values in zip("pqr", axes):
        cmd.extend(["-state-" + axis + "hat", ",".join(map(str, values))])
    if elevator is not None:
        cmd.extend(["-state-control", "1", str(elevator)])
    run(folder, cmd + ["rates"], "solver.log")
    with (folder / "rates.state_sweep/part-000000.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    data = {}
    for row in rows:
        key = tuple(float(row[i + "_hat"]) for i in "pqr")
        if key in data:
            raise ValueError("Duplicate rates")
        if elevator is not None and [
            float(v) for k, v in row.items() if k.endswith("_deflection_deg")
        ] != [elevator]:
            raise ValueError("Wrong elevator state")
        expected = {
            "alpha_deg": settings["AoA"],
            "beta_deg": settings["Beta"],
            "mach": settings.get("Mach", 0.1),
            "reynolds": settings.get("ReCref", 1e7),
        }
        if any(
            not math.isclose(float(row[k]), v, abs_tol=1e-10)
            for k, v in expected.items()
        ):
            raise ValueError("Unexpected flight condition")
        data[key] = [float(row[f]) for f in FIELDS]
        if not all(map(math.isfinite, data[key])):
            raise ValueError("Nonfinite coefficient")
    if set(data) != set(itertools.product(*axes)):
        raise ValueError("Incomplete rate grid")
    return data


def simulate(root, solver, name):
    geom, alpha, beta, cg, elevator = CASES[name]
    return setup(
        root / name,
        root / ("geom-" + geom),
        solver,
        {"AoA": alpha, "Beta": beta, "X_cg": cg},
        RATES,
        elevator if geom == "control" else None,
    )


def experiment():
    raw = (HERE / "alphaclcm_exp.dat").read_bytes().replace(b"\r\n", b"\n")
    if (
        hashlib.sha256(raw).hexdigest()
        != "c21467ce23a9736adcacc947fa17f0c4164d203f01f2f95840aadc83c7ac2432"
    ):
        raise ValueError("Unexpected NASA experimental data")
    return [
        tuple(map(float, s.split())) for s in raw.decode().splitlines()[1:] if s.strip()
    ]


def pitch(root, solver, index):
    alpha, cl, cm = experiment()[index]
    magnitude = 0.081 * math.radians(math.sqrt(2.44**2 - (alpha - 4.86) ** 2))
    folder = root / f"pitch-{index}"
    rows = setup(
        folder,
        root / "geom-pitching",
        solver,
        {
            "Mach": 0.6,
            "AoA": alpha,
            "Beta": 0,
            "X_cg": 0.25,
            "ReCref": 4800000,
            "Vinf": 204,
        },
        ((0,), (-magnitude, 0, magnitude), (0,)),
    )
    return {
        "alpha": alpha,
        "CL_exp": cl,
        "Cm_exp": cm,
        "q_abs": magnitude,
        "loads": [rows[k] for k in sorted(rows)],
    }


def generate(solver, root):
    root.mkdir(parents=True, exist_ok=False)

    def geometry(mode):
        folder = root / ("geom-" + mode)
        folder.mkdir()
        run(
            folder, [sys.executable, HERE / "geometry.py", solver, mode], "geometry.log"
        )

    with ThreadPoolExecutor(3) as pool:
        list(pool.map(geometry, ["control", "rates", "swept", "pitching"]))
        futures = [pool.submit(simulate, root, solver, name) for name in CASES]
        tests = [pool.submit(pitch, root, solver, i) for i in range(len(experiment()))]
        result = {
            name: [f.result()[k] for k in POINTS] for name, f in zip(CASES, futures)
        }
        result["pitch"] = [f.result() for f in tests]
    (root / "loads.json").write_text(json.dumps(result, allow_nan=False))
    return result


def reference():
    raw = (HERE / "avl_extended.json").read_bytes().replace(b"\r\n", b"\n")
    if (
        hashlib.sha256(raw).hexdigest()
        != "23c7874dd98b27b889394ef86e6ebfe91df9a3e8435eda6dfe7521f0389cb512"
    ):
        raise ValueError("Unexpected AVL data")
    return json.loads(raw)


def compare(data, ref):
    zero = POINTS.index((0, 0, 0))
    metrics = {}
    failures = []
    for name in CASES:
        case = metrics[name] = {}
        for j, field in enumerate(FIELDS):
            a, b = ([row[j] for row in grid[name]] for grid in (data, ref))
            errors = [
                abs((x - a[zero]) - (y - b[zero])) for x, y in zip(a, b, strict=True)
            ]
            peak = max(abs(y - b[zero]) for y in b)
            worst = max(errors)
            case[field] = {
                "static_bias": a[zero] - b[zero],
                "max_increment_error": worst,
                "peak_fraction": worst / peak,
                "worst_rates": POINTS[errors.index(worst)],
            }
            if worst > 0.3 * peak:
                failures.append(f"{name} {field} rate increments")
            if j >= 2:
                axis = j - 2
                step = RATES[axis][-1]
                hi, lo = [
                    POINTS.index(
                        tuple(sign * step if i == axis else 0 for i in range(3))
                    )
                    for sign in (1, -1)
                ]
                slopes = [(v[hi] - v[lo]) / (2 * step) for v in (a, b)]
                case[field].update(slope=slopes[0], avl_slope=slopes[1])
                if abs(slopes[0] - slopes[1]) > 0.25 * abs(slopes[1]):
                    failures.append(f"{name} {field} damping")
    for name in ("aft", "up", "down"):
        base = "slip" if name == "aft" else "neutral"
        shifts = [grid[name][zero][3] - grid[base][zero][3] for grid in (data, ref)]
        metrics[name]["CMm"].update(static_shift=shifts[0], avl_shift=shifts[1])
        if abs(shifts[0] - shifts[1]) > 0.3 * abs(shifts[1]):
            failures.append(f"{name} static pitch shift")
    mirror = max(
        abs(data["slip"][i][j] - sign * data["mirror"][POINTS.index((-p, q, -r))][j])
        for i, (p, q, r) in enumerate(POINTS)
        for j, sign in enumerate((1, -1, -1, 1, -1))
    )
    if mirror > 0.001:
        failures.append("Sideslip reflection")
    return {"cases": metrics, "mirror_error": mirror, "failures": failures}


def diagnostics(samples):
    points = []
    for direction, s in zip((1, 1, -1, -1, -1, -1, 1, 1), samples, strict=True):
        points.append(
            {
                "alpha": s["alpha"],
                "q_hat": direction * s["q_abs"],
                "CL_exp": s["CL_exp"],
                "Cm_exp": s["Cm_exp"],
                "CL": s["loads"][1 + direction][0],
                "Cm": s["loads"][1 + direction][3],
                "CL_static": s["loads"][1][0],
                "Cm_static": s["loads"][1][3],
            }
        )
    rms = {
        key + suffix: math.sqrt(
            sum((p[key + suffix] - p[key + "_exp"]) ** 2 for p in points) / len(points)
        )
        for key in ("CL", "Cm")
        for suffix in ("", "_static")
    }
    return {"points": points, "rms": rms}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("solver", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    solver = args.solver.resolve(strict=True)
    ref = reference()
    data = generate(solver, args.output.resolve())
    report = compare(data, ref)
    report["pitch_diagnostic"] = diagnostics(data["pitch"])
    report["solver_sha256"] = hashlib.sha256(solver.read_bytes()).hexdigest()
    (args.output / "report.json").write_text(
        json.dumps(report, indent=2, allow_nan=False) + "\n"
    )
    print("Pitch RMS", report["pitch_diagnostic"]["rms"])
    if report["failures"]:
        raise SystemExit(report["failures"])
    print("All extended numerical screens passed")


if __name__ == "__main__":
    main()
