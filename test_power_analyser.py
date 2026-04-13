# test_power_analyser.py
# Unit Test Scripts for Power Quality Waveform Analyser
# UGMFGT-15-1 — Programming for Engineers
#
# These tests verify the mathematical correctness of each analysis function
# by replicating the C logic in Python and comparing against known values.
#
# Run with: python test_power_analyser.py

import math
import csv
import unittest

CSV_PATH = "power_quality_log.csv"

# ------------------------------------------------------------------ #
# Helper functions (mirror the C implementations)                     #
# ------------------------------------------------------------------ #

def load_csv(filepath):
    samples = []
    with open(filepath, newline='') as f:
        reader = csv.DictReader(f)
        for row in reader:
            samples.append({k: float(v) for k, v in row.items()})
    return samples

def compute_rms(samples, field):
    n = len(samples)
    sum_sq = sum(s[field] ** 2 for s in samples)
    return math.sqrt(sum_sq / n)

def compute_peak_to_peak(samples, field):
    values = [s[field] for s in samples]
    return max(values) - min(values)

def compute_dc_offset(samples, field):
    return sum(s[field] for s in samples) / len(samples)

def compute_std_dev(samples, field, mean):
    n = len(samples)
    sum_sq_diff = sum((s[field] - mean) ** 2 for s in samples)
    return math.sqrt(sum_sq_diff / n)

def count_clipped(samples, field, threshold=324.9):
    return sum(1 for s in samples if abs(s[field]) >= threshold)

def check_compliance(rms, low=207.0, high=253.0):
    return low <= rms <= high

def build_status_byte(clipped_count, compliant):
    status = 0x00
    if clipped_count > 0:
        status |= 0x01   # bit 0 — clipping
    if not compliant:
        status |= 0x02   # bit 1 — out of tolerance
    return status


# ------------------------------------------------------------------ #
# Test Cases                                                          #
# ------------------------------------------------------------------ #

