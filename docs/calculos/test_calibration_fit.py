"""Unit tests for the oscillator calibration fit tool."""

import math
import os
import tempfile
import unittest

import calibration_fit as cf
import oscillator as osc

SLOPE_NS_PER_PF = 12.5
OFFSET_NS = 340.0
NS_PER_S = 1.0e9
DATE = "2026-11-26"
ANSI_PREFIX = "\x1b[1;32m[00:00:08.212,000] <inf> app: "
ANSI_SUFFIX = "\x1b[0m"


def period_ns(c_pf):
    return SLOPE_NS_PER_PF * c_pf + OFFSET_NS


def csv_line(period_value_ns, prefix=""):
    return "%sCSV,1000,500,400,100000,%.3f,250.0,%.3f" % (
        prefix, period_value_ns, NS_PER_S / period_value_ns)


def capture(c_pf, count=3):
    return "\n".join(csv_line(period_ns(c_pf) + delta_ns)
                     for delta_ns in (-0.5, 0.0, 0.5)[:count])


def sim_text(c_values_pf):
    lines = ["CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,"
             "ref_period_ns,probe_freq_hz",
             "SIM,model,slope_ns_per_pf=%s,offset_ns=%s,SYNTHETIC" % (SLOPE_NS_PER_PF, OFFSET_NS)]
    for index, c_pf in enumerate(c_values_pf):
        lines.append("SIM,step=%d,c_equiv_pf=%s,probe_hz=1.0,ref_hz=2.0" % (index, c_pf))
        lines.append(csv_line(period_ns(c_pf), ANSI_PREFIX))
        lines.append(csv_line(period_ns(c_pf)))
    return "\n".join(lines)


class ParseTests(unittest.TestCase):
    def test_ansi_prefixed_line_is_parsed(self):
        periods_ns = cf.parse_probe_periods_ns(csv_line(500.0, ANSI_PREFIX) + ANSI_SUFFIX)
        self.assertEqual(len(periods_ns), 1)
        self.assertAlmostEqual(periods_ns[0], 500.0, places=6)

    def test_header_and_noise_lines_are_ignored(self):
        text = "boot\nCSV_HEADER,a,b\n" + csv_line(500.0)
        self.assertEqual(len(cf.parse_probe_periods_ns(text)), 1)

    def test_capture_without_data_is_refused(self):
        with self.assertRaises(ValueError):
            cf.parse_probe_periods_ns("CSV_HEADER,a,b\nnothing")

    def test_non_finite_period_is_refused(self):
        with self.assertRaises(ValueError):
            cf.parse_probe_periods_ns("CSV,1,2,3,4,nan,6,7")

    def test_malformed_field_count_is_refused(self):
        with self.assertRaises(ValueError):
            cf.parse_probe_periods_ns("CSV,1,2,3")

    def test_sim_capture_splits_steps_and_reads_model(self):
        truth_ns, steps = cf.parse_sim_capture(sim_text([20.0, 40.0]))
        self.assertAlmostEqual(truth_ns[0], SLOPE_NS_PER_PF, places=9)
        self.assertAlmostEqual(truth_ns[1], OFFSET_NS, places=9)
        self.assertEqual([c_pf for c_pf, _ in steps], [20.0, 40.0])
        self.assertEqual(len(steps[0][1]), 2)
        self.assertAlmostEqual(steps[1][1][0], period_ns(40.0), places=6)

    def test_repeated_steps_of_the_cycle_are_pooled_by_capacitance(self):
        _, steps = cf.parse_sim_capture(sim_text([20.0, 40.0, 20.0, 40.0]))
        self.assertEqual([c_pf for c_pf, _ in steps], [20.0, 40.0])
        self.assertEqual(len(steps[0][1]), 4)
        self.assertEqual(len(steps[1][1]), 4)

    def test_sim_capture_without_model_is_refused(self):
        with self.assertRaises(ValueError):
            cf.parse_sim_capture("SIM,step=0,c_equiv_pf=1,probe_hz=1,ref_hz=2\n" + csv_line(5.0))

    def test_sim_step_without_data_is_refused(self):
        text = sim_text([20.0]) + "\nSIM,step=1,c_equiv_pf=40,probe_hz=1,ref_hz=2"
        with self.assertRaises(ValueError):
            cf.parse_sim_capture(text)


