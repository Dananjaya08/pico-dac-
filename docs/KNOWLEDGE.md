# Pengetahuan dan Batas Bukti

Dokumen ini memisahkan gagasan yang berpotensi portabel, rincian implementasi
ESP32-S3 yang tidak dibawa, dan hal yang harus diuji ulang pada RP2350. Semua
rujukan repo lama menunjuk `origin/docs/handover` @
`d11856e40899a23312e91b52867ac1351074e4a9` (`d11856e`). Nomor baris mengacu
pada berkas sumber lama sebelum banner legacy ditambahkan.

**Tidak ada hasil RP2350 yang diverifikasi secara independen.** Hasil yang
dilaporkan pengguna dicatat sebagai **terverifikasi perangkat (laporan
pengguna)**, bukan pengukuran independen. Pinout dan wiring Waveshare
RP2350-Plus belum terverifikasi secara fisik. Status "terbuild" atau laporan
uji dari ESP32-S3 tidak membuktikan perilaku pada RP2350.

## Status firmware Pico DAC dan bukti tahap 3a (2026-12-09)

Bagian ini mencatat implementasi yang ada pada branch eksperimen; jangan
menyamakan status build dengan hasil hardware.

| Bukti | Catatan |
|---|---|
| Branch/kode | `fw/stage3a-i2s-tone`; commit perbaikan urutan kata `42eabe9ba4613594a850f936cc2743d4e0d89208` setelah integrasi `5201365ce7aaa357be76cd01ca9a8092b09a9a89`. |
| Build | Pico SDK 2.3.1, TinyUSB 0.21.0, Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86, `arm-none-eabi-gcc` 15.2.1 20251203), target `waveshare_rp2350_plus_16mb`, platform `rp2350-arm-s` / Cortex-M33. Build bersih pada `42eabe9` lulus tanpa warning/error; rincian di [firmware/README.md](../firmware/README.md). |
| Artefak | Pada commit `42eabe9`: `.text` 37.688 B, `.data` 0 B, `.bss` 4.508 B; `pico_dac_stage3a.uf2` 68.096 B. `picotool info` mengenali image sebagai RP2350 ARM Secure. Artefak build diabaikan Git dan bukan bukti image baru sudah diflash. |
| Tes PC | Pada `5201365`, dua tes `verify_i2s_tone.py` lulus untuk periodisitas/puncak/rentang tabel sampel serta rumus packing PCM24 Python (bukan eksekusi fungsi C pengisi buffer, tidak menjalankan PIO/DMA atau hardware). Skrip belum dijalankan ulang sesudah `42eabe9`. |
| Perangkat | **lulus di perangkat (laporan pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun** (bukan pengukuran dengan alat, 2026-12-09). Setelah flash build `42eabe9`: tes telinga mengonfirmasi kiri 1 kHz dan kanan 2 kHz (**terkonfirmasi pengguna**); skrip serial 600 detik mencatat `602` baris status dengan `txstall=0`, `0` baris `txstall >= 1`, dan `602` baris `dma_blocks=1000/s`. Sebelum `42eabe9`, log UART ~62 detik dan log USB juga terlihat serta aplikasi spektrum menunjukkan temuan awal tertukar kiri/kanan. **Tetap BELUM dilakukan:** level keluaran, timing I2S terukur (tanpa logic analyzer/osiloskop), jitter, akurasi frekuensi puluhan ppm, kualitas audio terukur, Android, dan hasil tes build terbaru tahap 3b dengan firmware terkonfirmasi; lihat status tahap 3b terkini di bawah. |

### Laporan pengujian tahap 3a (2026-12-09) dan catatan untuk tahap 3b

Seluruh hasil berikut adalah **LAPORAN PENGGUNA (bukan pengukuran dengan alat)**:

- **Hasil sesudah perbaikan commit `42eabe9` (2026-12-09):**
  - **Tes telinga setelah flash build `42eabe9`:** kiri 1 kHz dan kanan 2 kHz
    (tidak tertukar lagi). Status: **terkonfirmasi pengguna**.
  - **Tes 10 menit:** log UART disimpan ke file lewat skrip serial 600 detik.
    Hasil hitungan pengguna: `602` baris status dengan `txstall=0`, `0` baris
    dengan `txstall` bernilai 1 atau lebih, dan `602` baris
    `dma_blocks=1000/s`. `txstall` adalah penghitung kumulatif sejak boot
    (`firmware/src/i2s_tone.c` baris 161–165: membaca bit `TXSTALL` milik PIO
    `FDEBUG`, membersihkannya, menambah penghitung), jadi `0` berarti tidak
    ada peristiwa FIFO kosong selama run.
- **Riwayat uji awal sebelum commit `42eabe9` (2026-12-09):**
  - **Log UART (~62 detik):** `i2s_rate=48000 Hz`, `dma_blocks=1000/s`,
    `max_irq_us=1` (`10` pada detik pertama setelah boot), `txstall=0`,
    `fifo_words=8` konstan, `tone_active=1`.
  - **Log USB terlihat:** `mount`, `set_interface`, `GET_RANGE 44100,48000`, dan
    `SET rate 48000` diterima.
  - **Temuan kanal tertukar (diperbaiki di `42eabe9`):** kedua kanal bernada
    saat diperiksa dengan dua IEM dan mikrofon dua HP dengan aplikasi analisis
    spektrum yang sama, dengan kiri ~2002 Hz dan kanan ~990 Hz. Penyebab dari
    pembacaan kode (`firmware/src/i2s_tone.pio`): kata FIFO pertama keluar di
    kanan (`LRCLK=1`).
  - **Kalibrasi aplikasi analisis spektrum (laporan pengguna, 2026-12-09):**
    nada referensi 1 kHz dan 2 kHz dari tone generator terbaca 990 Hz dan
    2002 Hz pada aplikasi yang sama, sama dengan pembacaan nada dari DAC. Jadi
    pergeseran itu berasal dari aplikasi, bukan dari clock DAC. Pada resolusi
    aplikasi (sekitar 1%), nada DAC sama dengan nada referensi.
- **Tetap BELUM dilakukan pada tahap 3a:** level keluaran, timing I2S terukur
  (tidak ada logic analyzer atau osiloskop), jitter, dan akurasi frekuensi
  puluhan ppm. Status audio USB ke DAC tahap 3b dicatat terpisah di bawah.
- **Catatan penting untuk tahap 3b:** pada program PIO ini
  (`firmware/src/i2s_tone.pio`), kata FIFO pertama keluar di kanal kanan
  (`LRCLK=1`), jadi jalur USB (urutan L, R) harus menukar urutan saat mengisi
  buffer; sebaiknya gunakan satu fungsi tunggal untuk itu.

### Keputusan desain nada uji

- Pada tahap 3a hanya 48 kHz; 44,1 kHz ditunda. Branch tahap 3b kini
  mengimplementasikan perpindahan 44,1/48 kHz; build berhasil, tetapi belum
  diverifikasi di perangkat. `BCK=64*Fs=3,072 MHz`; state machine
  berjalan rata-rata 6,144 MHz (`2*BCK`), dua instruksi PIO per bit clock.
- Pilihan `clk_sys=150 MHz` dan divider `24+106/256` tepat secara rata-rata:
  `150000000*256/6144000=6250`; periode frame adalah 3125 siklus `clk_sys`.
  Static assertions memeriksa relasi tersebut. `i2s_tone_init()` hanya
  menerima `clk_sys` 150 MHz; fungsi itu tidak mengatur clock.
- Divider pecahan membentuk interval 24/25 siklus sistem. Pecahan
  `106/256=53/128` mengulang dalam 128 siklus state machine (satu frame pada
  konfigurasi ini). Pergeseran sekitar satu siklus sistem (6,67 ns), resolusi
  langkah sekitar 160 ppm untuk 2× BCK (dibanding sekitar 320 ppm untuk 4×),
  dan margin setengah periode BCK sekitar 162,8 ns adalah hitungan/perkiraan,
  bukan pengukuran hardware. Pada 4×, SM 12,288 MHz dengan divider
  `12+53/256` juga memberi rata-rata BCK yang sama, tetapi menambah instruksi
  tanpa kebutuhan pada desain ini. Duty-cycle hanya nominal; jitter dan
  dampaknya pada audio tidak diketahui.
- PIO memakai `.side_set 2`, bit 0 BCK dan bit 1 LRCK; mapping yang dipilih
  GP2=BCK, GP3=LRCK, GP4=DIN. Slot stereo 32-bit memuat PCM24 MSB-first
  left-aligned dengan 8 bit terbawah nol. LRCK berubah satu BCK sebelum MSB;
  DIN dirancang berubah pada tepi turun untuk dicuplik pada tepi naik.
  Kebutuhan setup/hold PCM5102A belum diukur pada board. Program berasal dari
  adaptasi `audio_i2s.pio` pico-extras dan menyimpan SPDX BSD-3-Clause serta
  atribusi pada sumber.
- Nada dimulai setelah sekitar 200 ms nol: kiri 1 kHz (48 sampel/periode),
  kanan 2 kHz (24 sampel/periode). Puncak −30 dBFS dihitung sebagai
  `10^(-30/20)=0,0316228`, PCM24 `265271`, dan kata 32-bit left-aligned
  `67909376`. Kedua tabel dimulai di nilai nol. Karena program PIO
  mengeluarkan kata FIFO pertama saat `LRCLK=1` (kanan), pengisian awal pada
  `5201365` menghasilkan kiri/kanan tertukar pada laporan pengguna 2026-12-09;
  commit `42eabe9` menukar urutan penulisan kata di buffer (kanan dahulu,
  kiri kedua) tanpa mengubah PIO, dan tes telinga setelah flash build
  `42eabe9` mengonfirmasi kiri 1 kHz dan kanan 2 kHz (**terkonfirmasi
  pengguna**, bukan pengukuran alat).
- Dua buffer ping-pong masing-masing 48 frame / 96 kata / 384 B (1 ms per
  buffer) berada di SRAM. Tabel sinus `const` dibaca saat inisialisasi dan
  disalin ke buffer SRAM sebelum DMA dimulai. Dua kanal DMA 32-bit saling
  chain (dua controller transfer ping-pong, bukan kanal audio kiri/kanan);
  IRQ menaikkan counter, mencatat durasi maksimum dengan timer
  mikrodetik, dan menyiapkan ulang alamat/jumlah transfer. IRQ tidak logging,
  malloc, atau blocking. Loop utama membaca dan membersihkan flag
  `PIO_FDEBUG_TXSTALL`; stall PIO dapat menghentikan clock.
- Firmware tahap 3a tidak menetapkan pembagian kerja dua core atau memakai
  core kedua secara eksplisit; penempatan kerja dan beban CPU belum diukur.
- Loop utama tetap menjalankan `tud_task()` dan task discard audio. USB audio
  belum menjadi sumber data I2S; descriptor, PID, dan format CDC tidak diubah
  pada tahap ini. UART menampilkan rate konfigurasi, `clk_sys/usb/peri`,
  blok DMA per detik, durasi IRQ maksimum, TXSTALL teramati, level FIFO, dan
  status nada. Nilai rate 48 kHz bukan pengukuran independen.
- Mapping dari pengguna berdasarkan modul yang sama seperti proyek ESP:
  PCM5102A BCK/LRCK/DIN=GP2/GP3/GP4; SCK=GND, FMT=GND, XSMT=3,3 V; FLT/DEMP
  tidak diubah. OLED: SDA=GP6, SCL=GP7, I2C 400 kHz, alamat 0x3C; tombol
  UP/DOWN/OK/BACK=GP10/11/12/13 active-low dengan pull-up internal yang
  direncanakan. Ini laporan mapping, bukan verifikasi kabel fisik Pico.

Tes perangkat tertunda: ukur BCK 3,072 MHz/LRCK 48 kHz/64 BCK per frame,
periksa edge dan alignment dengan logic analyzer; ukur jitter dengan
osiloskop sekitar 200 MHz bandwidth atau lebih dengan persistence/histogram;
dengarkan kiri 1 kHz dan kanan 2 kHz lewat line-level (jangan langsung ke
headphone); jika tersedia, rekam output analog untuk FFT/sideband dan J-test.
Perkiraan 66 mVrms pada −30 dBFS hanya berlaku bila output modul benar-benar
2,1 Vrms pada 0 dBFS; level modul ini **belum diverifikasi**. Pantau sekitar
1000 blok DMA/detik dan TXSTALL selama 10 menit; uji reset berulang serta
enumerasi/echo USB sambil nada berjalan. Seluruh hasil tersebut **belum diuji
di perangkat**.

## (P) Berlaku sebagai konsep portabel

- **RBJ biquad dan Direct Form II.** Persamaan/algoritma biquad dapat
  dipertahankan tanpa membawa pustaka DSP khusus ESP. Perubahan koefisien
  mendadak dengan state lama dapat menghasilkan transien; rancangan crossfade
  memakai dua rantai filter dengan state terpisah, bukan interpolasi koefisien.
  Crossfade belum diimplementasikan pada sumber lama.
  Sumber: [ARCHITECTURE.md](legacy-esp32/ARCHITECTURE.md), sumber lama
  L80–82; [PROGRESS.md](legacy-esp32/PROGRESS.md), L145
  (`d11856e`). Status: biquad **terbuild pada ESP32-S3**; crossfade adalah
  keputusan/rencana, belum diimplementasikan; tidak terverifikasi pada RP2350.

- **Semantik protokol CDC JSON.** Baris JSON, perintah, struktur state, rentang
  yang diterima aplikasi, respons, dan keterbatasan validasi dapat menjadi
  acuan port. Detail framing USB dan runtime target tetap harus dikonfirmasi
  sebelum implementasi.
  Sumber: [PROTOCOL.md](legacy-esp32/PROTOCOL.md), sumber lama L7–11,
  L150–174 (`d11856e`). Status: terdokumentasi dan terverifikasi terhadap
  firmware ESP32-S3; belum terverifikasi pada RP2350.

- **Temuan perilaku host.** Windows shared/exclusive dan Android playback
  merupakan skenario uji yang relevan untuk port, bukan jaminan kompatibilitas
  RP2350. Laporan pada profil lama mencakup pergantian 44.1/48 kHz.
  Sumber: [KNOWLEDGE.md](legacy-esp32/KNOWLEDGE.md), sumber lama L9, L33,
  L45 (`d11856e`). Status: **dilaporkan pada ESP32-S3** oleh pengguna dan
  sebagian didukung capture/log ESP32; belum diuji pada RP2350.

- **Cache endpoint Windows berdasarkan VID/PID.** Perubahan PID diikuti
  laporan bahwa shared playback bekerja, tetapi tanpa capture USB atau log RX
  pascaperubahan yang independen. Ini hipotesis untuk diselidiki, bukan
  mekanisme yang sudah dibuktikan.
  Sumber: [PROGRESS.md](legacy-esp32/PROGRESS.md), sumber lama L35;
  [KNOWLEDGE.md](legacy-esp32/KNOWLEDGE.md), L32, L60 (`d11856e`). Status:
  shared playback **dilaporkan pada ESP32-S3**; dugaan cache tetap hipotesis.

- **Android dan volume.** Uji Android playback serta pembacaan volume host
  dapat diulang sebagai skenario; nilai lama tidak menetapkan perilaku volume
  pada perangkat baru.
  Sumber: [KNOWLEDGE.md](legacy-esp32/KNOWLEDGE.md), sumber lama L24, L81
  (`d11856e`). Status: playback dan angka sekitar −8 dB pada profil lama
  **dilaporkan pada ESP32-S3**; penyebab indikasi volume belum diketahui dan
  belum diuji pada RP2350.

- **Konsep preset.** Operasi daftar, muat, simpan, dan state preset dapat
  dipertahankan sebagai kebutuhan produk. Format penyimpanan dan perilaku
  penulisan saat playback bukan bagian dari konsep portabel.
  Sumber: [PROTOCOL.md](legacy-esp32/PROTOCOL.md), sumber lama bagian preset,
  L65–113; [ARCHITECTURE.md](legacy-esp32/ARCHITECTURE.md), L107
  (`d11856e`). Status: API dan implementasi preset terbuild pada ESP32-S3;
  dampak save saat playback belum diukur; belum terverifikasi pada RP2350.

- **Aturan kerja dan mutu bukti.** Langkah 0, persetujuan sebelum perubahan,
  commit kecil, pemisahan status build dari tes perangkat, dan pelaporan
  ketidakpastian adalah aturan proses yang berlaku untuk proyek ini.
  Sumber: [README.md](legacy-esp32/README.md), sumber lama L81–86;
  [HANDOVER.md](legacy-esp32/HANDOVER.md), L110–112 (`d11856e`). Status:
  aturan dokumentasi proyek, bukan klaim hasil perangkat.

## (E) Tidak dibawa dari implementasi ESP32-S3

Rincian di bawah tetap tersedia sebagai catatan historis melalui
[KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), tetapi tidak menjadi asumsi
implementasi RP2350.

- **ESP-IDF dan `sdkconfig`.** Build system, komponen, konfigurasi console,
  dan opsi SDK harus diganti dengan pilihan Pico SDK yang diteliti terpisah.
  Sumber: [README legacy](legacy-esp32/README.md), sumber lama bagian Build;
  [KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), L12 (`d11856e`). Status:
  build ESP-IDF v6.1 tercatat terbuild pada ESP32-S3; tidak membuktikan
  konfigurasi Pico SDK.

- **FreeRTOS task/core pinning.** Pembagian task Core 0/Core 1 adalah tata
  letak ESP32 lama, bukan rancangan penjadwalan RP2350.
  Sumber: [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), sumber lama
  L7–15 (`d11856e`); [KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), L12.
  Status: arsitektur firmware ESP32-S3 tercatat terbuild; belum membuktikan
  pembagian beban atau timing pada RP2350.

- **`portMUX` dan mekanisme sinkronisasi ESP.** Primitive ini tidak dibawa
  mentah; port harus memilih sinkronisasi yang sesuai dengan SDK dan kedua
  core target.
  Sumber: [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), sumber lama
  L36–48; [PROGRESS legacy](legacy-esp32/PROGRESS.md), L118–121
  (`d11856e`). Status: perubahan DSP tercatat terbuild pada ESP32-S3, belum
  dites di perangkat branch tersebut.

- **`esp-dsp` SIMD.** Pustaka dan jalur SIMD ESP bukan dependensi Pico DAC.
  Algoritma dapat dikaji ulang, tetapi optimasi M33 harus diukur tersendiri.
  Sumber: [PROGRESS legacy](legacy-esp32/PROGRESS.md), sumber lama L114–121
  (`d11856e`); [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), L23.
  Status: implementasi ESP32-S3 terbuild; kinerja RP2350 tidak terverifikasi.

- **FIFO USB DWC2 256 word dan estimasi paket 392 B.** Kapasitas dan rumus
  tersebut spesifik controller/TinyUSB ESP32 lama. Jangan menerapkannya
  sebagai batas RP2350.
  Sumber: [KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), sumber lama
  L87–89; [PROGRESS legacy](legacy-esp32/PROGRESS.md), L38–39
  (`d11856e`). Status: kegagalan profil 392 B **dilaporkan pada ESP32-S3**;
  sebab FIFO hanya hipotesis, bukan temuan terverifikasi.

- **NVS.** `nvs_set_blob`/`nvs_commit` adalah mekanisme penyimpanan ESP-IDF.
  Kebutuhan preset tidak mensyaratkan NVS sebagai backend RP2350.
  Sumber: [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), sumber lama
  L107; [PROTOCOL legacy](legacy-esp32/PROTOCOL.md), L105–113
  (`d11856e`). Status: implementasi ESP32-S3 terbuild; latensi dan dampak
  audio ketika menulis flash belum diukur.

- **CH343 dan console `sdkconfig`.** UART0/CH343 sebagai console/flash adalah
  jalur board ESP32 lama, bukan port USB kontrol DAC yang otomatis berlaku
  pada board target.
  Sumber: [KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), sumber lama L12;
  [README legacy](legacy-esp32/README.md), L36 (`d11856e`). Status: tercatat
  untuk board ESP32-S3; tidak ada bukti bahwa jalur atau pin tersebut berlaku
  pada RP2350.

## (V) Hipotesis dan tes ulang pada RP2350

- **“Taser”/jeda dan lubang `rx_delta`.** Laporan sesi tanpa taser tidak
  menghubungkan kejadian dengan `rx_delta` dan tidak membuktikan hilangnya
  masalah. Pada RP2350, definisikan counter/log yang dapat diuji dan korelasikan
  dengan playback.
  Sumber: [HANDOVER legacy](legacy-esp32/HANDOVER.md), sumber lama L146;
  [PROGRESS legacy](legacy-esp32/PROGRESS.md), L14 (`d11856e`). Status:
  sesi tanpa taser **dilaporkan pada ESP32-S3**; hubungan sebab-akibat tidak
  terverifikasi.

- **Clock drift sekitar 25 ppm.** Ulangi pengukuran dengan metode, kondisi,
  durasi, dan log yang tercatat; jangan menganggap angka historis sebagai
  karakteristik RP2350.
  Sumber: [HANDOVER legacy](legacy-esp32/HANDOVER.md), sumber lama L147
  (`d11856e`). Status: temuan lama dengan kondisi ukur yang perlu konfirmasi;
  belum terverifikasi pada RP2350.

- **Cushion I2S mendekati nol.** Ukur pada implementasi PIO I2S yang
  sebenarnya dan bandingkan dengan underrun serta penerimaan USB. Estimasi
  ring DMA ESP lama bukan bukti data fisik tersedia pada target.
  Sumber: [HANDOVER legacy](legacy-esp32/HANDOVER.md), sumber lama L148;
  [PROGRESS legacy](legacy-esp32/PROGRESS.md), L21 (`d11856e`). Status:
  risiko/estimasi lama pada ESP32-S3; belum terverifikasi pada RP2350.

- **`sof` dan `iso_incomplete`.** Pastikan dahulu event/counter apa yang
  diekspos stack USB RP2350. Nilai `sof` yang lama dilaporkan tidak tepercaya;
  `iso_incomplete=na` berasal dari batas driver ESP lama, bukan diagnosis
  controller target.
  Sumber: [HANDOVER legacy](legacy-esp32/HANDOVER.md), sumber lama L150;
  [PROGRESS legacy](legacy-esp32/PROGRESS.md), L20 (`d11856e`). Status:
  `sof` bermasalah **dilaporkan pada ESP32-S3**; counter incomplete tidak
  tersedia pada driver lama; implementasi target belum diverifikasi.

- **Beban CPU DSP, termasuk estimasi `<25%` pada 96 kHz.** Estimasi tersebut
  **bukan hasil ukur**. Ukur beban dan worst-case pada M33 untuk ukuran blok,
  sample rate, filter, dan workload yang benar-benar direncanakan.
  Sumber: [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), sumber lama
  L111; [PROGRESS legacy](legacy-esp32/PROGRESS.md), L119–121
  (`d11856e`). Status: estimasi lama **bukan hasil ukur**; telemetry branch
  DSP ESP32-S3 terbuild namun belum dites di perangkat; beban RP2350 belum
  terverifikasi.

- **Board, pinout, dan wiring RP2350-Plus.** Verifikasi dari dokumentasi
  board dan pengukuran yang sesuai sebelum menetapkan GPIO atau menyatakan
  perangkat keras berfungsi.
  Sumber: persyaratan Pico DAC saat ini; tidak ada bukti pinout RP2350 dalam
  ref lama `d11856e`. Status: **tidak terverifikasi**.

## Temuan dan keputusan setelah d11856e

Temuan kode di bawah berasal dari ref `origin/feature/windows-app` @
`21277b7c8183fb35ae17b740342b52c15435132e` dan
`origin/feature/dsp-smoothing` @
`9240558f211a155c56daa7fc0d1ed9b4d0aabc27`. Keputusan dan laporan baru
bersumber dari instruksi pengguna tanggal 2026-12-07.

1. **Desinkronisasi app dan OLED.** Kode firmware memakai satu konfigurasi DSP
   (`pending_cfg`); pembacaan CDC dan pengendali OLED mengakses konfigurasi
   tersebut. App meminta state saat koneksi dan setelah `load_preset` dari app,
   lalu men-seed coalescer. Saat mengirim perubahan band, app membentuk tuple
   lengkap dari state lokal; coalescer dapat menolak update yang sama dengan
   nilai terakhir yang di-seed/terkirim, meskipun nilai itu sudah usang setelah
   perubahan dari OLED. Sumber: `feature/windows-app` @ `21277b7`,
   `MainViewModel.cs` L124–144, L160–171, L252–268,
   `CdcProtocol.cs` L12–24, `CdcUpdateCoalescer.cs` L9–25, L28–53;
   `feature/dsp-smoothing` @ `9240558`, `main/cdc_protocol.c` L28–59,
   `main/dsp_engine.c` L19–27, L235–249, `main/oled_ui.c` L322–395.
   **Status: TERBUKTI DARI KODE.** Pengguna melaporkan slider terasa hampir
   tidak mengubah suara setelah mengganti profil di OLED. **Status dampak:
   LAPORAN PENGGUNA, belum terbukti sebagai penyebab.** Kandidat lain yang
   disebutkan: band `en=false`, atau gain kurang dari 0,05 dB dianggap
   identitas oleh DSP. Semua perilaku dan dampak ini adalah bukti/rencana pada
   ESP32-S3; belum diuji pada RP2350.

2. **Alur OLED.** Pada layar utama, UP/DOWN memuat preset dan BACK mengubah
   status Soundstage. Menu berisi Preset, Soundstage, Preamp, 15-Band PEQ, dan
   Save Flash. PEQ OLED hanya mengubah gain, dengan batas −12 sampai +12 dB
   dan langkah 0,5 dB. Untuk mencapai edit gain pertama dari home diperlukan
   enam penekanan: OK, tiga kali DOWN ke menu PEQ, OK, lalu OK untuk mode edit.
   Layar digambar ulang setiap 50 ms.
   Sumber: `feature/dsp-smoothing` @ `9240558`, `main/oled_ui.c` L317–395,
   L432–468, L473–488. **Status: TERBUKTI DARI KODE** pada sumber ESP32-S3;
   belum diverifikasi pada RP2350.

3. **Arah produk dan usulan mekanisme.** Arah dari pengguna: sinkronisasi,
   paritas profil OLED dan app, UX OLED baru (UP/DOWN volume di home, preset
   dipindah ke menu), serta UI app bergaya FiiO Control. Mekanisme nomor revisi
   konfigurasi (`rev`), `get_status`, dan ACK yang menggemakan nilai adalah
   usulan asisten AI (Claude), belum diputuskan pengguna.
   Sumber: arah produk dari pengguna dan usulan asisten AI (Claude), sesi
   perencanaan 2026-12-07. **Status: KEPUTUSAN/RENCANA, belum ada desain
   terverifikasi dan belum dikerjakan.**

4. **Volume host melalui HID Consumer Control.** Ide menggunakan Volume
   Up/Down/Mute dari OLED agar host mengubah volumenya sendiri. Di ESP32-S3
   ide ini dihindari karena keterbatasan endpoint; kebutuhan endpoint, PID,
   serta perilaku host harus diteliti ulang sebelum dipilih pada RP2350.
   Sumber: keputusan/ide pengguna, 2026-12-07. **Status: IDE, BELUM
   DITELITI.**

5. **Penemuan port COM Windows.** `Win32_PnPEntity.DeviceID` adalah ID
   perangkat, bukan nama port. Kode mengambil ID CDC dari `PNPDeviceID` dan
   mengekstrak `COMn` dari properti `Name` menggunakan regex
   `\((COM\d+)\)`. Sumber: commit app `7168ec2`, lalu
   `feature/windows-app` @ `21277b7`,
   `windows-app/HifiDac.Control/Transport/SerialPortCatalog.cs` L11–19,
   L26–54. **Status: PERBAIKAN TERBUILD dan lulus tes unit menurut catatan
   yang diberikan; deteksi otomatis di perangkat BELUM DIUJI.**

6. **Spesifikasi board Waveshare RP2350-Plus (16 MB).** Data halaman produk
   yang dilaporkan dibaca pada 2026-12-06: RP2350A, dua Cortex-M33 dan dua
   Hazard3, clock sampai 150 MHz (spesifikasi), SRAM 520 KB, flash W25Q128JVSIQ
   16 MB, Type-C, USB 1.1 device/host, 26 GPIO, 12 state machine PIO, regulator
   DC-DC MP28164, header baterai, tombol BOOT/RESET, titik debug, serta
   kompatibilitas add-on modul Pico. Sumber: [halaman produk Waveshare](https://www.waveshare.com/rp2350-plus.htm),
   dibaca oleh asisten AI (bukan Copilot) pada 2026-12-06. Copilot tidak dapat
   memverifikasi ulang karena HTTP 403. **Status: SPESIFIKASI PRODUSEN; pinout
   dan wiring TIDAK TERVERIFIKASI.** Tidak ada pengujian fisik board dalam
   pekerjaan ini.

7. **Risiko yang perlu diteliti.** Kemungkinan derau DC-DC terhadap PCM5102A;
   board tidak memiliki jembatan USB-UART sehingga log mungkin memerlukan
   UART eksternal atau CDC kedua; flashing lewat BOOT/UF2 dan opsi reboot ke
   BOOTSEL melalui antarmuka reset Pico SDK; PIO I2S biasanya memerlukan pin
   BCK dan LRCK berurutan; overclock di atas 150 MHz berada di luar spesifikasi.
   Mulai dari 150 MHz dan, jika diuji, naik bertahap hanya dengan telemetri.
   Sumber: saran asisten AI (Claude) dalam sesi perencanaan, 2026-12-07.
   **Status:
   HIPOTESIS/RISIKO, belum diuji.** Tidak ada klaim wiring atau performa board.

8. **Opsi debug dengan board lama.** Saran memakai board ESP32-S3 lama sebagai
   adapter USB-UART: tahan EN ke GND, sambungkan TX/RX ke UART RP2350 dengan
   ground bersama, dan tukar TX/RX bila tidak ada keluaran. Sebelum mencoba,
   verifikasi level tegangan dan sambungan board yang digunakan.
   Sumber: saran asisten AI (Claude) dalam sesi perencanaan, 2026-12-07.
   **Status: SARAN, belum dicoba.**

9. **Laporan uji drain-only USB tahap 3b (2026-12-09).** Laporan pengguna dari
   log UART 80 detik saat nada uji I2S masih aktif: `usb_rx_bytes/s=288000`
   ketika memutar PCM24 48 kHz dan nol saat idle; `usb_unexpected_pkt_sizes=0`,
   `overruns=0`, `txstall=0`, `dma_blocks=1000/s`, `max_irq_us=13` (17 pada
   detik pertama). Tiga kali, `usb_rx_bytes/s` turun menjadi `287712` tepat
   setiap 8 detik; `usb_frames_total=383952`, kurang 48 frame dari nominal
   384000 selama 8 detik. `virtual_underruns` juga berkelompok sekitar setiap
   8–9 detik. **Status: LAPORAN PENGGUNA, bukan pengukuran independen.**
   Interpretasi sekitar 125 ppm, ring turun kira-kira 6 frame/detik, dan
   perkiraan ring 384 frame kosong sekitar 64 detik adalah inferensi dari
   log; perbedaan basis waktu window perangkat dan SOF host masih mungkin dan
   belum diverifikasi. Ini belum menguji audio USB keluar ke DAC.

10. **Kebutuhan kendali laju dan kualitas clock tahap 3b.** Karena pola laporan
    di atas, trim lambat direncanakan terpisah setelah integrasi audio fixed
    48 kHz: EMA atas `ring_fill - 384`, konstanta waktu beberapa detik,
    `RATE_TRIM_MAX_PPM=400`, dan telemetri `rate_trim_ppm`. Sekitar 125 ppm
    setara rata-rata 0,78 langkah divider Q8 pada divider nominal 6250; dither
    6250/6251 diperkirakan memilih 6251 hampir terus-menerus untuk arah
    koreksi yang dibutuhkan bila ring memang menurun. **Status: RENCANA,
    belum diimplementasikan atau diuji.** Perkiraan sideband dithering blok
    1 ms sekitar −50 hingga −60 dB pada nada 10 kHz adalah perkiraan kasar,
    bukan pengukuran dan tidak terverifikasi. Pilihan kualitas lanjutan yang
    belum dikerjakan: dither lebih cepat dari 1 kHz (contoh DMA berpacu timer)
    atau endpoint asinkron dengan feedback; opsi terakhir memerlukan perubahan
    deskriptor dan PID baru. Acuan TinyUSB untuk Windows Full-Speed merujuk
    format feedback 16.16/4 byte; rincian mode harus diverifikasi sebelum
    eksperimen.

11. **Laporan uji perangkat audio USB-ke-I2S, commit 3 (2026-12-09).**
    Pengguna melaporkan log UART 390 detik dari firmware `7767e53` saat
    PCM24 48 kHz diputar dari Windows. USB audio masuk; state `PREFILL`→`RUN`
    pada iterasi 30; `tone_active=0` setelah iterasi 1; `atten_db=-20`,
    `txstall=0`, `dma_blocks=1000/s`, `overruns=0`; `max_irq_us` 37–38 us,
    mencapai 66 us saat masuk RUN. Isi ring dilaporkan turun 384→48 frame
    dalam ~57 s (`336/57 ≈ 5,9`, sekitar 6,0 frame/s atau 125 ppm relatif
    terhadap 48 kHz); satu paket 48 frame hilang tiap ~8 s, dengan enam
    underrun pada iterasi 95, 144, 200, 257, 323, 379. Tiga underrun lain
    pada iterasi 104, 297, 300 bertepatan dengan `usb_rx_bytes/s=282816`/
    `283104`, kekurangan 864/816 frame (17–18 paket, ~17–18 ms), dan
    `ring_fill_min=0`. `usb_unexpected_pkt_sizes` naik 0→11; laporan
    pengguna menyebut sisa 4 byte saat dibagi 6, tetapi ukuran paket aktual
    belum diketahui. **Status: LAPORAN PENGGUNA, bukan pengukuran independen.**
    Penurunan fill menunjukkan selisih laju relatif pada interval itu; tidak
    membuktikan apakah jam host atau Pico yang bergeser. Hasil mendengar audio
    belum dilaporkan. Ring 384 frame (8 ms) tidak cukup menahan lubang
    17–18 ms yang dilaporkan.

12. **Playback Android 44,1 kHz tersendat (laporan pengguna, 2026-12-10).**
    Pengguna melaporkan pemutaran musik 44,1 kHz melalui USB exclusive di
    Android tersendat dan merekam log UART sekitar 400 detik; segmen dimulai
    pada 44,1 kHz dan berakhir pada 48 kHz. Isi log belum dianalisis secara
    independen. Pembacaan kode pada `e724ceb` menunjukkan USB menerima kedua
    rate, tetapi `current_sample_rate` USB berawal 44,1 kHz sedangkan divider
    PIO I2S diinisialisasi tetap untuk 48 kHz dan tidak berubah saat `SET_CUR`.
    Ini mendukung **hipotesis** ketidakcocokan laju: I2S mengonsumsi 48.000
    frame/s saat USB memasok 44.100 frame/s, selisih teoritis 3.900 frame/s.
    Bila suplai USB benar-benar 44,1 kHz, tanda yang diharapkan pada segmen
    tersebut adalah `usb_rx_bytes/s` sekitar `264600` dan kenaikan underrun
    sekitar 2–3 per detik setelah prefill habis. Angka ini adalah prediksi
    dari laju dan ring 1536 frame, **bukan hasil yang diamati dari log**.
    **Status bukti:** gejala dan log 400 detik adalah LAPORAN PENGGUNA;
    mekanisme adalah hipotesis dari kode, belum dikonfirmasi melalui log atau
    pengukuran independen. Pada baseline `e724ceb`, jalur I2S 44,1 kHz belum
    didukung; branch tahap 3b kini memiliki implementasi yang terbuild, tetapi
    perpindahan rate dan playback 44,1 kHz belum diuji di perangkat.

13. **Status tahap 3b terkini (2026-12-16; branch `fw/stage3b-usb-audio`,
    firmware `8864689`).** Status ini memperbarui rencana dan hasil lama di
    butir 9–12:
    - **Drain USB 48 kHz — terverifikasi perangkat (laporan pengguna):**
      aliran `288000 B/s`, tanpa ukuran paket aneh. Perkiraan selisih clock
      host-Pico sekitar `125 ppm` dan ring berkurang sekitar `6 frame/s`
      adalah hitungan dari laporan; sumber perbedaan jam **belum diketahui**.
    - **Audio USB ke DAC — terverifikasi perangkat (laporan pengguna):**
      musik Spotify/Mornye dan tes kanal web terdengar dengan kanal kiri/kanan
      benar, tanpa letupan atau dropout terdengar. Ini bukan pengukuran
      kualitas audio.
    - **Log 390 detik dari firmware `7767e53` — terverifikasi perangkat
      (laporan pengguna):** 9 underrun; 6 terkait pola drift dengan jarak
      49–57 detik dan 3 bertepatan dengan lubang data host 17–18 ms. Firmware
      tersebut memakai ring 384 frame (8 ms), tidak cukup untuk lubang data
      yang dilaporkan.
    - **Ring 4096 frame/pre-fill 1536 frame — terbuild** pada firmware
      `8864689`; **belum dites** di perangkat dengan identitas firmware
      terkonfirmasi. Log sesudahnya dengan `ring_fill_max=384–433` dan jarak
      underrun sekitar 54 detik kemungkinan berasal dari firmware lama, jadi
      tidak membuktikan kondisi buffer baru.
    - **I2S 44,1 kHz — terbuild** pada `8864689`; perpindahan rate dan
      playback Android 44,1 kHz **belum dites** di perangkat. Gejala Android
      tersendat tercatat pada firmware tanpa dukungan I2S 44,1 kHz; penjelasan
      I2S terkunci 48 kHz adalah hipotesis dari kode lama.
    - **Atenuasi `OUTPUT_ATTEN=-20 dB` — terverifikasi perangkat (laporan
      pengguna):** volume Windows 100% dilaporkan tidak terlalu keras. Jangan
      menghapus atenuasi tanpa pengganti kendali volume.
    - **Belum dikerjakan:** trim laju sekitar 125 ppm, HID volume, dan
      endpoint feedback. Seluruh laporan di atas adalah laporan pengguna,
      bukan verifikasi independen; lihat pembaruan log yang lebih baru di
      bawah.

## Temuan terkini: drift ring, feedback USB, dan rencana (2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

### Audit source rate-matching (baca-saja, 2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- `firmware/src/usb_descriptors.h` memberi endpoint isochronous OUT atribut
  `TUSB_ISO_EP_ATT_ADAPTIVE | TUSB_ISO_EP_ATT_DATA`; ini endpoint data Adaptive,
  bukan endpoint asynchronous dengan explicit feedback.
- `firmware/tusb_config.h` menyetel `CFG_TUD_AUDIO_ENABLE_FEEDBACK_EP=0`,
  `CFG_TUD_AUDIO_ENABLE_EP_IN=0`, dan FIFO OUT TinyUSB maksimum maupun software
  sebesar 288 byte. Tidak ada endpoint feedback pada descriptor konfigurasi ini.
- `tud_audio_rx_done_isr()` pada `firmware/src/usb_device.c` membaca paket dari
  FIFO TinyUSB dan memindahkan frame ke ring aplikasi. Pada TinyUSB vendored,
  `audiod_rx_xfer_isr()` menulis paket ke FIFO, menjadwalkan transfer berikut,
  menjalankan update FIFO_COUNT (jika feedback diaktifkan), lalu memanggil
  callback aplikasi. Karena callback segera membaca `n_bytes_received`, FIFO
  tersebut hanya berisi paket sesaat; FIFO_COUNT biasa tidak mewakili tren ring
  aplikasi 4096 frame pada arsitektur ini.
- `firmware/src/i2s_tone.c` menerapkan divider nominal setelah rate SET_CUR dan
  mempertahankan 48 kHz tetap atau dithering statis 44,1 kHz. Tidak ditemukan
  loop kendali yang mengoreksi laju I2S berdasarkan occupancy ring. Maka buffer
  mampu menunda underrun tetapi tidak mengoreksi selisih laju rata-rata.
- Descriptor Adaptive membuat koreksi clock di sisi sink lokal (mengikuti
  suplai USB) kandidat yang paling konsisten dengan profil saat ini. Mengubah
  ke asynchronous sink + explicit feedback adalah alternatif arsitektural yang
  memerlukan desain endpoint/descriptor baru dan validasi host.
- `tools/summarize_log.py` menghitung slope dari regresi nilai tengah
  `(ring_fill_min + ring_fill_max) / 2` per jendela RUN, bukan dari sampel fill
  sesaat atau rata-rata fill kontinu. Tren turun tampak pada min, max, dan titik
  tengah, sehingga indikasi drift tetap berguna; nilai ppm harus disebut
  **estimasi occupancy**, bukan pengukuran clock.

**Kesimpulan audit:** ada alasan arsitektural yang masuk akal untuk penurunan
ring—endpoint menyatakan Adaptive, sementara laju I2S hanya nominal dan tidak
ditrim untuk mengikuti data masuk. Log menunjukkan tren yang konsisten, tetapi
tidak mengisolasi akurasi clock maupun menyingkirkan bias telemetry. Belum ada
perubahan firmware atau solusi yang diputuskan.

### Bukti dari log Pico

- Log [win_441khz.txt](../logs/win_441khz.txt) dan
  [win_48khz.txt](../logs/win_48khz.txt) masing-masing melaporkan
  `fw=95db8bf-dirty`. HEAD repo adalah `95db8bfd597ec831a86e465225210c4dd83ed406`,
  tetapi akhiran `-dirty` berarti source saat build memiliki perubahan lokal;
  log bukan identitas build bersih yang sepenuhnya dapat direproduksi.
- 44,1 kHz: raw UAC2 SET_CUR tercatat; callback mencatat requested/accepted
  `44100`, lalu UART mencatat `I2S rate applied=44100 Hz`. Segmen RUN sekitar
  179 detik; USB sekitar `264600 B/s`, rate telemetry `44100`, DMA rata-rata
  `918.9 blok/s`, dan `dither_high_blocks` naik rata-rata `662.5/s`.
- 48 kHz: raw SET_CUR tercatat dan `48000` diterima. Segmen RUN sekitar
  181 detik; USB sekitar `288000 B/s`, rate telemetry `48000`, dan DMA sekitar
  `1000 blok/s`.
- Kedua log mencatat nol kenaikan `underruns`, `overruns`, `txstall`, paket
  anomali, dan gap USB yang melebihi 2 ms selama segmen yang dianalisis.
  Parser menandai sejumlah interval dengan kemungkinan kurang satu paket;
  ini klasifikasi dari penghitung byte per jendela, bukan bukti analizer USB
  bahwa paket fisik hilang.
- Isi ring turun pada kedua rate: sekitar `−5.25 frame/s` (`−119.0 ppm`) pada
  44,1 kHz dan `−5.73 frame/s` (`−119.4 ppm`) pada 48 kHz. Nilai ini dihitung
  oleh `tools/summarize_log.py` dari tren ring log. Kesamaan besarnya
  menguatkan dugaan ada selisih laju relatif atau perbedaan basis hitung,
  tetapi tidak menentukan clock mana yang menjadi sumbernya.
- `rate_hz`, `i2s_rate`, divider, dan `dither_high_blocks` adalah telemetry
  software. Tidak ada pengukuran fisik clock I2S pada log ini. Nol underrun
  selama sekitar tiga menit juga tidak membuktikan pemutaran jangka panjang
  stabil; ekstrapolasi waktu sampai ring kosong bukan hasil pengukuran.
- Bukti baru ini menggantikan dugaan lama untuk sesi log ini bahwa SET_CUR
  44,1 kHz tidak sampai/diterapkan. Bukti tersebut tidak menghapus laporan
  underrun lama di ESP32 atau menjamin audio terbaru tidak tersendat secara
  terdengar.

### Penilaian catatan Gemini `buffer underun-v2.md`

- **Didukung secara prinsip:** host USB dan clock lokal I2S bisa berbeda;
  pre-fill mengurangi risiko kosong saat stream baru mulai; buffer lebih besar
  menyerap jeda host, tetapi tidak meniadakan drift permanen. UAC2 asynchronous
  speaker biasanya memakai feedback endpoint untuk membantu host menyesuaikan
  jumlah sampel.
- **Jangan samakan dua FIFO:** panduan Espressif tentang setengah FIFO merujuk
  FIFO software UAC/TinyUSB. Pico memiliki ring aplikasi audio 4096 frame dan
  pre-fill 1536 frame, terpisah dari FIFO EP OUT TinyUSB. Menaikkan pre-fill ke
  setengah kapasitas atau memakai `AUDIO_FEEDBACK_METHOD_FIFO_COUNT` tanpa
  memahami buffer yang sedang dipantau belum tentu memperbaiki drift ring
  aplikasi.
- TinyUSB menjelaskan `FIFO_COUNT` sebagai feedback berdasarkan level FIFO
  software OUT, dengan target default setengah FIFO; metode ini tidak otomatis
  mengukur clock I2S fisik. Bila audio segera dipindah dari FIFO TinyUSB ke
  ring aplikasi, audit harus memastikan loop feedback melihat buffer yang
  benar-benar mencerminkan selisih laju USB dan I2S.
- Klaim format feedback “Windows harus 16.16 dan Android menerima 16.16” tidak
  diperlakukan sebagai aturan lintas-host yang sudah terbukti. Cocokkan UAC2,
  full-speed, quirk OS, descriptor endpoint, serta versi TinyUSB yang benar-
  benar dipakai. Dokumentasi TinyUSB saat ini menyebut 4-byte 16.16 untuk UAC2;
  repo vendored dan host aktual tetap perlu diaudit sebelum dipilih.
- Ambang “tidak ada data selama 100 ms berarti stream baru” adalah heuristik
  implementasi, bukan persyaratan umum UAC. Nilai itu tidak boleh dimasukkan
  tanpa memeriksa dampaknya terhadap pause/seek dan state stream.
- Hitungan payload PCM24 stereo packed adalah 6 byte/frame: nominal 576 B/ms
  pada 96 kHz, sebelum headroom paket. Secara teori berada di bawah batas
  full-speed 1023 B/frame, tetapi itu hanya hitungan payload; descriptor,
  ukuran endpoint/FIFO, feedback, bandwidth gabungan, dan jalur I2S 88,2/96
  kHz tetap belum diverifikasi pada proyek ini.

### Arah kerja yang belum diputuskan

Audit baca-saja source selesai. Berikutnya bandingkan: (1) koreksi laju lokal
I2S berbasis occupancy ring, yang selaras dengan descriptor Adaptive saat ini,
atau (2) mengubah sink menjadi asynchronous dengan explicit feedback yang
mencerminkan konsumsi I2S/ring. Keduanya belum dipilih. Feedback memerlukan
perubahan endpoint/descriptor; trim lokal mengubah timing I2S. Jangan
mengimplementasikan salah satunya tanpa persetujuan pengguna.

Rujukan primer/implementasi:

- [USB Audio Class 2 specification, synchronization types](https://www.usb.org/sites/default/files/Audio2_with_Errata_and_ECN_through_Apr_2_2025.pdf)
- [TinyUSB Audio class documentation](https://docs.tinyusb.org/en/latest/reference/class/audio.html)
- [TinyUSB UAC2 speaker with feedback example](https://github.com/hathach/tinyusb/tree/master/examples/device/uac2_speaker_fb)
- [Espressif TinyUSB application guide, feedback and pre-fill](https://docs.espressif.com/projects/esp-iot-solution/en/latest/usb/usb_overview/tinyusb_guide.html)
- [RP2350 UAC2/I2S example with 48 kHz feedback](https://github.com/DaleFarnsworth/rp2350keyer)
- [pico-dac3: 44.1/48/88.2/96 kHz and explicit feedback](https://github.com/td2sk/pico-dac3); project README says RP2040 hardware-tested, RP2350 support build-tested only.

## Status implementasi async sink (2026-12-18)

Prototype descriptor asynchronous + feedback manual berbasis ring aplikasi
diterapkan pada branch `fw/stage3b-async-feedback`. Implementasi hanya
mendukung rate 44,1/48 kHz; 96 kHz belum tersedia. Build berhasil dan parser
log mencatat `feedback_ppm`, tetapi perangkat belum diflash atau diuji. Ini
belum membuktikan feedback dikenali host atau menghilangkan drift/underrun.
Build disalin ke `firmware/build/async-feedback/` pada checkout utama; branch
baseline tetap tidak diubah/di-merge ke `main`. Lihat
[ASYNC_SINK_USB_BANDWIDTH.md](ASYNC_SINK_USB_BANDWIDTH.md) untuk detail dan
status validasi.

**Editor terakhir bagian ini:** Codex (GPT-6), 2026-12-18.
