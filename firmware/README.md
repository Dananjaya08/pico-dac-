# Firmware Pico DAC: USB audio, I2S, dan diagnostik

> Branch eksperimen `fw/stage3b-async-feedback` menambahkan asynchronous sink
> untuk 44,1/48 kHz. Build tersedia di `firmware/build/async-feedback/`, tetapi
> belum diflash atau diuji pada perangkat. Firmware belum mendukung 96 kHz;
> jangan merge ke `main` sebelum gerbang uji pada
> [dokumen eksperimen](../docs/ASYNC_SINK_USB_BANDWIDTH.md) terpenuhi.
>
> **Editor terakhir pembaruan:** Codex (GPT-6), 2026-12-18.

`main` adalah baseline bring-up, UAC2/CDC, dan nada uji I2S 48 kHz. Branch
`fw/stage3b-usb-audio` mengalirkan USB audio ke I2S dan mendukung 44,1/48 kHz.
Build diagnostik lokal berhasil, tetapi file log menyatakan `fw=95db8bf-dirty`;
karena source punya perubahan lokal, identitas bersih yang persis belum
terbukti hanya dari log.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

## Status playback 44,1/48 kHz terbaru (2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Log [win_441khz.txt](../logs/win_441khz.txt) mencatat raw SET_CUR 44100,
`accepted=44100`, dan `I2S rate applied=44100 Hz`; log
[win_48khz.txt](../logs/win_48khz.txt) mencatat SET_CUR 48000 diterima. Pada
segmen playback sekitar 179/181 detik tidak ada kenaikan counter underrun,
overrun, TXSTALL, packet anomali, atau gap USB >2 ms.

Namun ring turun sekitar `-5.25 frame/s` (`-119 ppm`) pada 44,1 kHz dan
`-5.73 frame/s` (`-119.4 ppm`) pada 48 kHz, berdasarkan
`tools/summarize_log.py`. Ini indikasi tren drift atau perbedaan basis hitung;
sumber clock belum diketahui. Telemetry rate adalah nilai software, bukan
pengukuran fisik clock. Stabilitas jangka panjang belum terbukti, jadi jangan
menyebut firmware final/stabil atau melanjutkan ke DSP/88,2/96 kHz dulu.

Langkah selanjutnya adalah audit read-only descriptor/synchronization type,
feedback endpoint, TinyUSB FIFO, ring aplikasi, dan laju konsumsi I2S. Feedback
FIFO TinyUSB tidak otomatis mengendalikan ring aplikasi; tentukan buffer yang
benar sebelum memilih solusi. Tidak ada tes ulang panjang yang diminta saat ini.
Rencana lengkap: [docs/PROGRESS.md](../docs/PROGRESS.md) dan
[docs/STAGE3B_DESIGN.md](../docs/STAGE3B_DESIGN.md).

## Target dan toolchain

- Board SDK: `waveshare_rp2350_plus_16mb`
- Pico SDK: `2.3.1`
- TinyUSB: `0.21.0`, submodule pada commit `dae3f9a366bfcddbf9dcf1b48d7500286a849539`
- Platform: `rp2350-arm-s` (ARM Cortex-M33)
- Compiler SDK: `pico_arm_cortex_m33_gcc`
- Bundel ekstensi Pico SDK 2.3.1: ARM GNU Toolchain `15.2.Rel1`, CMake
  `4.3.4`, Ninja `1.13.2`, dan picotool `2.3.1`
- Nada I2S tahap 3a: hanya 48 kHz; `clk_sys` 150 MHz dengan divider PIO
  pecahan `24 + 106/256`.
- Kode `i2s_tone_init()` memeriksa `clk_sys` harus 150 MHz dan gagal bila
  berbeda; fungsi ini tidak mengatur clock sistem.

Pastikan CMake dan Ninja bisa dipanggil dari `PATH`; arahkan
`PICO_TOOLCHAIN_PATH` ke direktori toolchain yang memuat subfolder `bin`.
Sesuaikan semua lokasi instalasi dengan lingkungan setempat.

Inisialisasi submodule TinyUSB dari root repositori sebelum konfigurasi:

```powershell
git submodule update --init --recursive
```

CMake menampilkan versi SDK, board, platform, file toolchain, dan prosesor
target saat konfigurasi. Jika menggunakan ekstensi Raspberry Pi Pico di VS
Code, pasang SDK 2.3.1 beserta toolchain ARM-nya melalui pengelola komponen,
buka folder proyek, lalu jalankan konfigurasi dan build dari ekstensi. picotool
diperlukan untuk menghasilkan UF2.

