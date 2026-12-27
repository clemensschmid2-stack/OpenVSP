import math
import unittest

import naca as n


class Checks(unittest.TestCase):
    def test_axes(self):
        p, q, r = n.body_rates(30, -0.08)
        self.assertAlmostEqual(p, 0.04)
        self.assertEqual(q, 0)
        self.assertAlmostEqual(r, -0.04 * math.sqrt(3))
        cl, cn = n.stability(30, p, r)
        self.assertAlmostEqual(cl, 0)
        self.assertAlmostEqual(cn, -0.08)

    def test_fit_with_offset(self):
        self.assertAlmostEqual(n.slope([0, -0.03, -0.08], [0.3, 0.306, 0.316]), -0.2)

    def test_bad_loads(self):
        m = dict(n.models(False))["W"]
        for data in ([[0] * 3] * 15, [[math.nan] * 3] * 16):
            with self.assertRaises(ValueError):
                n.derivatives(m, data)

    def test_cache(self):
        refs = n.cached()
        rows = n.report(refs, refs)["comparisons"]
        self.assertEqual(len(rows), 34)
        self.assertTrue(all(row["vsp"] == row["avl"] for row in rows))

    def test_tail_increment(self):
        loads = n.cached()[0]
        for name, cn in [("WV", -0.1), ("WVH", -0.15)]:
            m = dict(n.models(False))[name]
            loads[name] = [[0, 0, k * cn] for _, k in n.states(m)]
        results = list(n.metrics(loads, False))
        self.assertAlmostEqual(results[-1][-1], -0.05)


if __name__ == "__main__":
    unittest.main()