class FitTests(unittest.TestCase):
    def check_recovers(self, c_values_pf):
        points = [(c_pf, period_ns(c_pf)) for c_pf in c_values_pf]
        slope_ns_per_pf, offset_ns = cf.fit_least_squares(points)
        self.assertAlmostEqual(slope_ns_per_pf, SLOPE_NS_PER_PF, places=6)
        self.assertAlmostEqual(offset_ns, OFFSET_NS, places=6)
        for residual_ns in cf.residuals_ns(points, slope_ns_per_pf, offset_ns):
            self.assertAlmostEqual(residual_ns, 0.0, places=6)

    def test_two_points(self):
        self.check_recovers([22.0, 44.0])

    def test_three_points(self):
        self.check_recovers([22.0, 33.0, 47.0])

    def test_four_points(self):
        self.check_recovers([10.0, 22.0, 33.0, 47.0])

    def test_two_points_match_oscillator_two_point_calibration(self):
        points = [(22.0, 801.3), (44.0, 1013.9)]
        slope_ns_per_pf, offset_ns = cf.fit_least_squares(points)
        ref_slope_s, ref_offset_s = osc.two_point_calibration(
            [(c_pf, t_ns / NS_PER_S) for c_pf, t_ns in points])
        self.assertAlmostEqual(slope_ns_per_pf, ref_slope_s * NS_PER_S, places=6)
        self.assertAlmostEqual(offset_ns, ref_offset_s * NS_PER_S, places=6)

    def test_residuals_of_noisy_data_are_reported(self):
        points = [(10.0, 465.0), (20.0, 592.0), (30.0, 715.0)]
        slope_ns_per_pf, offset_ns = cf.fit_least_squares(points)
        self.assertAlmostEqual(sum(cf.residuals_ns(points, slope_ns_per_pf, offset_ns)), 0.0, places=6)

    def test_single_capacitance_is_refused(self):
        with self.assertRaises(ValueError):
            cf.fit_least_squares([(22.0, 600.0)])

    def test_repeated_capacitance_is_refused(self):
        with self.assertRaises(ValueError):
            cf.fit_least_squares([(22.0, 600.0), (22.0, 601.0)])

    def test_capacitances_closer_than_min_spacing_are_refused(self):
        close_pf = 22.0 + osc.MIN_REFERENCE_SPACING_PF / 2.0
        with self.assertRaises(ValueError):
            cf.fit_least_squares([(22.0, 600.0), (close_pf, 601.0)])

    def test_non_finite_values_are_refused(self):
        with self.assertRaises(ValueError):
            cf.fit_least_squares([(22.0, 600.0), (float("inf"), 700.0)])
        with self.assertRaises(ValueError):
            cf.fit_least_squares([(22.0, float("nan")), (44.0, 700.0)])

    def test_median_is_robust_to_an_outlier(self):
        self.assertAlmostEqual(cf.median_ns([500.0, 501.0, 9000.0]), 501.0, places=9)


class ReportTests(unittest.TestCase):
    def test_c_block_text(self):
        block = cf.format_c_block(1.25, -3.5, ["cap22.txt", "cap44.txt"], DATE)
        self.assertIn("const core_osc_cal_t CAL_PROBE_OSC = "
                      "{.slope_ns_per_pf = 1.25f, .offset_ns = -3.5f};", block)
        self.assertIn("cap22.txt", block)
        self.assertIn("cap44.txt", block)
        self.assertIn(DATE, block)
        self.assertTrue(block.splitlines()[0].startswith("//"))

    def test_c_block_integer_values_are_valid_c_float_literals(self):
        block = cf.format_c_block(12.0, 340.0, ["a.txt"], DATE)
        self.assertIn(".slope_ns_per_pf = 12.0f, .offset_ns = 340.0f}", block)

    def test_sim_report_says_synthetic_and_not_calibration(self):
        text = cf.format_sim_report(SLOPE_NS_PER_PF * 1.01, OFFSET_NS, (SLOPE_NS_PER_PF, OFFSET_NS))
        self.assertIn("SYNTHETIC", text)
        self.assertIn("must NOT be used as calibration", text)
        self.assertIn("1.00", text)


class MainTests(unittest.TestCase):
    def run_main(self, args):
        return cf.main(args, today=DATE)

    def test_points_mode_returns_zero_and_sim_mode_too(self):
        with tempfile.TemporaryDirectory() as tmp:
            paths = []
            for c_pf in (22.0, 44.0, 68.0):
                path = os.path.join(tmp, "cap%d.txt" % c_pf)
                with open(path, "w") as handle:
                    handle.write(capture(c_pf))
                paths.append("%s:%s" % (c_pf, path))
            self.assertEqual(self.run_main(["--points"] + paths), 0)
            sim_path = os.path.join(tmp, "sim.txt")
            with open(sim_path, "w") as handle:
                handle.write(sim_text([20.0, 40.0]))
            self.assertEqual(self.run_main(["--sim", sim_path]), 0)

    def test_refusals_return_nonzero(self):
        with tempfile.TemporaryDirectory() as tmp:
            empty = os.path.join(tmp, "empty.txt")
            with open(empty, "w") as handle:
                handle.write("no data")
            self.assertNotEqual(self.run_main(["--points", "22:" + empty, "44:" + empty]), 0)
            self.assertNotEqual(self.run_main(["--points", "22:" + os.path.join(tmp, "missing")]), 0)
            self.assertNotEqual(self.run_main(["--points", "bad"]), 0)


if __name__ == "__main__":
    unittest.main()
