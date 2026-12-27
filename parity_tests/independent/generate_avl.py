"""Explicit maintainer utility. Generate AVL reference data outside the repository."""

import argparse
import hashlib
import json
import math
import re
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from extended import CASES, HERE, POINTS


def reference(exe, name, folder):
    geom, alpha, beta, cg, elevator = CASES[name]
    model = (HERE / "rates.avl").read_text().replace("0.25 0 0", f"{cg} 0 0")
    if geom == "swept":
        x = 5 * math.tan(math.radians(20))
        model = model.replace(
            "0 0 0 1 0\nSECTION\n0 5 0 1 0", f"0 0 0 1.4 0\nSECTION\n{x} 5 0 0.6 0"
        )
    if geom == "control":
        model = model.replace(
            "0.4 0.8 0\n", "0.4 0.8 0\nCONTROL\nElevator 1.0 0.75 0 0 0 1\n"
        )
    (folder / "case.avl").write_text(model)
    commands = ["load case.avl", "oper", "o", "r", "", f"a a {alpha}", f"b b {beta}"]
    if geom == "control":
        commands.append(f"d1 d1 {elevator}")
    for i, (p, q, r) in enumerate(POINTS):
        commands += [f"r r {p}", f"p p {q}", f"y y {r}", "x", "ft", f"{i}.txt"]
    subprocess.run(
        [exe],
        cwd=folder,
        input="\n".join(commands + ["", "quit", ""]),
        text=True,
        check=True,
        stdout=subprocess.DEVNULL,
        timeout=90,
    )
    rows = []
    for i, (p, q, r) in enumerate(POINTS):
        report = (folder / f"{i}.txt").read_text()

        def get(label, report=report):
            m = re.search(r"\b" + re.escape(label) + r"\s*=\s*([-0-9.]+)", report)
            if not m:
                raise ValueError((name, label, report[-350:]))
            return float(m[1])

        for key, val in {
            "Alpha": alpha,
            "Beta": beta,
            "pb/2V": p,
            "qc/2V": q,
            "rb/2V": r,
            "Xref": cg,
            "Mach": 0.1,
        }.items():
            if abs(get(key) - val) > 1e-6:
                raise ValueError((key, val, get(key)))
        if geom == "control" and get("Elevator") != elevator:
            raise ValueError("Deflection")
        rows.append([get(f + "tot") for f in ("CL", "CY", "Cl", "Cm", "Cn")])
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("avl", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    exe = args.avl.resolve(strict=True)
    if (
        hashlib.sha256(exe.read_bytes()).hexdigest()
        != "443520d255408491222a8df9060bd000f78da95a68845a2f6efdbc67e203f07a"
    ):
        raise ValueError("Expected MIT AVL 3.52 Windows reference")
    results = {}
    for name in CASES:
        with TemporaryDirectory() as work:
            results[name] = reference(exe, name, Path(work))
    with args.output.open("x", encoding="ascii", newline="\n") as f:
        f.write(
            "{\n"
            + ",\n".join(
                f'  "{k}": ' + json.dumps(v, allow_nan=False)
                for k, v in results.items()
            )
            + "\n}\n"
        )
