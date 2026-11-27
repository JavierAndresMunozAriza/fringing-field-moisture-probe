"""Schmitt-trigger RC relaxation oscillator model for the capacitive probe.

A hex Schmitt-trigger inverter (74HC14) with a resistor R from output to input
and the probe capacitance C from input to ground oscillates with period

    T = R*C*[ln((VCC - VT-) / (VCC - VT+)) + ln(VT+ / VT-)] + 2*tpd

(charging from VT- up to VT+, then discharging from VT+ down to VT-; each
output transition adds one propagation delay tpd). The ESP32 counts the output
with the PCNT unit over a fixed gate.

Source for the thresholds: TI SN74HC14 datasheet SCLS085L, section 5.5, typical
values at 25 C, tabulated only at VCC = 2 V, 4.5 V and 6 V (no 3.3 V column).

ASSUMPTION: between the tabulated supplies the thresholds are interpolated
linearly. The output swings rail to rail and the input leakage is negligible.
The firmware does not depend on these numbers: it calibrates T against known
reference capacitors (two_point_calibration), so only the design values (R,
frequency range) use this model.
"""

import logging
import math

import cps_capacitance as cps

# (VCC [V], VT+ typ [V], VT- typ [V]) from SCLS085L section 5.5.
THRESHOLD_TABLE_V = ((2.0, 1.2, 0.6), (4.5, 2.5, 1.6), (6.0, 3.3, 2.0))
PCNT_COUNTER_MAX_COUNTS = 32767
FF_PER_PF = 1.0e3
HZ_PER_MHZ = 1.0e6
MS_PER_S = 1.0e3
# Same minimum spacing as CORE_MIN_REFERENCE_SPACING_PF in the firmware core.
MIN_REFERENCE_SPACING_PF = 1.0e-6

# Design example used by main().
SUPPLY_V = 3.3
TARGET_FREQUENCY_HZ = 1.0e6
GATE_S = 20.0e-3
# ASSUMPTION: fixed capacitance (cable, gate input, strays) swept 5, 10 and 20 pF, to be measured.
FIXED_CAPACITANCE_SAMPLES_PF = (5.0, 10.0, 20.0)
# Air, and coffee at 12.6 % and 22.7 % moisture (wet basis) at 5 MHz: docs/investigacion/01_cafe.md.
EPS_R_SAMPLES = (1.0, 2.12, 3.65)
PROBE_LENGTH_M = cps.BASELINE_LENGTH_M
PROBE_WIDTH_M = cps.BASELINE_WIDTH_M
PROBE_GAP_M = cps.BASELINE_GAP_M

LOGGER = logging.getLogger(__name__)


def thresholds_v(vcc_v):
    """Return (VT+, VT-) in V at the given supply, interpolated from the datasheet rows."""
    first_vcc_v = THRESHOLD_TABLE_V[0][0]
    last_vcc_v = THRESHOLD_TABLE_V[-1][0]
    if not first_vcc_v <= vcc_v <= last_vcc_v:
        raise ValueError("vcc must be inside the datasheet range %.1f-%.1f V" % (first_vcc_v, last_vcc_v))
    for (low_v, low_pos_v, low_neg_v), (high_v, high_pos_v, high_neg_v) in zip(
            THRESHOLD_TABLE_V, THRESHOLD_TABLE_V[1:]):
        if vcc_v <= high_v:
            fraction = (vcc_v - low_v) / (high_v - low_v)
            return (low_pos_v + fraction * (high_pos_v - low_pos_v),
                    low_neg_v + fraction * (high_neg_v - low_neg_v))
    raise ValueError("vcc is outside the table")


def _resolve_thresholds(vcc_v, vt_pos_v, vt_neg_v):
    if vt_pos_v is None or vt_neg_v is None:
        vt_pos_v, vt_neg_v = thresholds_v(vcc_v)
    if not 0.0 < vt_neg_v < vt_pos_v < vcc_v:
        raise ValueError("thresholds must satisfy 0 < VT- < VT+ < VCC")
    return vt_pos_v, vt_neg_v


def _time_constant_factor(vcc_v, vt_pos_v, vt_neg_v):
    return math.log((vcc_v - vt_neg_v) / (vcc_v - vt_pos_v)) + math.log(vt_pos_v / vt_neg_v)


def period_s(resistor_ohm, capacitor_f, vcc_v, vt_pos_v=None, vt_neg_v=None, tpd_s=0.0):
    """Oscillation period in s."""
    if min(resistor_ohm, capacitor_f) <= 0.0 or tpd_s < 0.0:
        raise ValueError("resistor and capacitor must be positive, tpd must not be negative")
    vt_pos_v, vt_neg_v = _resolve_thresholds(vcc_v, vt_pos_v, vt_neg_v)
    factor = _time_constant_factor(vcc_v, vt_pos_v, vt_neg_v)
    return resistor_ohm * capacitor_f * factor + 2.0 * tpd_s


