# Progres dan Roadmap

## Snapshot (diperbarui 2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- `main` tetap baseline stabil proyek saat ini: bring-up, USB UAC2/CDC, dan
  nada uji I2S 48 kHz. Jangan anggap ini sudah memiliki audio USB passthrough.
- `fw/stage-oled-buttons` memiliki OLED dan empat tombol; laporan pengguna
  2026-12-10 menyatakan fungsi dasar tampil/tekan berjalan. Menu penuh,
  long-press, dan tes lama bersamaan audio belum dilaporkan.
- `fw/stage3b-usb-audio` mengalirkan USB audio ke I2S dan mendukung rate
  44,1/48 kHz menurut source/build. Dua log terbaru melaporkan rate diterima
  dan diterapkan oleh software. Belum ada verifikasi clock fisik.
- Log 44,1/48 kHz menunjukkan nol counter underrun selama sekitar 179/181
  detik RUN, tetapi ring turun sekitar 5-6 frame/detik pada keduanya
  (sekitar 119 ppm dari perhitungan parser). Ini membuat stabilitas jangka
  panjang **belum terbukti** dan rate-matching menjadi hambatan utama.
- Prioritas sekarang: audit baca-saja sinkronisasi USB-I2S dan buffer yang
  benar-benar dikendalikan. Audit source menemukan descriptor Adaptive tanpa
  feedback, sedangkan clock I2S hanya disetel nominal dan tidak mengikuti
  occupancy ring. Kandidat awal adalah trim lokal yang sesuai dengan Adaptive;
  explicit feedback memerlukan desain asynchronous dan descriptor/endpoint
  berbeda. Solusi belum dipilih. Jangan lanjut ke DSP atau 88,2/96 kHz sebelum
  stabilisasi 44,1/48 kHz.
- Semua laporan perangkat tetap diberi label **laporan pengguna**, bukan
  pengukuran independen. Status terbuild tidak sama dengan status teruji.

## Temuan playback USB 44,1 kHz lama (2026-12-10)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Pengguna sebelumnya melaporkan playback Android USB exclusive 44,1 kHz tersendat.
Pada firmware baseline lama `e724ceb`, kode menerima rate USB tetapi tidak
mengganti divider I2S dari 48 kHz; itu menjelaskan dugaan percepatan suara untuk
firmware **lama** saja. Jangan gunakan hipotesis lama itu untuk menjelaskan dua
log terbaru: di log baru, SET_CUR 44100 diterima dan telemetry software
mencatat `I2S rate applied=44100 Hz`. Rincian historis dan batas bukti ada di
[KNOWLEDGE.md](KNOWLEDGE.md).

## Status audio USB ke DAC tahap 3b (log terbaru diterima 2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

| Temuan | Status bukti |
|---|---|
| `win_441khz.txt`: SET_CUR 44100 accepted; `I2S rate applied=44100`; USB sekitar 264600 B/s; DMA sekitar 918.9 blok/s; dither sekitar 662.5/s. | Terlihat di log UART pengguna; rate terapan adalah telemetry software, bukan clock meter. |
| `win_48khz.txt`: SET_CUR 48000 accepted; USB 288000 B/s; DMA sekitar 1000 blok/s. | Terlihat di log UART pengguna; jendela awal stream parsial tidak dihitung sebagai kehilangan ratusan paket. |
| Counter underrun, overrun, TXSTALL, ukuran paket anomali, dan USB gap >2 ms tidak meningkat selama segmen playback yang direkam. | Terlihat di log pengguna; bukan jaminan tidak ada semua jenis gangguan terdengar atau jaminan jangka panjang. |
| Ring menurun sekitar `-5.25 frame/s` (`-119.0 ppm`) pada 44,1 kHz dan `-5.73 frame/s` (`-119.4 ppm`) pada 48 kHz. | Estimasi `tools/summarize_log.py` dari regresi titik tengah min/max per jendela; tren occupancy, bukan pengukuran clock atau rata-rata fill kontinu. Klasifikasi kemungkinan satu paket kurang bukan bukti paket fisik hilang. |
| Kedua log menunjukkan `fw=95db8bf-dirty`. | Mengidentifikasi source berbasis HEAD `95db8bf` dengan perubahan lokal; bukan build bersih/reproducible ID. |

**Kesimpulan kerja:** masalah lama tetap menghantui dalam bentuk tren penurunan
ring yang serupa di ESP32 dan Pico, tetapi sumber teknis spesifik belum terbukti.
Jangan menyimpulkan RP2350 bermasalah atau menyalahkan satu clock tanpa audit /
pengukuran sesuai. Lihat [HANDOVER.md](HANDOVER.md) dan
[KNOWLEDGE.md](KNOWLEDGE.md) untuk interpretasi rinci.

