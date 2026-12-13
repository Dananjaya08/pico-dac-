# Alat Bantu

Skrip proyek berada di `tools/`. Semua contoh perintah dijalankan dari root
repositori dengan Python 3.

## Meringkas log UART

```powershell
python tools/summarize_log.py path\ke\log.txt
```

Parser membaca token `key=value` dari setiap baris. Token-token dikumpulkan
menjadi satu rekaman setiap kali ditemukan `iteration=`; karena itu log status
firmware yang memisahkan satu detik ke beberapa baris dapat diproses bersama.
Tidak diperlukan pustaka pihak ketiga.

Kolom yang digunakan:

- `iteration`: awal rekaman per detik.
- `usb_frames_total`: delta kumulatif untuk menentukan laju frame normal dan
  mendeteksi interval paket hilang.
- `state`: menghitung rekaman ketika audio berada di `RUN`.
- `underruns` dan `ring_fill_min`: mendeteksi kejadian underrun dan
  membedakan indikasi lubang host dari drift ring.
- `ring_fill_min`, `ring_fill_max`, `uptime_ms`: perkiraan tren fill ring dari
  segmen `RUN` dengan setidaknya 20 rekaman.
- `txstall`, `overruns`, `usb_unexpected_pkt_sizes`, `max_irq_us`,
  `usb_gap_max_us`, `usb_gaps_over_2ms`, `rate_trim_ppm`, `ring_fill_min`, dan
  `ring_fill_max`: ringkasan nilai awal, akhir, minimum, dan maksimum jika
  kolom tersedia.

Skrip menampilkan hitungan dan estimasi dari data log, bukan verifikasi
perangkat independen. Tafsirkan hasil dengan membedakan fakta, hitungan,
hipotesis, dan hal yang tidak terverifikasi.

## Merekam port serial

Pyserial adalah satu-satunya dependensi eksternal:

```powershell
python -m pip install pyserial
```

Daftar port yang tersedia:

```powershell
python tools/logger.py --list
```

Rekam port selama 180 detik (default):

```powershell
python tools/logger.py --port COM13
```

Ubah durasi atau file keluaran:

```powershell
python tools/logger.py --port COM13 --seconds 600 --out logs\test-10-menit.txt
```

Jika `--out` tidak diberikan, file dibuat sebagai
`logs/log_<YYYYmmdd_HHMMSS>.txt`. Folder `logs/` dibuat otomatis dan
diabaikan Git. Setiap baris ditampilkan di terminal dan ditulis langsung ke
file. Tekan Ctrl+C untuk menghentikan dengan rapi; nama file dicetak saat
program selesai. Logger menggunakan 115200 baud untuk UART firmware proyek.

## Memeriksa dokumen

```powershell
python tools/check_docs.py
```

Pemeriksa memvalidasi tautan relatif dan jangkar baris `#L<n>` dalam seluruh
file Markdown repo, kecuali `docs/legacy-esp32/` yang tautannya berasal dari
struktur historis. Ia juga memverifikasi bahwa `AGENTS.md` dan
`.github/copilot-instructions.md` cocok setelah awalan `../docs/` pada salinan
`.github` dinormalisasi menjadi `docs/`; perbedaan lainnya dicetak dan
menghasilkan kode keluar non-zero. Ia mencetak klaim yang memuat kata “lulus”,
“terverifikasi”, “berfungsi”, atau “aman” untuk tinjauan manual. Klaim tersebut
hanya dilaporkan, tidak dinilai atau diubah. Kode keluar `0` berarti tidak
ditemukan tautan relatif rusak maupun perbedaan instruksi; klaim yang
dilaporkan tidak mengubah kode keluar.
