"""Regression and negative checks for the independent measurements."""
import unittest
import review


class TestReview(unittest.TestCase):
    def test_sr_stage(self):
        self.assertEqual(review.paired(review.read("paired.csv")), {
            "pairs": 600, "different_crc32": 600,
            "off_ms": 6.697984, "on_ms": 36.747776, "delta_ms": 30.049792,
        })

    def test_frame_order_and_units(self):
        rows = review.read("paired.csv")
        with self.assertRaises(ValueError):
            review.paired(rows[1:])
        with self.assertRaises(ValueError):
            review.paired([rows[1]] + rows[1:])
        rows[2]["frequency_hz"] = "0"
        with self.assertRaises(ValueError):
            review.paired(rows)

    def test_region(self):
        rows = review.read("pixel-differences.csv")
        self.assertEqual(review.pixels(rows), {
            "off_repeat": 0.007, "off_medium": 42.727,
            "medium_high": 36.569, "off_high": 52.871,
        })
        self.assertEqual(set(review.pixels(rows, 0).values()), {100.0})

    def test_invalid_region(self):
        rows = review.read("pixel-differences.csv")
        rows[0]["off_high"] = "-1"
        with self.assertRaises(ValueError):
            review.pixels(rows)

    def test_full_windows(self):
        result = review.stability(review.read("windows.csv"))
        for version, n in zip(review.VERSIONS, (14045, 13932)):
            with self.subTest(sr=version):
                self.assertEqual(result[version], {
                    "complete_windows": 79, "presents": n, "evaluations": n - 1,
                    "steady_count_matches": 78, "max_faults": 0,
                    "max_bypassed": 0, "steady_local_mib": [931],
                })

    def test_fault_and_missing_window(self):
        rows = review.read("windows.csv")
        rows[-1]["faults"] = "2"
        self.assertEqual(review.stability(rows)["310.9.1"]["max_faults"], 2)
        with self.assertRaises(ValueError):
            review.stability(rows[:-1])


if __name__ == "__main__":
    unittest.main()
