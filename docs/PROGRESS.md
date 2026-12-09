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
- Nada uji I2S 48 kHz tahap 3a pada branch `fw/stage3a-i2s-tone`
  (commit perbaikan `42eabe9ba4613594a850f936cc2743d4e0d89208` setelah
  integrasi `5201365ce7aaa357be76cd01ca9a8092b09a9a89`): **terbuild; nada
  terdengar di kedua kanal; tertukar kiri-kanan sudah diperbaiki di kode,
  belum diuji ulang di perangkat; tes 10 menit belum dilakukan**. Artefak dan
  ukuran: lihat [firmware/README.md](../firmware/README.md). Audio USB ke
  DAC belum diimplementasikan.
- Verifikasi perangkat RP2350, pinout, dan wiring: **belum dilakukan**.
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
   penerimaan data — **belum dikerjakan**. Nada mandiri I2S tahap 3a pada
   branch eksperimen berstatus **terbuild; nada terdengar di kedua kanal;
   tertukar kiri-kanan sudah diperbaiki di kode, belum diuji ulang di
   perangkat; tes 10 menit belum dilakukan**.
4. DSP biquad float pada M33; ukur budget dan worst-case di perangkat —
   **belum dikerjakan**.
5. CDC + app: state dan kontrol tanpa desinkronisasi dengan kontrol lokal —
   **belum dikerjakan**.
6. OLED: UX dan paritas profil dengan aplikasi — **belum dikerjakan**.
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
   **terbuild; nada terdengar di kedua kanal; tertukar kiri-kanan sudah
   diperbaiki di kode, belum diuji ulang di perangkat; tes 10 menit belum
   dilakukan**.
   - **Laporan pengguna 2026-12-09 (bukan pengukuran dengan alat)** pada build
     sebelum perbaikan `42eabe9`: log UART ~62 detik (`i2s_rate=48000 Hz`,
     `dma_blocks=1000/s`, `max_irq_us=1` dan `10` pada detik pertama setelah
     boot, `txstall=0`, `fifo_words=8` konstan, `tone_active=1`), log USB
     (`mount`, `set_interface`, `GET_RANGE 44100,48000`, `SET rate 48000`),
     kedua kanal bernada (dua IEM dan mikrofon dua HP dengan aplikasi analisis
     spektrum yang sama), dan temuan kiri-kanan tertukar (kiri ~2002 Hz,
     kanan ~990 Hz).
   - **Kalibrasi aplikasi analisis spektrum (laporan pengguna, 2026-12-09):**
     nada referensi 1 kHz dan 2 kHz terbaca 990 Hz dan 2002 Hz pada aplikasi
     yang sama (resolusi sekitar 1%; pergeseran berasal dari aplikasi, bukan
     clock DAC). Akurasi frekuensi lebih halus (puluhan ppm) **tidak terukur**
     (**belum diuji**).
   - **Belum dilakukan:** uji ulang urutan kanal setelah `42eabe9`, tes
     underrun 10 menit, level keluaran, timing I2S terukur (tanpa logic
     analyzer/osiloskop), jitter, kualitas audio, Android, dan audio USB ke
     DAC.

## Tes perangkat yang tertunda

- Verifikasi fisik board, pinout, wiring, level tegangan, dan koneksi PCM5102A
  dengan alat ukur — **belum dikerjakan** (belum ada pengukuran dengan alat).
- Uji ulang di perangkat sesudah perbaikan `42eabe9` bahwa kiri 1 kHz dan
  kanan 2 kHz, tes underrun 10 menit (`txstall=0`), level keluaran, timing I2S
  terukur (tidak ada logic analyzer/osiloskop), jitter, akurasi frekuensi
  puluhan ppm, kualitas audio, dan echo CDC saat I2S aktif — **belum
  dilakukan / belum diuji di perangkat**.
- Audio USB mengalir ke DAC, serta pengujian Android, 88.2/96 kHz, dan
  endpoint feedback — **belum dikerjakan**.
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
