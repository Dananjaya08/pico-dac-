# Handover Pico DAC

## Ringkasan

Pico DAC adalah proyek port USB DAC + DSP ke Waveshare RP2350-Plus. Firmware
bring-up tahap 1, USB UAC2 + CDC tahap 2, dan nada uji I2S 48 kHz tahap 3a
ada di `main` (`29d5dda`); tahap 3a berstatus **lulus di perangkat (laporan
pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**
(pengukuran dengan alat belum dilakukan). Branch `fw/stage-oled-buttons`
menambahkan driver OLED `I2C1` (`0x3C`), driver 4 tombol aktif-rendah, dan
layar uji sambil mempertahankan nada uji I2S dan log UART per detik:
**terbuild; belum dites di perangkat**. Wiring Pico fisik (termasuk PCM5102A,
OLED `GP6`/`GP7`, dan tombol `GP10`–`GP13`) tetap **belum diuji**. Audio USB
belum dialirkan ke D/A (tahap 3b, belum dikerjakan). Klaim spesifikasi
produsen, risiko, dan batas buktinya serta catatan tahap 3b dirangkum di
[KNOWLEDGE.md](KNOWLEDGE.md).

Build tahap OLED + tombol pada commit `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`
memakai Pico SDK 2.3.1 dan Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc`
15.2.1 20251203); `.text` 44.696 B, `.data` 0 B, `.bss` 5.684 B, UF2
81.920 B, tanpa warning/error. Status rinci build, wiring rencana, dan
checklist tes ada di [firmware/README.md](../firmware/README.md).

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

- Verifikasi fisik board, pinout, wiring (PCM5102A, OLED `GP6`/`GP7`, dan
  tombol `GP10`–`GP13`), level tegangan, dan sambungan perangkat keras —
  **belum diuji**.
- Tes perangkat tahap OLED + tombol pada `fw/stage-oled-buttons`: scan
  `I2C1`, tampilan layar uji OLED, respons 4 tombol + debounce 20 ms di UART
  dan kotak indikator OLED, skenario tanpa OLED, serta `oled_flush_max_us`
  dan kestabilan nada uji I2S/DMA — **belum dites di perangkat**.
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

Tahap OLED + tombol pada `fw/stage-oled-buttons` berstatus **terbuild; belum
dites di perangkat** (wiring Pico fisik **belum diuji**). Langkah berikutnya
adalah verifikasi wiring fisik OLED/tombol dan menjalankan checklist tes
perangkat di [firmware/README.md](../firmware/README.md); jangan mengklaim
hasil sebelum ada laporan uji. Setelah teruji, langkah selanjutnya adalah
tahap 3b (audio dari USB ke DAC, belum dikerjakan) sesuai
[RP2350_PORT_PLAN.md](RP2350_PORT_PLAN.md) dan catatan di
[KNOWLEDGE.md](KNOWLEDGE.md).
