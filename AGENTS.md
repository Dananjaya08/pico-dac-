# Panduan Agen — Pico DAC

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Pico DAC adalah proyek USB DAC + DSP untuk Waveshare RP2350-Plus. `main`
memuat baseline bring-up, USB UAC2/CDC, dan nada uji I2S tahap 3a.
`fw/stage-oled-buttons` memiliki OLED dan empat tombol; `fw/stage3b-usb-audio`
memuat eksperimen audio USB-ke-I2S dan perpindahan 44,1/48 kHz. Per 2026-12-18,
log terbaru menunjukkan kedua rate diterima dan dilaporkan diterapkan, tanpa
counter underrun selama sekitar tiga menit, tetapi isi ring turun sekitar
5–6 frame/detik pada kedua rate. Penyebab sumber selisih laju belum diketahui;
firmware belum layak disebut stabil jangka panjang atau dipromosikan ke `main`.
Lihat `docs/HANDOVER.md`, `docs/PROGRESS.md`, dan `docs/KNOWLEDGE.md` untuk status
bukti serta roadmap terkini.

Dokumen rujukan otoritatif: `AGENTS.md` di root repositori. Isi aturan ini
disalin identik ke `.github/copilot-instructions.md`.

## Aturan kerja

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Urutan baca wajib sebelum analisis repo: `docs/HANDOVER.md`, lalu
  `docs/KNOWLEDGE.md`, kemudian dokumen desain/sumber yang terkait.
- Langkah awal: rangkum fakta, status bukti, dan ketidakpastian. Untuk tugas
  dokumentasi yang telah diminta/diotorisasi pengguna, lanjutkan tanpa meminta
  konfirmasi berulang. Untuk perubahan kode, perilaku firmware, descriptor,
  protokol, atau keputusan desain yang belum disetujui, tunggu konfirmasi
  pengguna sebelum mengubahnya.
- Pengguna memberi Codex tanggung jawab utama untuk analisis, riset, review,
  roadmap, dan pemeliharaan dokumentasi proyek. Codex dan Copilot adalah agent
  terpisah; jangan menganggap mereka dapat membaca percakapan atau hasil kerja
  satu sama lain. Ringkas konteks secara eksplisit saat handoff.
- **Atribusi dokumentasi wajib:** setiap agent yang mengubah dokumentasi harus
  menambahkan atau memperbarui penanda pada setiap bagian yang diedit dengan
  nama agent/model dan tanggal, misalnya `Editor terakhir: Codex (GPT-6),
  2026-12-18`. Jangan mengubah atribusi bagian yang tidak diedit. Jika beberapa
  agent mengubah satu bagian, catat agent terakhir dan pertahankan riwayat
  relevan bila perlu.
- Saat memperbarui status, pertahankan pemisahan **fakta dari kode/log**,
  **hitungan**, **laporan pengguna**, **hipotesis**, **keputusan**, dan
  **belum diverifikasi**. Cantumkan file log/commit/sumber serta tanggal bila
  tersedia. Jangan menaikkan hasil build menjadi verifikasi perangkat.
- Setelah perubahan dokumentasi, periksa tautan, tanggal/status yang
  bertentangan, penanda editor pada bagian yang disentuh, dan pastikan
  `.github/copilot-instructions.md` tetap identik dengan dokumen ini.
- Satu commit berisi satu perubahan kecil yang dapat diperiksa atau dibangun
  sendiri. Setelah tiap commit, laporkan hash, berkas, hasil build/tes, dan
  hal yang perlu diuji di perangkat; berhenti pada batas commit yang diminta.
- Jangan gunakan `git add -A`, `git add .`, `--force`, `git push --all`, atau
  `git push --tags`. Stage path secara eksplisit; push dengan nama cabang yang
  eksplisit. Jangan commit atau push kecuali diminta pengguna.
- Sebelum pindah cabang, pastikan tidak ada perubahan pada file yang dilacak
  (`git status` tanpa baris M/A/D/R); file tak terlacak buatan ekstensi VS Code
  tidak boleh disentuh atau di-commit. Jangan menimpa atau menghapus perubahan
  lokal yang tidak terkait.
- Jangan mengubah descriptor USB, PID, ukuran paket/FIFO, timing I2S, atau
  format JSON CDC tanpa persetujuan pengguna.
- Jalur audio realtime tidak boleh melakukan `malloc`, logging, atau operasi
  blocking.
- `main` adalah cabang stabil; eksperimen dikerjakan pada cabang tersendiri.
  Jangan mempromosikan audio tahap 3b, DSP, atau 88,2/96 kHz sebelum kriteria
  stabilitas 44,1/48 kHz disepakati dan dipenuhi.
- Klaim perangkat keras RP2350 hanya boleh dibuat dengan bukti yang sesuai;
  pinout dan wiring tetap diberi status sesuai bukti aktual.
- Jika nama telemetri firmware berubah, perbarui `tools/summarize_log.py` dan
  tes-nya dalam perubahan kode yang sama.
- Jangan meminta tester mengulang sesi panjang yang sudah memiliki log relevan.
  Analisis bukti yang tersedia dahulu; minta data baru hanya bila ada
  pertanyaan spesifik yang belum dapat diputuskan.
- Panduan alat bantu: `docs/TOOLS.md` dan `docs/WORKFLOW.md`.
