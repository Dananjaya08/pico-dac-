# Alur Kerja Agen

- Claude: desain, review diff dari repo, verifikasi angka penting,
  persetujuan merge ke main.
- Gemini: merangkum log, memeriksa konsistensi dokumen, menyusun prompt
  Copilot untuk tugas rutin; BUKAN pengambil keputusan desain.
- Copilot: menulis kode dan dokumentasi sesuai prompt.
- Gemini harus naik ke Claude untuk: perubahan perilaku firmware, area
  terlarang (deskriptor USB, PID, program PIO, ukuran paket/FIFO, timing
  I2S, format CDC), angka yang bertentangan, dan sebelum merge ke main.
- Angka dihitung oleh skrip (tools/summarize_log.py), bukan oleh model;
  penafsiran boleh oleh model dengan empat bagian: FAKTA, HITUNGAN,
  HIPOTESIS, TIDAK TERVERIFIKASI.
- Pernyataan "lulus" hanya dari laporan pengguna (telinga atau alat).