Untuk CMake dan Ninja di PowerShell, siapkan variabel SDK dan toolchain
sesuai lokasi instalasi, lalu jalankan:

```powershell
$env:PICO_SDK_PATH = "$env:USERPROFILE\.pico-sdk\sdk\2.3.1"
$env:PICO_TOOLCHAIN_PATH = "$env:USERPROFILE\.pico-sdk\toolchain\15_2_Rel1"

cmake -S firmware -B firmware\build -G Ninja `
  -DPICO_BOARD=waveshare_rp2350_plus_16mb `
  -DPICO_PLATFORM=rp2350-arm-s `
  -DPICO_COMPILER=pico_arm_cortex_m33_gcc `
  -Dpicotool_DIR="$env:USERPROFILE\.pico-sdk\picotool\2.3.1\picotool"
cmake --build firmware\build
```

Jika CMake mencoba membangun `pioasm` dan tidak menemukan compiler C++ host,
sediakan compiler tersebut atau set `pioasm_DIR` ke direktori paket PIOASM
bawaan tool bundle yang berisi `pioasmConfig.cmake`. Folder build dan berkas
UF2 diabaikan Git.

Catatan reproduksi build 2026-12-09: `cmake` awalnya tidak tersedia di `PATH`,
dan konfigurasi pertama mencoba membangun `pioasm` tanpa compiler C++ host.
Build integrasi lulus setelah memakai tool bundle Pico SDK dan paket `pioasm`
bawaan melalui `pioasm_DIR`. Lokasi instalasi tool tidak di-hardcode karena
bergantung pada mesin; jangan memakai path sementara dari sesi build lama.

Nama UF2 yang dihasilkan:

- Build tahap 2 pada commit tahap 2: `firmware/build/pico_dac_stage2.uf2`
- Build tahap 3a dan cabang `fw/stage-oled-buttons` saat ini:
  `firmware/build/pico_dac_stage3a.uf2`

Gunakan artefak dari branch/commit tahap yang hendak diuji dan pastikan nama
UF2 cocok sebelum flashing.

## Hasil build tahap 1

- Tanggal: 2026-12-08
- Compiler: Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc` 15.2.1)
- Ukuran: `.text` 19.800 byte, `.bss` 796 byte, UF2 32.256 byte
- Tidak ada warning atau error kompilasi.
- **build lulus; hasil tes perangkat tahap 1 tercatat di bawah**

## Tahap 2: USB

- UAC2 playback-only adaptive, stereo PCM24 packed, 44.1/48 kHz, tanpa
  endpoint feedback.
- Implementasi CDC-ACM mencakup echo sederhana.
- Kode dirancang menolak rate selain 44.1/48 kHz. Mount, unmount, suspend,
  resume, alternate setting, serta permintaan GET/SET rate dicatat lewat UART;
  penolakan rate dan log UART belum dikonfirmasi pada tes perangkat.
- Audio OUT hanya dibaca lalu dibuang; tidak ada jalur audio ke DAC.
- VID `0xCAFE` dan PID `0xDACC` adalah ID pengembangan sementara, bukan untuk
  distribusi, dan dapat bertabrakan dengan perangkat lain. Filter app Windows
  `VID_303A&PID_8104` tetap belum diubah; penyesuaiannya pekerjaan terpisah.

Untuk pemeriksaan host, lihat perangkat audio dan port COM di Device Manager,
jalankan `pnputil /enum-devices /connected`, dan buka `mmsys.cpl`.

## Hasil build tahap 2

- Tanggal: 2026-12-08
- Compiler: Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc` 15.2.1)
- Ukuran: `.text` 35.200 byte, `.bss` 3.304 byte, UF2 62.976 byte
- Tidak ada warning atau error kompilasi.
- `picotool info` mengenali UF2 sebagai RP2350 ARM Secure.
- **build lulus; perangkat audio, port COM, echo CDC, dan format 44.1/48 kHz
  terlihat menurut laporan pengguna; belum diverifikasi independen**

## Hasil tes perangkat tahap 2

Tanggal 2026-12-08. Ini **laporan pengguna**, bukan pengukuran independen:

- Perangkat audio terlihat di Playback Windows: ya.
- Port COM CDC muncul: ya.
- Echo CDC berhasil: ya.
- Format 44.1 kHz dan 48 kHz terlihat di Windows: ya.
- Log UART USB: tidak dapat dipastikan dari laporan yang tersedia.
- Belum diuji: audio mengalir, Android, 88.2/96 kHz, dan endpoint feedback.

ID USB masih sementara: `0xCAFE:0xDACC`.

## Tahap 3a: nada uji I2S

Implementasi pada `fw/stage3a-i2s-tone` mengeluarkan nada uji dari buffer lokal;
stream UAC2 belum terhubung ke DAC.

- Rate tetap 48 kHz, stereo dengan slot 32-bit dan 24 bit valid di sisi paling
  signifikan. PIO memakai GP2=BCK, GP3=LRCK, GP4=DIN, dengan BCK/LRCK pada
  side-set dua bit. Satu kata FIFO adalah satu slot kanal; data dikirim
  MSB-first dengan delapan bit nol pada akhir slot.
- Pilihan 2× BCK berarti state machine berjalan rata-rata 6,144 MHz dan
  menghabiskan dua instruksi PIO per bit clock. BCK dan LRCK dikendalikan
  bersama oleh side-set; kode mengubah LRCK satu BCK sebelum MSB. `out pins,1`
  memperbarui DIN saat BCK turun dan DAC diharapkan mencuplik pada tepi naik.
  Margin nominal setengah periode BCK adalah sekitar 162,8 ns, tetapi setup/
  hold PCM5102A pada modul dan bentuk tepi aktual belum diukur.
- Implementasi mensyaratkan `clk_sys` 150 MHz (fungsi I2S tidak
  mengaturnya). SM PIO berjalan rata-rata
  6,144 MHz (`2 x BCK`) dengan divider `24 + 106/256`; hasil hitung nominalnya
  BCK 3,072 MHz dan LRCK 48 kHz. Divider pecahan membuat interval siklus
  deterministik 24/25 siklus sistem; jitter dan tepi clock pada board **belum
  diukur**. Rasio rata-rata tepat: `150000000 * 256 / 6144000 = 6250`,
  yaitu divider `24 + 106/256`; ada 3125 siklus sistem per frame. Pola pecahan
  `106/256 = 53/128` berulang tiap 128 siklus state machine (satu frame).
  Perubahan tepi sekitar satu siklus sistem (6,67 ns) adalah hitungan/
  perkiraan, bukan hasil pengukuran.
- **Perbaikan urutan kanal (2026-12-09):** program PIO mengeluarkan kata FIFO
  pertama dengan `LRCLK=1` (kanan). Pada build integrasi `5201365`, pengisi
  buffer menulis kata kiri lebih dulu sehingga kanal kiri dan kanan tertukar
  pada tes perangkat awal (laporan pengguna 2026-12-09). Commit `42eabe9`
  menukar urutan penulisan kata di buffer (kata pertama kanan, kata kedua
  kiri) tanpa mengubah program PIO; setelah flash build `42eabe9`, tes
  telinga oleh pengguna mengonfirmasi kiri 1 kHz dan kanan 2 kHz (tidak
  tertukar lagi).
- Dua buffer DMA ping-pong masing-masing memuat 48 frame (384 byte). Nada
  dimulai setelah sekitar 200 ms senyap: kiri 1 kHz (48 sampel/periode),
  kanan 2 kHz (24 sampel/periode). Setiap buffer adalah 1 ms audio; dua buffer
  berada di SRAM dan DMA mengulanginya dengan dua kanal yang saling chain.
  Tabel sinus `const` dibaca saat inisialisasi sebelum DMA dimulai, lalu
  dikemas ke buffer SRAM. Amplitudo `10^(-30/20) = 0,0316228`; puncak
  PCM24 265271 dikemas left-aligned menjadi `67909376` pada kata 32-bit.
  Kedua tabel dimulai pada sampel nol.
- FIFO PIO digabung untuk TX; DMA menulis kata 32-bit berdasarkan DREQ PIO.
  IRQ DMA menghitung blok, mengukur durasi teramati, dan menyiapkan ulang
  alamat/jumlah transfer kanal yang selesai. IRQ tidak melakukan logging,
  alokasi dinamis, atau operasi blocking. Loop utama membaca dan membersihkan
  flag `PIO_FDEBUG_TXSTALL`; flag yang teramati berarti PIO pernah stall dan
  clock dapat ikut berhenti. `max_irq_us` beresolusi mikrodetik dan bukan
  pengukuran jitter tepi.
