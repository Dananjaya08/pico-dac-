# Arsitektur Rencana RP2350

**Status: rencana dokumentasi.** Belum ada firmware, build, pengujian
perangkat, pemilihan pin, atau wiring RP2350 yang terverifikasi. Semua blok
di bawah adalah sasaran untuk riset port, bukan klaim implementasi.

## Sasaran sistem

- Board target: Waveshare RP2350-Plus; spesifikasi produsen yang dilaporkan
  dan batas verifikasinya dicatat di [KNOWLEDGE.md](KNOWLEDGE.md).
- Output audio yang direncanakan: PCM5102A melalui PIO I2S.
- USB yang direncanakan: UAC2 untuk audio dan CDC-ACM untuk kontrol.
- Format sampel, alternate setting, endpoint, ukuran paket/FIFO, timing I2S,
  pin, serta sumber clock belum diputuskan untuk implementasi target.

## Jalur sinyal konseptual

```text
USB UAC2 OUT (format/rate belum ditetapkan)
  -> penerimaan dan buffer yang dirancang untuk stack USB target
  -> konversi sampel ke representasi DSP
  -> biquad float pada Cortex-M33
  -> output buffer dan DMA/PIO yang diriset
  -> PIO I2S
  -> PCM5102A

USB CDC-ACM
  -> framing JSON yang didokumentasikan di PROTOCOL.md
  -> perubahan konfigurasi DSP yang tersinkron
```

Jalur ini belum dibangun. PIO/DMA, penanganan underrun, sinkronisasi clock,
format PCM, batas buffer, serta relasi pin BCK/LRCK harus diteliti sebelum
menetapkan implementasi. Jangan menyimpulkan pinout dari diagram ini.

## Pembagian kerja dua core (rencana)

Pembagian berikut adalah hipotesis arsitektur, bukan penempatan task yang
sudah diuji:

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
  merupakan arah yang diputuskan, tetapi belum memiliki desain terverifikasi
  atau implementasi.
- Urutan smoothing yang direncanakan dicatat di
  [PROGRESS.md](PROGRESS.md). Audio realtime harus memakai buffer/state yang
  sudah disiapkan; tidak melakukan alokasi dinamis, logging, atau operasi
  blocking di jalur audio.
- Pilihan representasi sampel, jumlah filter, ukuran blok, strategi crossfade,
  penanganan NaN, dan beban terburuk harus diuji sebelum dinyatakan layak.

## Batas USB dan protokol

- `docs/PROTOCOL.md` mendeskripsikan perilaku legacy CDC sebagai acuan; itu
  bukan bukti stack USB target menyediakan framing atau endpoint yang sama.
- USB UAC2 + CDC harus diriset dan dibawa naik bertahap pada SDK/stack target.
  Jangan mengubah descriptor, PID, ukuran paket/FIFO, timing audio, atau format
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

## Pertanyaan riset sebelum implementasi

1. Dukungan UAC2 + CDC dan batas endpoint pada SDK/stack USB RP2350 yang dipilih.
2. Format audio awal yang disepakati, clock 48 kHz, dan cara memvalidasi
   penerimaan paket tanpa mengubah descriptor secara spekulatif.
3. Hubungan PIO, DMA, GPIO, BCK/LRCK, dan clock PCM5102A.
4. Kepemilikan clock recovery, ukuran buffer, dan strategi underrun.
5. Budget DSP terukur pada sample rate/blok target dan cara sinkronisasi config.
6. Jalur log/debug tanpa mengganggu UAC2, termasuk kemungkinan CDC kedua atau
   UART eksternal.
