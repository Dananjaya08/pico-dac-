import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "summarize_log.py"


def make_log():
    lines = ["Pico DAC USB and I2S tone initialized fw=test-build"]
    frames_total = 0
    underruns = 0
    state = "PREFILL"
    fill = 0

    for iteration in range(1, 201):
        frame_delta = 0
        if iteration >= 20:
            frame_delta = 48000
            if iteration > 20 and (iteration - 20) % 8 == 0:
                frame_delta -= 48
            if iteration == 100:
                frame_delta -= 816
            frames_total += frame_delta

            if state == "RUN":
                fill -= 6
                if iteration == 100:
                    fill = 0
                if fill < 48:
                    underruns += 1
                    state = "PREFILL"
            else:
                fill = min(384, fill + 48)
                if fill == 384:
                    state = "RUN"
        else:
            frame_delta = 0

        if iteration == 20:
            fill = 384
            state = "RUN"

        lines.append(
            f"iteration={iteration} fw=test-build clk_sys=150000000 Hz "
            f"uptime_ms={iteration * 1000 + 21} oled_flush_max_us=3489"
        )
        lines.append(
            f"i2s_rate=48000 Hz dma_blocks=1000/s max_irq_us=37 txstall=0 "
            f"fifo_words=8 tone_active=0 ring_fill_min={max(0, fill - 5)} "
            f"ring_fill_max={fill} ring_fill={fill} underruns={underruns} "
            f"state={state} atten_db=-20"
        )
        lines.append(
            f"usb_rx_bytes/s={frame_delta * 6} usb_frames_total={frames_total} "
            f"usb_unexpected_pkt_sizes=0 overruns=0 feedback_ppm=125"
        )
    return "\n".join(lines) + "\n"


def make_rate_transition_log():
    lines = ["Pico DAC USB and I2S tone initialized fw=rate-test"]
    frames_total = 0
    for iteration in range(1, 241):
        rate_hz = 44100 if iteration <= 120 else 48000
        frames_total += rate_hz
        lines.append(f"iteration={iteration} fw=rate-test")
        lines.append(
            f"rate_hz={rate_hz} usb_rx_bytes/s={rate_hz * 6} "
            f"usb_frames_total={frames_total} underruns=0 state=2 "
            f"ring_fill={384 + iteration}"
        )
    return "\n".join(lines) + "\n"


def make_44100_metrics_log():
    lines = ["Pico DAC USB and I2S tone initialized fw=metrics-test"]
    for iteration in range(1, 11):
        dither_high_blocks = iteration * 662
        divider = 6802 if iteration % 2 else 6803
        lines.append(
            f"iteration={iteration} fw=metrics-test uptime_ms={iteration * 1000}"
        )
        lines.append(
            "rate_hz=44100 dma_blocks=918/s "
            f"i2s_div_q8={divider} dither_high_blocks={dither_high_blocks} "
            f"underruns=0 state=RUN ring_fill={1000 - iteration}"
        )
    return "\n".join(lines) + "\n"


def make_high_underrun_rate_log():
    lines = ["Pico DAC USB and I2S tone initialized fw=underrun-test"]
    underruns = 0
    for iteration in range(1, 12):
        if iteration > 1:
            underruns += 3 if iteration <= 4 else 2
        lines.append(
            f"iteration={iteration} fw=underrun-test uptime_ms={iteration * 1000}"
        )
        lines.append(
            "rate_hz=48000 dma_blocks=1000/s i2s_div_q8=6250 "
            f"dither_high_blocks=0 underruns={underruns} state=RUN "
            f"ring_fill={2000 - iteration}"
        )
    return "\n".join(lines) + "\n"


