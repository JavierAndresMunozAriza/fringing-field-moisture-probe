"""Unit tests for the Schmitt-trigger RC relaxation oscillator model."""

import math
import unittest

import oscillator as osc

TWO_LN2 = 2.0 * math.log(2.0)
VCC_V = 3.3
RESISTOR_OHM = 100.0e3
CAPACITOR_F = 10.0e-12
GATE_S = 20.0e-3
FREQ_HZ = 1.0e6
COUNTER_MAX_COUNTS = 32767


class ThresholdTests(unittest.TestCase):
    def test_thresholds_match_datasheet_rows_at_tabulated_supplies(self):
        for vcc_v, vt_pos_v, vt_neg_v in ((2.0, 1.2, 0.6), (4.5, 2.5, 1.6), (6.0, 3.3, 2.0)):
            got_pos_v, got_neg_v = osc.thresholds_v(vcc_v)
            self.assertAlmostEqual(got_pos_v, vt_pos_v, places=9)
            self.assertAlmostEqual(got_neg_v, vt_neg_v, places=9)

    def test_thresholds_interpolate_linearly_between_rows(self):
        midpoint_v = (2.0 + 4.5) / 2.0
        got_pos_v, got_neg_v = osc.thresholds_v(midpoint_v)
        self.assertAlmostEqual(got_pos_v, (1.2 + 2.5) / 2.0, places=9)
        self.assertAlmostEqual(got_neg_v, (0.6 + 1.6) / 2.0, places=9)

    def test_thresholds_reject_supply_outside_datasheet_range(self):
        for vcc_v in (1.9, 6.1):
            with self.assertRaises(ValueError):
                osc.thresholds_v(vcc_v)


class PeriodTests(unittest.TestCase):
    def test_symmetric_thresholds_give_two_ln2_rc(self):
        period_s = osc.period_s(RESISTOR_OHM, CAPACITOR_F, VCC_V, vt_pos_v=VCC_V * 2.0 / 3.0,
                                vt_neg_v=VCC_V / 3.0)
        self.assertAlmostEqual(period_s, TWO_LN2 * RESISTOR_OHM * CAPACITOR_F, places=15)

    def test_propagation_delay_adds_two_delays_per_period(self):
        base_s = osc.period_s(RESISTOR_OHM, CAPACITOR_F, VCC_V)
        delayed_s = osc.period_s(RESISTOR_OHM, CAPACITOR_F, VCC_V, tpd_s=30.0e-9)
        self.assertAlmostEqual(delayed_s - base_s, 60.0e-9, places=15)

    def test_frequency_is_inverse_of_period(self):
        self.assertAlmostEqual(osc.frequency_hz(RESISTOR_OHM, CAPACITOR_F, VCC_V),
                               1.0 / osc.period_s(RESISTOR_OHM, CAPACITOR_F, VCC_V), places=3)

    def test_period_rejects_non_positive_values(self):
        with self.assertRaises(ValueError):
            osc.period_s(0.0, CAPACITOR_F, VCC_V)
        with self.assertRaises(ValueError):
            osc.period_s(RESISTOR_OHM, -1.0e-12, VCC_V)

    def test_period_rejects_inverted_thresholds(self):
        with self.assertRaises(ValueError):
            osc.period_s(RESISTOR_OHM, CAPACITOR_F, VCC_V, vt_pos_v=1.0, vt_neg_v=2.0)


class DesignTests(unittest.TestCase):
    def test_resistor_for_frequency_round_trips(self):
        resistor_ohm = osc.resistor_for_frequency_ohm(FREQ_HZ, CAPACITOR_F, VCC_V)
        self.assertAlmostEqual(osc.frequency_hz(resistor_ohm, CAPACITOR_F, VCC_V), FREQ_HZ, delta=1e-3)

    def test_resistor_rejects_frequency_with_period_below_delay(self):
        with self.assertRaises(ValueError):
            osc.resistor_for_frequency_ohm(100.0e6, CAPACITOR_F, VCC_V, tpd_s=30.0e-9)

    def test_max_gate_keeps_counts_inside_16_bit_counter(self):
        gate_s = osc.max_gate_s(FREQ_HZ)
        self.assertLessEqual(FREQ_HZ * gate_s, COUNTER_MAX_COUNTS)
        self.assertGreater(FREQ_HZ * (gate_s + 1.0e-6), COUNTER_MAX_COUNTS)

    def test_resolution_ff_for_one_count_in_the_gate(self):
        # 1 count in 20 ms = 50 Hz = 5e-5 of 1 MHz; 5e-5 x 10 pF = 0.5 fF.
        self.assertAlmostEqual(osc.resolution_ff(FREQ_HZ, GATE_S, 10.0), 0.5, places=9)

    def test_frequency_shift_is_negative_when_capacitance_grows(self):
        base_hz = osc.frequency_hz(RESISTOR_OHM, 10.0e-12, VCC_V)
        shifted_hz = osc.frequency_hz(RESISTOR_OHM, 11.0e-12, VCC_V)
        self.assertLess(shifted_hz, base_hz)

    def test_probe_frequency_falls_as_permittivity_rises(self):
        low_hz = osc.probe_frequency_hz(2.12, RESISTOR_OHM, fixed_pf=8.0, vcc_v=VCC_V)
        high_hz = osc.probe_frequency_hz(3.65, RESISTOR_OHM, fixed_pf=8.0, vcc_v=VCC_V)
        self.assertGreater(low_hz, high_hz)

    def test_probe_frequency_includes_fixed_plus_cps_capacitance(self):
        import cps_capacitance as cps

        cps_pf = cps.cps_half_space_capacitance_pf(3.0, osc.PROBE_LENGTH_M, osc.PROBE_WIDTH_M,
                                                   osc.PROBE_GAP_M)
        expected_hz = osc.frequency_hz(RESISTOR_OHM, (8.0 + cps_pf) * 1.0e-12, VCC_V)
        got_hz = osc.probe_frequency_hz(3.0, RESISTOR_OHM, fixed_pf=8.0, vcc_v=VCC_V)
        self.assertAlmostEqual(got_hz, expected_hz, places=3)


class ReferenceCapacitorTests(unittest.TestCase):
    def test_two_point_calibration_recovers_both_reference_capacitors(self):
        slope, offset_s = osc.two_point_calibration(
            ((10.0, 3.0e-7), (100.0, 1.2e-6)))
        self.assertAlmostEqual(slope * 10.0 + offset_s, 3.0e-7, places=15)
        self.assertAlmostEqual(slope * 100.0 + offset_s, 1.2e-6, places=15)

    def test_two_point_calibration_rejects_equal_references(self):
        with self.assertRaises(ValueError):
            osc.two_point_calibration(((10.0, 3.0e-7), (10.0, 4.0e-7)))


if __name__ == "__main__":
    unittest.main()
