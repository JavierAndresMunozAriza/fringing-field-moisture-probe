"""Capacitance of two coplanar strips (CPS) over a dielectric half-space.

Conformal-mapping result for the sample half-space only:

    C = eps0 * eps_r * L * K(k') / (2 * K(k)),  k = g / (g + 2 * w),  k' = sqrt(1 - k^2)

ASSUMPTION: the formula is recalled from the literature (Gupta et al.,
"Microstrip Lines and Slotlines"); confirm it against the source before using
it in a report. The result excludes the acrylic substrate, the varnish layer
and parasitic capacitances.

Eq. 4 of Delivery 1, C = (eps0 * eps_r * L / pi) * ln(4 * w / g), is kept for
comparison.
"""

import logging
import math

EPS0_F_PER_M = 8.8541878128e-12
PF_PER_F = 1.0e12
MM_PER_M = 1.0e3
AGM_MAX_ITERATIONS = 64
AGM_TOLERANCE = 1.0e-15

BASELINE_LENGTH_M = 0.100
BASELINE_WIDTH_M = 0.010
BASELINE_GAP_M = 0.005
EPS_R_SAMPLES = (1.0, 2.0, 2.5, 3.0, 3.5, 4.0)

LOGGER = logging.getLogger(__name__)


def agm(a, b):
    """Arithmetic-geometric mean of two positive numbers."""
    for _ in range(AGM_MAX_ITERATIONS):
        if abs(a - b) < AGM_TOLERANCE * a:
            break
        a, b = (a + b) / 2.0, math.sqrt(a * b)
    return a


def ellipk(k):
    """Complete elliptic integral of the first kind K(k), with modulus 0 <= k < 1."""
    if not 0.0 <= k < 1.0:
        raise ValueError("modulus k must satisfy 0 <= k < 1")
    return math.pi / (2.0 * agm(1.0, math.sqrt(1.0 - k * k)))


def _validate(eps_r, length_m, width_m, gap_m):
    if min(eps_r, length_m, width_m, gap_m) <= 0.0:
        raise ValueError("eps_r, length, width and gap must be positive")


def cps_half_space_capacitance_pf(eps_r, length_m, width_m, gap_m):
    """Capacitance in pF of two coplanar strips over a dielectric half-space."""
    _validate(eps_r, length_m, width_m, gap_m)
    modulus = gap_m / (gap_m + 2.0 * width_m)
    complementary = math.sqrt(1.0 - modulus * modulus)
    farads = EPS0_F_PER_M * eps_r * length_m * ellipk(complementary) / (2.0 * ellipk(modulus))
    return farads * PF_PER_F


def eq4_capacitance_pf(eps_r, length_m, width_m, gap_m):
    """Capacitance in pF from Eq. 4 of Delivery 1 (thin coplanar electrodes)."""
    _validate(eps_r, length_m, width_m, gap_m)
    farads = EPS0_F_PER_M * eps_r * length_m / math.pi * math.log(4.0 * width_m / gap_m)
    return farads * PF_PER_F


def main():
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    LOGGER.info("L=%.0f mm, w=%.0f mm, g=%.0f mm (sample half-space only)",
                BASELINE_LENGTH_M * MM_PER_M, BASELINE_WIDTH_M * MM_PER_M,
                BASELINE_GAP_M * MM_PER_M)
    LOGGER.info("%8s %12s %12s %8s", "eps_r", "CPS [pF]", "Eq.4 [pF]", "ratio")
    for eps_r in EPS_R_SAMPLES:
        cps_pf = cps_half_space_capacitance_pf(eps_r, BASELINE_LENGTH_M, BASELINE_WIDTH_M, BASELINE_GAP_M)
        eq4_pf = eq4_capacitance_pf(eps_r, BASELINE_LENGTH_M, BASELINE_WIDTH_M, BASELINE_GAP_M)
        LOGGER.info("%8.2f %12.3f %12.3f %8.2f", eps_r, cps_pf, eq4_pf, cps_pf / eq4_pf)


if __name__ == "__main__":
    main()
