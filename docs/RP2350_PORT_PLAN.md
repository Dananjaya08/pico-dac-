# Rencana Riset Port RP2350

**Status per 2026-12-18:** pembaruan ini merevisi rencana lama setelah
implementasi tahap 3b dan analisis log 44,1/48 kHz. Firmware USB-ke-I2S
terbuild dan log pengguna mencatat SET_CUR serta rate software diterapkan,
tetapi ring turun sekitar 5-6 frame/detik pada kedua rate. Stabilitas jangka
panjang dan sumber selisih laju belum diketahui. Tahap prioritas adalah audit
rate-matching, bukan DSP atau high-rate.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

## 1. Toolchain dan target board

- Rilis stabil Pico SDK terbaru yang dapat diverifikasi saat riset ini adalah
  **2.3.1** (rilis 2026-09-04) [R1]. Dokumentasi resmi SDK menampilkan
  Release 2.3.1 dan mengarahkan pengguna Windows ke ekstensi Raspberry Pi Pico
  untuk VS Code [R2].
- Pico SDK 2.3.1 memuat board definition
  `waveshare_rp2350_plus_16mb`; header menyetel varian `PICO_RP2350A` dan
  ukuran flash 16 MiB. Nama target CMake yang direncanakan:
  `PICO_BOARD=waveshare_rp2350_plus_16mb` [R3]. Ini adalah konfigurasi SDK,
  bukan verifikasi bahwa pin header board fisik sudah sesuai.
- Panduan Windows: pasang VS Code dan ekstensi resmi Raspberry Pi Pico,
  pilih SDK 2.3.1 serta toolchain yang dikelola ekstensi, lalu buat proyek
  C/C++ dengan target `waveshare_rp2350_plus_16mb`. Ekstensi mengelola SDK,
  compiler, CMake, dan Ninja; README ekstensi menyatakan Windows 10/11
  didukung, tetapi juga memberi catatan bahwa ekstensi masih dalam
  pengembangan [R2][R4]. Jangan menganggap versi tool lain yang dipasang
  ekstensi sebagai pin proyek tanpa mencatatnya.
- Alternatif konfigurasi CMake untuk proyek yang kelak memiliki `CMakeLists.txt`:

  ```powershell
  cmake -S . -B build -G Ninja -DPICO_BOARD=waveshare_rp2350_plus_16mb
  cmake --build build
  ```

  Konfigurasi build nyata dicatat di [firmware/README.md](../firmware/README.md).
- TinyUSB **0.21.0** adalah rilis upstream terbaru yang terverifikasi
  (2026-06-30) [R5]. Catatan rilis Pico SDK 2.3.1 menyatakan TinyUSB bawaan
  tidak diperbarui pada rilis tersebut dan menyebut `PICO_TINYUSB_PATH` untuk
  menggunakan salinan upstream [R1]. Karena itu, versi TinyUSB yang benar-benar
  dipakai harus dipilih dan dikunci terpisah; jangan mengasumsikan SDK 2.3.1
  sudah menyertakan 0.21.0.
- Target prosesor yang direncanakan adalah ARM Cortex-M33, bukan Hazard3.
  Dokumentasi Raspberry Pi menyebut pilihan arsitektur RP2350 sebagai dual-core
  Arm Cortex-M33 atau dual-core Hazard3 RISC-V; frekuensi sampai 150 MHz,
  SRAM 520 kB, USB 1.1, dan 12 state machine PIO [R6]. Operasi port harus
  memilih konfigurasi M33 secara eksplisit dan mencatat konfigurasi toolchain.

## 2. USB: UAC2, CDC-ACM, HID, endpoint, dan DPRAM

RP2350 memiliki USB 1.1 controller/PHY dengan dukungan device dan host [R6].
Rencana perangkat adalah USB device full-speed dengan UAC2 speaker, CDC-ACM
untuk protokol kontrol, dan antarmuka HID Consumer Control opsional. TinyUSB
menyediakan driver UAC1/UAC2, CDC, dan HID; UAC2 + CDC juga memiliki contoh
komposit [R7][R8]. Usage Consumer Control untuk Volume Up/Down/Mute harus
mengikuti HID Usage Tables dan dites per host [R17].

### Sinkronisasi audio

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Implementasi tahap 3b saat ini menerima PCM24 packed stereo 44,1/48 kHz dan
  mengirimnya ke PIO I2S. Audit source memastikan endpoint OUT menyatakan
  Adaptive (`usb_descriptors.h`), sedangkan feedback endpoint dinonaktifkan di
  `tusb_config.h`.
- Log terbaru mencatat SET_CUR 44,1/48 kHz accepted dan telemetry `I2S rate`
  sama dengan request. Ini membuktikan jalur software pada sesi log, bukan
  frekuensi fisik clock.