## Roadmap

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. **Audit arsitektur rate-matching (baca-saja) — source selesai:** descriptor
   menyatakan Adaptive, feedback endpoint tidak ada/disabled, dan jalur callback
   memindahkan paket dari FIFO TinyUSB 288 byte ke ring aplikasi 4096 frame.
   Clock I2S menerapkan rate nominal dari SET_CUR tanpa koreksi berkelanjutan.
   Estimasi ring dari parser adalah proxy titik tengah min/max per jendela.
2. **Tentukan solusi bersama pengguna:** kandidat paling selaras dengan
   descriptor saat ini adalah trim I2S lokal berbasis occupancy ring. Alternatif
   explicit feedback berarti merancang sink asynchronous dan mengubah
   descriptor/endpoint. Bandingkan stabilitas, host, dampak timing/audio, dan
   telemetry sebelum memilih; belum ada solusi yang disetujui.
3. **Stabilkan playback 44,1/48 kHz tanpa DSP:** perubahan kecil di branch
   eksperimen; jangan mengubah descriptor, PID, FIFO/paket, timing I2S, atau
   format CDC tanpa persetujuan. Tentukan kriteria stabilitas sebelum klaim
   siap. Jangan minta tes panjang baru sebelum ada build/pertanyaan spesifik.
4. **Siapkan baseline produk:** setelah rate-matching lulus kriteria, hilangkan
   nada uji untuk mode produk dan gunakan OLED/empat tombol tanpa mengganggu
   audio. Verifikasi desain UI terpisah dari kerja rate-matching.
5. **Promosikan baseline tanpa DSP ke `main`** hanya setelah perubahan direview
   dan bukti yang disepakati lengkap. `main` tidak otomatis berubah hanya
   karena branch eksperimen berjalan.
6. **Branch DSP 44,1/48 kHz:** terapkan filter/smoothing dan ukur beban serta
   worst-case setelah baseline audio stabil.
7. **Branch eksperimen 88,2/96 kHz:** evaluasi descriptor, endpoint/FIFO,
   payload, I2S/clock, feedback, SRAM dan beban DSP. Jangan menganggap hitungan
   payload saja sebagai bukti dukungan.
8. Fitur lain (CDC/app, preset, HID volume, sinkronisasi state) dijadwalkan
   setelah prioritas audio dan keputusan produk terkait.

### Urutan pekerjaan DSP (setelah baseline audio 44,1/48 kHz stabil)

> Editor terakhir: Codex (GPT-6), 2026-12-18.


1. Smoothing gain — **belum dikerjakan**.
2. Smoothing PEQ dengan crossfade dua rantai filter dan state terpisah —
   **belum dikerjakan**.
3. Smoothing transisi preset — **belum dikerjakan**.
4. Limiter dan pembacaan puncak — **belum dikerjakan**.
5. Mode bypass — **belum dikerjakan**.
6. Tes DSP di PC — **belum dikerjakan**.
7. Filter digital — **belum dikerjakan; ditunda**.

## Status bring-up

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. Bring-up tahap 1 (clock dan UART): **lulus di perangkat (laporan pengguna
   dari log UART), GP15 belum dites**.
2. Bring-up tahap 2 (USB UAC2 + CDC): perangkat audio Playback, port COM,
   echo CDC, dan format 44.1/48 kHz **dilaporkan terlihat pengguna pada
   2026-12-08; belum diverifikasi independen**. Log UART tidak dapat
   dipastikan.