- UART melaporkan rate/clock, jumlah blok DMA per detik, durasi IRQ maksimum,
  TXSTALL, level FIFO, dan status nada. TXSTALL mengindikasikan PIO pernah
  kehabisan data; bila terjadi, clock dapat berhenti. Nilai rate adalah
  konfigurasi 48 kHz, bukan pengukuran independen. USB tetap diproses di loop
  utama dan audio USB masih dibuang, tidak dialirkan ke I2S.
- Kabel yang direncanakan/dilaporkan pengguna: PCM5102A BCK=GP2, LRCK=GP3,
  DIN=GP4; SCK ke GND, FMT ke GND, XSMT ke 3,3 V. FLT/DEMP tidak diubah dari
  modul yang sebelumnya bekerja. Pemetaan ini **belum diuji secara fisik pada
  Pico**. Hubungkan GND bersama dan jangan sambungkan keluaran DAC langsung ke
  headphone; gunakan masukan line-level dengan volume rendah.
- Nada 44,1 kHz, audio USB ke DAC, feedback USB, DSP, OLED, dan tombol belum
  termasuk tahap ini. Descriptor USB, VID/PID, dan format CDC tidak diubah.

### Hasil build tahap 3a

- Tanggal: 2026-12-09
- Commit kode: `42eabe9ba4613594a850f936cc2743d4e0d89208` (perbaikan urutan
  kata kiri-kanan setelah integrasi `5201365ce7aaa357be76cd01ca9a8092b09a9a89`)
- Pico SDK: 2.3.1; compiler: Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86,
  `arm-none-eabi-gcc` 15.2.1 20251203)
- `.text`: 37.688 byte; `.data`: 0 byte; `.bss`: 4.508 byte
- UF2 `pico_dac_stage3a.uf2`: 68.096 byte; dikenali `picotool info` sebagai
  RP2350 ARM Secure
- Build bersih dari awal pada commit `42eabe9` lulus tanpa warning maupun error.
- Catatan tes PC sebelumnya (commit `5201365`): pemeriksaan
  `firmware/tests/verify_i2s_tone.py` memiliki dua tes yang lulus untuk
  tabel, periode, puncak, dan rumus expected word packing (bukan eksekusi
  fungsi C pengisi buffer), bukan PIO/DMA atau hardware; skrip tersebut belum
  dijalankan ulang sesudah `42eabe9`.
- **lulus di perangkat (laporan pengguna): nada kiri 1 kHz dan kanan 2 kHz,
  tes 10 menit tanpa underrun**

### Hasil tes perangkat tahap 3a

Tanggal 2026-12-09. Seluruh catatan di bawah adalah **LAPORAN PENGGUNA (bukan
pengukuran dengan alat)**:

1. **Uji setelah perbaikan commit `42eabe9` (2026-12-09):**
   - **Tes telinga setelah flash build `42eabe9`:** kiri 1 kHz dan kanan
     2 kHz (tidak tertukar lagi). Status: **terkonfirmasi pengguna**.
   - **Tes 10 menit:** log UART disimpan ke file lewat skrip serial 600 detik.
     Hasil hitungan pengguna: `602` baris status dengan `txstall=0`, `0` baris
     dengan `txstall` bernilai 1 atau lebih, dan `602` baris
     `dma_blocks=1000/s`. `txstall` adalah penghitung kumulatif sejak boot
     (`firmware/src/i2s_tone.c` baris 161–165: membaca bit `TXSTALL` milik
     PIO `FDEBUG`, membersihkannya, dan menambah penghitung), sehingga `0`
     berarti tidak ada peristiwa FIFO kosong selama run.