- Ring aplikasi turun sekitar 5-6 frame/detik pada kedua rate, walau counter
  underrun masih nol selama segmen sekitar tiga menit. Temuan ini konsisten
  dengan risiko drift; sumbernya (host, clock lokal, atau basis hitung) belum
  terisolasi.
- TinyUSB EP OUT software FIFO adalah 288 byte. Jalur driver menulis paket ke
  FIFO lalu memanggil callback; callback aplikasi segera menguras paket ke ring
  aplikasi 4096 frame. Karena update FIFO_COUNT dilakukan sebelum callback,
  metode itu tidak mengamati tren ring jangka panjang pada arsitektur ini.
- `i2s_tone.c` memakai divider nominal 48 kHz atau dither statis 44,1 kHz dan
  tidak mengoreksi laju berdasarkan occupancy ring. Ini celah rate-matching yang
  konsisten dengan tren log, tetapi belum membuktikan sumber clock fisiknya.
- **Arah kandidat, belum dipilih:** koreksi laju lokal I2S berbasis occupancy
  paling konsisten dengan endpoint Adaptive saat ini. Alternatif adalah
  asynchronous sink dengan explicit feedback berbasis laju konsumsi/ring;
  memerlukan desain endpoint/descriptor dan validasi host. Kedua jalur memerlukan
  persetujuan sebelum perubahan firmware.
- Prefill memberi headroom saat stream mulai; buffer lebih besar menahan jeda
  host, tetapi tidak menghilangkan selisih laju menetap. Rekomendasi 50% dari
  panduan Espressif merujuk FIFO UAC internal dan bukan otomatis ambang ring
  aplikasi [R19]. Ambang idle 100 ms adalah heuristik, bukan kewajiban UAC.
- Format feedback 16.16/10.14 harus diverifikasi untuk UAC2 full-speed, versi
  TinyUSB yang benar-benar dipakai, descriptor, serta host sasaran. Jangan
  menganggap pernyataan format/kompatibilitas lintas-OS dari catatan sekunder
  sebagai fakta universal.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

### Paket PCM24 dan anggaran endpoint

Asumsi perhitungan: stereo, PCM packed 24-bit (3 byte per kanal), satu frame
USB full-speed per 1 ms; setiap paket memuat jumlah frame bulat dan endpoint
isochronous full-speed dibatasi 1023 byte per frame oleh USB 2.0 [R9].

| Rate | Frame audio rata-rata per ms | Paket yang bergantian | Ukuran paket maksimum |
|---:|---:|---:|---:|
| 44.1 kHz | 44.1 | 44 / 45 frame | 270 byte |
| 48 kHz | 48 | 48 frame | 288 byte |
| 88.2 kHz | 88.2 | 88 / 89 frame | 534 byte |
| 96 kHz | 96 | 96 frame | 576 byte |

Rumus: `rate * 6 byte / 1000`; contoh 96 kHz = `96 * 6 = 576 byte/ms`.
Keempat ukuran maksimum berada di bawah 1023 byte. Ini hanya hitungan payload;
enumerasi, bandwidth gabungan, timing host, descriptor, dan implementasi TinyUSB
belum diuji.

Pemetaan endpoint **konseptual** berikut memberi gambaran kemungkinan jumlah
dan payload, bukan descriptor final atau profil tahap 2. Feedback dan HID pada
tabel adalah opsi eksperimen yang belum dipilih:

| Endpoint | Arah dan fungsi | Maksimum asumsi |
|---|---|---:|
| EP1 | CDC bulk IN + OUT | 64 + 64 byte |
| EP2 | Notifikasi CDC IN | 8 byte |
| EP3 | UAC2 audio isochronous OUT | 576 byte |
| EP4 | UAC2 explicit feedback IN, opsi eksperimen terpisah | 4 byte |
| EP5 | HID Consumer Control interrupt IN, belum dipilih | 8 byte |
| **Total payload non-EP0** | 5 nomor endpoint; 6 arah | **724 byte** |

Di `usb_dpram.h`, `USB_DPRAM_SIZE` adalah 4096 dan
`USB_DPRAM_MAX` default ke nilai tersebut. Struktur `usb_device_dpram_t`
menempatkan setup packet, kontrol endpoint, buffer control, serta `ep0_buf_a`
dan `ep0_buf_b` sebelum `epx_data` pada offset `0x180`; ukuran area data
didefinisikan sebagai `USB_DPRAM_MAX - 0x180` [R10]. Dengan nilai default,
kapasitas area data endpoint non-EP0 adalah 3712 byte. EP0 64 + 64 byte berada
di area 0x180-byte awal dan tidak dikurangkan lagi dari area data ini.

