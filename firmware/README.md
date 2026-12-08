# Bring-up Tahap 1

Tahap ini hanya menguji clock sistem, UART, waktu sejak boot, dan satu GPIO
indikator. USB, audio, I2S, DSP, serta OLED belum digunakan. Firmware ini
belum diuji pada perangkat fisik.

## Target dan toolchain

- Board SDK: `waveshare_rp2350_plus_16mb`
- Pico SDK: `2.3.1`
- Platform: `rp2350-arm-s` (ARM Cortex-M33)
- Compiler SDK: `pico_arm_cortex_m33_gcc`
- Bundel ekstensi Pico SDK 2.3.1: ARM GNU Toolchain `15.2.Rel1`, CMake
  `4.3.4`, Ninja `1.13.2`, dan picotool `2.3.1`

Pastikan CMake dan Ninja bisa dipanggil dari `PATH`; arahkan
`PICO_TOOLCHAIN_PATH` ke direktori toolchain yang memuat subfolder `bin`.
Sesuaikan semua lokasi instalasi dengan lingkungan setempat.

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

UF2 dibuat di `firmware/build/pico_dac_stage1.uf2`. Folder build dan berkas
UF2 diabaikan Git.

## Hasil build

- Tanggal: 2026-12-08
- Compiler: Arm GNU Toolchain 15.2.Rel1 (`arm-none-eabi-gcc` 15.2.1)
- Ukuran: `.text` 19.800 byte, `.bss` 796 byte, UF2 32.256 byte
- Tidak ada warning atau error kompilasi.
- **build lulus; belum diuji di perangkat**

## Hasil tes perangkat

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
2. Salin `pico_dac_stage1.uf2` ke drive tersebut.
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