2. **Riwayat uji awal sebelum commit `42eabe9` (2026-12-09):**
   - Log UART sekitar 62 detik: `i2s_rate=48000 Hz`, `dma_blocks=1000/s`,
     `max_irq_us=1` (`10` pada detik pertama setelah boot), `txstall=0`,
     `fifo_words=8` konstan, `tone_active=1`.
   - Log USB terlihat: `mount`, `set_interface`, `GET_RANGE 44100,48000`, dan
     `SET rate 48000` diterima.
   - Kedua kanal bernada, diperiksa dengan dua IEM dan mikrofon dua HP
     menggunakan aplikasi analisis spektrum yang sama.
   - **TEMUAN awal (sudah diperbaiki di `42eabe9`):** kanal kiri dan kanan
     tertukar (kiri terbaca ~2002 Hz, kanan ~990 Hz) karena program PIO
     (`firmware/src/i2s_tone.pio`) mengeluarkan kata FIFO pertama pada kanal
     kanan (`LRCLK=1`).
   - **Kalibrasi aplikasi analisis spektrum (laporan pengguna, 2026-12-09):**
     nada referensi 1 kHz dan 2 kHz dari tone generator terbaca 990 Hz dan
     2002 Hz pada aplikasi yang sama, sama dengan pembacaan nada dari DAC.
     Jadi pergeseran itu berasal dari aplikasi, bukan dari clock DAC. Pada
     resolusi aplikasi (sekitar 1%), nada DAC sama dengan nada referensi.
3. **Tetap BELUM dilakukan:** level keluaran, timing I2S terukur (tidak ada
   logic analyzer atau osiloskop), jitter, akurasi frekuensi puluhan ppm,
   kualitas audio, Android, dan audio dari USB ke DAC (tahap 3b, belum
   dikerjakan).

### Checklist tes perangkat tahap 3a

Item berikut tetap **belum terverifikasi dengan alat ukur** atau belum diuji;
catat alat, konfigurasi, dan hasil aktual sebelum mengubah status:

1. Dengan logic analyzer (saat ini tidak tersedia), periksa BCK 3,072 MHz,
   LRCK 48 kHz, 64 BCK per frame, perubahan LRCK satu BCK sebelum MSB, serta
   data berubah pada tepi turun dan stabil sebelum tepi naik. Uji
   logika/frekuensi tidak cukup untuk mengukur jitter beberapa nanodetik.
2. Dengan osiloskop sekitar 200 MHz bandwidth atau lebih (saat ini tidak
   tersedia), gunakan persistence/histogram untuk mengukur variasi tepi BCK.
   Logic analyzer 24 MHz cukup untuk frekuensi, urutan, dan fase kasar, bukan
   jitter beberapa nanodetik. Bandingkan dengan clock 147,456 MHz/divider
   bulat hanya pada eksperimen terpisah yang disetujui.
3. Urutan kanal kiri 1 kHz dan kanan 2 kHz sudah **terkonfirmasi pengguna**
   lewat tes telinga sesudah build `42eabe9`; tetap **belum dilakukan**
   pengukuran level keluaran, akurasi frekuensi puluhan ppm, kualitas audio,
   dan rekaman analog/FFT/J-test.
4. Tes 10 menit tanpa underrun (`602` baris `txstall=0`, `0` baris
   `txstall >= 1`, `602` baris `dma_blocks=1000/s`) sudah dilaporkan pengguna
   lewat log UART pada skrip serial 600 detik.
5. Pastikan echo CDC serta penolakan rate di luar 44,1/48 kHz juga teruji
   sambil nada berjalan (pada laporan pengguna 2026-12-09 untuk build sebelum
   `42eabe9`, log `mount`, `set_interface`, `GET_RANGE 44100,48000`, dan
   `SET rate 48000` terlihat).

## Tahap OLED dan tombol (`fw/stage-oled-buttons`)

Cabang `fw/stage-oled-buttons` menambahkan driver OLED SSD1306/SSD1315 128×64,
driver 4 tombol aktif-rendah, dan layar uji tanpa mengubah descriptor USB,
ID USB, konfigurasi TinyUSB, program PIO, DMA, `i2s_tone*`, maupun format CDC.

### Wiring OLED dan tombol

Mapping di bawah berasal dari dokumentasi ESP dan diagram pin SDK. Pada
laporan pengguna tanggal 2026-12-10, wiring OLED (`SDA=GP6`, `SCL=GP7`) dan
4 tombol (`GP10`–`GP13`) **berfungsi menurut laporan pengguna** (bukan
pengukuran dengan alat):

- **OLED SSD1306/SSD1315 (128×64, alamat `0x3C`, `I2C1` `400 kHz`):**
  - `SDA` → `GP6` (dengan `gpio_pull_up` internal aktif)
  - `SCL` → `GP7` (dengan `gpio_pull_up` internal aktif)
  - `VCC` → `3,3 V`, `GND` → `GND`