Dengan asumsi satu buffer per arah, sisa aritmetis dari 3712 byte setelah
payload tabel non-EP0 adalah 2988 byte. Jika audio OUT memakai double buffer,
tambahkan satu buffer 576 byte: kebutuhan payload menjadi 1300 byte dan sisa
aritmetis 2412 byte. Ini **hitungan dari header, bukan alokasi driver yang
diverifikasi**. Angka tersebut tidak memperhitungkan pembulatan/alignment,
control words, strategi buffering DCD, atau endpoint lain. Verifikasi layout
DPRAM dari driver yang dipilih sebelum menentukan buffer. FIFO audio TinyUSB
adalah buffer software terpisah yang juga memakai SRAM [R7].

CDC memerlukan pasangan bulk IN/OUT dan endpoint notifikasi; HID Consumer
Control menambah antarmuka serta interrupt IN. Jumlah dan alamat endpoint
tersebut hanya rancangan awal dan harus dicocokkan dengan DCD RP2350/TinyUSB
yang dipilih. Gunakan descriptor PCM24 dan PID hanya setelah persetujuan
pengguna. Perubahan descriptor, PID, ukuran paket/FIFO, timing I2S, dan format
JSON CDC tetap memerlukan persetujuan.

## 3. I2S PIO ke PCM5102A

- Gunakan PIO untuk mengirim data I2S secara deterministik; BCK dan LRCK
  direncanakan pada dua GPIO **berurutan** agar dapat dikendalikan dari
  side-set yang sama. DATA memakai GPIO tersendiri. RP2350 PIO mendukung
  program state machine, pemetaan GPIO fleksibel, DMA, dan pembagi clock
  pecahan 16.8 [R11].
- Mode clock yang diusulkan: stereo I2S dengan slot 32-bit yang membawa 24 bit
  valid, sehingga `BCK = 64 * Fs`. Ini asumsi desain, bukan hasil validasi pada
  PCM5102A breakout. BCK teoretisnya 2.8224, 3.072, 5.6448, dan 6.144 MHz untuk
  44.1, 48, 88.2, dan 96 kHz.
- PCM5102A memiliki PLL internal yang menghasilkan SCK dengan referensi BCK;
  TI menyebut penggunaan 3-wire I2S tanpa system clock eksternal [R12]. Rencana
  adalah tidak mengirim MCLK eksternal. Pengguna melaporkan modul dipasang
  dengan SCK ke GND, FMT ke GND, XSMT ke 3,3 V; FLT/DEMP dibiarkan seperti
  sebelumnya. Ini laporan konfigurasi modul, bukan verifikasi wiring pada Pico.
- **Pilihan tahap 3a:** hanya 48 kHz, `clk_sys=150 MHz`, state machine PIO
  rata-rata 6,144 MHz (`2 x BCK`), divider `24 + 106/256`, BCK nominal
  3,072 MHz, LRCK 48 kHz. Implementasi memakai dua instruksi PIO per bit dan
  side-set dua pin: GP2=BCK (bit 0), GP3=LRCK (bit 1), GP4=DIN. Satu slot
  kanal berisi 24 bit PCM valid diikuti 8 bit nol, MSB-first; stereo memakai
  64 BCK per frame. Program merupakan adaptasi `audio_i2s.pio` dari
  pico-extras; header sumber mempertahankan atribusi dan SPDX BSD-3-Clause.
- Alasan desain memilih 2× BCK: satu instruksi untuk fase rendah dan satu
  untuk fase tinggi memberi duty-cycle nominal 50%, tanpa delay tambahan
  dalam setiap periode BCK. Margin nominal dari tepi data ke tepi sampling
  berikutnya adalah setengah periode BCK, sekitar 162,8 ns. Pada 4× BCK,
  SM 12,288 MHz dengan divider `12 + 53/256` juga mewakili rata-rata BCK yang
  sama, tetapi memberi
  resolusi langkah divider lebih kasar (sekitar 320 ppm dibanding 160 ppm
  untuk 2×) dan instruksi tambahan yang tidak dibutuhkan oleh rancangan ini.
  Semua angka ini analisis/hitungan; timing listrik PCM5102A dan duty tepi
  aktual belum diuji.
- Relasi divider 2× tepat secara rata-rata:
  `150000000 * 256 / 6144000 = 6250`, yaitu `24 + 106/256`. Static assertions
  di firmware juga memeriksa 3125 siklus `clk_sys` per frame pada 48 kHz dan
  relasi `SM clock = 2 * 64 * Fs`. Firmware mengharuskan `clk_sys` tepat
  150 MHz saat inisialisasi I2S, tetapi fungsi I2S tidak mengatur clock itu.