3. Bring-up tahap 3a (nada uji mandiri I2S, 48 kHz) pada branch
   `fw/stage3a-i2s-tone`, commit `42eabe9ba4613594a850f936cc2743d4e0d89208`:
   **lulus di perangkat (laporan pengguna): nada kiri 1 kHz dan kanan 2 kHz,
   tes 10 menit tanpa underrun**.
   - **Laporan pengguna 2026-12-09 (bukan pengukuran dengan alat)** setelah
     flash build `42eabe9`:
     - Tes telinga: kiri 1 kHz dan kanan 2 kHz (tidak tertukar lagi;
       **terkonfirmasi pengguna**).
     - Tes 10 menit: log UART disimpan ke file lewat skrip serial 600 detik;
       hitungan pengguna mencatat `602` baris status dengan `txstall=0`, `0`
       baris dengan `txstall >= 1`, dan `602` baris `dma_blocks=1000/s`.
       `txstall` adalah penghitung kumulatif sejak boot
       (`firmware/src/i2s_tone.c` baris 161–165: membaca bit `TXSTALL` milik
       PIO `FDEBUG`, membersihkannya, menambah penghitung), jadi `0` berarti
       tidak ada peristiwa FIFO kosong selama run.
   - **Riwayat uji awal sebelum perbaikan `42eabe9` (2026-12-09):** log UART
     ~62 detik (`i2s_rate=48000 Hz`, `dma_blocks=1000/s`, `max_irq_us=1` dan
     `10` pada detik pertama setelah boot, `txstall=0`, `fifo_words=8`
     konstan, `tone_active=1`), log USB (`mount`, `set_interface`,
     `GET_RANGE 44100,48000`, `SET rate 48000`), temuan awal kiri-kanan
     tertukar (~2002 Hz kiri, ~990 Hz kanan lewat dua IEM/mikrofon dua HP
     dan aplikasi spektrum), serta kalibrasi aplikasi spektrum (referensi
     1/2 kHz juga terbaca 990/2002 Hz pada resolusi ~1%; pergeseran berasal
     dari aplikasi, bukan clock DAC).
   - **Tetap BELUM dilakukan:** level keluaran, timing I2S terukur (tidak ada
     logic analyzer atau osiloskop), jitter, akurasi frekuensi puluhan ppm,
     dan kualitas audio terukur. Playback USB ke DAC sudah direkam dalam log
     tahap 3b di atas; kestabilan jangka panjang dan kualitas dengarnya tetap
     belum terbukti.

4. Tahap OLED + tombol pada branch `fw/stage-oled-buttons` (`134aca4` / commit
   kode `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`): **lulus di perangkat
   (laporan pengguna)**.
   - **Laporan pengguna 2026-12-10 (bukan pengukuran dengan alat):**
     - Log UART saat boot: `"I2C1 scan (0x08-0x77, SDA=GP6, SCL=GP7): 0x3C"`
       dan `"OLED SSD1306/SSD1315 initialized at 0x3C"`. Wiring OLED `SDA=GP6`
       dan `SCL=GP7` berfungsi.
     - Tombol `UP` (`GP10`), `DOWN` (`GP11`), `OK` (`GP12`), `BACK` (`GP13`):
       setiap tekan dan lepas menghasilkan satu event `press` dan satu event
       `release` di UART, tanpa event ganda akibat pantulan.
     - Selama OLED dan tombol aktif, baris status I2S tetap `txstall=0`,
       `dma_blocks=1000/s` (dua jendela `1003/s` dan `997/s` yang saling
       meniadakan adalah jitter batas jendela log), `max_irq_us=1`,
       `tone_active=1`.
     - `oled_flush_max_us=3489` (flush satu halaman 128 byte pada I2C 400 kHz,
       kira-kira 3,5 ms). Flush memblokir loop utama sekitar 3,5 ms per
       halaman dan harus dipertimbangkan saat tahap 3b menambah beban di loop
       utama.
     - Pengguna melaporkan `"semua berjalan dengan baik"`. Layar menampilkan
       judul dan indikator tombol: **teks tegak**.
   - **Tetap BELUM dilakukan:** tes lama (jam-jaman) OLED dan tombol bersamaan
     dengan streaming USB tahap 3b, Android, tombol tekan lama (long press),
     antarmuka menu, serta dampak flush OLED terhadap kestabilan audio.

## Bukti/perangkat yang masih tertunda

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Log 44,1/48 kHz sudah diterima dan dianalisis; jangan meminta pengulangan
  sesi yang sama sekarang. Build log bertanda `95db8bf-dirty`, dan tren ring
  masih memerlukan audit/solusi rate-matching sebelum kriteria stabilitas bisa
  dinilai.
- Setelah solusi disetujui/diimplementasikan: uji perangkat untuk memastikan
  rate-matching, tren ring, underrun/overrun, dan playback pada host sasaran
  sesuai kriteria yang disepakati. Durasi dan acceptance threshold belum
  ditentukan.
- Verifikasi fisik pinout/wiring, level keluaran, timing I2S, jitter dan
  akurasi frekuensi dengan alat yang sesuai: belum dilakukan. Wiring OLED
  GP6/GP7 dan tombol GP10-GP13 dilaporkan berfungsi pengguna pada 2026-12-10;
  jangan menggeneralisasi laporan itu ke seluruh board/audio wiring.
- Tes jangka lama OLED/tombol bersamaan dengan audio USB, ketiadaan OLED,
  long-press dan menu penuh: belum dilaporkan.
- Penolakan rate di luar 44,1/48 kHz; reconnect/suspend-resume; perubahan
  sample rate saat streaming; konsistensi state app/CDC/OLED: belum diuji.
- 88,2/96 kHz, endpoint feedback, DSP/performance worst-case, serta HID volume
  belum dikerjakan; semuanya menunggu stabilisasi dasar dan keputusan desain.
