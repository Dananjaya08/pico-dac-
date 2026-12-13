import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "summarize_log.py"


def make_log():
    lines = []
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
            f"iteration={iteration} clk_sys=150000000 Hz "
            f"uptime_ms={iteration * 1000 + 21} oled_flush_max_us=3489"
        )
        lines.append(
            f"i2s_rate=48000 Hz dma_blocks=1000/s max_irq_us=37 txstall=0 "
            f"fifo_words=8 tone_active=0 ring_fill_min={max(0, fill - 5)} "
            f"ring_fill_max={fill} underruns={underruns} state={state} atten_db=-20"
        )
        lines.append(
            f"usb_rx_bytes/s={frame_delta * 6} usb_frames_total={frames_total} "
            f"usb_unexpected_pkt_sizes=0 overruns=0"
        )
    return "\n".join(lines) + "\n"


class SummarizeLogTests(unittest.TestCase):
    def test_synthetic_stream_classifies_gaps_and_drift(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            log_path = Path(temp_dir) / "synthetic.log"
            log_path.write_text(make_log(), encoding="utf-8")
            result = subprocess.run(
                [sys.executable, str(SCRIPT), str(log_path)],
                check=True,
                capture_output=True,
                text=True,
            )

        for expected in (
            "rekaman: 200 detik",
            "frame/detik normal: 48000",
            "LUBANG HOST",
            "DRIFT",
            "-125 ppm",
            "lubang >= 2 paket",
        ):
            with self.subTest(output=expected):
                self.assertIn(expected, result.stdout)


if __name__ == "__main__":
    unittest.main()