- Divider pecahan menjadwalkan interval 24/25 siklus sistem. `106/256`
  disederhanakan menjadi `53/128`, sehingga pola pembagi berulang setiap 128
  siklus state machine (satu frame pada konfigurasi ini). Pergeseran tepi
  hingga sekitar satu siklus sistem (6,67 ns) adalah perkiraan aritmetis,
  bukan hasil ukur. Logic analyzer 24 MHz cukup untuk frekuensi, urutan, dan
  fase kasar, bukan jitter tersebut; ukur jitter tepi dengan osiloskop
  bandwidth memadai. Dampaknya terhadap audio **tidak terverifikasi**.
  Prinsip pembagi PIO dirujuk ke RP2350 datasheet [R6]; nomor halaman rumus
  divider belum dicatat.
- `clk_sys=147.456 MHz` dengan divider bulat 24 adalah alternatif eksperimen
  terpisah untuk 48 kHz, bukan konfigurasi yang dipilih. 44.1 kHz belum
  dipilih atau diimplementasikan; kandidat clock historis tidak boleh
  dianggap sebagai keputusan.
- Dalam program PIO, LRCK berubah satu BCK sebelum MSB; DIN diperbarui saat
  tepi turun dan seharusnya dicuplik PCM5102A pada tepi naik berikutnya.
  Nilai setup/hold dan nomor halaman datasheet PCM5102A Rev. C belum dicatat;
  angka tersebut harus diambil dari datasheet sebelum menyatakan timing cocok.
  Bentuk sinyal fisik dan timing board belum diukur.
- Drift sekitar 25 ppm hanya **dilaporkan pada ESP32-S3** dan bukan karakteristik
  yang boleh diasumsikan pada RP2350. Ukur rasio clock I2S terhadap USB/SOF,
  perubahan fill FIFO, dan feedback yang dikirim; korelasikan dengan
  underrun/overrun [L1].

## 4. DSP, dua core, dan konkurensi

Algoritma biquad float dapat dipertahankan sebagai konsep portabel; optimasi
`esp-dsp` SIMD dan sinkronisasi `portMUX` adalah implementasi ESP lama, bukan
pilihan untuk target ini [L2]. Kandidat yang perlu dibandingkan:

- **CMSIS-DSP 1.18.0** dengan `arm_biquad_cascade_df2T_f32`: pustaka resmi
  menyediakan fungsi DSP untuk Cortex-M dan dokumentasinya menyatakan core M33
  termasuk konfigurasi yang diuji. Integrasi, akurasi numerik, dan kinerja pada
  build Pico tetap belum diuji [R13].
- **Biquad float sendiri** dengan state Direct Form II Transposed per kanal
  dan per band: lebih mudah mengendalikan layout state/crossfade, tetapi harus
  diuji terhadap vektor referensi di PC dan terhadap CMSIS-DSP.

Estimasi aritmetis berikut sengaja konservatif dalam cakupan tetapi **bukan
hasil ukur atau prediksi timing**. Asumsi: seluruh 15 band aktif pada kedua
kanal; satu biquad memerlukan 5 perkalian + 4 penjumlahan per sampel; satu
operasi floating-point dianggap satu siklus ideal; M33 berjalan pada 150 MHz.
Satu frame stereo melewati 30 biquad, jadi sekitar **270 operasi/siklus ideal
per frame stereo**:

| Rate | Satu rantai: operasi/s | Persentase ideal satu core 150 MHz | Dua rantai PEQ saat crossfade |
|---:|---:|---:|---:|
| 48 kHz | 12.96 juta | 8.64% | 17.28% |
| 96 kHz | 25.92 juta | 17.28% | 34.56% |

Perhitungan mengabaikan load/store, loop, konversi PCM24/float, preamp,
limiter, soundstage, pencampuran crossfade, gangguan cache/flash, IRQ, dan
waktu tunggu memori. Laju instruksi float nyata juga tidak diasumsikan sama
dengan satu siklus. Asumsi satu siklus per operasi adalah **batas bawah ideal**;
biquad nyata di M33 kemungkinan 2–3 kali lebih mahal karena load/store, loop,
dan konversi PCM24. Faktor ini hanya peringatan estimasi, bukan hasil benchmark.
Karena itu angka persentase adalah hitungan ideal, bukan angka performa
terukur; angka `<25%` dari dokumen lama juga bukan hasil ukur [L1]. Tidak ada
angka beban DSP yang terukur pada perangkat ini. Benchmark pada perangkat
menjadi syarat sebelum membahas overclock.

Pembagian kerja yang diusulkan:

- Core audio: konsumsi buffer, konversi sampel, DSP, dan refill DMA/PIO.
- Core kontrol: `tud_task()`, CDC, HID, OLED, preset, dan kalkulasi koefisien.
  Pastikan TinyUSB dipanggil dari konteks yang konsisten; dokumentasinya
  memperingatkan pemanggilan core USB serentak dari beberapa task memerlukan
  penguncian yang benar [R14].
