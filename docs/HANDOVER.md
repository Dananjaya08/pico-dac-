# Handover Pico DAC

## Ringkasan

Pico DAC adalah proyek port USB DAC + DSP ke Waveshare RP2350-Plus. Firmware
bring-up tahap 1 dan USB UAC2 + CDC tahap 2 sudah terbuild. Pengguna
melaporkan hasil perangkat tahap 1 dari UART dan enumerasi/CDC tahap 2 pada
2026-12-08; keduanya belum diverifikasi independen. Branch `fw/stage3a-i2s-tone` menambahkan nada uji I2S 48 kHz: **lulus di
perangkat (laporan pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit
tanpa underrun**. Pada laporan pengguna 2026-12-09 (bukan pengukuran dengan
alat), uji awal sebelum `42eabe9` menunjukkan kiri/kanan tertukar; setelah
perbaikan urutan kata di `42eabe9` diflash, tes telinga mengonfirmasi kiri
1 kHz dan kanan 2 kHz (**terkonfirmasi pengguna**) dan skrip serial 600 detik
mencatat `602` baris status dengan `txstall=0` (`0` baris `txstall >= 1`)
serta `602` baris `dma_blocks=1000/s`. **Tetap BELUM dilakukan:** level
keluaran, timing I2S terukur (tidak ada logic analyzer atau osiloskop), jitter,
akurasi frekuensi puluhan ppm, kualitas audio, Android, dan audio dari USB ke
DAC (tahap 3b, belum dikerjakan). Wiring dan level sinyal Pico tetap **tidak
terverifikasi dengan alat ukur**. Klaim spesifikasi produsen, risiko, dan
batas buktinya serta catatan tahap 3b (kata FIFO pertama keluar di kanan, jadi
jalur USB L/R harus ditukar lewat satu fungsi tunggal) dirangkum di
[KNOWLEDGE.md](KNOWLEDGE.md).

Build tahap 3a terbaru pada commit `42eabe9ba4613594a850f936cc2743d4e0d89208`
memakai Pico SDK 2.3.1 dan Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc`
15.2.1 20251203); `.text` 37.688 B, `.data` 0 B, `.bss` 4.508 B, UF2
68.096 B, tanpa warning/error. Status rinci build dan laporan tes ada di
[firmware/README.md](../firmware/README.md).

## Peta repositori

- [`README.md`](../README.md) — pengantar singkat dan status proyek.
- [`AGENTS.md`](../AGENTS.md) dan
  [`copilot-instructions.md`](../.github/copilot-instructions.md) — aturan
  kerja agen yang identik.
- [`docs/`](.) — dokumentasi proyek saat ini.
- [`docs/legacy-esp32/`](legacy-esp32/) — dokumen historis, jangan diedit.
- [`windows-app/`](../windows-app/) — salinan source app lama; kode tidak
  diubah, filter PID masih perlu disesuaikan sebelum penggunaan target.
- [`reference/esp32/`](../reference/esp32/) — sumber firmware lama untuk
  referensi saja, tidak dibuild.
- [`RP2350_PORT_PLAN.md`](RP2350_PORT_PLAN.md) — rencana port, keputusan clock,
  dan daftar pertanyaan/tes yang belum dijawab.
- [`firmware/`](../firmware/) — firmware tahap 1/2 dan implementasi nada uji
  eksperimen tahap 3a.

Tautan relatif di dalam docs/legacy-esp32/ berasal dari struktur repo lama dan tidak dipelihara.

## Board dan batas bukti

Board target adalah Waveshare RP2350-Plus, dilaporkan memiliki RP2350A dan
flash 16 MB. Detail spesifikasi yang dikutip dari produsen serta status
verifikasinya tercatat di [KNOWLEDGE.md](KNOWLEDGE.md). Halaman produsen
dilaporkan dibaca 2026-12-06; pengambilan ulang pada 2026-12-07 tidak berhasil.
Pengguna menyatakan modul PCM5102A dan OLED sama dengan proyek ESP dan memberi
mapping rencana Pico. Wiring fisik Pico, level sinyal, dan koneksi PCM5102A
tetap **tidak terverifikasi**. Jangan menyatakan board atau jalur audio
berfungsi.

## Titik pulang repo lama

Repo historis: [Dananjaya08/HIFI-Dac](https://github.com/Dananjaya08/HIFI-Dac).
Sumber hanya dibaca lewat Git dan tidak diubah.

| Ref | Hash | Peran historis |
|---|---|---|
| `main` | `31f96764e9cf75ef32f5bc2a08056b615111df00` | Baseline firmware lama; laporan perangkat berlaku hanya untuk ESP32-S3. |
| `feature/dsp-smoothing` | `9240558f211a155c56daa7fc0d1ed9b4d0aabc27` | Perubahan DSP/telemetri lama; branch tersebut belum diverifikasi di perangkat. |
| `feature/windows-app` | `21277b7c8183fb35ae17b740342b52c15435132e` | Source aplikasi Windows lama. |
| `origin/docs/handover` | `d11856e40899a23312e91b52867ac1351074e4a9` | Snapshot dokumentasi sumber untuk arsip legacy. |

Tautan commit: [main](https://github.com/Dananjaya08/HIFI-Dac/tree/31f96764e9cf75ef32f5bc2a08056b615111df00),
[DSP](https://github.com/Dananjaya08/HIFI-Dac/tree/9240558f211a155c56daa7fc0d1ed9b4d0aabc27),
[app](https://github.com/Dananjaya08/HIFI-Dac/tree/21277b7c8183fb35ae17b740342b52c15435132e),
[dokumentasi](https://github.com/Dananjaya08/HIFI-Dac/tree/d11856e40899a23312e91b52867ac1351074e4a9).

## Keputusan dan aturan kerja

- Firmware hanya dianggap terbuild sesuai catatan masing-masing branch; tes
  hardware tetap berstatus belum terverifikasi sampai ada bukti perangkat.
- `main` adalah cabang stabil; eksperimen berada pada cabang tersendiri.
- Baca `docs/HANDOVER.md`, lalu `docs/KNOWLEDGE.md`, sebelum sumber lain.
  Ringkas bukti dan ketidakpastian, lalu tunggu konfirmasi sebelum mulai kerja.
- Satu commit untuk satu kelompok perubahan kecil; stage path eksplisit, push
  cabang secara eksplisit, dan laporkan hasil commit.
- Jangan mengubah descriptor USB, PID, ukuran paket/FIFO, timing I2S, atau
  format CDC JSON tanpa persetujuan.
- Audio realtime tidak boleh melakukan alokasi dinamis, logging, atau blocking.
- Bedakan **terbuild**, **terverifikasi di perangkat**, **dilaporkan pengguna**,
  dan **hipotesis**. Jangan mengarang hasil; gunakan **tidak terverifikasi**
  bila bukti tidak tersedia.
- Sebelum pindah cabang, pastikan `git status` bersih.
- Rujukan aturan lengkap: [AGENTS.md](../AGENTS.md).

## Tes perangkat yang tertunda

Item berikut **belum dikerjakan**:

- Verifikasi fisik board, pinout, wiring, level tegangan, dan sambungan PCM5102A
  dengan alat ukur.
- Pengukuran yang tetap belum dilakukan pada tahap 3a: level keluaran, timing
  I2S terukur (tidak ada logic analyzer atau osiloskop), jitter, akurasi
  frekuensi puluhan ppm, kualitas audio, serta echo CDC / penolakan rate
  sambil nada berjalan.
- Riset derau catu daya dan jalur audio.
- Konfirmasi independen enumerasi USB UAC2 + CDC dan perilaku GET/SET rate.
- Streaming 48 kHz dari USB ke DAC melalui PIO I2S (tahap 3b, belum
  dikerjakan), termasuk penerimaan USB, underrun, dan kualitas audio.
- Profil DSP float dan beban worst-case di M33.
- Sinkronisasi perubahan state dari CDC/app dan OLED.
- Uji Android, sample-rate 88.2/96 kHz, dan feedback endpoint.
- Riset endpoint, PID, dan perilaku host untuk HID Consumer Control.

## Langkah berikutnya

Tahap 3a berstatus **lulus di perangkat (laporan pengguna): nada kiri 1 kHz dan
kanan 2 kHz, tes 10 menit tanpa underrun**; langkah berikutnya adalah
perencanaan/implementasi tahap 3b (audio dari USB ke DAC, yang belum
dikerjakan, dengan memperhatikan catatan penukaran urutan kata L/R di
[KNOWLEDGE.md](KNOWLEDGE.md)) serta melengkapi pengukuran dengan alat bila
perangkat ukur tersedia. Rencana port dan keputusan teknis ada di
[RP2350_PORT_PLAN.md](RP2350_PORT_PLAN.md).
