# Arsitektur Rencana RP2350

**Status per 2026-12-18:** `main` memuat baseline bring-up, USB UAC2/CDC,
dan nada I2S 48 kHz. Branch `fw/stage-oled-buttons` menambahkan OLED dan empat
tombol. Branch `fw/stage3b-usb-audio` memuat USB audio ke I2S dan perpindahan
rate 44,1/48 kHz. Dua log terbaru mencatat rate diterima/diterapkan software,
tanpa underrun selama kira-kira tiga menit, tetapi ring turun sekitar 5-6
frame/detik pada kedua rate. Sumber selisih belum diketahui; jangan anggap
stream stabil jangka panjang. Status terinci di [PROGRESS.md](PROGRESS.md),
[HANDOVER.md](HANDOVER.md), dan [KNOWLEDGE.md](KNOWLEDGE.md).

> Editor terakhir: Codex (GPT-6), 2026-12-18.

## Sasaran sistem

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Board target: Waveshare RP2350-Plus; spesifikasi produsen dan batas
  verifikasinya dicatat di [KNOWLEDGE.md](KNOWLEDGE.md).
- Output: PCM5102A melalui PIO I2S.
- Implementasi tahap 3b pada branch eksperimen: USB UAC2 PCM24 packed stereo
  ke ring aplikasi, lalu DMA/PIO I2S. Rate 44,1/48 kHz tersedia di source dan
  dicatat diterima/diterapkan pada log terbaru.
- DSP, UI produk final, stabilisasi laju jangka panjang, dan rate 88,2/96 kHz
  belum selesai. Wiring board tetap dilabeli sesuai bukti yang tersedia.

## Implementasi sekarang dan arsitektur target

> Editor terakhir: Codex (GPT-6), 2026-12-18.

```text
Host USB UAC2 OUT
  -> TinyUSB EP OUT software FIFO
  -> ring aplikasi audio (eksperimen tahap 3b)
  -> buffer ping-pong DMA
  -> PIO I2S
  -> PCM5102A

USB CDC-ACM -> framing JSON yang didokumentasikan di PROTOCOL.md
OLED / 4 tombol -> antarmuka kontrol pada branch terpisah
DSP biquad -> belum diletakkan pada jalur realtime
```

> Editor terakhir: Codex (GPT-6), 2026-12-18.

Log 44,1/48 kHz membuktikan hanya bahwa callback menerima SET_CUR dan firmware
melaporkan rate software terapan pada sesi itu. Log menghitung ring turun
sekitar 5-6 frame/detik, tanpa counter underrun selama jendela rekaman. Ini
menunjukkan risiko drift sebelum underrun, bukan pengukuran fisik clock atau
penetapan clock mana yang meleset. Lihat audit/rencana terkini di
[STAGE3B_DESIGN.md](STAGE3B_DESIGN.md).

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

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- `docs/PROTOCOL.md` mendeskripsikan protokol CDC historis; itu bukan bukti
  bahwa setiap perilaku legacy sudah dipindahkan ke RP2350.
- Pada eksperimen tahap 3b, descriptor source menyatakan endpoint OUT UAC2
  Adaptive; konfigurasi TinyUSB menonaktifkan endpoint feedback. Rate I2S hanya
  diterapkan nominal dari SET_CUR, tanpa trim occupancy yang berkelanjutan.
- Callback RX segera menguras FIFO TinyUSB 288 byte ke ring aplikasi. Karena
  TinyUSB mengukur FIFO sebelum callback menguras paket, mode FIFO_COUNT tidak
  otomatis mengendalikan drift ring aplikasi.
- Parser memperkirakan drift dengan titik tengah min/max per jendela; tren turun
  terlihat pada log, tetapi angka ppm bukan pengukuran clock atau fill rata-rata.
- Jangan mengubah descriptor, PID, ukuran paket/FIFO, timing audio, atau format
  CDC JSON tanpa persetujuan pengguna.
- HID Consumer Control untuk volume host tetap ide yang belum diteliti.

## Batas realtime dan verifikasi

- Jalur audio: tanpa `malloc`, logging, atau operasi blocking.
- Pisahkan callback/interrupt USB, kerja kontrol, dan DSP; jangan melakukan
  kerja tak terbatas di callback.
- Siapkan buffer dan state sebelum streaming. Ukur underrun, aliran USB,
  cushion output, penggunaan CPU, serta latensi setelah hardware tersedia.
- Catat terpisah: **terbuild**, **terverifikasi di perangkat**, **dilaporkan
  pengguna**, dan **hipotesis**. Sampai bukti tersedia, status target adalah
  **tidak terverifikasi**.

## Rintangan sebelum menyebut baseline stabil

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. **Audit source selesai:** endpoint Adaptive, tanpa feedback; FIFO TinyUSB
   288 byte dikuras ke ring 4096 frame; DMA/I2S mengonsumsi pada rate nominal
   tanpa koreksi ring.
2. Bandingkan koreksi laju I2S lokal berbasis occupancy (paling sesuai dengan
   descriptor Adaptive saat ini) dengan migrasi ke asynchronous sink + explicit
   feedback (descriptor/endpoint berubah). Belum ada pilihan yang disetujui;
   kedua jalur mengubah perilaku firmware dan memerlukan persetujuan pengguna.
3. Perlakukan slope parser sebagai estimasi tren occupancy karena dihitung dari
   titik tengah nilai min/max per jendela, bukan pengukuran langsung clock.
4. Pahami perbedaan drift lambat dan jeda host: buffer lebih besar menyerap
   jeda sementara, tetapi tidak mengganti rate matching.
5. Setelah stabilisasi 44,1/48 kHz, lanjutkan penghilangan nada uji dan UI OLED
   empat tombol; kemudian branch DSP 44,1/48 kHz dan branch eksperimen
   88,2/96 kHz.
6. Jangan meminta pengulangan tes lama tanpa pertanyaan spesifik yang belum
   terjawab dari log yang sudah tersedia.
