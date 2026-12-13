"""Meringkas telemetri UART Pico DAC dan menaksir drift ring dari log."""

import re, sys, collections, statistics

tok = re.compile(r'([A-Za-z_][A-Za-z0-9_/]*)=([^\s]+)')

def conv(v):
    m = re.match(r'-?\d+', v)
    if m and (len(m.group()) == len(v) or v[len(m.group())] == '/'):
        return int(m.group())
    return v.rstrip(',')

recs, cur = [], None
firmware_versions = []
for line in open(sys.argv[1], errors='replace'):
    for k, v in tok.findall(line):
        if k == 'fw' and v not in firmware_versions:
            firmware_versions.append(v)
        if k == 'iteration':
            cur = {}
            recs.append(cur)
        if cur is not None:
            cur[k] = conv(v)

if firmware_versions:
    print(f"firmware: {', '.join(firmware_versions)}")
    if len(firmware_versions) > 1:
        print(
            f"PERINGATAN: ditemukan {len(firmware_versions)} nilai fw= "
            f"(lebih dari satu firmware dalam log)"
        )
else:
    print("firmware: tidak ditemukan")
    print("PERINGATAN: tidak ditemukan nilai fw= dalam log")

if not recs:
    print('tidak ada data iteration=')
    sys.exit()

def val(r, k):
    v = r.get(k)
    return v if isinstance(v, int) else None

n = len(recs)
iteration_values = [val(r, 'iteration') for r in recs]
iteration_jumps = sum(
    1
    for previous, current in zip(iteration_values, iteration_values[1:])
    if previous is not None and current is not None and current <= previous
)
if iteration_jumps:
    print(
        "PERINGATAN: iteration tidak monoton naik; "
        f"jumlah lompatan={iteration_jumps}"
    )

fr = [val(r, 'usb_frames_total') for r in recs]
d = [None] + [(fr[i] - fr[i-1]) if fr[i] is not None and fr[i-1] is not None else None
              for i in range(1, n)]
nz = [x for x in d if x]
expected = collections.Counter(nz).most_common(1)[0][0] if nz else 0

print(f'rekaman: {n} detik | frame/detik normal: {expected}')
run = sum(1 for r in recs if r.get('state') == 'RUN')
print(f'detik state=RUN: {run}')

cls = collections.Counter()
big = []
for i in range(1, n):
    if not d[i] or not expected:
        continue
    nxt = d[i+1] if i + 1 < n else None
    prv = d[i-1]
    if not prv or not nxt:
        continue
    miss = expected - d[i]
    if miss == 0:
        cls['normal'] += 1
    elif miss == 48 or miss == 44 or miss == 45:
        cls['1 paket hilang'] += 1
    elif miss > 0 and miss % 48 == 0:
        cls['lubang >= 2 paket'] += 1
        big.append((recs[i].get('iteration'), miss // 48))
    else:
        cls['tidak teratur'] += 1
        big.append((recs[i].get('iteration'), f'miss={miss}'))
print('detik aktif per jenis:', dict(cls))
if big:
    print('lubang/tidak teratur (iterasi, ukuran paket/ms):', big[:15])

ev = []
for i in range(1, n):
    a, b = val(recs[i-1], 'underruns'), val(recs[i], 'underruns')
    if a is not None and b is not None and b > a:
        ev.append((recs[i].get('iteration'), b - a, val(recs[i], 'ring_fill_min'),
                   (expected - d[i]) // 48 if d[i] else None))
print('underrun total:', val(recs[-1], 'underruns'))
for it, dl, fmin, gap in ev:
    jenis = 'LUBANG HOST' if (fmin == 0 or (gap or 0) > 1) else 'DRIFT'
    print(f'  iter {it}: +{dl}, ring_fill_min={fmin}, paket_hilang={gap} -> {jenis}')
if len(ev) > 1:
    drift_it = [e[0] for e in ev if not (e[2] == 0 or (e[3] or 0) > 1)]
    if len(drift_it) > 1:
        gaps = [drift_it[i] - drift_it[i-1] for i in range(1, len(drift_it))]
        print('  selang antar underrun drift (detik):', gaps)

boundaries = [e[0] for e in ev]
segs, cur = [], []
for r in recs:
    it = r.get('iteration')
    if r.get('state') == 'RUN' and val(r, 'ring_fill_min') is not None:
        cur.append(r)
    if it in boundaries or r.get('state') != 'RUN':
        if len(cur) >= 20:
            segs.append(cur)
        cur = []
if len(cur) >= 20:
    segs.append(cur)
slopes = []
for s in segs:
    xs = [(x.get('uptime_ms') or 0) / 1000.0 for x in s]
    ys = [(x['ring_fill_min'] + x['ring_fill_max']) / 2 for x in s]
    xm, ym = statistics.mean(xs), statistics.mean(ys)
    den = sum((x - xm) ** 2 for x in xs)
    if den:
        slopes.append(sum((x - xm) * (y - ym) for x, y in zip(xs, ys)) / den)
if slopes and expected:
    sm = statistics.median(slopes)
    print(f'perkiraan drift: {sm:.2f} frame/s = {sm/expected*1e6:.0f} ppm '
          f'(median {len(slopes)} segmen; negatif = ring terkuras)')

for k in ('txstall', 'overruns', 'usb_unexpected_pkt_sizes', 'max_irq_us',
          'usb_gap_max_us', 'usb_gaps_over_2ms', 'rate_trim_ppm',
          'ring_fill_min', 'ring_fill_max'):
    v = [val(r, k) for r in recs if val(r, k) is not None]
    if v:
        print(f'{k}: awal={v[0]} akhir={v[-1]} min={min(v)} maks={max(v)}')
