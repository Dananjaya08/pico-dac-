# Bring-up Tahap 2: enumerasi USB

Tahap ini menambahkan dukungan enumerasi UAC2 playback-only dan CDC-ACM, selain
mempertahankan telemetry UART dan indikator tahap 1. Belum ada keluaran audio,
I2S, DSP, atau OLED; paket audio USB yang diterima hanya dibuang. Hasil uji
perangkat tahap 2 dilaporkan pengguna pada 2026-12-08 dan belum diverifikasi
secara independen.

## Target dan toolchain

- Board SDK: `waveshare_rp2350_plus_16mb`
- Pico SDK: `2.3.1`
- TinyUSB: `0.21.0`, submodule pada commit `dae3f9a366bfcddbf9dcf1b48d7500286a849539`
- Platform: `rp2350-arm-s` (ARM Cortex-M33)
- Compiler SDK: `pico_arm_cortex_m33_gcc`
- Bundel ekstensi Pico SDK 2.3.1: ARM GNU Toolchain `15.2.Rel1`, CMake
  `4.3.4`, Ninja `1.13.2`, dan picotool `2.3.1`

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

UF2 dibuat di `firmware/build/pico_dac_stage2.uf2`. Folder build dan berkas
UF2 diabaikan Git.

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
2. Salin `pico_dac_stage2.uf2` ke drive tersebut.
3. Untuk log, gunakan adaptor USB-UART TTL 3,3 V: `GP0/TX` ke `RX` adaptor,
   `GP1/RX` ke `TX` adaptor, dan `GND` ke `GND`. Buka port COM pada
   `115200` baud, `8N1`.

Board ini tidak menyediakan jembatan USB-UART bawaan. Firmware mengirim
nomor iterasi, `clk_sys`, `clk_usb`, `clk_peri`, serta waktu sejak boot
setiap detik.

## GPIO indikator

GPIO indikator usulan adalah `GP15` (header pin 20, fungsi alternatif
`SPI1 TX` pada diagram board). Firmware hanya menggunakannya sebagai output
indikator; jangan gunakan SPI1 bersamaan. Pastikan pin dan sambungan board
fisik sebelum menghubungkan beban eksternal. Pinout/wiring fisik belum
diverifikasi. Definisi board di SDK 2.3.1 tidak menetapkan pin LED bawaan;
gunakan alat ukur atau LED eksternal beresistor untuk melihat perubahan
GPIO setelah sambungan diverifikasi.
