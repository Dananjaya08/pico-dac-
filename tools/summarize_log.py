#!/usr/bin/env python3
"""Summarize Pico DAC UART logs, grouped by the reported or inferred rate."""

import argparse
import re
import statistics
from collections import Counter


FIELD_RE = re.compile(r"([a-zA-Z_][a-zA-Z0-9_]*)=([^\s,]+)")
FW_RE = re.compile(r"\bfw=([^\s,]+)")
ITERATION_RE = re.compile(r"\biteration=(\d+)")
RATE_EVENT_RE = re.compile(r"USB rate SET accepted=(\d+)")
SUPPORTED_RATES = (44100, 48000)


def parse_value(value):
    try:
        return int(value)
    except ValueError:
        try:
            return float(value)
        except ValueError:
            numeric_prefix = re.match(r"-?\d+", value)
            return int(numeric_prefix.group()) if numeric_prefix else value


def parse_log(path):
    records = []
    firmware_versions = []
    rate_events = []
    current_record = None

    with open(path, encoding="utf-8", errors="replace") as log_file:
        for line in log_file:
            firmware_versions.extend(FW_RE.findall(line))
            event = RATE_EVENT_RE.search(line)
            if event:
                rate_events.append((len(records), int(event.group(1))))

            fields = {
                key: parse_value(field_value)
                for key, field_value in FIELD_RE.findall(line)
            }
            if ITERATION_RE.search(line):
                current_record = fields
                records.append(current_record)
            elif current_record is not None:
                current_record.update(fields)

    return records, firmware_versions, rate_events


def value(record, key):
    return record.get(key)


def rate_from_frames(frames):
    if frames is None or frames <= 0:
        return None

    closest = min(SUPPORTED_RATES, key=lambda rate: abs(rate - frames))
    if abs(closest - frames) <= closest * 0.05:
        return closest
    return None


def infer_rates(records, rate_events):
    event_rate_by_record = {}
    for record_index, rate in rate_events:
        if rate in SUPPORTED_RATES and record_index < len(records):
            event_rate_by_record[record_index] = rate

    rates = []
    active_event_rate = None
    previous_total = None
    for index, record in enumerate(records):
        explicit_rate = value(record, "rate_hz")
        if explicit_rate not in SUPPORTED_RATES:
            explicit_rate = None

        if index in event_rate_by_record:
            active_event_rate = event_rate_by_record[index]

        total_frames = value(record, "usb_frames_total")
        frame_delta = None
        if total_frames is not None and previous_total is not None:
            if total_frames >= previous_total:
                frame_delta = total_frames - previous_total
        previous_total = total_frames

        if frame_delta is None or frame_delta == 0:
            byte_rate = value(record, "usb_rx_bytes/s")
            if byte_rate is not None and byte_rate > 0:
                frame_delta = byte_rate // 6

        inferred_rate = rate_from_frames(frame_delta)
        rates.append(explicit_rate or active_event_rate or inferred_rate)

    known_rates = [(index, rate) for index, rate in enumerate(rates) if rate]
    for index, rate in enumerate(rates):
        if rate is not None or not known_rates:
            continue
        nearest_index, nearest_rate = min(
            known_rates, key=lambda entry: (abs(entry[0] - index), entry[0] > index)
        )
        rates[index] = nearest_rate

    return rates


def classify_missing_frames(missing_frames, rate_hz):
    if missing_frames <= 0:
        return 0
    if rate_hz == 48000:
        if missing_frames % 48 == 0:
            return missing_frames // 48
        return 0
    if rate_hz == 44100:
        packets = round(missing_frames / 44.5)
        if packets >= 1 and abs(missing_frames - packets * 44.5) <= max(2, packets):
            return packets
    return 0


def frame_deltas(records):
    deltas = [None] * len(records)
    previous_total = None
    for index, record in enumerate(records):
        total = value(record, "usb_frames_total")
        if total is not None and previous_total is not None:
            if total >= previous_total:
                deltas[index] = total - previous_total
        if total is not None:
            previous_total = total

        if deltas[index] in (None, 0):
            byte_rate = value(record, "usb_rx_bytes/s")
            if byte_rate is not None and byte_rate > 0:
                deltas[index] = byte_rate // 6
    return deltas


def segment_records(records, rates):
    segments = []
    start = 0
    while start < len(records):
        rate = rates[start]
        end = start + 1
        while end < len(records) and rates[end] == rate:
            end += 1
        segments.append((rate, records[start:end]))
        start = end
    return segments


