"""Exercise the independent benchmark checks without solver binaries."""

import csv
import importlib.util
import itertools
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    "rate_bench", Path(__file__).with_name("run.py")
)
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


def linear_grid(step):
    return {
        key: tuple(
            step * sum(k * bench.AVL[a][j] for k, a in zip(key, "pqr"))
            for j in range(5)
        )
        for key in itertools.product((-1, 0, 1), repeat=3)
    }


class Rates(unittest.TestCase):
    def test_derivatives_and_swapped_axes(self):
        full = linear_grid(0.005)
        half = linear_grid(0.0025)
        for swap in (False, True):
            grids = [
                {k: g[k[::-1]] for k in g} if swap else g for g in (full, full, half)
            ]
            result = bench.compare(grids)
            result["hershey"] = {
                "CL": 0.08568,
                "avl_CL": 0.08568,
                "CDi": 0.00024,
                "avl_CDi": 0.00024,
                "max_strip_error": 0,
            }
            self.assertEqual(len(result["derivatives"]), 15)
            self.assertEqual(bool(bench.failures(result)), swap)

    def test_invalid_inputs(self):
        rows = []
        for (p, q, r), loads in linear_grid(0.005).items():
            rows.append(
                [
                    0.1,
                    0,
                    0,
                    34,
                    0.005 * p,
                    0.005 * q,
                    0.005 * r,
                    0.034 * p,
                    0.34 * q,
                    0.034 * r,
                    *loads,
                ]
            )
        fields = [
            "mach",
            "alpha_deg",
            "beta_deg",
            "vinf_m_per_s",
            "p_hat",
            "q_hat",
            "r_hat",
            "p_rad_per_tunit",
            "q_rad_per_tunit",
            "r_rad_per_tunit",
        ]
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "in.csv"

            def read(cases):
                with path.open("w", newline="") as f:
                    csv.writer(f).writerows([[*fields, *bench.FIELDS], *cases])
                return bench.read_grid(path, 0.005)

            self.assertEqual(len(read(rows)), 27)
            for invalid in [rows[:-1], rows + [rows[0]]]:
                with self.assertRaises(ValueError):
                    read(invalid)
            for column, value in [(8, -0.034), (10, float("nan"))]:
                corrupted = [row[:] for row in rows]
                corrupted[0][column] = value
                with self.assertRaises(ValueError):
                    read(corrupted)


if __name__ == "__main__":
    unittest.main()
