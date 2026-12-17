# Handover Pico DAC

## Status branch async sink (2026-12-18)

Prototipe async sink kini berada di branch lokal `fw/stage3b-async-feedback`
dan di checkout utama. Build UF2 berada di
`firmware/build/async-feedback/pico_dac_stage3a.uf2`. Perubahan tersebut
terbuild, tetapi belum diflash atau diuji pada perangkat; jangan merge ke
`main`. Baseline `fw/stage3b-usb-audio` tetap ada di remote. Rincian desain,
hitungan bandwidth, dan gerbang uji ada di
[ASYNC_SINK_USB_BANDWIDTH.md](ASYNC_SINK_USB_BANDWIDTH.md).

**Editor terakhir bagian ini:** Codex (GPT-6), 2026-12-18.

## Ringkasan

Pico DAC adalah proyek USB DAC + DSP untuk Waveshare RP2350-Plus. `main` adalah
baseline stabil proyek (bring-up, UAC2/CDC, nada uji 48 kHz);
`fw/stage-oled-buttons` menambahkan OLED dan empat tombol;
`fw/stage3b-usb-audio` adalah eksperimen audio USB-ke-I2S.

Log terbaru dari eksperimen tahap 3b mencatat SET_CUR 44,1/48 kHz diterima dan
rate I2S yang sama dilaporkan terterapkan. Counter underrun, overrun, TXSTALL,
paket anomali, dan gap USB >2 ms tetap nol selama segmen playback sekitar tiga
menit. Namun, ring turun sekitar 5-6 frame/detik pada kedua rate. Penyebab
sumber selisih belum diketahui dan stabilitas jangka panjang belum terbukti.
Prioritas sekarang adalah audit/rencana rate-matching, bukan DSP atau 88,2/96
kHz. Status bukti dan batas inferensi ada pada bagian tahap 3b di bawah serta
[PROGRESS.md](PROGRESS.md) dan [KNOWLEDGE.md](KNOWLEDGE.md).