- Kirim konfigurasi DSP lengkap sebagai snapshot immutable melalui antrean
  single-producer/single-consumer atau double buffer. Core audio mengganti
  snapshot pada batas blok/frame dan tidak membaca buffer yang sedang ditulis.
  Jangan menghitung koefisien, mengalokasikan heap, menulis flash, mencetak log,
  atau menunggu operasi blocking pada jalur audio realtime.
- Untuk smoothing PEQ, siapkan koefisien dan state rantai baru di luar loop
  audio, lalu crossfade dua rantai lama/baru dengan ramp terukur. Pertahankan
  state filter independen selama transisi dan ukur biaya CPU dua rantai.
  Rencana ini belum diimplementasikan.

## 5. Overclock sebagai eksperimen

150 MHz adalah batas spesifikasi produsen yang dipakai sebagai baseline, bukan
jaminan board telah diuji [R6]. Jangan menaikkan clock default. Setelah seluruh
tahap audio/USB stabil pada 150 MHz, eksperimen opsional dapat berjalan
bertahap **150 -> 200 -> 250 MHz**, satu perubahan per tes, hanya jika ada
kebutuhan terukur.

Pada setiap tahap catat clock yang benar-benar disetel, temperatur sensor
internal sebagai tren (bukan pengganti suhu junction terkalibrasi), tegangan
board jika dapat diukur dengan aman, underrun/overrun, puncak fill FIFO,
deadline DSP, error/reset USB, dan stabilitas selama tes beban panjang.
Hentikan segera pada error audio/USB, deadline terlewat, reset, gejala daya
tidak stabil, atau tren temperatur yang tidak terkendali. Batas temperatur
aman board dan kemampuan regulator belum terverifikasi; jangan menetapkan
ambang numerik tanpa datasheet board. 200/250 MHz berada di luar spesifikasi
150 MHz dan tidak boleh menjadi default.

## 6. Preset, OLED, dan usulan GPIO

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Flash RP2350 eksternal perlu dibagi agar sektor preset tidak menimpa firmware.
Pico SDK menyatakan erase per sektor 4096 byte dan program per halaman
256 byte; operasi flash tidak aman bila core lain atau ISR masih mengeksekusi
kode dari XIP tanpa sinkronisasi [R15]. Rencana: reservasi sektor di ujung
partisi setelah layout firmware ditentukan, simpan record versi + panjang +
CRC + nomor generasi, gunakan dua sektor bergilir untuk pemulihan saat daya
terputus, dan simpan hanya atas perintah pengguna saat audio dihentikan atau
di-mute. Ketahanan/wear dan atomicity harus diuji sebelum dipakai.

OLED I2C beralamat 0x3C dan empat tombol berasal dari implementasi historis
`reference/esp32/oled_ui.h` (file tidak tersedia pada checkout saat ini);
itu bukan bukti modul atau jalur board Pico sama. Board definition resmi SDK
menetapkan default I2C1 SDA=GP6/SCL=GP7, UART0 TX/RX=GP0/GP1, SPI0 GP16-19,
GP23 sebagai pin mode SMPS, serta GP29 sebagai ADC baterai [R3]. Gambar pinout
produsen yang dikirim pengguna menunjukkan pin header fisik untuk GPIO kandidat
[R18].

| Sinyal | GPIO kandidat | Pin header pada diagram | Dasar / batas |
|---|---:|---:|---|
| I2S BCK | GP2 | 4 | Kandidat; berurutan dengan LRCK untuk side-set |
| I2S LRCK | GP3 | 5 | Kandidat; pinout produsen, wiring belum diuji |
| I2S DATA | GP4 | 6 | Kandidat; pinout produsen, wiring belum diuji |
| OLED SDA | GP6 | 9 | Default I2C1 SDK [R3] dan diagram produsen [R18] |
| OLED SCL | GP7 | 10 | Default I2C1 SDK [R3] dan diagram produsen [R18] |
| Tombol UP | GP10 | 14 | Kandidat GPIO; wiring tombol belum diuji |
| Tombol DOWN | GP11 | 15 | Kandidat GPIO; wiring tombol belum diuji |
| Tombol OK | GP12 | 16 | Kandidat GPIO; wiring tombol belum diuji |
| Tombol BACK | GP13 | 17 | Kandidat GPIO; wiring tombol belum diuji |

Nomor header di tabel dibaca dari gambar pinout produsen, bukan hasil
pemeriksaan kontinuitas board fisik. GPIO adalah fungsi multiplex; hindari
memakai GP0/GP1, GP16-19, GP23, dan GP29 bersamaan dengan fungsi board yang
tercatat di SDK [R3]. Sebelum wiring, cocokkan level tegangan, jalur OLED,
tombol, dan jalur DAC dengan board/modul yang tersedia. Alamat 0x3C harus
dikonfirmasi pada modul OLED sesungguhnya.

