# Arsitektur Rencana RP2350

**Status per 2026-12-09:** firmware bring-up tahap 1 dan USB UAC2 + CDC tahap
2 ada di `main`. Branch eksperimen `fw/stage3a-i2s-tone` juga memuat nada uji
I2S 48 kHz dan lulus build pada commit
`5201365ce7aaa357be76cd01ca9a8092b09a9a89`. Firmware tahap 3a **belum diuji
di perangkat**; wiring dan sinyal fisik tetap tidak terverifikasi. Detail
build dan batas bukti ada di [firmware/README.md](../firmware/README.md) dan
[KNOWLEDGE.md](KNOWLEDGE.md).

## Sasaran sistem

- Board target: Waveshare RP2350-Plus; spesifikasi produsen yang dilaporkan
  dan batas verifikasinya dicatat di [KNOWLEDGE.md](KNOWLEDGE.md).
- Output target akhir: PCM5102A melalui PIO I2S.
- USB tahap 2: UAC2 playback-only dan CDC-ACM; host audio OUT diterima tetapi
  belum dialirkan ke I2S.
- Nada uji mandiri tahap 3a: PCM24 stereo dalam slot 32-bit, 48 kHz saja,
  `clk_sys` yang disyaratkan 150 MHz, PIO 6,144 MHz dan divider
  `24 + 106/256`. Pin rencana menurut pengguna: BCK=GP2, LRCK=GP3, DIN=GP4.
- Jalur USB audio ke DSP/I2S, sample rate lain, DSP, OLED, serta tombol belum
  diimplementasikan. Wiring Pico belum diuji secara fisik.

## Implementasi tahap ini dan jalur target

```text
Firmware tahap 2:
USB UAC2 OUT -> task penerimaan/discard (belum diteruskan ke DAC)

Eksperimen tahap 3a pada fw/stage3a-i2s-tone:
tabel sinus -> buffer SRAM -> DMA ping-pong -> PIO I2S -> PCM5102A

Arsitektur produk yang masih direncanakan:
USB UAC2 OUT -> buffer audio -> DSP biquad -> output DMA/PIO -> PCM5102A

USB CDC-ACM
  -> framing JSON yang didokumentasikan di PROTOCOL.md
  -> kontrol (integrasi dengan state DSP target belum dikerjakan)
```

Nada uji PIO/DMA sudah dibangun, tetapi belum diuji di board. Implementasi
belum membuktikan timing, urutan kanal, wiring, kualitas analog, atau ketahanan
underrun. Jangan menyamakan generator nada mandiri dengan streaming audio USB.

## Pembagian kerja dua core (rencana)

Firmware bring-up saat ini tidak menetapkan pembagian kerja dua core atau
menggunakan core kedua secara eksplisit; beban CPU belum diukur. Pembagian
berikut adalah hipotesis arsitektur, bukan penempatan task yang sudah diuji:

| Core rencana | Tanggung jawab |
|---|---|
| Core 0 | Layanan USB UAC2 + CDC, parsing command di luar jalur audio, dan status berprioritas rendah. |
| Core 1 | Pemrosesan blok audio, pengelolaan state runtime DSP, dan pemindahan buffer audio menuju PIO/DMA. |

Model komunikasi core, prioritas, interrupt, serta apakah tugas USB harus
berpindah core tetap perlu diukur pada SDK/stack target. Hindari mengunci
strategi sebelum bring-up USB dan profiling.

## DSP dan sinkronisasi konfigurasi (rencana)

- Rencana DSP adalah biquad floating-point pada M33; RBJ dan bentuk Direct
  Form II dapat dikaji dari
  [pengetahuan legacy](legacy-esp32/KNOWLEDGE.md). Tidak ada hasil ukur beban
  CPU pada target.
- Perubahan parameter dari CDC dan antarmuka lokal perlu menghasilkan satu
  konfigurasi konsisten. Nomor revisi konfigurasi (`rev`) dan `get_status`
  adalah usulan yang belum diputuskan pengguna, belum memiliki desain
  terverifikasi, dan belum diimplementasikan.
- Urutan smoothing yang direncanakan dicatat di
  [PROGRESS.md](PROGRESS.md). Audio realtime harus memakai buffer/state yang
  sudah disiapkan; tidak melakukan alokasi dinamis, logging, atau operasi
  blocking di jalur audio.
- Pilihan representasi sampel, jumlah filter, ukuran blok, strategi crossfade,
  penanganan NaN, dan beban terburuk harus diuji sebelum dinyatakan layak.

## Batas USB dan protokol

- `docs/PROTOCOL.md` mendeskripsikan perilaku legacy CDC sebagai acuan; itu
  bukan bukti stack USB target menyediakan framing atau endpoint yang sama.
- Enumerasi USB UAC2 + CDC dan echo sederhana sudah diimplementasikan pada
  tahap 2; pengguna melaporkan visibilitas host pada 2026-12-08. Audio OUT
  belum masuk jalur I2S. Log/penolakan sample rate belum seluruhnya
  dikonfirmasi lewat pengujian.
- Jangan mengubah descriptor, PID, ukuran paket/FIFO, timing audio, atau format
  CDC JSON tanpa persetujuan pengguna.
- Kebutuhan endpoint HID Consumer Control untuk volume host masih berupa ide
  yang belum diteliti. Jangan menganggapnya tersedia atau menambahkannya ke
  komposisi USB tanpa riset endpoint, PID, dan perilaku host.

## Batas realtime dan verifikasi

- Jalur audio: tanpa `malloc`, logging, atau operasi blocking.
- Pisahkan callback/interrupt USB, kerja kontrol, dan DSP; jangan melakukan
  kerja tak terbatas di callback.
- Siapkan buffer dan state sebelum streaming. Ukur underrun, aliran USB,
  cushion output, penggunaan CPU, serta latensi setelah hardware tersedia.
- Catat terpisah: **terbuild**, **terverifikasi di perangkat**, **dilaporkan
  pengguna**, dan **hipotesis**. Sampai bukti tersedia, status target adalah
  **tidak terverifikasi**.

## Pertanyaan tersisa sebelum streaming audio USB dan DSP

1. Verifikasi perangkat untuk enumerasi UAC2 + CDC, GET/SET rate, dan log UART.
2. Verifikasi fisik mapping GP2/GP3/GP4 dan timing BCK/LRCK/DIN tahap 3a.
3. Hubungkan aliran UAC2 OUT dengan format PCM yang disetujui ke buffer I2S;
   pertahankan descriptor/PID tanpa perubahan yang tidak disetujui.
4. Kepemilikan clock recovery, ukuran buffer/cushion, dan strategi underrun
   saat audio USB benar-benar mengalir.
5. Budget DSP terukur pada sample rate/blok target dan sinkronisasi konfigurasi.
6. Jalur log/debug tanpa mengganggu UAC2, termasuk UART eksternal yang
   digunakan pada tahap bring-up.
