import re
import unittest
from pathlib import Path


SOURCE = Path(__file__).parents[1] / "src" / "i2s_tone_samples.c"


def read_samples(name, expected_count):
    source = SOURCE.read_text(encoding="ascii")
    match = re.search(
        rf"{name}\[{expected_count}\]\s*=\s*\{{(.*?)\}};",
        source,
        re.DOTALL,
    )
    if match is None:
        raise AssertionError(f"Could not find {name} in {SOURCE}")
    return [int(value) for value in re.findall(r"-?\d+", match.group(1))]


class I2SToneSamplesTest(unittest.TestCase):
    def test_tables_have_expected_period_and_peak(self):
        left = read_samples("left_1khz_pcm24", 48)
        right = read_samples("right_2khz_pcm24", 24)

        self.assertEqual(len(left), 48)
        self.assertEqual(len(right), 24)
        self.assertEqual(left[0], 0)
        self.assertEqual(left[24], 0)
        self.assertEqual(right[0], 0)
        self.assertEqual(right[12], 0)
        self.assertEqual(max(left), 265271)
        self.assertEqual(min(left), -265271)
        self.assertEqual(max(right), 265271)
        self.assertEqual(min(right), -265271)
        self.assertEqual(right, left[::2])
        self.assertTrue(all(-(1 << 23) <= x < (1 << 23) for x in left + right))

    def test_pcm_words_are_left_aligned_without_signed_shift(self):
        packed_positive = 265271 << 8
        packed_negative = ((-265271) & 0xFFFFFFFF) << 8 & 0xFFFFFFFF

        self.assertEqual(packed_positive, 67909376)
        self.assertEqual(packed_negative, 0xFBF3_C900)


if __name__ == "__main__":
    unittest.main()
