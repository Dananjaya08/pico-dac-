# Eksperimen USB asynchronous sink dan kapasitas bandwidth

**Status:** prototipe firmware asynchronous sink pada branch
`fw/stage3b-async-feedback` **terbuild**; **belum diuji pada perangkat**.
Perubahan ini tidak digabungkan ke `main`. Sampai firmware ini diuji dengan
host dan DAC, jangan menyebut underrun telah diperbaiki.

**Editor terakhir:** Codex (GPT-6), 2026-12-18.

## Tujuan dan ruang lingkup

Eksperimen ini mengubah playback USB dari endpoint adaptive menjadi
asynchronous sink dengan endpoint feedback eksplisit. Implementasi saat ini
hanya menerima 44,1 dan 48 kHz. Tujuan langsungnya mengurangi drift ring antara
clock USB host dan clock I2S RP2350; ini belum membuktikan audio stabil pada
semua host. Dukungan 88,2/96 kHz tidak ditambahkan.

Branch dasar: `fw/stage3b-usb-audio` pada commit `95db8bfd`.
Branch eksperimen: `fw/stage3b-async-feedback`.

## Perhitungan USB Full-Speed

RP2350 memakai USB Full-Speed (12 Mbit/s); bus rate tersebut adalah kapasitas
raw sebelum overhead protokol dan penjadwalan, bukan laju payload aplikasi.

PCM24 stereo packed memakai 6 byte/frame:

| Rate | Payload rata-rata | Mbit/s payload | Pemakaian raw 12 Mbit/s | Budget paket per 1 ms** |
|---:|---:|---:|---:|---:|
| 44,1 kHz | 264.600 B/s | 2,1168 Mbit/s | 17,64% | 276 B (46 frame) |
| 48 kHz | 288.000 B/s | 2,304 Mbit/s | 19,20% | 294 B (49 frame) |
| 96 kHz | 576.000 B/s | 4,608 Mbit/s | 38,40% | 582 B (97 frame) |

\* Payload rata-rata dihitung sebagai `rate × 6 byte/frame`.
\*\* Budget endpoint asynchronous dihitung konservatif sebagai
`(ceil(rate/1000) + 1) frame × 6 byte`, yaitu ceiling pembagian per frame USB
ditambah satu frame audio untuk variasi clock/paket. 96 kHz mengirim rata-rata
576 byte per frame USB, bukan 576 kB per frame.

Endpoint feedback UAC2 mengirim 4 byte per interval 1 ms (sekitar 4 kB/s atau
0,032 Mbit/s raw). Jadi payload audio 96 kHz ditambah feedback sekitar
4,640 Mbit/s, atau 38,67% dari raw bus rate, sebelum overhead transaksi.
Paket maksimum audio 96 kHz (582 B) ditambah feedback 4 B membutuhkan sekitar
391 µs pada laju raw 12 Mbit/s; overhead token, CRC, bit stuffing, SOF, dan
endpoint periodik lain menambah waktu yang harus dihitung pada penjadwal host.
Transfer isochronous periodic secara keseluruhan dibatasi alokasi frame USB;
angka ini masih menyisakan ruang yang berarti untuk overhead dan endpoint
periodik lain. CDC memakai bulk dan mendapat kesempatan pada sisa jadwal.
Karena itu, **secara kapasitas bus, USB Full-Speed RP2350 tampak cukup untuk
PCM24/96 kHz stereo dan CDC**, tetapi ini bukan jaminan performa throughput
CDC maksimum, kompatibilitas host, ataupun bebas underrun. Hanya pengujian
perangkat bersamaan yang dapat mengonfirmasinya.

## Perubahan prototipe pada branch

- Audio OUT memakai tipe sink asynchronous; endpoint feedback eksplisit berada
  di `0x81`. Endpoint CDC yang sudah ada (`0x82`, `0x03`, `0x83`) tidak
  bertabrakan.
