import copy
import unittest

import extended as bench


class ExtendedTests(unittest.TestCase):
    def setUp(self):
        self.ref = bench.reference()
        self.data = copy.deepcopy(self.ref)

    def test_identity(self):
        self.assertEqual(bench.compare(self.data, self.ref)["failures"], [])

    def test_missing_elevator(self):
        self.data["up"] = self.data["neutral"]
        self.assertIn(
            "up static pitch shift", bench.compare(self.data, self.ref)["failures"]
        )

    def test_reversed_damping(self):
        for row in self.data["slip"]:
            row[4] *= -1
        errors = bench.compare(self.data, self.ref)["failures"]
        self.assertIn("slip CMn damping", errors)
        self.assertIn("Sideslip reflection", errors)

    def test_mixed_rate_outlier(self):
        self.data["large"][0][0] += 1
        self.assertIn(
            "large CL rate increments", bench.compare(self.data, self.ref)["failures"]
        )

    def test_phase_order(self):
        samples = [
            {
                "alpha": a,
                "CL_exp": l,
                "Cm_exp": m,
                "q_abs": 0.001,
                "loads": [[s, 0, 0, s, 0] for s in (-1, 0, 1)],
            }
            for a, l, m in bench.experiment()
        ]
        points = bench.diagnostics(samples)["points"]
        self.assertEqual([p["CL"] for p in points], [1, 1, -1, -1, -1, -1, 1, 1])


if __name__ == "__main__":
    unittest.main()