- **4 tombol aktif-rendah (dengan `gpio_pull_up` internal, kaki lain ke `GND`):**
  - `UP` → `GP10`
  - `DOWN` → `GP11`
  - `OK` → `GP12`
  - `BACK` → `GP13`

### Perilaku firmware OLED dan tombol

- Saat boot, firmware memindai `I2C1` pada alamat `0x08`–`0x77` dan mencetak
  alamat yang ditemukan lewat UART. Jika OLED tidak ditemukan di `0x3C`,
  peringatan dicetak ke UART dan firmware tetap berjalan tanpa crash (tombol
  tetap bekerja).
- Inisialisasi OLED memakai urutan perintah teruji dari
  `reference/esp32/oled_ui.c` (`0xA1` segment remap, `0xC8` COM scan dec),
  framebuffer statis 1024 byte, font 5×7 (`0x20`–`0x7E`), dan primitif teks/kotak
  tanpa `malloc`.
- Semua akses I2C dan cetak UART dilakukan dari loop utama. Flush OLED menulis
  paling banyak satu halaman (128 byte) per iterasi loop dan hanya jika ada
  halaman dirty; durasi flush terlama dicatat sebagai `oled_flush_max_us` pada
  baris status UART per detik.
- Empat tombol dipolling dari loop utama dengan debounce 20 ms dan mencetak
  event `press`/`release` beserta `uptime_ms` ke UART.
- Layar uji menampilkan baris judul `"PICO DAC"`, `clk_sys` dalam MHz, status
  nada I2S (`AKTIF`/`TIDAK`), dan empat indikator kotak `UP DN OK BK` yang
  terisi saat ditekan. Layar hanya diperbarui saat ada perubahan, maksimal 20
  kali per detik (interval minimal 50 ms).

### Hasil build tahap OLED + tombol

- Tanggal: 2026-12-10
- Commit kode: `29ad9e84c76061b0f02e0cb49eb2a06852e5540f` (rangkaian commit
  `b480360`, `1f07bea`, `29ad9e8` di `fw/stage-oled-buttons`)
- Pico SDK: `2.3.1`; compiler: Arm GNU Toolchain `15.2.Rel1` (Build arm-15.86,
  `arm-none-eabi-gcc` `15.2.1 20251203`)
- `.text`: 44.696 byte; `.data`: 0 byte; `.bss`: 5.684 byte
- UF2 `pico_dac_stage3a.uf2`: 81.920 byte; dikenali `picotool info` sebagai
  RP2350 ARM Secure
- Build bersih dari awal (`firmware/build` dihapus dulu) lulus tanpa warning
  maupun error.
- **lulus di perangkat (laporan pengguna)**

### Hasil tes perangkat tahap OLED + tombol

Tanggal 2026-12-10, pada build dari cabang `fw/stage-oled-buttons` (`134aca4` /
kode `29ad9e8`). Seluruh catatan di bawah adalah **LAPORAN PENGGUNA (bukan
pengukuran dengan alat)**:

1. **Log UART saat boot:** `"I2C1 scan (0x08-0x77, SDA=GP6, SCL=GP7): 0x3C"`
   dan `"OLED SSD1306/SSD1315 initialized at 0x3C"`. Wiring OLED `SDA=GP6` dan
   `SCL=GP7` berfungsi.
2. **Tombol `UP` (`GP10`), `DOWN` (`GP11`), `OK` (`GP12`), `BACK` (`GP13`):**
   setiap tekan dan lepas menghasilkan satu event `press` dan satu event
   `release` di UART, tanpa event ganda akibat pantulan.
3. **Status I2S selama OLED dan tombol aktif:** baris status I2S tetap
   `txstall=0`, `dma_blocks=1000/s` (dua jendela `1003/s` dan `997/s` yang
   saling meniadakan adalah jitter batas jendela log), `max_irq_us=1`,
   `tone_active=1`.
4. **Durasi flush OLED:** `oled_flush_max_us=3489` (flush satu halaman
   128 byte pada I2C 400 kHz, kira-kira 3,5 ms). Flush ini memblokir loop
   utama sekitar 3,5 ms per halaman dan harus dipertimbangkan saat tahap 3b
   menambah beban di loop utama.
5. **Tampilan layar:** pengguna melaporkan `"semua berjalan dengan baik"`.
   Layar menampilkan judul dan indikator tombol: **teks tegak**.
