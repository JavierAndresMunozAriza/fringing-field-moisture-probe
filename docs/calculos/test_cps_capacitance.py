"""Unit tests for the coplanar-strip (CPS) capacitance model."""

import math
import unittest

import cps_capacitance as cps

LENGTH_M = 0.100
WIDTH_M = 0.010
GAP_M = 0.005
BASELINE_CPS_PF_PER_EPS_R = 0.841
BASELINE_EQ4_PF_PER_EPS_R = 0.586
ELLIPK_AT_HALF = 1.685750354812596


class EllipticIntegralTests(unittest.TestCase):
    def test_ellipk_at_zero_is_half_pi(self):
        self.assertAlmostEqual(cps.ellipk(0.0), math.pi / 2, places=12)

    def test_ellipk_matches_reference_value(self):
        self.assertAlmostEqual(cps.ellipk(0.5), ELLIPK_AT_HALF, places=9)

    def test_ellipk_rejects_modulus_outside_range(self):
        with self.assertRaises(ValueError):
            cps.ellipk(1.0)
        with self.assertRaises(ValueError):
            cps.ellipk(-0.1)


class CapacitanceTests(unittest.TestCase):
    def test_cps_half_space_baseline_per_unit_eps_r(self):
        pf = cps.cps_half_space_capacitance_pf(1.0, LENGTH_M, WIDTH_M, GAP_M)
        self.assertAlmostEqual(pf, BASELINE_CPS_PF_PER_EPS_R, places=3)

    def test_eq4_baseline_per_unit_eps_r(self):
        pf = cps.eq4_capacitance_pf(1.0, LENGTH_M, WIDTH_M, GAP_M)
        self.assertAlmostEqual(pf, BASELINE_EQ4_PF_PER_EPS_R, places=3)

    def test_capacitance_scales_linearly_with_eps_r(self):
        one = cps.cps_half_space_capacitance_pf(1.0, LENGTH_M, WIDTH_M, GAP_M)
        three = cps.cps_half_space_capacitance_pf(3.0, LENGTH_M, WIDTH_M, GAP_M)
        self.assertAlmostEqual(three, 3.0 * one, places=9)

    def test_eq4_underestimates_cps_for_baseline_geometry(self):
        cps_pf = cps.cps_half_space_capacitance_pf(1.0, LENGTH_M, WIDTH_M, GAP_M)
        eq4_pf = cps.eq4_capacitance_pf(1.0, LENGTH_M, WIDTH_M, GAP_M)
        self.assertAlmostEqual(cps_pf / eq4_pf, 1.44, places=2)

    def test_rejects_non_positive_geometry_or_permittivity(self):
        for bad_args in (
            (2.0, LENGTH_M, WIDTH_M, 0.0),
            (2.0, LENGTH_M, -WIDTH_M, GAP_M),
            (2.0, 0.0, WIDTH_M, GAP_M),
            (0.0, LENGTH_M, WIDTH_M, GAP_M),
        ):
            with self.subTest(args=bad_args):
                with self.assertRaises(ValueError):
                    cps.cps_half_space_capacitance_pf(*bad_args)
                with self.assertRaises(ValueError):
                    cps.eq4_capacitance_pf(*bad_args)


if __name__ == "__main__":
    unittest.main()