- Audio OUT maksimum berubah dari 288 ke 294 byte agar mencakup 49 frame
  PCM24 stereo pada rate maksimum firmware saat ini, 48 kHz. Ini bukan ukuran
  untuk 96 kHz.
- Feedback manual memakai isi ring audio aplikasi, bukan FIFO internal
  TinyUSB. Callback USB langsung menguras FIFO TinyUSB ke ring pada setiap
  paket; mode feedback `FIFO_COUNT` bawaan akan mengukur FIFO paket sementara,
  bukan antrean yang dipakai konsumen DMA.
- Target ring adalah 2048 frame. Pengukuran fill dihaluskan EMA 1/16 setiap
  frame USB; koreksi proporsional 1 ppm per frame selisih target dibatasi
  ±400 ppm. Jika ring rendah, nilai feedback dinaikkan agar host mengirim
  sedikit lebih cepat; jika ring tinggi, feedback diturunkan. Algoritme tidak
  mengubah clock I2S. Telemetri UART menambahkan `feedback_ppm`; parser log
  menampilkan rentangnya.
- Jalur realtime tidak mencetak log atau mengalokasikan memori. Perhitungan
  feedback dijalankan pada callback interval USB; pencetakan nilai koreksi
  hanya dari loop utama.

## Batasan 96 kHz yang belum diselesaikan

Walaupun payload bus muat secara teori, firmware belum siap diklaim mendukung
96 kHz:

- descriptor clock/range dan callback `SET_CUR` saat ini hanya menerima
  44,1/48 kHz;
- batas paket dan buffer firmware saat ini 294 byte, sedangkan 96 kHz perlu
  sekurangnya 582 byte dengan margin satu frame; batas buffer TinyUSB, buffer
  paket aplikasi, dan validasi ukuran harus dinaikkan bersama;
- PIO divider, perpindahan rate, telemetri rate, test sintetis, dan perilaku
  endpoint feedback 96 kHz belum ditambahkan;
- DMA tetap mengambil 48 frame per blok, sehingga IRQ menjadi sekitar
  2.000/s pada 96 kHz; beban CPU perlu diukur, terutama saat OLED/UI dan CDC
  aktif;
- ring statis 4096 frame menjadi sekitar 42,7 ms pada 96 kHz; prefill 1536
  frame menjadi 16 ms. Kecukupannya terhadap jeda USB aktual belum dibuktikan.

## Validasi dan rencana gerbang

- Build firmware dengan Pico SDK 2.3.1, TinyUSB 0.21.0, dan Arm GNU Toolchain
  15.2.Rel1: **lulus**; image `pico_dac_stage3a.uf2` dihasilkan di direktori
  build eksperimen. Identitas source ditandai `-dirty` sampai ada commit.
- `python -m unittest discover -s tools/tests`: **10 tes lulus**.
- `git diff --check`: **lulus**.
- Flash, enumerasi endpoint async di Windows/Android/Linux, playback 44,1 dan
  48 kHz, kestabilan ring/underrun, CDC bersamaan, dan kualitas audio:
  **belum diuji pada perangkat**.

Jangan merge ke `main` sampai perangkat menunjukkan endpoint feedback dikenali,
rate yang diminta tetap benar, koreksi feedback masuk akal dan tidak berosilasi,
underrun/overrun tetap terkendali pada sesi panjang, dan CDC tetap responsif
sambil streaming. Jika gagal, pertahankan hasil di branch eksperimen dan
analisis log terlebih dahulu.

## Referensi primer

- [RP2350 datasheet — USB Full-Speed device](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf)
- [USB-IF Audio Device Class Definition 2.0 — asynchronous sink dan feedback](https://www.usb.org/sites/default/files/Audio2_with_Errata_and_ECN_through_Apr_2_2025.pdf)
- [USB-IF USB 2.0 specification document library](https://www.usb.org/document-library/usb-20-specification)

Perhitungan di atas adalah analisis payload dan penjadwalan teoretis; tidak
mengukur throughput USB aktual Pico atau host.