6. **Tetap BELUM dilakukan:** tes lama (jam-jaman) OLED dan tombol bersamaan
   dengan audio USB, Android, tombol tekan lama (long press), antarmuka menu,
   dan audio dari USB ke DAC (tahap 3b).

### Checklist tes perangkat tahap OLED + tombol

Status tahap ini: **lulus di perangkat (laporan pengguna)** untuk butir yang
dilaporkan di atas; item yang belum diuji tetap dicatat apa adanya:

1. Verifikasi koneksi fisik OLED (`SDA=GP6`, `SCL=GP7`) dan 4 tombol
   (`GP10`–`GP13` ke `GND`) — **terkonfirmasi berfungsi oleh pengguna** pada
   2026-12-10 (pengukuran dengan alat belum dilakukan).
2. Scan `I2C1 (0x08-0x77)` dan inisialisasi `0x3C` di UART — **terkonfirmasi
   pengguna** (`"I2C1 scan (0x08-0x77, SDA=GP6, SCL=GP7): 0x3C"` dan
   `"OLED SSD1306/SSD1315 initialized at 0x3C"`).
3. Skenario tanpa OLED terpasang di `0x3C` — **belum diuji**.
4. Tampilan layar OLED: judul dan indikator tombol tampil **teks tegak**
   (**terkonfirmasi pengguna**).
5. Tekan/lepas 4 tombol menghasilkan masing-masing satu event `press` dan satu
   event `release` di UART tanpa event ganda akibat pantulan — **terkonfirmasi
   pengguna**.
6. Baris status I2S saat OLED dan tombol aktif (`txstall=0`,
   `dma_blocks=1000/s`, `max_irq_us=1`, `tone_active=1`) serta
   `oled_flush_max_us=3489` (~3,5 ms per halaman) — **terkonfirmasi pengguna**.
7. Tetap **belum dilakukan**: tes lama (jam-jaman) OLED dan tombol bersamaan
   dengan audio USB, Android, tombol tekan lama (long press), antarmuka menu,
   dan audio dari USB ke DAC (tahap 3b).

## Hasil tes perangkat tahap 1

Tanggal 2026-12-08. Commit yang diflash: **tidak dicatat**. Catatan berikut
berasal dari **laporan pengguna dari log UART**, bukan pengukuran independen:

- `clk_sys=150000000 Hz`, `clk_usb=48000000 Hz`, `clk_peri=150000000 Hz`.
- `uptime_ms` naik sekitar 1008 ms per iterasi (sleep 1000 ms ditambah waktu
  pencetakan UART). Nomor iterasi mulai dari 1 dan `uptime_ms=0` setelah reset.
- Reset berulang konsisten; nomor iterasi yang dilaporkan setelah reset:
  38, 7, 4, 2, 1, dan 6.
- Satu byte NUL (`U+0000`) muncul di awal setiap boot. Penyebab belum
  didiagnosis; derau pada jalur TX/adaptor saat reset hanya hipotesis.
- GP15: belum dites.

## Flash dan log UART

1. Cabut kabel USB, tahan tombol `BOOT`, lalu sambungkan board ke USB-C.
   Lepaskan tombol setelah drive bootloader muncul.
2. Salin UF2 untuk tahap yang hendak diuji ke drive tersebut. Untuk nada I2S
   tahap 3a, gunakan `pico_dac_stage3a.uf2`.
3. Untuk log, gunakan adaptor USB-UART TTL 3,3 V: `GP0/TX` ke `RX` adaptor,
   `GP1/RX` ke `TX` adaptor, dan `GND` ke `GND`. Buka port COM pada
   `115200` baud, `8N1`.

Board ini tidak menyediakan jembatan USB-UART bawaan. Firmware tahap 1
mengirim nomor iterasi, clock, serta waktu sejak boot; tahap 3a mencetak status
USB dan DMA dari loop utama.

## GPIO indikator

GPIO indikator usulan adalah `GP15` (header pin 20, fungsi alternatif
`SPI1 TX` pada diagram board). Firmware hanya menggunakannya sebagai output
indikator; jangan gunakan SPI1 bersamaan. Pastikan pin dan sambungan board
fisik sebelum menghubungkan beban eksternal. Pinout/wiring fisik belum
diverifikasi. Definisi board di SDK 2.3.1 tidak menetapkan pin LED bawaan;
gunakan alat ukur atau LED eksternal beresistor untuk melihat perubahan
GPIO setelah sambungan diverifikasi.