class TestComputeRMS(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.samples = load_csv(CSV_PATH)

    def test_rms_phase_A(self):
        rms = compute_rms(self.samples, "phase_A_voltage")
        self.assertAlmostEqual(rms, 229.8097, places=2,
            msg="Phase A RMS should be ~229.81 V")

    def test_rms_phase_B(self):
        rms = compute_rms(self.samples, "phase_B_voltage")
        self.assertAlmostEqual(rms, 229.8097, places=2,
            msg="Phase B RMS should be ~229.81 V")

    def test_rms_phase_C(self):
        rms = compute_rms(self.samples, "phase_C_voltage")
        self.assertAlmostEqual(rms, 229.8097, places=2,
            msg="Phase C RMS should be ~229.81 V")

    def test_rms_single_element(self):
        fake = [{"v": 325.0}]
        rms = math.sqrt(sum(s["v"]**2 for s in fake) / 1)
        self.assertAlmostEqual(rms, 325.0, places=4)

    def test_rms_all_zeros(self):
        fake = [{"v": 0.0} for _ in range(100)]
        rms = math.sqrt(sum(s["v"]**2 for s in fake) / 100)
        self.assertAlmostEqual(rms, 0.0, places=6)


class TestPeakToPeak(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.samples = load_csv(CSV_PATH)

    def test_peak_to_peak_phase_A(self):
        ptp = compute_peak_to_peak(self.samples, "phase_A_voltage")
        self.assertAlmostEqual(ptp, 650.0, places=1,
            msg="Phase A peak-to-peak should be ~650.0 V")

    def test_peak_to_peak_phase_B(self):
        ptp = compute_peak_to_peak(self.samples, "phase_B_voltage")
        self.assertAlmostEqual(ptp, 649.857, places=1,
            msg="Phase B peak-to-peak should be ~649.86 V")

    def test_peak_to_peak_phase_C(self):
        ptp = compute_peak_to_peak(self.samples, "phase_C_voltage")
        self.assertAlmostEqual(ptp, 649.857, places=1,
            msg="Phase C peak-to-peak should be ~649.86 V")

    def test_peak_to_peak_simple(self):
        fake = [{"v": -1.0}, {"v": 0.0}, {"v": 1.0}]
        ptp = max(s["v"] for s in fake) - min(s["v"] for s in fake)
        self.assertAlmostEqual(ptp, 2.0, places=6)


class TestDCOffset(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.samples = load_csv(CSV_PATH)

    def test_dc_offset_phase_A(self):
        dc = compute_dc_offset(self.samples, "phase_A_voltage")
        self.assertAlmostEqual(dc, 0.0, places=3,
            msg="Phase A DC offset should be ~0 V")

    def test_dc_offset_phase_B(self):
        dc = compute_dc_offset(self.samples, "phase_B_voltage")
        self.assertAlmostEqual(dc, 0.0, places=3)

    def test_dc_offset_phase_C(self):
        dc = compute_dc_offset(self.samples, "phase_C_voltage")
        self.assertAlmostEqual(dc, 0.0, places=3)

    def test_dc_offset_constant(self):
        fake = [{"v": 2.0}, {"v": 2.0}, {"v": 2.0}]
        dc = sum(s["v"] for s in fake) / len(fake)
        self.assertAlmostEqual(dc, 2.0, places=6)

    def test_dc_offset_symmetric(self):
        fake = [{"v": -5.0}, {"v": 5.0}]
        dc = sum(s["v"] for s in fake) / len(fake)
        self.assertAlmostEqual(dc, 0.0, places=6)


class TestClipping(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.samples = load_csv(CSV_PATH)

    def test_clipped_phase_A(self):
        count = count_clipped(self.samples, "phase_A_voltage")
        self.assertEqual(count, 20,
            msg="Phase A should have exactly 20 clipped samples")

    def test_clipped_phase_B(self):
        count = count_clipped(self.samples, "phase_B_voltage")
        self.assertEqual(count, 20)

    def test_clipped_phase_C(self):
        count = count_clipped(self.samples, "phase_C_voltage")
        self.assertEqual(count, 20)

    def test_no_clipping(self):
        fake = [{"v": v} for v in [100.0, -100.0, 200.0, -200.0]]
        self.assertEqual(count_clipped(fake, "v"), 0)

    def test_boundary_clipping(self):
        fake = [{"v": 324.9001}]
        self.assertEqual(count_clipped(fake, "v"), 1)


class TestCompliance(unittest.TestCase):

    def test_compliant_normal(self):
        self.assertTrue(check_compliance(229.81))

    def test_non_compliant_low(self):
        self.assertFalse(check_compliance(206.9))

    def test_non_compliant_high(self):
        self.assertFalse(check_compliance(253.1))

    def test_boundary_low(self):
        self.assertTrue(check_compliance(207.0))

    def test_boundary_high(self):
        self.assertTrue(check_compliance(253.0))


class TestStatusByte(unittest.TestCase):

    def test_healthy(self):
        self.assertEqual(build_status_byte(0, True), 0x00)

    def test_clipping_only(self):
        self.assertEqual(build_status_byte(20, True), 0x01)

    def test_out_of_range_only(self):
        self.assertEqual(build_status_byte(0, False), 0x02)

    def test_both_faults(self):
        self.assertEqual(build_status_byte(5, False), 0x03)


class TestSystemMetrics(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.samples = load_csv(CSV_PATH)

    def test_frequency_range(self):
        freqs = [s["frequency"] for s in self.samples]
        self.assertAlmostEqual(min(freqs), 50.0, places=2)
        self.assertAlmostEqual(max(freqs), 50.0475, places=2)

    def test_mean_power_factor(self):
        mean_pf = sum(s["power_factor"] for s in self.samples) / len(self.samples)
        self.assertAlmostEqual(mean_pf, 0.9561, places=2)

    def test_mean_thd(self):
        mean_thd = sum(s["thd_percent"] for s in self.samples) / len(self.samples)
        self.assertAlmostEqual(mean_thd, 2.093, places=1)

    def test_sample_count(self):
        self.assertEqual(len(self.samples), 1000)


if __name__ == "__main__":
    unittest.main(verbosity=2)
