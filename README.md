# Pico DAC

Pico DAC adalah proyek USB DAC + DSP untuk Waveshare RP2350-Plus. `main`
memuat baseline bring-up, USB UAC2/CDC, dan nada uji I2S tahap 3a.
`fw/stage3b-usb-audio` memuat playback USB-ke-I2S 44,1/48 kHz. Log terbaru
menunjukkan kedua rate diterima dan dilaporkan diterapkan tanpa underrun selama
rekaman sekitar tiga menit, tetapi ring turun sekitar 5–6 frame/detik pada
keduanya. Penyebab selisih laju belum diketahui; stabilitas jangka panjang
belum terbukti. Jangan lanjut ke DSP atau 88,2/96 kHz sebelum masalah
rate-matching 44,1/48 kHz diselesaikan dan baseline disepakati.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Pengukuran fisik wiring, clock, dan keluaran audio tetap belum dilakukan.
Fungsi OLED/tombol tertentu dilaporkan pengguna berjalan, tetapi itu bukan
verifikasi seluruh hardware. Basis ESP32-S3 dipertahankan sebagai referensi
historis, bukan implementasi target.

Dokumentasi:

- [Firmware dan hasil build/tes](firmware/README.md)
- [Handover](docs/HANDOVER.md)
- [Progres dan roadmap](docs/PROGRESS.md)
- [Desain audio USB tahap 3b](docs/STAGE3B_DESIGN.md)
- [Arsitektur rencana](docs/ARCHITECTURE.md)
- [Pengetahuan](docs/KNOWLEDGE.md)
- [Protokol CDC](docs/PROTOCOL.md)
