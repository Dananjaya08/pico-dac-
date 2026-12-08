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
- Nada uji I2S 48 kHz tahap 3a pada branch `fw/stage3a-i2s-tone`:
  commit kode `5201365ce7aaa357be76cd01ca9a8092b09a9a89`, **terbuild; belum
  diuji di perangkat**. Artefak dan ukuran: lihat
  [firmware/README.md](../firmware/README.md). Audio USB ke DAC belum
  diimplementasikan.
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
   penerimaan data — **belum dikerjakan**. Nada mandiri I2S tahap 3a sudah
   terbuild pada branch eksperimen; tes perangkat tertunda.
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
3. Bring-up tahap 3a (nada uji mandiri I2S, 48 kHz): **build lulus** pada
   branch `fw/stage3a-i2s-tone`, commit
   `5201365ce7aaa357be76cd01ca9a8092b09a9a89`; **belum diuji di perangkat**.

## Tes perangkat yang tertunda

- Verifikasi fisik board, pinout, wiring, level tegangan, dan koneksi PCM5102A —
  **belum dikerjakan**.
- Nada 1 kHz kiri/2 kHz kanan, BCK/LRCK/DIN, jitter, TXSTALL, dan regresi USB
  saat I2S aktif — **belum diuji di perangkat**.
- Audio USB mengalir ke DAC, serta pengujian Android, 88.2/96 kHz, dan
  endpoint feedback — **belum dikerjakan**.
- GET/SET rate, penolakan rate di luar 44.1/48 kHz, serta log event USB di
  UART — **belum dikonfirmasi dari tes perangkat**.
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
