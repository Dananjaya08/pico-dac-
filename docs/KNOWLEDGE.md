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
