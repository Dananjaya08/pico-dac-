# Pico DAC

Pico DAC adalah proyek port USB DAC + DSP menuju Waveshare RP2350-Plus.
Firmware bring-up USB tahap 1 dan 2 ada di `main`; branch
`fw/stage3a-i2s-tone` menambahkan nada uji I2S 48 kHz yang sudah terbuild,
tetapi **belum diuji di perangkat**. Audio USB belum dialirkan ke DAC.

Wiring Pico dan perilaku hardware tetap **tidak terverifikasi**. Basis ESP32-S3
dipertahankan sebagai titik pemulihan historis, bukan implementasi target.

Dokumentasi:

- [Firmware dan hasil build/tes](firmware/README.md)
- [Handover](docs/HANDOVER.md)
- [Arsitektur rencana](docs/ARCHITECTURE.md)
- [Progres](docs/PROGRESS.md)
- [Pengetahuan](docs/KNOWLEDGE.md)
- [Protokol CDC](docs/PROTOCOL.md)
