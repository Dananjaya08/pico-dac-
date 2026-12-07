# Progres dan Roadmap

## Snapshot

- **Phase 0 — Bootstrap dokumentasi dan tata kerja: selesai.**
- Firmware RP2350: **belum dibuat**.
- Build Pico SDK: **belum dilakukan**.
- Verifikasi perangkat RP2350, pinout, dan wiring: **belum dilakukan**.
- Dokumen ini memisahkan status desain, build, dan tes perangkat; tidak ada
  fitur target yang dinyatakan berfungsi.

## Roadmap

1. Riset port: SDK/stack USB, PIO I2S, DMA, clocking, debug, dan validasi
   pinout/wiring — **belum dikerjakan**.
2. Bring-up USB UAC2 + CDC dan verifikasi enumerasi di host —
   **belum dikerjakan**.
3. Audio 48 kHz PCM5102A melalui PIO I2S; ukur underrun dan penerimaan data —
   **belum dikerjakan**.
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

## Tes perangkat yang tertunda

- Verifikasi fisik board, pinout, wiring, level tegangan, dan koneksi PCM5102A —
  **belum dikerjakan**.
- Enumerasi USB UAC2 + CDC pada host yang dituju — **belum dikerjakan**.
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