class SummarizeLogTests(unittest.TestCase):
    def run_summarizer(self, text):
        with tempfile.TemporaryDirectory() as temp_dir:
            log_path = Path(temp_dir) / "synthetic.log"
            log_path.write_text(text, encoding="utf-8")
            return subprocess.run(
                [sys.executable, str(SCRIPT), str(log_path)],
                check=True,
                capture_output=True,
                text=True,
            ).stdout

    def test_synthetic_stream_classifies_gaps_and_drift(self):
        output = self.run_summarizer(make_log())

        for expected in (
            "rekaman: 200 detik/status",
            "frame/detik normal: 48000",
            "koreksi feedback (ppm): 125..125",
            "firmware: test-build",
            ">=2 paket hilang: 1",
            "perkiraan drift ring:",
            "-125.0 ppm",
        ):
            with self.subTest(output=expected):
                self.assertIn(expected, output)
        self.assertNotIn("PERINGATAN", output)

    def test_multiple_firmware_values_warn(self):
        log = (
            "Pico DAC USB and I2S tone initialized fw=build-a\n"
            "iteration=1 fw=build-a usb_frames_total=0\n"
            "iteration=2 fw=build-b usb_frames_total=48000\n"
        )

        output = self.run_summarizer(log)

        self.assertIn("firmware: build-a, build-b", output)
        self.assertIn("PERINGATAN:", output)
        self.assertIn("lebih dari satu nilai firmware", output)

    def test_non_monotonic_iterations_warn_with_jump_count(self):
        iterations = list(range(1, 51)) + list(range(20, 31))
        log = "".join(
            f"iteration={iteration} fw=build-a usb_frames_total={index * 48000}\n"
            for index, iteration in enumerate(iterations)
        )

        output = self.run_summarizer(log)

        self.assertIn(
            "PERINGATAN: iteration tidak monoton naik, jumlah lompatan=1",
            output,
        )

    def test_clean_log_has_no_warnings(self):
        output = self.run_summarizer(make_log())

        self.assertIn("firmware: test-build", output)
        self.assertNotIn("PERINGATAN", output)

    def test_rate_change_splits_analysis_into_two_segments(self):
        output = self.run_summarizer(make_rate_transition_log())

        for expected in (
            "segmen 1: rate_hz=44100 Hz",
            "frame/detik normal: 44100",
            "segmen 2: rate_hz=48000 Hz",
            "frame/detik normal: 48000",
        ):
            with self.subTest(output=expected):
                self.assertIn(expected, output)

    def test_rate_change_events_are_used_when_rate_field_is_absent(self):
        log = (
            "iteration=1 usb_frames_total=0 usb_rx_bytes/s=0\n"
            "USB rate SET accepted=44100\n"
            "iteration=2 usb_frames_total=44100 usb_rx_bytes/s=264600\n"
            "iteration=3 usb_frames_total=88200 usb_rx_bytes/s=264600\n"
        )

        output = self.run_summarizer(log)

        self.assertIn("segmen 1: rate_hz=44100 Hz", output)
        self.assertIn("frame/detik normal: 44100", output)

    def test_44100_segment_reports_dma_divider_and_dither_metrics(self):
        output = self.run_summarizer(make_44100_metrics_log())

        for expected in (
            "segmen 1: rate_hz=44100 Hz",
            "dma_blocks/s: rata-rata=918.0, min=918, maks=918",
            "histogram i2s_div_q8 (nilai: jumlah): 6802: 5, 6803: 5",
            "kenaikan dither_high_blocks/detik: rata-rata=662.0",
            "underruns/detik: rata-rata=0.0",
        ):
            with self.subTest(output=expected):
                self.assertIn(expected, output)

    def test_high_underrun_rate_warns_and_short_run_has_no_drift(self):
        output = self.run_summarizer(make_high_underrun_rate_log())

        self.assertIn("underruns/detik: rata-rata=2.3", output)
        self.assertIn("PERINGATAN: laju underrun tinggi", output)
        self.assertIn(
            "drift: tidak cukup data (tidak ada segmen RUN >= 20 s)",
            output,
        )


if __name__ == "__main__":
    unittest.main()
