"""Oscillator calibration from firmware serial captures (host tool, stdlib only).

Fits T_ns = slope_ns_per_pf * C_pf + offset_ns by least squares and prints a
C block for firmware/src/calibration/calibration.c.

Mode A (--points): one capture per known capacitor measured with an LCR meter.
Mode B (--sim): loopback capture with SYNTHETIC data; it only checks the tool
and the firmware chain and must NOT be used as calibration.

Usage:
    python3 docs/calculos/calibration_fit.py --points 22:cap22.txt 44:cap44.txt
    python3 docs/calculos/calibration_fit.py --sim capture.txt
"""

import argparse
import logging
import math
import re
import statistics
import sys
from datetime import date

from oscillator import MIN_REFERENCE_SPACING_PF

LOGGER = logging.getLogger(__name__)

ANSI_PATTERN = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
DATA_PATTERN = re.compile(r"CSV,(.*)$")
SIM_MODEL_PATTERN = re.compile(
    r"SIM,model,slope_ns_per_pf=(\S+?),offset_ns=(\S+?),SYNTHETIC")
SIM_STEP_PATTERN = re.compile(r"SIM,step=\d+,c_equiv_pf=([^,\s]+),")

MIN_CALIBRATION_POINTS = 2
CSV_FIELD_COUNT = 7  # time_ms ... probe_freq_hz after the CSV marker
MIN_TRUTH_MAGNITUDE = 1.0e-30
PROBE_PERIOD_FIELD_INDEX = 4
POINT_SEPARATOR = ":"
PERCENT = 100.0
C_FLOAT_DIGITS = 9  # significant digits that round-trip a C float
RESIDUAL_WIDTH = 10
VALUE_SPEC = ".6g"  # recovered and truth values in the reports
ERROR_SPEC = ".2f"  # relative error in percent
CAPACITANCE_SPEC = ".4f"
RESIDUAL_SPEC = ".4f"
EXIT_OK = 0
EXIT_REFUSED = 2

C_BLOCK_TEMPLATE = (
    "// Oscillator calibration from {sources} on {day}\n"
    "const core_osc_cal_t CAL_PROBE_OSC = "
    "{{.slope_ns_per_pf = {slope}, .offset_ns = {offset}}};\n")


def strip_ansi(line):
    return ANSI_PATTERN.sub("", line)


def _parse_finite(token, what):
    try:
        value = float(token)
    except ValueError:
        raise ValueError("%s is not a number: %r" % (what, token)) from None
    if not math.isfinite(value):
        raise ValueError("%s is not finite: %r" % (what, token))
    return value


def _probe_period_ns(line):
    match = DATA_PATTERN.search(line)
    if match is None:
        return None
    fields = match.group(1).split(",")
    if len(fields) != CSV_FIELD_COUNT:
        raise ValueError("CSV line has %d fields, expected %d: %r"
                         % (len(fields), CSV_FIELD_COUNT, line))
    return _parse_finite(fields[PROBE_PERIOD_FIELD_INDEX], "probe_period_ns")


def parse_probe_periods_ns(text):
    """Return every probe_period_ns found in the CSV data lines of a capture."""
    periods_ns = []
    for raw_line in text.splitlines():
        period_ns = _probe_period_ns(strip_ansi(raw_line))
        if period_ns is not None:
            periods_ns.append(period_ns)
    if not periods_ns:
        raise ValueError("capture has no CSV data lines")
    return periods_ns


def parse_sim_capture(text):
    """Return ((slope_ns_per_pf, offset_ns), [(c_equiv_pf, [period_ns, ...]), ...])."""
    truth_slope_ns_per_pf = None
    truth_offset_ns = None
    steps_by_c_token = {}  # the firmware repeats its cycle: pool repeated steps by capacitance
    current_periods_ns = None
    for raw_line in text.splitlines():
        line = strip_ansi(raw_line)
        model_match = SIM_MODEL_PATTERN.search(line)
        step_match = SIM_STEP_PATTERN.search(line)
        if model_match:
            truth_slope_ns_per_pf = _parse_finite(model_match.group(1), "model slope")
            truth_offset_ns = _parse_finite(model_match.group(2), "model offset")
        elif step_match:
            c_token = step_match.group(1)
            step = steps_by_c_token.setdefault(
                c_token, (_parse_finite(c_token, "c_equiv_pf"), []))
            current_periods_ns = step[1]
        else:
            period_ns = _probe_period_ns(line)
            if period_ns is not None and current_periods_ns is not None:
                current_periods_ns.append(period_ns)
    if truth_slope_ns_per_pf is None or truth_offset_ns is None:
        raise ValueError("capture has no SIM,model line")
    steps = list(steps_by_c_token.values())
    if not steps:
        raise ValueError("capture has no SIM,step markers")
    for c_pf, periods_ns in steps:
        if not periods_ns:
            raise ValueError("SIM step c_equiv_pf=%g has no CSV data lines" % c_pf)
    return (truth_slope_ns_per_pf, truth_offset_ns), steps


def median_ns(values_ns):
    return statistics.median(values_ns)