def expected_frames_per_second(records, deltas, rate_hz):
    if rate_hz:
        return rate_hz
    positive = [
        delta
        for delta in deltas
        if delta is not None and delta > 0
    ]
    if positive:
        return Counter(positive).most_common(1)[0][0]
    return rate_hz


def print_firmware_versions(versions):
    if versions:
        unique_versions = list(dict.fromkeys(versions))
        print(f"firmware: {', '.join(unique_versions)}")
        if len(unique_versions) > 1:
            print("PERINGATAN: lebih dari satu nilai firmware ditemukan")
    else:
        print("firmware: tidak ditemukan")
        print("PERINGATAN: nilai firmware fw= tidak ditemukan")


def print_iteration_warnings(records):
    iterations = [record["iteration"] for record in records if "iteration" in record]
    jumps = sum(
        1 for previous, current in zip(iterations, iterations[1:])
        if current <= previous
    )
    if jumps:
        print(
            "PERINGATAN: iteration tidak monoton naik, "
            f"jumlah lompatan={jumps} (tumpang tindih/reset)"
        )


def print_stats(records, deltas, rate_hz):
    if not records:
        return

    print(f"rekaman: {len(records)} detik/status")
    print(
        f"rate_hz: {rate_hz if rate_hz else 'tidak diketahui'}"
        + (" Hz" if rate_hz else "")
    )
    expected = expected_frames_per_second(records, deltas, rate_hz)
    if expected is not None:
        print(f"frame/detik normal: {expected}")

    fields = (
        ("ring_fill_min", "ring minimum"),
        ("ring_fill_max", "ring maksimum"),
        ("underruns", "underruns"),
        ("feedback_ppm", "koreksi feedback (ppm)"),
        ("sof", "SOF"),
        ("iso_incomplete", "iso_incomplete"),
        ("rx_delta", "rx_delta"),
        ("usb_rx_bytes/s", "byte USB/detik"),
    )
    for key, label in fields:
        values = [value(record, key) for record in records if key in record]
        if values:
            print(f"{label}: {min(values)}..{max(values)}")

    dma_blocks = [
        value(record, "dma_blocks")
        for record in records
        if value(record, "dma_blocks") is not None
    ]
    if dma_blocks:
        print(
            "dma_blocks/s: "
            f"rata-rata={statistics.mean(dma_blocks):.1f}, "
            f"min={min(dma_blocks)}, maks={max(dma_blocks)}"
        )

    div_histogram = Counter(
        value(record, "i2s_div_q8")
        for record in records
        if value(record, "i2s_div_q8") is not None
    )
    if div_histogram:
        histogram = ", ".join(
            f"{divider}: {count}"
            for divider, count in sorted(div_histogram.items())
        )
        print(f"histogram i2s_div_q8 (nilai: jumlah): {histogram}")

    dither_rate = counter_rate_per_second(records, "dither_high_blocks")
    if dither_rate is not None:
        print(f"kenaikan dither_high_blocks/detik: rata-rata={dither_rate:.1f}")

    first_underruns = value(records[0], "underruns")
    last_underruns = value(records[-1], "underruns")
    underrun_rate = counter_rate_per_second(records, "underruns")
    if first_underruns is not None and last_underruns is not None:
        if last_underruns >= first_underruns:
            print(
                "kenaikan underrun: "
                f"{last_underruns - first_underruns}"
            )
        else:
            print("kenaikan underrun: counter reset")
    if underrun_rate is not None:
        print(f"underruns/detik: rata-rata={underrun_rate:.1f}")
        if underrun_rate > 0.5:
            print("PERINGATAN: laju underrun tinggi")

    classifications = Counter()
    underrun_events = []
    for index in range(1, len(records)):
        delta = deltas[index]
        if delta is None or delta <= 0 or expected is None:
            continue
        missing = expected - delta
        if missing == 0:
            classifications["normal"] += 1
        elif missing > 0:
            packets = classify_missing_frames(missing, rate_hz)
            if packets == 1:
                classifications["1 paket hilang"] += 1
                underrun_events.append((index, missing, packets))
            elif packets > 1:
                classifications[">=2 paket hilang"] += 1
                underrun_events.append((index, missing, packets))
            else:
                classifications["selisih lain"] += 1
                underrun_events.append((index, missing, packets))
        else:
            classifications["lebih dari normal"] += 1

    if classifications:
        print("klasifikasi interval:")
        for label in (
            "normal",
            "1 paket hilang",
            ">=2 paket hilang",
            "selisih lain",
            "lebih dari normal",
        ):
            if classifications[label]:
                print(f"  {label}: {classifications[label]}")

    if underrun_events:
        print("interval dengan kemungkinan kehilangan frame:")
        for index, missing, packets in underrun_events[:20]:
            suffix = f", sekitar {packets} paket" if packets else ""
            print(
                f"  iteration={records[index].get('iteration', '?')}: "
                f"kurang {missing} frame{suffix}"
            )
        if len(underrun_events) > 20:
            print(f"  ... {len(underrun_events) - 20} interval lainnya")

    run_groups = []
    run_records = []
    for index, record in enumerate(records):
        has_ring_measurement = "ring_fill" in record or (
            "ring_fill_min" in record and "ring_fill_max" in record
        )
        if value(record, "state") in (2, "RUN") and has_ring_measurement:
            run_records.append(record)
        else:
            if run_records:
                run_groups.append(run_records)
            run_records = []
        if index > 0:
            previous = value(records[index - 1], "underruns")
            current = value(record, "underruns")
            if previous is not None and current is not None and current > previous:
                if run_records:
                    run_groups.append(run_records)
                run_records = []
    if run_records:
        run_groups.append(run_records)

    eligible_run_groups = [
        group for group in run_groups if run_duration_seconds(group) >= 20
    ]
    if not eligible_run_groups:
        print("drift: tidak cukup data (tidak ada segmen RUN >= 20 s)")
        return

    slopes = [
        slope
        for group in eligible_run_groups
        for slope in ring_fill_slopes(group)
    ]
    if slopes:
        slope = statistics.median(slopes)
        estimated_drift = slope / expected * 1_000_000 if expected else slope
        print(
            "perkiraan drift ring: "
            f"{slope:.2f} frame/detik ({estimated_drift:.1f} ppm)"
        )
    else:
        print("perkiraan drift ring: tidak tersedia (data ring tidak memadai)")


