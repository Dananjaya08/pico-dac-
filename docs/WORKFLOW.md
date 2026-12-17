# Alur Kerja Agen

> Editor terakhir: Codex (GPT-6), 2026-12-18.

## Peran

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- **Pengguna** menentukan kebutuhan produk dan menyetujui perubahan yang
  berdampak pada perilaku firmware atau antarmuka USB.
- **Codex** adalah pengelola utama analisis teknis, riset, review, roadmap,
  handover, dan dokumentasi proyek sesuai arahan pengguna. Gunakan bahasa
  Indonesia yang mudah dipahami; jelaskan dampak sebelum meminta keputusan.
- **Copilot** membantu implementasi kode berdasarkan tugas/prompt yang disetujui
  pengguna. Copilot dan Codex berjalan sebagai agent terpisah; jangan
  menganggap keduanya melihat percakapan atau perubahan satu sama lain.
- **Gemini dan agent lain** dapat membantu riset, membaca log, atau memberi
  alternatif. Saran mereka adalah masukan, bukan keputusan desain atau bukti
  keberhasilan sampai diverifikasi terhadap sumber primer, repo, dan log.

## Alur tugas

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. Baca `AGENTS.md`, `docs/HANDOVER.md`, lalu `docs/KNOWLEDGE.md`; lanjutkan
   dengan dokumen desain dan sumber yang terkait.
2. Bedakan fakta dari kode/log, hitungan, laporan pengguna, hipotesis,
   keputusan, dan hal yang belum diverifikasi.
3. Untuk pekerjaan dokumentasi yang sudah diotorisasi pengguna, lakukan
   pembaruan langsung dan laporkan cakupan serta bukti. Tidak perlu meminta
   persetujuan berulang untuk penyuntingan dokumentasi rutin.
4. Untuk perubahan kode atau desain yang mengubah descriptor USB, PID,
   ukuran paket/FIFO, timing I2S, format CDC, atau perilaku firmware, rangkum
   dampak dan tunggu persetujuan pengguna sebelum mengedit.
5. Buat perubahan kecil yang mudah direview. Jangan commit atau push kecuali
   diminta; jangan menyentuh perubahan lokal yang tidak terkait.
6. Jangan meminta tester mengulang tes panjang bila log terkait sudah tersedia.
   Analisis log terlebih dahulu dan minta data baru hanya untuk pertanyaan
   spesifik yang belum terjawab.

## Atribusi dokumentasi

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Setiap agent yang mengedit dokumentasi menambahkan atau memperbarui penanda
editor pada setiap bagian yang diubah, dengan nama agent/model dan tanggal.
Contoh: `Editor terakhir: Codex (GPT-6), 2026-12-18.` Untuk bagian yang tidak
diubah, pertahankan penanda sebelumnya. Jaga sumber bukti, status verifikasi,
dan tanggal agar riwayat keputusan dapat ditelusuri.

## Status dan bukti

- Sebut build sebagai **terbuild**, bukan teruji di perangkat.
- Sebut pengamatan tester sebagai **laporan pengguna**, walaupun berasal dari
  log; pengukuran instrumen dan inferensi harus dibedakan.
- Angka ringkasan log dihitung dengan `tools/summarize_log.py`; periksa batas
  segmen, idle, reset iterasi, dan jendela parsial sebelum menafsirkan.
- Setiap perubahan nama telemetri harus menyertakan pembaruan parser dan tes
  parser dalam perubahan implementasi yang sama.
- Setelah mengedit dokumentasi, periksa tautan, atribusi, konsistensi status,
  serta keselarasan `AGENTS.md` dan `.github/copilot-instructions.md`.
