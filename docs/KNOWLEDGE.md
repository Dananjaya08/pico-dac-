# Pengetahuan dan Batas Bukti

Dokumen ini memisahkan gagasan yang berpotensi portabel, rincian implementasi
ESP32-S3 yang tidak dibawa, dan hal yang harus diuji ulang pada RP2350. Semua
rujukan repo lama menunjuk `origin/docs/handover` @
`d11856e40899a23312e91b52867ac1351074e4a9` (`d11856e`). Nomor baris mengacu
pada berkas sumber lama sebelum banner legacy ditambahkan.

**Tidak ada hasil RP2350 yang terverifikasi.** Pinout dan wiring Waveshare
RP2350-Plus belum terverifikasi. Status "terbuild" atau laporan uji dari
ESP32-S3 tidak membuktikan perilaku pada RP2350.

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