def record_time_seconds(record):
    time_ms = value(record, "uptime_ms")
    if time_ms is not None:
        return time_ms / 1000
    return value(record, "iteration")


def counter_rate_per_second(records, key):
    total_increase = 0
    total_seconds = 0
    previous_value = None
    previous_time = None

    for record in records:
        current_value = value(record, key)
        current_time = record_time_seconds(record)
        if current_value is None or current_time is None:
            previous_value = None
            previous_time = None
            continue

        if previous_value is not None and current_time > previous_time:
            increase = current_value - previous_value
            if increase >= 0:
                total_increase += increase
                total_seconds += current_time - previous_time

        previous_value = current_value
        previous_time = current_time

    if total_seconds == 0:
        return None
    return total_increase / total_seconds


def run_duration_seconds(records):
    if len(records) < 2:
        return 0
    start = record_time_seconds(records[0])
    end = record_time_seconds(records[-1])
    if start is None or end is None or end < start:
        return 0
    return end - start


def ring_fill_slopes(records):
    if len(records) < 2:
        return []

    xs = []
    ys = []
    for record in records:
        x = record_time_seconds(record)
        if x is None:
            continue
        if "ring_fill" in record:
            y = value(record, "ring_fill")
        elif "ring_fill_min" in record and "ring_fill_max" in record:
            y = (value(record, "ring_fill_min") +
                 value(record, "ring_fill_max")) / 2
        else:
            continue
        xs.append(x)
        ys.append(y)

    if len(xs) < 2:
        return []
    x_mean = statistics.mean(xs)
    y_mean = statistics.mean(ys)
    denominator = sum((x - x_mean) ** 2 for x in xs)
    if denominator == 0:
        return []
    slope = sum(
        (x - x_mean) * (y - y_mean) for x, y in zip(xs, ys)
    ) / denominator
    return [slope]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", help="path to UART log")
    args = parser.parse_args()

    records, firmware_versions, rate_events = parse_log(args.log)
    print_firmware_versions(firmware_versions)
    if not records:
        print("PERINGATAN: tidak ada baris iteration= ditemukan")
        return 1

    print_iteration_warnings(records)
    rates = infer_rates(records, rate_events)
    all_deltas = frame_deltas(records)
    offset = 0
    for segment_index, (rate_hz, segment) in enumerate(
        segment_records(records, rates), start=1
    ):
        segment_rate = rate_hz
        segment_deltas = all_deltas[offset:offset + len(segment)]
        offset += len(segment)
        print(
            f"\nsegmen {segment_index}: "
            f"rate_hz={segment_rate if segment_rate else 'tidak diketahui'}"
            + (" Hz" if segment_rate else "")
        )
        print_stats(segment, segment_deltas, segment_rate)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
