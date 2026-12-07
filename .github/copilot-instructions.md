# Panduan Agen — Pico DAC

Pico DAC adalah dokumentasi dan rencana port USB DAC + DSP ke Waveshare
RP2350-Plus. Target yang direncanakan adalah output PCM5102A melalui PIO I2S
dan USB UAC2 + CDC-ACM. Proyek masih pada tahap dokumentasi; firmware belum
dibuat. Pinout dan wiring board belum terverifikasi. Basis ESP32-S3 hanya
dipertahankan sebagai titik pemulihan historis.

Dokumen rujukan otoritatif: `AGENTS.md` di root repositori. Isi aturan ini
disalin identik ke `.github/copilot-instructions.md`.

## Aturan kerja

- Urutan baca pertama wajib: `docs/HANDOVER.md`, lalu `docs/KNOWLEDGE.md`,
  kemudian sumber yang terkait dengan tugas.
- Langkah 0 wajib: baca sumber terkait, rangkum fakta, klasifikasi status bukti
  dan ketidakpastian, serta tunggu konfirmasi pengguna sebelum mulai bekerja.
- Satu commit berisi satu perubahan kecil yang dapat diperiksa atau dibangun
  sendiri. Setelah tiap commit, laporkan hash, berkas, hasil build/tes, dan
  hal yang perlu diuji di perangkat; berhenti pada batas commit yang diminta.
- Jangan gunakan `git add -A`, `git add .`, `--force`, `git push --all`, atau
  `git push --tags`. Stage path secara eksplisit; push dengan nama cabang yang
  eksplisit.
- Sebelum pindah cabang, pastikan `git status` bersih.
- Jangan mengubah descriptor USB, PID, ukuran paket/FIFO, timing I2S, atau
  format JSON CDC tanpa persetujuan pengguna.
- Jalur audio realtime tidak boleh melakukan `malloc`, logging, atau operasi
  blocking.
- Bedakan status **terbuild** dari **terverifikasi di perangkat**. Jangan
  mengarang hasil tes; tulis **tidak terverifikasi** bila bukti tidak tersedia.
- `main` adalah cabang stabil. Eksperimen dikerjakan pada cabang tersendiri.
- Klaim perangkat keras RP2350 hanya boleh dibuat dengan bukti yang sesuai;
  pinout dan wiring saat ini belum terverifikasi.