## 7. Debug, flash, dan reset ke BOOTSEL

- Board definition menetapkan UART0 TX/RX default GP0/GP1 [R3]. Gunakan
  USB-UART eksternal dengan level yang sesuai dan ground bersama, atau CDC
  kedua bila anggaran endpoint/descriptor mengizinkan. Log tidak boleh berasal
  dari jalur audio realtime.
- Usulan memakai board ESP32-S3 lama sebagai adapter USB-UART berstatus
  **saran, belum dicoba**; tahan EN ke GND, sambungkan TX/RX silang dan ground
  bersama, serta verifikasi level tegangan sebelum menghubungkan [L3].
- SDK 2.3.1 menyediakan `reset_usb_boot()` melalui ROM [R16]. Ini kandidat
  untuk permintaan software reboot ke USB boot mode tanpa menekan tombol.
  Enumerasi boot ROM pada board Waveshare dan dukungan upload UF2 harus diuji;
  tombol BOOT/RESET board belum diverifikasi secara fisik.
- SWD adalah opsi debug pada silikon RP2350; ketersediaan pad/konektor dan
  pinout SWD board ini belum terverifikasi. Jangan menghubungkan probe sebelum
  memeriksa skematik board.

## 8. Catu daya dan risiko derau

Kemungkinan derau DC-DC MP28164 terhadap output PCM5102A adalah **risiko,
belum diuji**, bukan temuan pengukuran [L3]. Jangan menyuntikkan catu eksternal
ke rail sebelum skematik board dan batas arus/tegangan diketahui. Setelah itu,
bandingkan konfigurasi catu yang disetujui dengan level output, kabel, beban,
dan sampel digital yang sama; ukur noise/spektrum output analog dan lakukan
perbandingan dengar tersamar dengan perangkat ESP32-S3 historis. Catat
konfigurasi catu dan kondisi uji. Perbandingan dengar sendiri tidak
membuktikan noise rendah atau kesetaraan kualitas.

## 9. Sinkronisasi dan protokol v2

Ini pekerjaan terpisah dari port perangkat keras. Arah paritas profil OLED dan
app, sinkronisasi keadaan, UX OLED (UP/DOWN untuk volume dan preset di menu),
serta UI app bergaya FiiO Control adalah keputusan/arah pengguna. Mekanisme
`rev`, `get_status`, ACK yang menggemakan nilai, serta format perubahan
protokol v2 adalah usulan asisten AI (Claude), belum diputuskan pengguna [L4].
HID Consumer Control untuk mengubah volume host dari OLED tetap ide yang belum
diteliti, bukan keputusan implementasi. Tidak ada perubahan pada perilaku
protokol lama dalam dokumen ini. Setiap spesifikasi baru harus ditinjau dan
disetujui sebelum implementasi; hingga itu, format CDC yang berlaku tetap
[PROTOCOL.md](./PROTOCOL.md).

## 10. Tahap kerja dan gerbang kelulusan

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Log yang sudah diberikan pengguna dianalisis sebelum mengusulkan tes baru.
Urutan berikut memperbarui roadmap lama; tiap gerbang harus memiliki bukti
sesuai target dan tidak menyamakan build dengan uji perangkat.

| Tahap | Pekerjaan | Gerbang sebelum lanjut |
|---:|---|---|
| 1-3a | Bring-up, USB enumerasi, nada I2S 48 kHz | Hasil lama tetap berstatus laporan pengguna/build sebagaimana dicatat di `docs/HANDOVER.md`; wiring dan pengukuran fisik tetap dibatasi oleh bukti yang ada. |
| 3b-a | Audit read-only mode sinkronisasi, endpoint feedback, alur FIFO/ring/I2S | Catat fakta source/descriptor dan batas bukti; tidak ada perubahan firmware pada tahap audit. |
| 3b-b | Pilih dan implementasikan solusi rate-matching 44,1/48 kHz | Persetujuan pengguna untuk perubahan endpoint/descriptor atau timing I2S; satu perubahan kecil per langkah; build bersih dan hasil dapat diidentifikasi. |
| 3b-c | Stabilitas audio tanpa DSP | Ring tidak terus bergerak ke kosong/penuh; log underrun/overrun, packet/gap, dan rate diperiksa pada durasi serta host yang disepakati. Kriteria durasi numerik belum ditetapkan. |
| 4 | Lepas nada uji untuk mode produk; OLED dan empat tombol | UI tidak mengganggu audio; hindari kerja blocking pada jalur audio; fitur diuji dalam konfigurasi yang disepakati. |
| 5 | Baseline audio/UI stabil ke `main` | Review, bukti gerbang sebelumnya, dan persetujuan pengguna. |
| 6 | DSP biquad pada branch 44,1/48 kHz | Vektor PC/perangkat cocok dan worst-case beban/latensi diukur sebelum klaim mampu. |
| 7 | Eksperimen branch 88,2/96 kHz | Descriptor, endpoint/buffer, bandwidth gabungan, I2S clock, feedback, SRAM, dan tes durasi dievaluasi; hitungan payload saja tidak cukup. |
| 8 | HID volume, app/CDC v2, preset lanjutan | Riset endpoint/PID/host dan keputusan produk lebih dahulu. |

