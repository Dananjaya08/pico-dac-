# Handover Pico DAC

## Ringkasan

Pico DAC adalah proyek port USB DAC + DSP ke Waveshare RP2350-Plus. Sasaran:
PCM5102A lewat PIO I2S serta USB UAC2 + CDC-ACM. Firmware bring-up tahap 1
sudah terbuild dan dilaporkan lulus pengguna dari log UART; GP15 belum dites.
Dukungan USB UAC2 + CDC tahap 2 sudah terbuild. Pengguna melaporkan perangkat
audio Playback, port COM, echo CDC, serta format 44.1/48 kHz terlihat pada
2026-12-08; hasil ini belum diverifikasi independen. Audio belum dialirkan ke
D/A. Pinout dan wiring board tetap **tidak terverifikasi**. Klaim spesifikasi
produsen, risiko, dan batas buktinya dirangkum di [KNOWLEDGE.md](KNOWLEDGE.md).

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
- [`RP2350_PORT_PLAN.md`](RP2350_PORT_PLAN.md) — stub riset port dan daftar
  pertanyaan yang belum dijawab.

Tautan relatif di dalam docs/legacy-esp32/ berasal dari struktur repo lama dan tidak dipelihara.

## Board dan batas bukti

Board target adalah Waveshare RP2350-Plus, dilaporkan memiliki RP2350A dan
flash 16 MB. Detail spesifikasi yang dikutip dari produsen serta status
verifikasinya tercatat di [KNOWLEDGE.md](KNOWLEDGE.md). Halaman produsen
dilaporkan dibaca 2026-12-06; pengambilan ulang pada 2026-12-07 tidak berhasil.
Tidak ada bukti fisik untuk pinout, wiring, level sinyal, atau koneksi PCM5102A.
Jangan menyatakan board atau jalur audio berfungsi.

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

- Proyek saat ini dokumentasi/struktur; tidak ada firmware target.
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

- Verifikasi board, pinout, wiring, level tegangan, dan sambungan PCM5102A.
- Riset derau catu daya dan jalur audio.
- Konfirmasi independen enumerasi USB UAC2 + CDC dan perilaku GET/SET rate.
- Streaming 48 kHz melalui PIO I2S, termasuk penerimaan USB, underrun, dan
  kualitas audio.
- Profil DSP float dan beban worst-case di M33.
- Sinkronisasi perubahan state dari CDC/app dan OLED.
- Uji Android, sample-rate 88.2/96 kHz, dan feedback endpoint.
- Riset endpoint, PID, dan perilaku host untuk HID Consumer Control.

## Langkah berikutnya

Setelah pengguna menggabungkan tahap 2 ke `main`, lakukan Langkah 0 untuk
tahap 3a (nada uji I2S ke PCM5102A) dan tunggu konfirmasi sebelum menulis kode.
Rencana port ada di [RP2350_PORT_PLAN.md](RP2350_PORT_PLAN.md).