def fit_least_squares(points):
    """Fit T_ns = slope*C_pf + offset over (c_pf, period_ns) points.

    Returns (slope_ns_per_pf, offset_ns). Needs at least two capacitances that
    differ by at least MIN_REFERENCE_SPACING_PF.
    """
    for c_pf, period_ns in points:
        if not (math.isfinite(c_pf) and math.isfinite(period_ns)):
            raise ValueError("non-finite point: C=%r pF, T=%r ns" % (c_pf, period_ns))
    sorted_c_pf = sorted(c_pf for c_pf, _ in points)
    if len(sorted_c_pf) < MIN_CALIBRATION_POINTS:
        raise ValueError("need at least %d distinct capacitances" % MIN_CALIBRATION_POINTS)
    for low_pf, high_pf in zip(sorted_c_pf, sorted_c_pf[1:]):
        if high_pf - low_pf < MIN_REFERENCE_SPACING_PF:
            raise ValueError("capacitances %g pF and %g pF are closer than %g pF"
                             % (low_pf, high_pf, MIN_REFERENCE_SPACING_PF))
    mean_c_pf = statistics.fmean(c_pf for c_pf, _ in points)
    mean_period_ns = statistics.fmean(period_ns for _, period_ns in points)
    spread = sum((c_pf - mean_c_pf) ** 2 for c_pf, _ in points)
    covariance = sum((c_pf - mean_c_pf) * (period_ns - mean_period_ns)
                     for c_pf, period_ns in points)
    slope_ns_per_pf = covariance / spread
    return slope_ns_per_pf, mean_period_ns - slope_ns_per_pf * mean_c_pf


def residuals_ns(points, slope_ns_per_pf, offset_ns):
    return [period_ns - (slope_ns_per_pf * c_pf + offset_ns) for c_pf, period_ns in points]


def _c_float_literal(value):
    text = "%.*g" % (C_FLOAT_DIGITS, value)
    if not any(marker in text for marker in ".eE"):
        text += ".0"  # '340f' is not valid C; '340.0f' is
    return text + "f"


def format_c_block(slope_ns_per_pf, offset_ns, source_names, day):
    return C_BLOCK_TEMPLATE.format(
        sources=", ".join(source_names), day=day,
        slope=_c_float_literal(slope_ns_per_pf), offset=_c_float_literal(offset_ns))


def _relative_error_pct(recovered, truth):
    if abs(truth) < MIN_TRUTH_MAGNITUDE:
        return math.nan
    return (recovered - truth) / truth * PERCENT


def _fmt(value, spec):
    return format(value, spec)


def format_sim_report(slope_ns_per_pf, offset_ns, truth):
    truth_slope_ns_per_pf, truth_offset_ns = truth
    lines = ["SYNTHETIC loopback result: this must NOT be used as calibration."]
    for name, recovered, truth_value in (("slope_ns_per_pf", slope_ns_per_pf, truth_slope_ns_per_pf),
                                         ("offset_ns", offset_ns, truth_offset_ns)):
        lines.append("%s: recovered %s, SYNTHETIC truth %s, error %s %%" % (
            name, _fmt(recovered, VALUE_SPEC), _fmt(truth_value, VALUE_SPEC),
            _fmt(_relative_error_pct(recovered, truth_value), ERROR_SPEC)))
    return "\n".join(lines) + "\n"


def format_fit(points, slope_ns_per_pf, offset_ns):
    lines = ["slope_ns_per_pf = " + _fmt(slope_ns_per_pf, VALUE_SPEC),
             "offset_ns = " + _fmt(offset_ns, VALUE_SPEC), "residuals (ns):"]
    for (c_pf, _), residual_ns in zip(points, residuals_ns(points, slope_ns_per_pf, offset_ns)):
        lines.append("  C = %s pF  residual = %s ns" % (
            _fmt(c_pf, "%d%s" % (RESIDUAL_WIDTH, CAPACITANCE_SPEC)),
            _fmt(residual_ns, "%d%s" % (RESIDUAL_WIDTH, RESIDUAL_SPEC))))
    return "\n".join(lines) + "\n"


def _read_text(path):
    with open(path, encoding="utf-8", errors="replace") as handle:
        return handle.read()


def _parse_point_spec(spec):
    c_text, separator, path = spec.partition(POINT_SEPARATOR)
    if not separator or not path:
        raise ValueError("expected <C_pF>:<capture file>, got %r" % spec)
    return _parse_finite(c_text, "capacitance"), path


def _fit_report(points):
    """Fit the points; return (slope_ns_per_pf, offset_ns, text with the fit)."""
    slope_ns_per_pf, offset_ns = fit_least_squares(points)
    return slope_ns_per_pf, offset_ns, format_fit(points, slope_ns_per_pf, offset_ns)


def _run_points(specs, day):
    points = []
    paths = []
    for spec in specs:
        c_pf, path = _parse_point_spec(spec)
        points.append((c_pf, median_ns(parse_probe_periods_ns(_read_text(path)))))
        paths.append(path)
    slope_ns_per_pf, offset_ns, fit_text = _fit_report(points)
    return fit_text + format_c_block(slope_ns_per_pf, offset_ns, paths, day)


def _run_sim(path):
    truth, steps = parse_sim_capture(_read_text(path))
    points = [(c_pf, median_ns(periods_ns)) for c_pf, periods_ns in steps]
    slope_ns_per_pf, offset_ns, fit_text = _fit_report(points)
    return fit_text + format_sim_report(slope_ns_per_pf, offset_ns, truth)


def _build_parser():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--points", nargs="+", metavar="C_PF:FILE",
                      help="known capacitance in pF and its capture file")
    mode.add_argument("--sim", metavar="FILE", help="SYNTHETIC loopback capture")
    return parser


def main(argv=None, today=None):
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    args = _build_parser().parse_args(argv)
    day = today or date.today().isoformat()
    try:
        report = _run_sim(args.sim) if args.sim else _run_points(args.points, day)
    except (ValueError, OSError) as error:
        LOGGER.error("refused: %s", error)
        return EXIT_REFUSED
    sys.stdout.write(report)
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
