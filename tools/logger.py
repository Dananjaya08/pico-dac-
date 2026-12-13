"""Merekam baris dari port serial ke layar dan file teks."""

import argparse
from datetime import datetime
from pathlib import Path
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Port serial, misalnya COM13")
    parser.add_argument("--seconds", type=int, default=180, help="Durasi rekaman (default: 180)")
    parser.add_argument("--out", help="File keluaran")
    parser.add_argument("--list", action="store_true", help="Tampilkan port serial yang tersedia")
    args = parser.parse_args()

    if args.list:
        from serial.tools import list_ports

        ports = list(list_ports.comports())
        if ports:
            for port in ports:
                print(f"{port.device}\t{port.description}")
        else:
            print("Tidak ada port serial.")
        return

    if not args.port:
        parser.error("--port wajib kecuali jika menggunakan --list")
    if args.seconds <= 0:
        parser.error("--seconds harus lebih besar dari 0")

    out_path = Path(args.out) if args.out else Path(
        "logs", f"log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.txt"
    )
    out_path.parent.mkdir(parents=True, exist_ok=True)

    import serial

    try:
        with out_path.open("w", encoding="utf-8", newline="") as log_file:
            with serial.Serial(args.port, baudrate=115200, timeout=1) as port:
                deadline = time.monotonic() + args.seconds
                while time.monotonic() < deadline:
                    raw = port.readline()
                    if raw:
                        line = raw.decode("utf-8", errors="replace").rstrip("\r\n")
                        print(line, flush=True)
                        log_file.write(line + "\n")
                        log_file.flush()
    except KeyboardInterrupt:
        pass

    print(f"Log disimpan ke: {out_path}")


if __name__ == "__main__":
    main()
