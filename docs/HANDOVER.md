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
dengan audio USB, Android, tombol tekan lama (long press), dan antarmuka menu.
Audio dari USB ke DAC tahap 3b kini memiliki laporan pengguna; ring buffer
terbaru dan 44,1 kHz tetap belum dites di perangkat dengan firmware
terverifikasi. Pengukuran dengan alat ukur pada board dan wiring tetap
**belum dilakukan**. Klaim spesifikasi produsen, risiko, dan batas buktinya
serta catatan tahap 3b dirangkum di [KNOWLEDGE.md](KNOWLEDGE.md).

Pada branch `fw/stage3b-usb-audio`, audio USB ke I2S **terbuild** dan ada
laporan pengguna tentang kanal stereo benar tanpa gangguan terdengar. Buffer
4096/pre-fill 1536 dan 44,1 kHz **belum dites** dengan firmware yang
identitasnya terkonfirmasi; rincian bukti dan build terbaru ada di bawah.

Build tahap OLED + tombol pada commit `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`
memakai Pico SDK 2.3.1 dan Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc`
15.2.1 20251203); `.text` 44.696 B, `.data` 0 B, `.bss` 5.684 B, UF2
81.920 B, tanpa warning/error. Status rinci build, wiring rencana, dan
checklist tes ada di [firmware/README.md](../firmware/README.md).

## Status tahap 3b (2026-12-16)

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

### Memulai sesi baru dan gerbang branch

Mulai dengan membaca `AGENTS.md`, lalu `docs/HANDOVER.md`,
`docs/KNOWLEDGE.md`, `docs/WORKFLOW.md`, dan dokumen desain/tugas yang relevan
(untuk tahap ini: `docs/STAGE3B_DESIGN.md`), baru kemudian sumber terkait.
Ringkas fakta, status bukti, dan ketidakpastian; tunggu konfirmasi sebelum
mengubah apa pun. Gerbang branch untuk sesi ini:

```powershell
git status --short
git fetch origin
git branch --show-current
git rev-parse HEAD
git rev-parse main
```

Pastikan tidak ada perubahan file terlacak, branch `fw/stage3b-usb-audio` dan
hash yang diharapkan sesuai instruksi, serta jangan menyentuh file tak terlacak
buatan ekstensi VS Code.

Hash branch saat gerbang awal tugas ini:

| Branch | Hash |
|---|---|
| `main` | `e2f42ddddf34b224fafd715e56a16bf434a14a87` |
| `fw/stage3b-usb-audio` | `88646898abdd0882950f322570e5f575c999744b` |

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
- Uji buffer 4096/pre-fill 1536 dan perpindahan I2S 44,1/48 kHz dengan
  firmware yang identitasnya dikonfirmasi; log/audio dari firmware lama tidak
  membuktikan perilaku build baru.
- Uji kualitas audio, transisi rate, play/stop, Android, dan beban OLED/tombol
  bersamaan dengan streaming USB.
- Ukur sumber dan kendali selisih clock; trim laju belum diimplementasikan.
- Profil DSP float dan beban worst-case di M33.
- Sinkronisasi perubahan state dari CDC/app dan OLED.
- Uji Android, sample-rate 88.2/96 kHz, dan feedback endpoint.
- Riset endpoint, PID, dan perilaku host untuk HID Consumer Control.

## Langkah berikutnya

Tahap 3b sudah **terbuild** dan ada laporan pengguna bahwa audio mengalir
dengan kanal benar tanpa gangguan terdengar; hasil belum diverifikasi
independen. Langkah berikutnya adalah flash build yang identitasnya
terkonfirmasi, lalu uji buffer 4096/pre-fill 1536 selama musik 48 kHz,
perpindahan/streaming 44,1 kHz, dan transisi play/stop sambil mencatat log
yang diringkas dengan `tools/summarize_log.py`. Catat terpisah status
**terbuild** dan **terverifikasi perangkat (laporan pengguna)**; jangan
menganggap hasil firmware lama sebagai bukti build baru. Jangan merge ke
`main`.