def frequency_hz(resistor_ohm, capacitor_f, vcc_v, vt_pos_v=None, vt_neg_v=None, tpd_s=0.0):
    """Oscillation frequency in Hz."""
    return 1.0 / period_s(resistor_ohm, capacitor_f, vcc_v, vt_pos_v, vt_neg_v, tpd_s)


def resistor_for_frequency_ohm(target_hz, capacitor_f, vcc_v, vt_pos_v=None, vt_neg_v=None, tpd_s=0.0):
    """Resistor in ohm that makes the oscillator run at target_hz with the given capacitor."""
    if min(target_hz, capacitor_f) <= 0.0:
        raise ValueError("target frequency and capacitor must be positive")
    rc_period_s = 1.0 / target_hz - 2.0 * tpd_s
    if rc_period_s <= 0.0:
        raise ValueError("target period is not longer than two propagation delays")
    vt_pos_v, vt_neg_v = _resolve_thresholds(vcc_v, vt_pos_v, vt_neg_v)
    return rc_period_s / (capacitor_f * _time_constant_factor(vcc_v, vt_pos_v, vt_neg_v))


def max_gate_s(frequency_hz_value):
    """Longest gate in s that keeps the count inside the 16-bit signed PCNT counter."""
    if frequency_hz_value <= 0.0:
        raise ValueError("frequency must be positive")
    return PCNT_COUNTER_MAX_COUNTS / frequency_hz_value


def resolution_ff(frequency_hz_value, gate_s, total_capacitance_pf):
    """Capacitance step in fF that one count in the gate represents (quantization only)."""
    if min(frequency_hz_value, gate_s, total_capacitance_pf) <= 0.0:
        raise ValueError("frequency, gate and capacitance must be positive")
    relative_step = (1.0 / gate_s) / frequency_hz_value
    return total_capacitance_pf * relative_step * FF_PER_PF


def probe_sample_capacitance_pf(eps_r):
    """Capacitance in pF that a sample of relative permittivity eps_r adds to the baseline probe."""
    return cps.cps_half_space_capacitance_pf(eps_r, PROBE_LENGTH_M, PROBE_WIDTH_M, PROBE_GAP_M)


def probe_frequency_hz(eps_r, resistor_ohm, fixed_pf, vcc_v, tpd_s=0.0):
    """Frequency in Hz with the sample of relative permittivity eps_r over the probe.

    fixed_pf is every capacitance that does not depend on the sample (cable,
    gate input, substrate, strays). ASSUMPTION: 3-20 pF, to be measured.
    """
    sample_pf = probe_sample_capacitance_pf(eps_r)
    total_f = (fixed_pf + sample_pf) / cps.PF_PER_F
    return frequency_hz(resistor_ohm, total_f, vcc_v, tpd_s=tpd_s)


def two_point_calibration(references):
    """Fit T = slope*C + offset from two (capacitance_pf, period_s) reference points.

    Returns (slope in s/pF, offset in s). The offset absorbs the propagation
    delays and every fixed parasitic capacitance, so the datasheet thresholds
    do not enter the measurement chain.
    """
    (first_pf, first_s), (second_pf, second_s) = references
    if abs(second_pf - first_pf) < MIN_REFERENCE_SPACING_PF:
        raise ValueError("the two reference capacitors must differ")
    slope_s_per_pf = (second_s - first_s) / (second_pf - first_pf)
    return slope_s_per_pf, first_s - slope_s_per_pf * first_pf


def main():
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    LOGGER.info("VCC=%.1f V thresholds (VT+, VT-)=%.3f, %.3f V (interpolated)", SUPPLY_V,
                *thresholds_v(SUPPLY_V))
    for fixed_pf in FIXED_CAPACITANCE_SAMPLES_PF:
        air_pf = probe_sample_capacitance_pf(1.0)
        resistor_ohm = resistor_for_frequency_ohm(
            TARGET_FREQUENCY_HZ, (fixed_pf + air_pf) / cps.PF_PER_F, SUPPLY_V)
        LOGGER.info("fixed=%5.1f pF  R for %.1f MHz in air = %8.0f ohm  gate<=%.1f ms",
                    fixed_pf, TARGET_FREQUENCY_HZ / HZ_PER_MHZ, resistor_ohm,
                    max_gate_s(TARGET_FREQUENCY_HZ) * MS_PER_S)
        for eps_r in EPS_R_SAMPLES:
            freq_hz = probe_frequency_hz(eps_r, resistor_ohm, fixed_pf, SUPPLY_V)
            total_pf = fixed_pf + probe_sample_capacitance_pf(eps_r)
            LOGGER.info("    eps_r=%5.2f  f=%10.0f Hz  1 count/%.0f ms = %.2f fF",
                        eps_r, freq_hz, GATE_S * MS_PER_S, resolution_ff(freq_hz, GATE_S, total_pf))


if __name__ == "__main__":
    main()