## 11. Risiko dan daftar tidak terverifikasi

1. Halaman produk Waveshare yang diminta mengembalikan HTTP 403/challenge saat
   riset ini. Gambar pinout produsen yang dikirim pengguna berhasil dibuka dan
   memverifikasi label GPIO/header yang dicantumkan di tabel, tetapi bukan
   spesifikasi lengkap board atau tes fisik [R18].
2. Pengguna melaporkan mapping rencana Pico berdasarkan modul yang sama dengan
   proyek ESP: PCM5102A BCK=GP2, LRCK=GP3, DIN=GP4, SCK=GND, FMT=GND,
   XSMT=3.3 V; OLED SDA=GP6, SCL=GP7, alamat 0x3C; tombol GP10-13 active-low.
   Mapping dan jumper fisik pada Pico **belum diuji**. FLT/DEMP tidak diubah
   dari modul pengguna. Verifikasi wiring, level, dan strap secara fisik sebelum
   menghubungkan daya.
3. Dukungan gabungan UAC2 full-speed + PCM24 + feedback pada versi TinyUSB/DCD
   RP2350 yang dipilih, jumlah/penempatan endpoint aktual, dan penggunaan DPRAM
   setelah alignment/double buffering: **belum diuji**.
4. Clock PLL kandidat, jitter PIO, BCK/LRCK timing, drift, buffer cushion,
   feedback stabil, USB SOF/iso error, serta perilaku 88.2/96 kHz: **hipotesis
   dan tes ulang diperlukan**. Drift ~25 ppm lama hanya dilaporkan pada
   ESP32-S3 [L1].
5. Biaya siklus DSP M33, akurasi biquad, FPU/compiler flags, waktu crossfade,
   serta beban gabungan USB + OLED + CDC: **bukan hasil ukur**. Angka tabel
   DSP hanya model hitungan ideal.
6. Ketahanan flash, atomic save/power loss, noise DC-DC, kompatibilitas
   host HID, reboot software ke boot ROM, dan adaptor USB-UART board lama:
   **belum diuji**.
7. Overclock 200/250 MHz berada di luar batas spesifikasi 150 MHz; stabilitas,
   temperatur, regulator, dan umur board pada frekuensi tersebut
   **tidak terverifikasi**.

