# Rencana Riset Port RP2350

**Status: stub.** Riset port belum dikerjakan. Tidak ada keputusan
implementasi, build, atau verifikasi perangkat yang dapat disimpulkan dari
dokumen ini. Pinout dan wiring board belum terverifikasi.

## Pertanyaan riset

Setiap tahap di bawah **belum dikerjakan**:

1. Verifikasi dokumen produsen dan board fisik, termasuk jalur daya, USB,
   debug, dan pinout.
2. Pilih versi Pico SDK dan stack USB; verifikasi dukungan UAC2 + CDC,
   endpoint, host yang dituju, dan batas controller.
3. Tetapkan format audio awal hanya setelah kebutuhan produk dan batas USB
   dipahami; jangan mengubah descriptor/PID tanpa persetujuan.
4. Riset PIO I2S, DMA, clock, urutan pin BCK/LRCK, dan koneksi PCM5102A.
5. Rancang buffer serta alur dua core; ukur penerimaan USB, underrun, dan
   beban DSP pada perangkat.
6. Riset penyimpanan preset, jalur console, dan opsi reset/BOOTSEL.
7. Tentukan rencana tes host serta pencatatan hasil yang membedakan build,
   verifikasi perangkat, laporan pengguna, dan hipotesis.

## Batas

- Jangan menganggap pinout atau wiring dari board lain berlaku untuk
  RP2350-Plus.
- Jangan menyatakan target USB/audio berfungsi sebelum ada bukti perangkat.
- Perubahan descriptor, PID, ukuran paket/FIFO, timing I2S, atau format CDC
  memerlukan persetujuan pengguna.
