# Progres dan Roadmap

## Snapshot

- **Phase 0 — Bootstrap dokumentasi dan tata kerja: selesai.**
- Firmware bring-up tahap 1 dan dukungan enumerasi USB tahap 2 tersedia.
- Perangkat audio Playback, port COM, echo CDC, serta format 44.1/48 kHz
  dilaporkan terlihat oleh pengguna pada tahap 2; belum diverifikasi independen.
- Firmware bring-up tahap 1: **lulus di perangkat (laporan pengguna dari log
  UART), GP15 belum dites**.
- Build Pico SDK tahap 1: **lulus**; lihat hasil build di
  [firmware/README.md](../firmware/README.md).
- Nada uji I2S 48 kHz tahap 3a (`main` @ `29d5dda`, setelah perbaikan
  `42eabe9ba4613594a850f936cc2743d4e0d89208`): **lulus di perangkat (laporan
  pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**.
  Audio USB ke DAC (tahap 3b) belum dikerjakan.
- Tahap OLED + tombol pada branch `fw/stage-oled-buttons` (commit kode
  `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`): **terbuild; belum dites di
  perangkat**. Wiring Pico fisik **belum diuji**.
- Verifikasi perangkat RP2350, pinout, dan wiring dengan alat ukur: **belum
  dilakukan**.
- Dokumen ini memisahkan status desain, build, dan tes perangkat; tidak ada
  fitur target yang dinyatakan berfungsi.

## Roadmap

1. Riset port: SDK/stack USB, PIO I2S, DMA, clocking, debug, dan validasi
   pinout/wiring — **sebagian dikerjakan** untuk enumerasi USB dan nada uji
   48 kHz; riset jalur audio USB/DSP serta verifikasi pinout/wiring tetap
   tertunda.
2. Bring-up USB UAC2 + CDC: perangkat audio Playback, port COM, echo CDC,
   serta format 44.1/48 kHz **dilaporkan terlihat oleh pengguna; belum
   diverifikasi independen**. Audio mengalir, Android, 88.2/96 kHz, dan
   feedback **belum diuji**.
3. Audio 48 kHz dari USB ke PCM5102A melalui PIO I2S; ukur underrun dan
   penerimaan data (tahap 3b) — **belum dikerjakan**. Nada mandiri I2S
   tahap 3a pada branch eksperimen berstatus **lulus di perangkat (laporan
   pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**
   (pengukuran dengan alat belum dilakukan).
4. DSP biquad float pada M33; ukur budget dan worst-case di perangkat —
   **belum dikerjakan**.
5. CDC + app: state dan kontrol tanpa desinkronisasi dengan kontrol lokal —
   **belum dikerjakan**.
6. OLED dan tombol: driver I2C1 OLED, 4 tombol debounced, dan layar uji
   pada branch `fw/stage-oled-buttons` — **terbuild; belum dites di
   perangkat** (wiring Pico fisik **belum diuji**). UX menu lengkap dan
   paritas profil dengan aplikasi — **belum dikerjakan**.
7. Evaluasi 88.2/96 kHz setelah USB, FIFO/buffer, clock, dan DSP terukur —
   **belum dikerjakan**.
8. Riset HID Consumer Control untuk volume host — **belum dikerjakan**.
9. Sinkronisasi revisi (`rev`), `get_status`, ACK echo, paritas profil, dan
   `set_all` sebagai protokol v2; belum ada perubahan perilaku protokol —
   **belum dikerjakan**.

### Urutan pekerjaan DSP

1. Smoothing gain — **belum dikerjakan**.
2. Smoothing PEQ dengan crossfade dua rantai filter dan state terpisah —
   **belum dikerjakan**.
3. Smoothing transisi preset — **belum dikerjakan**.
4. Limiter dan pembacaan puncak — **belum dikerjakan**.
5. Mode bypass — **belum dikerjakan**.
6. Tes DSP di PC — **belum dikerjakan**.
7. Filter digital — **belum dikerjakan; ditunda**.

## Status bring-up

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
     kualitas audio, Android, dan audio dari USB ke DAC (tahap 3b, belum
     dikerjakan).

4. Tahap OLED + tombol pada branch `fw/stage-oled-buttons`, commit
   `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`: **terbuild; belum dites di
   perangkat**. Driver OLED `I2C1` (`GP6`/`GP7`, `0x3C`), scan I2C boot,
   4 tombol aktif-rendah (`GP10`–`GP13`, debounce 20 ms), dan layar uji
   sambil mempertahankan nada uji I2S dan log UART; wiring Pico fisik tetap
   **belum diuji**.

## Tes perangkat yang tertunda

- Verifikasi fisik board, pinout, wiring (termasuk OLED `GP6`/`GP7` dan 4
  tombol `GP10`–`GP13`), level tegangan, dan koneksi PCM5102A — **belum diuji
  / belum dilakukan dengan alat ukur**.
- Tes perangkat tahap OLED + tombol: scan `I2C1` `0x08`–`0x77`, tampilan layar
  uji OLED (`PICO DAC`, `clk_sys` MHz, status `I2S tone`, kotak `UP DN OK BK`),
  event tombol + debounce 20 ms di UART, skenario tanpa OLED di `0x3C`, serta
  `oled_flush_max_us` dan kestabilan nada uji I2S/DMA selama pembaruan layar —
  **belum dites di perangkat**.
- Level keluaran, timing I2S terukur (tidak ada logic analyzer atau
  osiloskop), jitter, akurasi frekuensi puluhan ppm, kualitas audio, dan echo
  CDC saat I2S aktif — **belum dilakukan / belum diuji**.
- Audio USB mengalir ke DAC (tahap 3b), serta pengujian Android,
  88.2/96 kHz, dan endpoint feedback — **belum dikerjakan**.
- Penolakan rate di luar 44.1/48 kHz dan verifikasi independen event USB
  (`mount`, `set_interface`, `GET_RANGE 44100,48000`, `SET rate 48000`
  dilaporkan terlihat di log UART 2026-12-09 oleh pengguna) — **belum
  dikonfirmasi secara independen / penolakan rate belum diuji**.
- Streaming 48 kHz sambil memantau `rx_delta`/counter penerimaan, underrun,
  cushion output, dan kualitas audio — **belum dikerjakan**.
- Perubahan state bersamaan dari CDC/app dan kontrol OLED; pastikan state
  konsisten serta ukur dampak suara — **belum dikerjakan**.
- Ukur waktu DSP dan beban CPU untuk konfigurasi terberat —
  **belum dikerjakan**.
- Uji perubahan sample rate, reconnect host, dan perilaku setelah preset
  disimpan/dimuat — **belum dikerjakan**.
- Evaluasi 88.2/96 kHz hanya setelah tahap dasar selesai dan disetujui —
  **belum dikerjakan**.
- Uji HID volume hanya jika riset endpoint/PID/host menyatakan layak —
  **belum dikerjakan**.