## Sumber

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- [R1] Raspberry Pi, [Pico SDK releases](https://github.com/raspberrypi/pico-sdk/releases),
  tag 2.3.1, 2026-09-04; termasuk catatan bahwa TinyUSB bawaan tidak diperbarui
  pada rilis tersebut.
- [R2] Raspberry Pi, [Pico C/C++ SDK documentation](https://www.raspberrypi.com/documentation/pico-sdk/)
  (Release 2.3.1, diakses 2026-12-07) dan
  [Getting Started](https://pip.raspberrypi.com/documents/RP-008276-DS).
- [R3] Raspberry Pi Pico SDK 2.3.1,
  [waveshare_rp2350_plus_16mb.h](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/boards/include/boards/waveshare_rp2350_plus_16mb.h).
- [R4] Raspberry Pi,
  [Pico VS Code extension README](https://github.com/raspberrypi/pico-vscode/blob/main/README.md),
  accessed 2026-12-07; extension README menyebut Windows 10/11 dan status
  pengembangan.
- [R5] TinyUSB,
  [releases](https://github.com/hathach/tinyusb/releases/tag/0.21.0),
  tag 0.21.0, 2026-06-30.
- [R6] Raspberry Pi,
  [Pico-series documentation](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html)
  (fitur RP2350/Pico 2, diakses 2026-12-07) dan
  [RP2350 datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf),
  RP-008373-DS-4. PDF dapat diakses tetapi teks bagian DPRAM tidak dapat
  diekstrak di lingkungan riset; ukuran 4 KiB perlu dicocokkan kembali pada
  datasheet saat implementasi.
- [R7] TinyUSB documentation, versi upstream 0.21.0,
  [Audio class](https://docs.tinyusb.org/en/latest/reference/class/audio.html),
  [CDC class](https://docs.tinyusb.org/en/latest/reference/class/cdc.html),
  [HID class](https://docs.tinyusb.org/en/latest/reference/class/hid.html),
  dan [UAC2 speaker feedback example](https://docs.tinyusb.org/en/latest/examples/device/uac2_speaker_fb.html).
- [R8] TinyUSB 0.21.0,
  [CDC + UAC2 example](https://docs.tinyusb.org/en/latest/examples/device/cdc_uac2.html)
  serta [UAC2 headset example](https://docs.tinyusb.org/en/latest/examples/device/uac2_headset.html).
- [R9] USB-IF,
  [USB 2.0 Specification](https://www.usb.org/document-library/usb-20-specification),
  halaman spesifikasi diperbarui 2025-06-03; rujukan full-speed isochronous
  payload.
- [R10] Raspberry Pi, RP2350 datasheet RP-008373-DS-4 [R6], bagian USB
  controller/DPRAM; konfirmasi ukuran implementasi melalui Pico SDK 2.3.1,
  header [`USB_DPRAM_SIZE` dan `USB_DPRAM_MAX`](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2350/hardware_structs/include/hardware/structs/usb_dpram.h#L54),
  [`usb_device_dpram_t.epx_data`](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2350/hardware_structs/include/hardware/structs/usb_dpram.h#L87),
  dan [`usb_host_dpram_t.epx_data`](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2350/hardware_structs/include/hardware/structs/usb_dpram.h#L117).
  Anggaran endpoint di atas adalah hitungan dari header, bukan alokasi driver
  yang diverifikasi.
- [R11] Raspberry Pi Pico SDK 2.3.1,
  [hardware/pio.h](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2_common/hardware_pio/include/hardware/pio.h)
  dan
  [hardware/clocks.h](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2_common/hardware_clocks/include/hardware/clocks.h).
- [R12] Texas Instruments,
  [PCM5102A datasheet, Rev. C](https://www.ti.com/document-viewer/PCM5102A/datasheet);
  PLL internal dengan referensi BCK dan mode 3-wire I2S.
- [R13] Arm, [CMSIS-DSP documentation](https://arm-software.github.io/CMSIS-DSP/main/)
  dan rilis [CMSIS-DSP v1.18.0](https://github.com/ARM-software/CMSIS-DSP/releases/tag/v1.18.0),
  2026-09-10.
- [R14] TinyUSB 0.21.0,
  [Concurrency](https://docs.tinyusb.org/en/latest/reference/concurrency.html).
- [R15] Raspberry Pi Pico SDK 2.3.1,
  [hardware/flash.h](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2_common/hardware_flash/include/hardware/flash.h).
- [R16] Raspberry Pi Pico SDK 2.3.1,
  [pico/bootrom.h](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2_common/pico_bootrom/include/pico/bootrom.h).
- [R17] USB-IF,
  [HID Usage Tables 1.5](https://usb.org/sites/default/files/hut1_5.pdf),
  bagian Consumer.
- [R18] Waveshare,
  [gambar detail/pinout RP2350-Plus](https://www.waveshare.com/img/devkit/RP2350-Plus/RP2350-Plus-details-inter.jpg),
  URL yang dikirim pengguna; dibuka dan dibaca secara visual pada 2026-12-07.
- [R19] Espressif, [TinyUSB application guide: UAC feedback and pre-fill](https://docs.espressif.com/projects/esp-iot-solution/en/latest/usb/usb_overview/tinyusb_guide.html). FIFO half-level guidance refers to the UAC software FIFO; do not automatically apply to the application's audio ring.
- [R20] TinyUSB, [Audio class documentation](https://docs.tinyusb.org/en/latest/reference/class/audio.html) and [UAC2 speaker feedback example](https://github.com/hathach/tinyusb/tree/master/examples/device/uac2_speaker_fb).
- [R21] USB-IF, [USB Audio Class 2.0 specification, synchronization types](https://www.usb.org/sites/default/files/Audio2_with_Errata_and_ECN_through_Apr_2_2025.pdf).
- [R22] [Pico 2 Vail Audio](https://github.com/DaleFarnsworth/rp2350keyer), RP2350 UAC2 48 kHz/I2S with async feedback; [pico-dac3](https://github.com/td2sk/pico-dac3) documents 44.1/48/88.2/96 kHz with explicit feedback but says RP2350 is build-tested only.
- [L1] [KNOWLEDGE.md, bagian hipotesis/tes ulang](./KNOWLEDGE.md#L128).
- [L2] `reference/esp32/dsp_engine.c` (file tidak tersedia pada checkout saat
  ini) dan [PROTOCOL.md, bagian implementasi lama](./PROTOCOL.md#L23); hanya
  bukti historis, bukan desain implementasi RP2350.
- [L3] [KNOWLEDGE.md, butir 7-8](./KNOWLEDGE.md#L250); saran/risiko, belum diuji.
- [L4] [KNOWLEDGE.md, temuan dan keputusan](./KNOWLEDGE.md#L215); arah pengguna
  dan mekanisme yang masih merupakan usulan asisten AI dipisahkan di sana.
