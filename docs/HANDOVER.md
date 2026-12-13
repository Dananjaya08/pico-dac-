# Handover Pico DAC

## Ringkasan

Pico DAC adalah proyek port USB DAC + DSP ke Waveshare RP2350-Plus. Firmware
bring-up tahap 1, USB UAC2 + CDC tahap 2, dan nada uji I2S 48 kHz tahap 3a
ada di `main` (`29d5dda`); tahap 3a berstatus **lulus di perangkat (laporan
pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**
(pengukuran dengan alat belum dilakukan). Branch `fw/stage-oled-buttons`
menambahkan driver OLED `I2C1` (`0x3C`), driver 4 tombol aktif-rendah, dan
layar uji sambil mempertahankan nada uji I2S dan log UART per detik:
**lulus di perangkat (laporan pengguna)** pada 2026-12-10 (build `134aca4` /
kode `29ad9e8`). Menurut laporan pengguna (bukan pengukuran dengan alat):
scan boot menemukan `0x3C` dan OLED terinisialisasi (wiring `SDA=GP6`,
`SCL=GP7` berfungsi), 4 tombol (`GP10`–`GP13`) memberi satu `press` dan satu
`release` tanpa pantulan, layar menampilkan judul dan indikator tombol dengan
**teks tegak**, baris status I2S tetap (`txstall=0`, `dma_blocks=1000/s`
dengan dua jendela `1003/s` dan `997/s` akibat jitter batas jendela log,
`max_irq_us=1`, `tone_active=1`), dan `oled_flush_max_us=3489` (~3,5 ms per
halaman 128 byte pada I2C 400 kHz; memblokir loop utama ~3,5 ms per halaman
dan harus dipertimbangkan saat tahap 3b menambah beban di loop utama).
**Tetap BELUM dilakukan:** tes lama (jam-jaman) OLED dan tombol bersamaan
dengan audio USB, Android, tombol tekan lama (long press), antarmuka menu, dan
audio dari USB ke DAC (tahap 3b). Pengukuran dengan alat ukur pada board dan
wiring tetap **belum dilakukan**. Klaim spesifikasi produsen, risiko, dan
batas buktinya serta catatan tahap 3b dirangkum di [KNOWLEDGE.md](KNOWLEDGE.md).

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
- [`tools/`](../tools/) — skrip untuk meringkas log UART, merekam log serial,
  dan memeriksa tautan/claim dalam dokumentasi.
- [`TOOLS.md`](TOOLS.md) dan [`WORKFLOW.md`](WORKFLOW.md) — panduan penggunaan
  alat bantu dan alur kerja Claude/Gemini/Copilot.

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
  dengan alat ukur — **belum dilakukan dengan alat ukur** (wiring OLED
  `GP6`/`GP7` dan tombol `GP10`–`GP13` dilaporkan berfungsi oleh pengguna pada
  2026-12-10).
- Yang tetap belum dilakukan pada tahap OLED + tombol: tes lama (jam-jaman)
  OLED dan tombol bersamaan dengan audio USB, skenario tanpa OLED di `0x3C`,
  tombol tekan lama (long press), dan antarmuka menu.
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

Tahap OLED + tombol pada `fw/stage-oled-buttons` berstatus **lulus di
perangkat (laporan pengguna)** (catatan `oled_flush_max_us=3489`, ~3,5 ms
blocking loop utama per halaman 128 byte pada I2C 400 kHz, harus
dipertimbangkan untuk beban loop utama pada tahap 3b). Langkah berikutnya
adalah perencanaan/implementasi tahap 3b (audio dari USB ke DAC, belum
dikerjakan) sesuai [RP2350_PORT_PLAN.md](RP2350_PORT_PLAN.md) dan catatan di
[KNOWLEDGE.md](KNOWLEDGE.md).