Hasil OLED/tombol 2026-12-10 tetap merupakan laporan pengguna: scan menemukan
OLED `0x3C`, tombol GP10-GP13 memberi event press/release, dan flush OLED
pernah tercatat sekitar 3,5 ms per halaman. Tes lama OLED/tombol bersamaan
dengan audio USB, long press, serta menu penuh belum dilaporkan.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Build tahap OLED + tombol pada commit `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`
memakai Pico SDK 2.3.1 dan Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc`
15.2.1 20251203); `.text` 44.696 B, `.data` 0 B, `.bss` 5.684 B, UF2
81.920 B, tanpa warning/error. Status rinci build, wiring rencana, dan
checklist tes ada di [firmware/README.md](../firmware/README.md).

## Status build dan riwayat tahap 3b (snapshot 2026-12-16; diperbarui log 2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Firmware USB audio ke I2S dan perpindahan rate I2S 44,1/48 kHz pada
`fw/stage3b-usb-audio` **terbuild**. Build bersih terbaru untuk sumber
firmware `8864689` (dijalankan pada commit dokumentasi `12a92bc`, tanpa
perubahan firmware sejak `8864689`) memakai Pico SDK 2.3.1 dan Arm GNU
Toolchain 15.2.Rel1 (`arm-none-eabi-gcc` 15.2.1 20251203): `.text` 48.220 B,
`.data` 0 B, `.bss` 38.556 B; `pico_dac_stage3a.uf2` 89.088 B; tanpa
warning/error. Artefak berada di `firmware/build/verification-a/` dan bukan
bukti bahwa image telah diflash.

| Temuan | Status bukti |
|---|---|
| Drain USB 48 kHz: 288000 B/s dan tidak ada ukuran paket aneh pada pengujian drain-only. | **terverifikasi perangkat (laporan pengguna)** |
| Audio USB ke DAC: kiri/kanan benar, tanpa letupan atau dropout terdengar saat tes Spotify, Mornye, dan tes kanal web. | **terverifikasi perangkat (laporan pengguna)** |
| Log 390 detik dari firmware `7767e53`: 9 underrun; 6 dikaitkan dengan drift (selang 49–57 detik), 3 bertepatan dengan lubang data host 17–18 ms; ring 384 frame hanya menahan 8 ms. | **terverifikasi perangkat (laporan pengguna)** |
| Selisih laju sekitar 125 ppm / penurunan ring sekitar 6 frame/s. | Hitungan dari laporan pengguna; apakah sumbernya jam host atau Pico **belum diketahui**. |
| Ring 4096 frame dan pre-fill 1536 frame (~32 ms pada 48 kHz). | **terbuild** pada `8864689`; **belum dites** di perangkat dengan firmware terverifikasi. Log sesudahnya dengan `ring_fill_max=384–433` kemungkinan dari firmware lama dan bukan bukti untuk buffer baru. |
| I2S 44,1 kHz dengan dithering divider statis. | **terbuild** pada `8864689`; **belum dites** di perangkat. Android USB exclusive 44,1 kHz tersendat adalah laporan pada firmware tanpa dukungan 44,1 kHz; dugaan I2S terkunci 48 kHz adalah hipotesis dari kode lama. |
| Atenuasi output -20 dB (`OUTPUT_ATTEN`). Pengguna melaporkan volume Windows 100% tidak terlalu keras. | **terverifikasi perangkat (laporan pengguna)**; jangan hapus sebelum ada pengganti kendali volume. |
| Trim laju ±125 ppm, HID volume, dan endpoint feedback. | **belum dikerjakan**. |


### Pembacaan log UART terbaru (2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Log `logs/win_441khz.txt` dan `logs/win_48khz.txt` menyatakan `fw=95db8bf-dirty`.
HEAD repo adalah `95db8bfd597ec831a86e465225210c4dd83ed406`; tanda `-dirty`
berarti identitas baris log bukan build bersih yang dapat direproduksi persis.

| Log | Bukti yang terlihat | Batas kesimpulan |
|---|---|---|
| 44,1 kHz | Raw SET_CUR tercatat; requested/accepted=44100 dan `I2S rate applied=44100 Hz`. Segmen RUN 179 status/detik; USB rata-rata 264600 B/s, I2S 44100, DMA 918,9 blok/s, dither 662,5 blok/s. Underrun/overrun/TXSTALL/paket anomali/gap >2 ms: nol. | Ring drift dihitung skrip sekitar -5,25 frame/s (-119 ppm); ring berakhir sekitar 500-550 frame. Rate/status adalah telemetry software, bukan pengukuran clock fisik. |
| 48 kHz | Raw SET_CUR tercatat; requested/accepted=48000. Segmen RUN sekitar 181 status/detik; USB 288000 B/s, I2S 48000, DMA 1000 blok/s. Counter underrun/overrun/TXSTALL/paket anomali/gap >2 ms: nol. | Ring drift dihitung skrip sekitar -5,73 frame/s (-119,4 ppm); ring berakhir sekitar 480 frame. Satu jendela awal parsial akibat stream mulai di tengah interval; jangan tafsirkan sebagai ratusan paket USB hilang. |

Kedua ring menurun dengan besar relatif yang hampir sama walaupun laju nominal
berbeda. Ini mendukung adanya selisih relatif dalam sistem pemasok/pengonsumsi
atau pengukuran interval, tetapi **tidak membuktikan sumber clock mana yang
melenceng** dan tidak membuktikan data USB benar-benar kehilangan satu paket
pada setiap jendela yang ditandai parser. Jika tren ring berlanjut, underrun
mungkin terjadi kemudian; perkiraan waktunya hanya ekstrapolasi.

### Metode dan rencana saat ini

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. Pertahankan log sebagai bukti bahwa SET_CUR sampai ke callback dan rate
   software diterapkan pada sesi itu; jangan lagi memakai dugaan "I2S tetap
   48 kHz pada log 44,1 kHz" untuk kedua log ini.
2. Audit source baca-saja menemukan endpoint OUT pada
   `firmware/src/usb_descriptors.h` memakai synchronization type **Adaptive**,
   tanpa endpoint feedback; `firmware/tusb_config.h` juga menonaktifkan feedback
   TinyUSB. Rate I2S saat ini disetel nominal setelah SET_CUR, lalu berjalan
   dengan divider tetap/dither statis—tidak ada koreksi berkelanjutan menurut
   ring. Ini celah rate-matching yang cocok dengan tren ring turun, tetapi
   hubungan kausal besaran drift tetap dibatasi oleh cara telemetry dihitung.
3. TinyUSB EP OUT FIFO disetel 288 byte. Jalur vendored menulis satu paket ke
   FIFO, memanggil callback RX, dan aplikasi segera menguras paket ke ring
   aplikasi 4096 frame. Karena itu `AUDIO_FEEDBACK_METHOD_FIFO_COUNT` bawaan,
   jika sekadar diaktifkan, akan mengamati FIFO paket sesaat sebelum callback
   mengurasnya, bukan ring jangka panjang. Jangan menjadikannya solusi otomatis.
4. `tools/summarize_log.py` memperkirakan slope dengan regresi titik tengah
   `ring_fill_min` dan `ring_fill_max` tiap jendela telemetry. Tren negatif
   muncul di kedua log, tetapi angka ppm adalah proxy occupancy, bukan rata-rata
   fill yang diukur terus-menerus atau pengukuran clock fisik.
5. Kandidat paling kecil yang selaras dengan descriptor Adaptive adalah
   koreksi laju lokal I2S berbasis occupancy ring (sink mengikuti laju data
   masuk). Alternatifnya mengubah desain ke asynchronous sink dan explicit
   feedback yang memberi tahu host laju konsumsi perangkat. Belum ada solusi
   dipilih/diimplementasikan; trim mengubah timing I2S, sedangkan feedback
   mengubah descriptor/endpoint dan memerlukan persetujuan pengguna.
6. Tidak perlu meminta tester mengulang tes sekarang. Sesudah opsi dan batas
   perubahan disepakati, barulah buat satu perubahan terukur; minta tes baru
   hanya setelah ada build yang dapat diidentifikasi dan pertanyaan penerimaan
   yang spesifik.
7. Buffer lebih besar dapat menahan jeda host, tetapi bukan obat drift menetap.
   Prefill membantu mulai stream; ambang 50% FIFO TinyUSB tidak otomatis berlaku
   pada ring aplikasi.
8. Stabilkan baseline 44,1/48 kHz sebelum menghilangkan nada uji/mengaktifkan UI
   produk, mempromosikan ke `main`, menambah DSP, atau bereksperimen dengan
   88,2/96 kHz. Jangan meminta tes panjang tambahan sebelum audit menentukan
   bukti spesifik yang masih dibutuhkan.

### Memulai sesi baru dan gerbang branch

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Baca `AGENTS.md`, `docs/HANDOVER.md`, `docs/KNOWLEDGE.md`, `docs/WORKFLOW.md`,
dan dokumen desain yang relevan. Untuk perubahan kode, laporkan fakta, bukti,
ketidakpastian, lalu tunggu persetujuan bila aturan proyek mensyaratkannya.
Pembaruan dokumentasi yang sudah diminta pengguna boleh dilakukan tanpa
konfirmasi berulang. Sebelum pindah cabang, periksa `git status --short`,
`git branch --show-current`, `git rev-parse HEAD`, dan `git rev-parse main`.

Status saat pembaruan 2026-12-18: branch `fw/stage3b-usb-audio`, HEAD
`95db8bfd597ec831a86e465225210c4dd83ed406`; `main` berada di
`e2f42ddddf34b224fafd715e56a16bf434a14a87`. Worktree memiliki perubahan
instrumen diagnostik pada `firmware/src/main.c`, `firmware/src/usb_device.c`,
dan submodule TinyUSB, penghapusan lokal di `reference/esp32/`, serta file
untracked `tools/__pycache__/`, `tools/tests/__pycache__/`, dan
`windows-app/reference/`. Semua itu perubahan yang sudah ada dan harus dijaga;
jangan pindah branch, menghapus, stage, atau commit tanpa instruksi pengguna.

## Peta repositori

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- [`README.md`](../README.md) — pengantar singkat dan status proyek.
- [`AGENTS.md`](../AGENTS.md) dan
  [`copilot-instructions.md`](../.github/copilot-instructions.md) — aturan
  kerja agen yang identik.
- [`docs/`](.) — dokumentasi proyek saat ini.
- [`docs/legacy-esp32/`](legacy-esp32/) — dokumen historis, jangan diedit.
- [`windows-app/`](../windows-app/) — salinan source app lama; kode tidak
  diubah, filter PID masih perlu disesuaikan sebelum penggunaan target.
- `reference/esp32/` — sumber firmware lama untuk referensi saja; direktori
  tidak tersedia pada checkout saat ini. Riwayat dan analisis yang masih
  dipakai dirangkum pada `docs/legacy-esp32/` dan `docs/KNOWLEDGE.md`.
- [`RP2350_PORT_PLAN.md`](RP2350_PORT_PLAN.md) — rencana port, keputusan clock,
  dan daftar pertanyaan/tes yang belum dijawab.
- [`firmware/`](../firmware/) — firmware tahap 1/2 dan implementasi tahap 3a
  serta eksperimen audio USB ke I2S tahap 3b.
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

## Bukti dan pekerjaan perangkat yang masih tertunda

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Log 44,1/48 kHz sudah diberikan pengguna dan dianalisis; jangan meminta
  rekaman ulang yang sama. Setelah solusi rate-matching dipilih dan diterapkan,
  sepakati baru durasi dan kriteria penerimaan untuk tes berikutnya.
- Audit source descriptor/mode sinkronisasi, feedback endpoint, FIFO TinyUSB,
  ring aplikasi, dan konsumen I2S sudah dilakukan baca-saja; hasil serta batas
  inferensinya tercatat di `docs/KNOWLEDGE.md` dan `docs/PROGRESS.md`. Langkah
  berikutnya adalah membandingkan trim lokal (lebih selaras dengan endpoint
  Adaptive sekarang) dengan migrasi asynchronous + explicit feedback. Belum
  ada solusi rate-matching yang disetujui atau diimplementasikan.
- Verifikasi fisik board/pinout/wiring lengkap, level analog, BCK/LRCK, jitter,
  dan frekuensi clock dengan alat ukur: belum dilakukan. Laporan wiring OLED
  dan tombol tahun 2026-12-10 hanya berlaku pada pengujian tersebut.
- Tes OLED/tombol jangka lama saat streaming, menu/long-press, reconnect dan
  suspend/resume USB, penolakan rate, serta sinkronisasi app/CDC/OLED: belum
  dilaporkan atau belum dikerjakan.
- DSP 44,1/48 kHz, feedback endpoint, 88,2/96 kHz, HID volume, dan pengukuran
  worst-case audio/DSP: belum dikerjakan; menunggu baseline audio stabil.
