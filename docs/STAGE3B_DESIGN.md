# Desain Tahap 3b: Audio USB (UAC2) ke DAC PCM5102A

> **Status eksperimen terbaru, 2026-12-18:** branch terpisah
> `fw/stage3b-async-feedback` kini berisi prototipe asynchronous sink +
> explicit feedback untuk 44,1/48 kHz. Ia terbuild, belum diuji pada perangkat,
> dan tidak mengubah baseline/`main`. Gunakan
> [ASYNC_SINK_USB_BANDWIDTH.md](ASYNC_SINK_USB_BANDWIDTH.md) sebagai catatan
> eksperimen terbaru; bagian baseline di bawah tetap menjelaskan desain
> adaptive sebelumnya.
>
> **Editor terakhir pembaruan:** Codex (GPT-6), 2026-12-18.

**Status terbaru (2026-12-18):** cabang `fw/stage3b-usb-audio` memiliki log
UART bertanda `fw=95db8bf-dirty`. SET_CUR 44,1/48 kHz diterima dan rate
software I2S yang sama dilaporkan terterapkan. Kedua rekaman sekitar tiga menit
menunjukkan nol counter underrun, tetapi ring turun kira-kira 5-6 frame/detik
pada kedua rate. Ini belum membuktikan stabilitas jangka panjang atau sumber
selisih clock. Log dan interpretasinya diperbarui pada Bagian 9.

> Editor terakhir: Codex (GPT-6), 2026-12-18.

---

## Baseline implementasi dan keputusan yang masih perlu ditinjau

> Editor terakhir: Codex (GPT-6), 2026-12-18.

1. **Profil USB saat ini** tercatat sebagai UAC2 playback-only adaptive, dua
   kanal PCM24 packed (3 byte/kanal), rate 44,1/48 kHz, tanpa explicit
   feedback endpoint, tanpa feature unit/volume. Ini deskripsi implementasi
   saat ini, bukan keputusan bahwa sinkronisasi sudah benar. Log ring yang
   menurun mengharuskan audit ulang mode sinkronisasi, descriptor, dan
   jalur feedback sebelum perubahan disetujui.
2. **Pengisian buffer DMA tidak bergantung pada loop utama**, karena
   `oled_flush_step()` dapat memblokir loop utama sekitar 3,5 ms per halaman
   OLED (`oled_flush_max_us=3489` menurut laporan pengguna).
3. **Rate I2S:** 48 kHz memakai divider nominal tetap `6250/256`; 44,1 kHz
   memakai dithering divider `6802/6803`. Log baru menunjukkan rate software
   berganti sesuai SET_CUR, tetapi ring tetap turun pada kedua rate. Trim laju
   sekitar 125 ppm pernah direncanakan; belum dipilih atau diimplementasikan.
4. **Keselamatan telinga:** atenuasi digital bawaan `-20 dB` melalui
   `OUTPUT_ATTEN_DB`, fade-in sekitar 50 ms saat `alt=1`, serta fade-out/isi
   nol saat `alt=0` atau underrun.
5. **Satu fungsi konversi tunggal `i2s_pack_frame()`:** mengonversi `(L, R)`
   dari USB ke urutan FIFO PIO (KANAN dulu, KIRI kedua), rata kiri 32-bit
   (`<< 8`). Nada uji dihentikan saat streaming USB pada implementasi tahap 3b.
6. **Jalur realtime bebas alokasi/blocking:** tanpa `malloc`, `printf`/logging,
   atau operasi blocking di ISR USB maupun IRQ DMA. Cetak UART dilakukan dari
   loop utama.

---

## 1. Aliran Data, Ukuran Paket, Buffer, dan Latensi

### 1.1 Aliran data ujung-ke-ujung

```text
Host USB (UAC2 Isochronous OUT, 1 ms/SOF)
  │  Paket 24-bit packed LE: L0[2:0], R0[2:0], L1[2:0], R1[2:0], ...
  ▼
USB Controller RP2350 -> dcd_rp2040 -> audiod_xfer_isr() -> audiod_rx_xfer_isr()
  │  [Konteks: USB ISR] audio_device.c:466-490, 1495-1527
  │  Menyalin ke ep_out_ff, menjadwalkan RX berikutnya, memanggil tud_audio_rx_done_isr()
  ▼
tud_audio_rx_done_isr() [Konteks: USB ISR]
  │  Membaca paket via tud_audio_n_read(), unpack PCM24 LE -> int32_t (L, R),
  │  menulis ke SPSC Frame Ring Buffer (kapasitas 4096 frame)
  ▼
SPSC Frame Ring Buffer (SRAM statis: 4096 frame x 8 B = 32768 B)
  │  Prefill: 1536 frame (~32 ms @ 48 kHz)
  ▼
dma_irq_handler() [Konteks: DMA_IRQ_0, tiap 1 blok = 48 frame]
  │  Commit 2 sementara: menguras hingga 48 frame, membuang sampelnya,
  │  dan menghitung underrun virtual jika kurang; sumber I2S tetap buffer
  │  nada/senyap tahap 3a sehingga output tidak berubah.
  │  Commit 3 mengganti konsumen sementara dengan atenuasi/fade/packing.
  ▼
DMA Ping-Pong (2 x 48 frame = 2 x 96 kata 32-bit = 2 x 384 B)
  ▼
PIO0 SM TX FIFO (join TX 8 kata = 4 frame stereo) -> i2s_tone.pio -> PCM5102A
```

### 1.2 Ukuran paket dan periode DMA

- **48 kHz (`48.000` frame/s):**
  - Per frame USB Full-Speed (1 ms): tepat `48` frame.
  - Ukuran paket: `48 frame × 2 kanal × 3 byte = 288 byte/ms` (sesuai `CFG_TUD_AUDIO_FUNC_1_EP_OUT_SZ_MAX = 288` di `firmware/tusb_config.h:31`).
  - Buffer DMA `48` frame (`96` kata, `384` byte di `firmware/src/i2s_tone_config.h:11-14`) tepat `48 / 48000 = 1,000 ms` per blok.
- **44,1 kHz (`44.100` frame/s):**
  - Rata-rata `44,1` frame/ms. Karena tiap paket berisi jumlah frame bulat, dalam siklus `10 ms` host mengirim `9` paket berisi `44` frame (`44 × 6 = 264 byte`) dan `1` paket berisi `45` frame (`45 × 6 = 270 byte`).
  - Verifikasi: `(9 × 44 + 1 × 45) = 441 frame / 10 ms = 44.100 frame/s`; `(9 × 264 + 1 × 270) = 2646 byte / 10 ms`.
  - Buffer DMA `48` frame berdurasi `48 / 44100 = 1,0884 ms` per blok (~918,75 blok/s). Pemakaian ukuran blok DMA tetap `48` frame menghindari rekonfigurasi ukuran transfer DMA saat ganti rate dan tetap berada di bawah ~1,1 ms.

### 1.3 Perhitungan latensi total

| Komponen | @ 48 kHz | @ 44,1 kHz |
|---|---:|---:|
| Prefill SPSC Ring Buffer (`1536` frame) | `32,00 ms` | `34,83 ms` |
| DMA ping-pong (`1` blok aktif + `1` blok siap, `48`–`96` frame) | `1,00`–`2,00 ms` | `1,09`–`2,18 ms` |
| PIO TX FIFO (`8` kata = `4` frame stereo, `i2s_tone.c:84,101`) | `0,083 ms` | `0,091 ms` |
| **Total latensi nominal dari prefill + pipeline** | **~33,1–34,1 ms** | **~36,0–37,1 ms** |

---

## 2. Evaluasi & Rekomendasi Arsitektur (Opsi A / B / C)

### 2.1 Analisis keamanan konkurensi TinyUSB FIFO (`ep_out_ff`) dan jalur ISR

Dari pembacaan sumber TinyUSB 0.21.0:
- `usbd.c:1460-1464`: pada `DCD_EVENT_XFER_COMPLETE`, jika `driver->xfer_isr != NULL`, `dcd_event_handler()` memanggil `driver->xfer_isr(...)` **langsung dalam konteks ISR USB** (bukan ditunda ke `tud_task()`).
- `audio_device.c:1495-1527`: `audiod_xfer_isr()` memanggil `audiod_rx_xfer_isr()` saat `ep_out` selesai menerima paket.
- `audio_device.c:471, 474, 487`: `audiod_rx_xfer_isr()` menyalin `audio->lin_buf_out` ke `audio->ep_out_ff` lewat `tu_fifo_write_n()`, menjadwalkan `usbd_edpt_xfer()` berikutnya, lalu memanggil `tud_audio_rx_done_isr()`.
- Build memakai `CFG_TUSB_OS=OPT_OS_PICO` (definisi compile dari Pico SDK; `OPT_OS_NONE` di `tusb_config.h:5` hanya fallback). Walau `OSAL_MUTEX_REQUIRED == 1`, FIFO audio tidak diberi mutex melalui `tu_fifo_config_mutex()`, sehingga pointer mutex `ep_out_ff` tetap NULL dan `ff_lock()`/`ff_unlock()` tidak menunggu mutex.
- `audio_device.c:730`: `ep_out_ff` dikonfigurasi dengan `overwritable = true`. Di `tusb_fifo.c:538-575, 621-624`, saat mode `overwritable` mengalami overflow/double-overflow, `tu_fifo_write_n_access_mode()` menggeser `wr_idx` relatif terhadap `rd_idx` dan `tu_fifo_peek_n_access_mode()` memodifikasi `rd_idx` saat `ovf_count > depth`. Selain itu, `CFG_TUD_AUDIO_FUNC_1_EP_OUT_SW_BUF_SZ` saat ini hanya `288` byte (1 paket).
- **Kesimpulan konkurensi:**
  - Membaca `ep_out_ff` dari **ISR lain** (`DMA_IRQ_0`) saat `ep_out_ff` berukuran kecil atau mode `overwritable` berisiko memicu kondisi balap pada kasus overflow serta mencampur konversi format langsung dengan manajemen FIFO TinyUSB.
  - Sebaliknya, jika `tud_audio_rx_done_isr()` (berjalan di **USB ISR**) segera menguras paket yang baru masuk melalui `tud_audio_n_read()` (`audio_device.c:448-451`) — pada saat itulah `ep_out_ff` baru saja diisi oleh USB ISR yang sama — lalu mendorong frame ke **SPSC Ring Buffer milik sendiri** (non-overwritable), maka:
    1. `ep_out_ff` selalu kosong kembali sebelum paket SOF berikutnya tiba (bahkan dengan `EP_OUT_SW_BUF_SZ = 288`).
    2. Produser SPSC **hanya** USB ISR (`wr_idx` hanya ditulis USB ISR) dan konsumen SPSC **hanya** `DMA_IRQ_0` (`rd_idx` hanya ditulis `DMA_IRQ_0`).
    3. Pada satu core (Cortex-M33), meskipun USB ISR dan `DMA_IRQ_0` saling preempt, akses terpisah pada `wr_idx` dan `rd_idx` (`uint32_t` ter-align + `__dmb()`) bersifat lock-free dan bebas race condition.
    4. Callback RX adalah satu-satunya pembaca `ep_out_ff`; jangan menambahkan pembaca kedua dari loop utama karena FIFO audio TinyUSB tidak memakai mutex.

### 2.2 Perbandingan opsi arsitektur

| Opsi | Deskripsi | Keunggulan | Risiko / Kelemahan | Waktu terburuk (Cortex-M33 @ 150 MHz) |
|---|---|---|---|---|
| **(A) Unpack di USB ISR -> SPSC -> Konversi/Atenuasi/Pack di IRQ DMA** | USB ISR menguras `tud_audio_n_read()` ke SPSC 4096 frame; `DMA_IRQ_0` mengonversi, mengatenuasi, mem-pack `(R, L)`, dan mengisi buffer ping-pong. | Kebal total terhadap blokade loop utama (`oled_flush_max_us=3489` µs); latensi sekitar 33–34 ms pada prefill 1536 frame; satu core; tanpa kompleksitas sinkronisasi antar-core. | Menambah kerja di `DMA_IRQ_0` dan USB ISR; perlu menjaga durasi kedua ISR tetap singkat. | USB ISR: ~48 frame × ~15 siklus ≈ **~4,8 µs**. DMA IRQ: ~48 frame × ~25 siklus ≈ **~8,0 µs** per 1 ms (< 0,8% CPU; bandingkan `max_irq_us=1` saat ini). |
| **(B) Core 1 khusus audio** | Core 1 memproses USB->I2S atau DSP. | Membebaskan Core 0 sepenuhnya. | Overkill untuk beban < 1,5% CPU; menambah sinkronisasi antar-core dan pertimbangan flash/XIP lock sebelum DSP ada. | Sama (~13 µs/ms), ditambah overhead spinlock/FIFO antar-core. |
| **(C) Antrean dalam yang diisi loop utama** | `tud_task()` / loop utama membaca `tud_audio_read()` dan mengisi antrean untuk DMA. | Tidak menambah kode di USB ISR. | **Berisiko gagal/underrun:** `oled_flush_step()` memblokir loop utama ~3,5 ms (`oled_flush_max_us=3489`), sedangkan `ep_out_ff` hanya 1 ms (`288` B), sehingga `ep_out_ff` akan overflow dan loop utama telat mengisi saat jeda OLED. | Blokade loop utama **3.489 µs** > periode 1 ms paket USB. |

**Rekomendasi:** **Opsi (A)** — kombinasi **USB ISR (`tud_audio_rx_done_isr`) -> SPSC Ring Buffer -> `DMA_IRQ_0` (`i2s_pack_frame` + atenuasi/fade)**.

---

## 3. Desain SPSC Ring Buffer dan Perhitungan Isi Buffer

- **Struktur data:**
  - Elemen frame: `typedef struct { int32_t left; int32_t right; } audio_frame_t;` (`8` byte/frame; sampel 24-bit signed disimpan sign-extended di `int32_t`).
  - Kapasitas: `AUDIO_RING_CAPACITY = 4096u` frame (pangkat dua; total SRAM `4096 × 8 = 32768` byte = `32 KiB` dari `520 KB` SRAM RP2350).
  - Indeks: `volatile uint32_t wr_idx` (monoton, hanya ditulis produser/USB ISR) dan `volatile uint32_t rd_idx` (monoton, hanya ditulis konsumen/`DMA_IRQ_0`). Akses array memakai `idx & (AUDIO_RING_CAPACITY - 1u)`.
  - `fill = wr_idx - rd_idx` (aritmetika unsigned 32-bit aman terhadap wrap).
  - Barrier memori: `__dmb()` setelah menulis elemen sebelum `wr_idx = next_wr`, dan `__dmb()` setelah membaca `wr_idx` sebelum membaca elemen.
- **Konstanta ambang dan perilaku:**
  - `AUDIO_RING_PREFILL_FRAMES = 1536u` (~32 ms @ 48 kHz; ~34,83 ms @ 44,1 kHz). Saat `alt=1` mulai atau setelah underrun, DMA tetap mengirim senyap hingga isi ring mencapai ambang ini, lalu memulai fade-in ~50 ms.
  - Ring yang sepenuhnya terisi menampung `4096 / 48000 ≈ 85,3 ms` pada 48 kHz. Kapasitas ini adalah batas atas buffering, bukan target latensi normal.
  - **Underrun (`fill < 48` saat streaming aktif):** frame yang tersedia dalam blok diturunkan dengan fade-out lalu sisa diisi `0`; penghitung `underruns++`, dan status kembali ke PREFILL hingga isi mencapai 1536 frame.
  - **Overrun (`(wr_idx - rd_idx) + pkt_frames > 4096`):** frame berlebih dari paket baru dibuang (tidak menimpa data yang belum dibaca), penghitung `overruns++` satu kali untuk setiap paket yang kehilangan sedikitnya satu frame.
  - **Validasi panjang paket USB:** `n_bytes_received` harus kelipatan `6` byte dan `<= 288` byte. Jika bukan kelipatan `6` (atau `> 288`), penghitung `usb_unexpected_pkt_sizes++` dinaikkan; hanya kelipatan `6` yang utuh yang diproses (sisa byte diabaikan).
  - **Permintaan flush/reset:** callback siklus hidup USB tidak boleh menulis `rd_idx` atau mengubah ring seolah-olah menjadi konsumen. Callback hanya menerbitkan `volatile uint32_t flush_request = 1` dengan barrier memori. `DMA_IRQ_0` adalah satu-satunya pihak yang membaca lalu menghapus permintaan dan memindahkan `rd_idx` ke `wr_idx`; semua pengosongan/reset logis dilakukan di sana. Permintaan bersifat idempoten dan beberapa event sebelum dikonsumsi boleh bergabung menjadi satu flush.
  - **Kepemilikan state realtime:** `wr_idx` hanya ditulis USB ISR; `rd_idx`, fade state dan penghitung slip hanya ditulis DMA IRQ. `flush_request` ditulis event USB/lifecycle, tetapi hanya dibaca/dihapus DMA IRQ. Variabel dither dan filter error tidak ada pada langkah 48 kHz. Jika kelak diperlukan pada 44,1 kHz, kepemilikannya tunggal di DMA IRQ; tidak ada penulis lain dari callback atau loop utama.
  - **Konsumen sementara commit 2:** DMA IRQ tetap meminta 48 frame per blok, membuang sampel yang tersedia, dan menghitung satu `virtual_underrun` per blok aktif jika jumlahnya kurang dari 48. Ini mengukur laju produsen/konsumen tanpa mengubah sumber DMA I2S; kode sementara diganti konsumen output asli pada commit 3.

---

## 4. Algoritma Kendali Laju (Sink Adaptif) & Divider PIO

### 4.1 Perhitungan divider PIO (`clk_sys = 150.000.000 Hz`, `SM_clk = 2 × BCK = 128 × Fs`)

Rumus dasar: `div_q8 = (clk_sys * 256) / (128 * Fs) = (clk_sys * 2) / Fs`.

1. **48.000 Hz (`i2s_tone_config.h:6-29`):**
   - `SM_clk = 128 × 48.000 = 6.144.000 Hz`.
   - `div = 150.000.000 / 6.144.000 = 24,4140625`.
   - Dalam format 16.8 (`× 256`): tepat **`6250`** (`div_int = 24`, `div_frac8 = 106`; galat `0 ppm`).
   - Resolusi 1 langkah `1/256`: `1 / 6250 = 160,0 ppm`.
2. **44.100 Hz:**
   - `SM_clk = 128 × 44.100 = 5.644.800 Hz`.
   - `div = 150.000.000 / 5.644.800 = 26,5731292517...`
   - Dalam format 16.8 (`× 256`): **`6802,721088...`**
   - Pembulatan terdekat tanpa dithering: `6803` (`div_int = 26`, `div_frac8 = 147`, yaitu `26,57421875`), menghasilkan `Fs = 44.098,19 Hz` -> **galat pembulatan `-41,0 ppm`** (`-0,2789 / 6802,72`).
   - Nilai tetangga bawah `6802` (`26 + 146/256`): `Fs = 44.104,68 Hz` (`+106,0 ppm`).
   - Resolusi 1 langkah `1/256`: `1 / 6803 = 147,0 ppm`.
   - Dengan dithering 1-LSB di antara `6802` dan `6803` (fraksi sub-LSB `0,7211`), galat rata-rata pembulatan terkoreksi menjadi `< 1 ppm`.

### 4.2 Kebijakan tahap awal dan langkah 44,1 kHz

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- **48 kHz pada commit 3:** gunakan pembagi nominal tetap `6250/256` (`24 + 106/256`), tanpa trim dan tanpa dithering. Pengulangan/pembuangan frame tidak lagi menjadi kompensasi laju pada tahap ini; kondisi underrun ditangani dengan fade-out, nol, lalu pre-fill.
- **44,1 kHz pada implementasi branch tahap 3b:** menggunakan dithering statis dua nilai `6802/256` dan `6803/256` dengan akumulator fraksi tetap (`31800/44100`) untuk mendekati divider ideal. Ini bukan kendali laju berdasarkan isi ring; tidak ada trim. Log perangkat terbaru menunjukkan SET_CUR diterima dan telemetry software melaporkan 44100 Hz diterapkan, tetapi ring tetap menurun. Ini belum membuktikan frekuensi clock fisik atau stabilitas jangka panjang.
- **Modulasi divider dan sideband:** dithering divider yang diperbarui per blok sekitar 1 ms memodulasi fase clock dan dapat menimbulkan sideband; ini juga perlu dievaluasi untuk pola dua nilai 44,1 kHz. Perkiraan kasar sideband sekitar `-50` sampai `-60 dB` pada nada 10 kHz adalah **bukan hasil pengukuran** dan **tidak terverifikasi**. Opsi perbaikan nanti adalah pembaruan divider lebih cepat dari 1 kHz (misalnya DMA berpacu timer), yang memerlukan evaluasi tersendiri.
- **Laporan pengguna commit 2 (2026-12-09):** pada log UART 80 detik dengan nada uji I2S masih aktif, `usb_rx_bytes/s=288000` saat memutar PCM24 48 kHz dan nol saat idle; `usb_unexpected_pkt_sizes=0`, `overruns=0`, `txstall=0`, `dma_blocks=1000/s`, `max_irq_us=13` (17 pada detik pertama). Tiga kali, byte rate turun menjadi `287712` tepat pada jendela 8 detik; selisih kumulatif `usb_frames_total=383952`, yaitu kurang 48 frame dari `8 × 48000`. `virtual_underruns` juga berkelompok setiap sekitar 8–9 detik.
- **Tafsiran laju, belum diverifikasi independen:** pola tersebut ditafsirkan sekitar `125 ppm` antara clock frame host dan clock perangkat. Perbedaan jam/window penghitungan 1 detik perangkat dengan SOF host masih merupakan penjelasan alternatif. Jika ring target `384` frame turun sekitar `6` frame/detik, estimasi waktu sampai kosong sekitar `64` detik (`384 / 6`); ini inferensi, bukan uji streaming USB-ke-DAC.
- **Rencana commit 3b — kendali laju lambat (belum dikerjakan):** gunakan `RATE_TRIM_MAX_PPM = 400` dan EMA atas `ring_fill - 1536` dengan konstanta waktu beberapa detik. Trim dirancang mempertahankan isi sekitar ambang prefill 1536 frame. Pada 48 kHz satu langkah divider Q8 bernilai sekitar 160 ppm; estimasi laju relatif 125 ppm setara rata-rata kira-kira `0,78` langkah. Perilaku dan arah dithering 6250/6251 harus dikonfirmasi melalui telemetri dan uji perangkat.
- **Prefill dan underrun untuk trim 3b (belum dikerjakan):** selama `PREFILL`, pakai divider nominal dan jangan memperbarui EMA. Jika terjadi underrun, fade-out/keluarkan nol, kembali ke `PREFILL`, kembalikan trim ke nominal dan reset EMA; aktifkan trim kembali hanya setelah ring mencapai 1536 frame dan masuk `RUN`. Seluruh state EMA, trim, dan accumulator divider hanya dimiliki DMA IRQ.
- **Dithering, sideband, dan opsi kualitas (belum dikerjakan):** pembaruan divider per blok sekitar 1 ms memodulasi fase clock. Perkiraan kasar sideband `-50` sampai `-60 dB` pada nada 10 kHz adalah **bukan pengukuran** dan **tidak terverifikasi**. Opsi yang pernah diusulkan—dithering lebih cepat atau explicit feedback USB—belum dipilih. Feedback memerlukan desain dan kemungkinan perubahan deskriptor/endpoint; kebutuhan perubahan PID harus dinilai terpisah, bukan dianggap syarat universal. Format feedback dan perilaku host harus diverifikasi terhadap mode UAC2/full-speed, descriptor, TinyUSB vendored, dan OS sasaran.
- **Perubahan divider/rate:** `pio_sm_set_clkdiv_int_frac8()` menulis register divider ketika SM aktif didukung API SDK. Dokumentasi juga mengizinkan restart fase accumulator setelah perubahan divisor saat SM aktif; ini tidak menjamin transisi bebas glitch atau tepat batas frame I2S, dan tidak membuktikan solusi untuk drift ring. Jangan menambahkan restart/stop-restart secara spekulatif. Saat host mengubah `SET_CUR`, callback menerbitkan permintaan rate dan DMA IRQ menerapkan divider sesuai implementasi saat ini.

### 4.3 Hasil uji perangkat commit 3 (LAPORAN PENGGUNA)

Laporan pengguna tanggal 2026-12-09, firmware `7767e53`, log UART 390 detik saat PCM24 48 kHz diputar dari Windows:

- Streaming USB berjalan; state beralih `PREFILL` ke `RUN` pada iterasi 30. `tone_active=0` setelah iterasi 1, `atten_db=-20`, `txstall=0`, `dma_blocks=1000/s`, dan `overruns=0`.
- `max_irq_us` tercatat 37–38 us, meningkat hingga 66 us saat masuk `RUN`.
- **Drift terhitung dari log ring:** isi turun dari 384 ke 48 frame dalam sekitar 57 detik, yaitu `336 / 57 ≈ 5,9` frame/s (dilaporkan sebagai 6,0 frame/s), setara kira-kira 125 ppm dari 48.000 frame/s. Ini menunjukkan laju relatif ring pada jendela tersebut; tidak membuktikan apakah clock host atau Pico yang bergeser.
- Kehilangan satu paket 48 frame (baris `usb_rx_bytes/s=287712`) dilaporkan tiap sekitar 8 detik. Enam underrun yang dikaitkan pengguna dengan drift terjadi pada iterasi 95, 144, 200, 257, 323, dan 379; jaraknya sekitar 49–57 detik.
- Tiga underrun lain (iterasi 104, 297, 300) bertepatan dengan turunnya `usb_rx_bytes/s` ke `282816`/`283104`, atau kekurangan 864/816 frame (17–18 paket, sekitar 17–18 ms), dan `ring_fill_min=0`. Ring prefill 384 frame (8 ms) tidak menahan lubang data sebesar itu dalam uji tersebut. Commit buffer berikutnya menaikkan prefill menjadi 1536 frame (32 ms); ketahanan terhadap lubang serupa belum diuji.
- `usb_unexpected_pkt_sizes` naik dari 0 ke 11. Pengguna mendapati sisa 4 byte setelah membagi panjang dengan 6 byte/frame; ukuran paket aktual belum diketahui dan perlu dicatat langsung oleh telemetri.
- **Hasil mendengar audio: belum dilaporkan.** Angka, urutan peristiwa, dan kesimpulan di atas adalah laporan pengguna dari UART, bukan pengukuran independen atau verifikasi kualitas audio.

---

## 5. Keselamatan Telinga & Fungsi Konversi Tunggal

- **Konstanta tunggal:** `#define OUTPUT_ATTEN_DB (-20)` -> rasio linear `10^(-20/20) = 0,1`.
  - Dalam integer Q16: `ATTEN_Q16 = 6554u` (`6554 / 65536 = 0,100006`, galat `< 0,001 dB`).
  - Atenuasi ini menurunkan rentang dinamis efektif sekitar 20 dB; ini konsekuensi sementara demi keselamatan level awal dan nantinya diganti kontrol volume.
- **Fade-in (~50 ms) dan fade-out:**
  - `fade_q15` bergerak dari `0` ke `32768` (`1.0` dalam Q15). Untuk ~50 ms pada 48 kHz (`2400` frame), langkah `+14` per frame mencapai `32768` dalam `2341` frame (`48,8 ms`; pada 44,1 kHz `53,1 ms`).
  - Saat `alt=0` atau underrun, output diturunkan/diisi nol (`0`) dan `fade_q15` di-reset ke `0` untuk mencegah letupan.
- **Perhitungan tanpa overflow/clipping (`int32_t` PCM24 -> kata 32-bit rata kiri):**
  - Sampel masukan 24-bit signed memiliki rentang `[-8.388.608, +8.388.607]` (`-2^23` s/d `2^23 - 1`).
  - Perkalian memakai `int64_t`: `scaled = (sample * (int64_t)ATTEN_Q16 * (int64_t)fade_q15) >> 31;`
  - Nilai maksimum mutlak `8.388.608 × 0,1 × 1,0 = 838.861`, jauh di dalam rentang `[-8.388.608, +8.388.607]`, sehingga mustahil overflow/clipping.
- **Fungsi tunggal `i2s_pack_frame(int32_t left, int32_t right, uint32_t *dst)`:**
  - `dst[0] = (uint32_t)right << 8;` (kata FIFO pertama -> `LRCLK=1`, kanal **KANAN**, sesuai `firmware/src/i2s_tone.pio:11-22` dan `docs/KNOWLEDGE.md:60-63`).
  - `dst[1] = (uint32_t)left << 8;` (kata FIFO kedua -> `LRCLK=0`, kanal **KIRI**).
- **Nada uji saat boot:** aktif saat boot (sama seperti tahap 3a) dan dimatikan secara permanen ketika host pertama kali memilih `alt=1` untuk streaming USB.

---

## 6. Siklus Hidup Streaming & Penanganan DMA/PIO

Pada commit 2, event lifecycle hanya mengaktifkan/menonaktifkan konsumen drain-only dan meminta flush. Sumber DMA I2S tetap buffer nada/senyap tahap 3a; fase `PREFILL`, fade, serta penggantian sumber output berlaku mulai commit 3.

| Peristiwa | Sumber Callback / Konteks | Tindakan pada Ring Buffer, DMA, dan PIO |
|---|---|---|
| **Boot** | `main()` | PIO0 + DMA ping-pong mulai berjalan mengeluarkan senyap 200 ms lalu nada uji boot (48 kHz). |
| **`alt = 1` (mulai)** | `tud_audio_set_itf_cb()` (`usb_device.c:139-154`) | Aktifkan konsumen drain-only dan terbitkan permintaan flush; jangan menulis `rd_idx`. Commit 2 mempertahankan output tahap 3a; prefill/fade berlaku mulai commit 3. |
| **`alt = 0` (berhenti)** | `tud_audio_set_itf_cb()` / `tud_audio_set_itf_close_ep_cb()` (`usb_device.c:156-163`) | Nonaktifkan drain ring dan terbitkan permintaan flush. Sumber output nada/senyap tahap 3a tidak berubah pada commit 2. |
| **`SET_CUR` rate (`44100`/`48000`)** | `audio_clock_set_request()` (`usb_device.c`) | Callback hanya menerbitkan rate yang diminta. DMA IRQ melakukan fade-out, mengeluarkan blok nol, flush ring, mengganti divider (termasuk dithering 44,1 kHz), lalu kembali ke `PREFILL`; fade-in terjadi saat ring mencapai ambang. Clock BCK/LRCK tidak dihentikan. |
| **`unmount` / `suspend`** | `tud_umount_cb()`, `tud_suspend_cb()` (`usb_device.c:170-178`) | Nonaktifkan drain ring dan terbitkan permintaan flush. Output nada/senyap tahap 3a tetap berjalan pada commit 2. |
| **`resume`** | `tud_resume_cb()` (`usb_device.c:180-183`) | Drain ring tetap nonaktif dan meminta flush sampai host mengirim `alt=1`; keluaran nada/senyap tahap 3a tetap berjalan pada commit 2. |

**Aturan penulis dan prioritas IRQ:** `wr_idx` hanya USB ISR, `rd_idx` hanya DMA IRQ. Callback `alt`, `SET_CUR`, unmount, dan suspend hanya menerbitkan flag flush volatile dengan barrier; DMA IRQ mengonsumsi dan menghapusnya. Pada Cortex-M33 RP2350, tetapkan DMA IRQ `0x40` dan USB IRQ `0x80` (prioritas numerik lebih rendah berarti lebih tinggi; empat bit teratas yang berlaku). DMA lebih tinggi agar blok audio dan operasi consume-clear tidak dipreempt penulis permintaan; USB tetap lebih tinggi daripada kerja loop utama/UART. Jangan menjalankan `printf`, `malloc`, atau operasi blocking pada kedua IRQ.

---

## 7. Telemetri UART Per Detik (Hanya dari Loop Utama)

Dicetak setiap 1 detik dari `main.c` setelah pembacaan snapshot atomik (seperti pola `i2s_tone_take_stats()` di `i2s_tone.c:169-182`):
- `usb_rx_bytes/s`: total byte paket audio USB yang diterima dalam 1 detik terakhir, termasuk byte pada paket tidak valid.
- `usb_frames_total`: penghitung kumulatif frame lengkap yang diterima; termasuk frame yang tidak masuk ring akibat overrun.
- `ring_fill_min` dan `ring_fill_max` (frame): nilai minimum dan maksimum `fill` sebelum ring dikuras oleh DMA IRQ saat stream aktif dalam jendela 1 detik (di-reset tiap detik saat pembacaan).
- `underruns`: penghitung kumulatif underrun audio keluaran, ditambahkan pada commit 3; commit 2 hanya memakai underrun virtual.
- `overruns`: penghitung kumulatif paket yang kehilangan setidaknya satu frame saat dimasukkan oleh `tud_audio_rx_done_isr()`.
- `virtual_underruns/s` dan `virtual_underruns_total`: jumlah blok DMA aktif per detik dan total ketika ring berisi kurang dari 48 frame; ini khusus pengukuran sementara commit 2, bukan underrun audio keluaran.
- `slips`, `slip_repeats`, `slip_drops`: total koreksi ambang ring serta jumlah pengulangan/pembuangan frame; setiap kejadian dihitung.
- `usb_unexpected_pkt_sizes`: penghitung kumulatif paket dengan ukuran bukan kelipatan 6 byte atau `> 288` byte.
- `usb_gap_max_us`: jarak callback `tud_audio_rx_done_isr()` terpanjang dalam jendela statistik sekitar 1 detik; pengukuran memakai selisih wrapping-safe `time_us_32()`.
- `usb_gaps_over_2ms`: jumlah jarak callback lebih dari 2000 us dalam jendela statistik tersebut.
- `usb_last_unexpected_size`: ukuran byte callback terakhir yang diklasifikasikan sebagai ukuran anomali (atau panjang callback yang gagal dibaca penuh).
- `usb_unexpected_by_size`: jumlah anomali per jendela statistik pada bin `<48`, `48`, `49-287`, `288`, dan `>288` byte. Nilai ini menghitung ukuran yang anomali menurut pemeriksaan ukuran/framing, bukan histogram semua paket normal; `func_id` yang tidak valid hanya menaikkan total unexpected.
- `rate_hz`: sample rate I2S aktif (`44100` atau `48000` Hz).
- `i2s_div_q8`: divider Q8 yang sedang dipakai; 44,1 kHz berganti antara `6802` dan `6803`, sedangkan 48 kHz tetap `6250`.
- `dither_high_blocks`: jumlah blok sejak boot yang memakai divider tinggi `6803` pada 44,1 kHz.
- `atten_db`: nilai atenuasi aktif (`-20` dB, dari `OUTPUT_ATTEN_DB`).
- `state`: status konsumen/ring (misalnya `PREFILL`, `STREAMING`, `SILENCE`).
- Metrik yang sudah ada tetap dipertahankan: `dma_blocks/s`, `max_irq_us`, `txstall`, `fifo_words`, dan `oled_flush_max_us`.
- `tools/summarize_log.py` memisahkan ringkasan, klasifikasi interval, underrun, dan estimasi drift berdasarkan segmen rate yang terdeteksi.

---

## 8. Rencana Commit dan Pengujian Historis

> Editor terakhir: Codex (GPT-6), 2026-12-18. Rencana commit di bawah adalah
> snapshot tahap implementasi awal; beberapa status dan langkahnya sudah
> superseded oleh kode/log tahap 3b terbaru. Gunakan roadmap aktif di
> [PROGRESS.md](PROGRESS.md) dan rencana pada status terbaru dokumen ini; jangan
> mengeksekusi daftar commit lama secara otomatis.

### 8.1 Rencana commit bertahap (tiap commit dapat dibuild bersih)

0. **Commit 0 — `docs: revise stage 3b concurrency and rate plan`:** revisi dokumen ini sebelum kode.
1. **Commit 1 — `feat(audio): add lock-free SPSC frame ring buffer and i2s_pack_frame`:** modul ring buffer statis `1024` frame, fungsi tunggal `i2s_pack_frame()`, konstanta `OUTPUT_ATTEN_DB = -20`, serta fade-in/out Q15; belum dipakai jalur audio.
2. **Commit 2 — `feat(usb): drain UAC2 OUT packets in tud_audio_rx_done_isr and track lifecycle`:** sambungkan `tud_audio_rx_done_isr()`, `alt=0/1`, `SET_CUR` rate, `unmount/suspend/resume`, dan telemetri USB/ring. Konsumen sementara berada di DMA IRQ: meminta 48 frame per blok, membuang sampel, dan menghitung underrun virtual; keluaran nada/senyap I2S tidak berubah. Ukur `max_irq_us` melalui telemetri setelah perubahan. **Berhenti, push, laporkan; pengguna menguji aliran USB.**
3. **Commit 3 — `feat(i2s): consume USB ring in DMA IRQ at fixed 48 kHz`:** integrasikan konsumsi ring di `DMA_IRQ_0`, matikan nada uji saat `alt=1` pertama, fade-in, atenuasi, urutan kanan-kiri melalui `i2s_pack_frame`, serta telemetri `underruns`, `slips`, `atten_db`, `state`; hapus konsumen sementara. **Berhenti, push, laporkan.**
3b. **Commit 3b — `feat(i2s): add slow ring-fill rate trim`:** rencana lama, belum dikerjakan. Bukan keputusan terkini; opsi rate-matching perlu dibandingkan setelah audit jalur buffer/feedback.
4. **Commit 4 — `feat(i2s): add 44.1 kHz static divider dithering`:** rencana lama. Implementasi sekarang tercatat pada branch tahap 3b dan rate software 44,1/48 kHz muncul pada log perangkat terbaru; clock fisik dan stabilitas jangka panjang belum diverifikasi.
5. **Commit 5 — `docs: record stage 3b build and test checklist`:** pembaruan `firmware/README.md`, `docs/PROGRESS.md`, `docs/HANDOVER.md`, dan `docs/KNOWLEDGE.md`; status hanya **terbuild; belum dites di perangkat** kecuali ada laporan pengguna.

Commit 3 memakai fixed divider tanpa trim; trim hanya direncanakan untuk commit 3b setelah uji commit 3. Setiap commit harus dibangun bersih; push dengan nama branch eksplisit dan berhenti pada tiap batas yang ditetapkan. Jangan merge ke `main`.

### 8.2 Rencana pengujian perangkat

> **PERINGATAN KESELAMATAN TELINGA:** Sebelum memutar audio apa pun, **atur volume Windows ke level sangat rendah (misal 2–5%)** dan **JANGAN memakai IEM/earphone di telinga sebelum pengujian volume awal melalui speaker/line-level aman**. Meskipun firmware menerapkan atenuasi digital `-20 dB`, level keluaran modul PCM5102A belum pernah diukur dengan alat.

#### Commit 2: uji aliran USB drain-only

- Putar audio `48 kHz` dari Windows untuk mengaktifkan UAC2 alt setting 1; output DAC tetap nada/senyap tahap 3a dan **bukan** audio host.
- Catat `usb_rx_bytes/s`, kenaikan `usb_frames_total`, `usb_unexpected_pkt_sizes`, `overruns`, `ring_fill_min/max`, serta `virtual_underruns/s` dan `virtual_underruns_total`. Jangan menganggap laju atau hasil tertentu sebelum log pengguna tersedia.
- Catat nilai `max_irq_us` maksimum yang dilaporkan selama aliran; angka runtime ini belum dapat diukur dari build saja.
- Uji play/stop, unmount, suspend/resume, dan perubahan `SET_CUR`; pastikan state drain berhenti/aktif kembali dan tidak ada perubahan output nada I2S.
- **Hasil yang dilaporkan pengguna (2026-12-09, 80 detik):** `usb_rx_bytes/s=288000` saat memutar dan `0` saat idle; `usb_unexpected_pkt_sizes=0`, `overruns=0`, `txstall=0`, `dma_blocks=1000/s`, `max_irq_us=13` (17 pada detik pertama). Byte rate `287712` dan kurang 48 frame muncul tepat per 8 detik sebanyak tiga kali; `virtual_underruns` mengelompok setiap sekitar 8–9 detik. Temuan ini laporan pengguna, bukan pengukuran independen dan belum merupakan tes audio USB ke DAC.

- **(a) Nada uji dari Windows:** putar sinus 1 kHz / 2 kHz pada `48 kHz`, lalu ganti ke `44,1 kHz`; verifikasi kanal kiri/kanan benar dan nada terdengar bersih.
- **(b) Musik 3 menit (buffer 4096):** simpan log UART; periksa gap USB, bin paket anomali, `ring_fill_min/max`, `underruns`, `txstall`, dan `max_irq_us`. Catat terpisah apakah audio terdengar dan apakah ada klik/putus; jangan menganggap hasil sebelum laporan pengguna.
- **(c) Ganti rate saat memutar:** ubah format Windows antara `48 kHz` dan `44,1 kHz` saat audio berjalan; pastikan tidak ada crash, stall, atau letupan keras.
- **(d) Mulai/berhenti 20 kali:** play/pause/seek 20 kali berturut-turut; periksa transisi `alt=1`/`alt=0` dan fade-in/out tanpa bunyi letupan (*pop/click*).
- **(e) Regresi fitur lain saat streaming:** uji echo CDC, tampilan OLED, dan penekanan 4 tombol (`UP/DOWN/OK/BACK`) bersamaan dengan audio USB mengalir; pantau `oled_flush_max_us` dan pastikan `underruns=0`.
- **(f) USB suspend/resume:** lakukan sleep/suspend dan bangun kembali host USB; pastikan perangkat kembali siap memutar tanpa reset manual.

---

## 9. Pemisahan Fakta, Hitungan, Asumsi Desain, dan Klaim Tidak Terverifikasi

### Fakta (terverifikasi dari berkas repositori)
- Profil USB saat ini: PCM24 packed (3 byte/sampel), 2 kanal RX, `EP_OUT_SZ_MAX = 288`, `EP_OUT_SW_BUF_SZ = 288`, tanpa EP IN dan tanpa feedback (`firmware/tusb_config.h:22-32`); deskriptor endpoint tidak memakai `EP_OUT_SW_BUF_SZ` (`firmware/src/usb_descriptors.h:82-86`).
- Rate yang diterima `audio_clock_set_request()` hanya `44100` dan `48000` (`firmware/src/usb_device.c:10-13, 96-103`).
- `tud_audio_rx_done_isr()` menguras paket audio ke ring pada USB ISR; pada commit 2 DMA IRQ menguras hingga 48 frame per blok lalu membuangnya, sedangkan sumber I2S tetap tone/silence tahap 3a.
- TinyUSB `audiod_xfer_isr()` memanggil `audiod_rx_xfer_isr()` dan `tud_audio_rx_done_isr()` dari konteks USB ISR (`usbd.c:1460-1464`, `audio_device.c:466-489, 1495-1527`); `ep_out_ff` diset `overwritable=true` (`audio_device.c:730`). Build menggunakan `CFG_TUSB_OS=OPT_OS_PICO`, tetapi FIFO audio tidak dikonfigurasi dengan mutex (`tu_fifo_config_mutex()` tidak dipanggil untuk `ep_out_ff`), sehingga pointer mutex-nya NULL.
- Program PIO `i2s_tone.pio:8-22` mengirim kata FIFO pertama dengan `LRCLK=1` (kanan); `i2s_tone.c:63-147` menjalankan DMA ping-pong `2 × 48` frame pada `clk_sys = 150 MHz`, divider `24 + 106/256` untuk `48 kHz` (`i2s_tone_config.h:6-14`).
- `pio_sm_set_clkdiv_int_frac8()` menulis `pio->sm[sm].clkdiv` langsung dalam satu store 32-bit (`hardware/pio.h:1856-1865`).
- `oled_flush_step()` (`firmware/src/oled.c:332-399`) memblokir loop utama hingga `3489 µs` per halaman 128 byte menurut laporan pengguna (`docs/HANDOVER.md:19-21`).
- Telemetri interval `tud_audio_rx_done_isr()` memakai `time_us_32()`; update counter dilakukan di callback tanpa logging, dan snapshot/reset counter per jendela dilakukan dari loop utama dengan interrupt dimatikan singkat.

### Hitungan
- `48 kHz`: `48 frame/ms × 6 B = 288 B/ms`; `div_q8 = 6250` (`0 ppm` galat, `160 ppm/langkah`).
- `44,1 kHz`: `9 × 44 + 1 × 45 = 441 frame / 10 ms` (`264/270 B`); `150e6 / 5,6448e6 = 26,573129...`; `div_q8` terdekat `6803` memberi `-41,0 ppm`, dikoreksi menjadi `< 1 ppm` lewat dithering `6802`/`6803` (`147 ppm/langkah`).
- Latensi nominal: `~9,1–10,1 ms` (`48 kHz`) dan `~9,9–11,0 ms` (`44,1 kHz`).
- Atenuasi `-20 dB` (`ATTEN_Q16 = 6554`) menghasilkan puncak maks `838.861` (tidak mungkin overflow 24-bit).
- Estimasi CPU ISR gabungan (`~4,8 µs` USB ISR + `~8,0 µs` DMA IRQ per 1 ms < `1,5%` CPU @ 150 MHz).

### Laporan pengguna (bukan pengukuran independen)
- Uji drain-only commit 2, 2026-12-09, log UART 80 detik: `288000 byte/s` saat playback dan nol saat idle; `usb_unexpected_pkt_sizes=0`, `overruns=0`, `txstall=0`, `dma_blocks=1000/s`, `max_irq_us=13` (`17` pada detik pertama).
- Tiga kali penurunan menjadi `287712 byte/s` per interval 8 detik; penghitung menunjukkan 383952 frame dalam 8 detik (48 frame lebih sedikit dari nominal 384000). Virtual underrun mengelompok sekitar 8–9 detik.
- Interpretasi sekitar `125 ppm`, ring turun sekitar `6 frame/s`, dan estimasi kosong dalam `64 detik` adalah inferensi pengguna dari pola tersebut. Perbedaan basis waktu perangkat/SOF host belum diverifikasi independen; audio belum dialirkan ke DAC pada pengujian ini.
- Uji commit 3, 2026-12-09, log UART 390 detik: ring turun 336 frame (`384` ke `48`) dalam ~57 s (`~6 frame/s`, sekitar 125 ppm relatif), enam underrun yang dikaitkan dengan drift, dan tiga lubang host 17–18 ms yang bertepatan dengan `ring_fill_min=0`. `usb_unexpected_pkt_sizes` naik 0→11. Seluruhnya LAPORAN PENGGUNA; audio terdengar belum dilaporkan, dan sumber clock serta ukuran paket abnormal belum diketahui.
- **Android 44,1 kHz tersendat (laporan pengguna, 2026-12-10):** pemutaran melalui USB exclusive dilaporkan tersendat; pengguna merekam log UART sekitar 400 detik dengan segmen awal 44,1 kHz dan akhir 48 kHz. Log belum dianalisis independen. Pada baseline `e724ceb`, USB menerima kedua rate, tetapi divider PIO I2S disetel sekali untuk 48 kHz dan callback `SET_CUR` hanya mengubah rate USB serta meminta flush ring. Ketidakcocokan laju adalah hipotesis dari kode, belum dikonfirmasi dengan isi log. Branch tahap 3b kini memiliki implementasi perpindahan 44,1/48 kHz yang terbuild, tetapi belum diverifikasi di perangkat. Prediksi `usb_rx_bytes/s` sekitar `264600` dan 2–3 underrun per detik hanya berlaku untuk perilaku baseline yang tidak mendukung 44,1 kHz; angka itu bukan hasil yang dilaporkan.


### Pembaruan log UART terbaru (2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- `logs/win_441khz.txt`: raw SET_CUR 44100 terlihat; accepted dan `I2S rate
  applied=44100 Hz`. Segmen RUN 179 status; USB rata-rata `264600 B/s`, DMA
  `918.9 blok/s`, dithering `662.5 high-block/s`. Parser menghitung drift ring
  `-5.25 frame/s` (`-119.0 ppm`).
- `logs/win_48khz.txt`: raw SET_CUR 48000 terlihat dan diterima. Segmen RUN
  sekitar 181 status; USB `288000 B/s`, DMA sekitar `1000 blok/s`; drift ring
  `-5.73 frame/s` (`-119.4 ppm`). Iterasi pertama segmen adalah jendela parsial
  karena stream mulai di tengah jendela, bukan bukti 308 paket hilang.
- Kedua log mencatat `underruns=0`, `overruns=0`, `txstall=0`, tidak ada ukuran
  paket anomali dan tidak ada gap USB >2 ms. Parser mengklasifikasikan beberapa
  jendela sebagai kemungkinan kurang satu paket; itu bukan bukti paket hilang
  secara fisik. Ring menurun pada kedua rate; asal clock atau metode hitung
  yang menimbulkan slope tersebut belum dibuktikan.
- Firmware field `95db8bf-dirty` mengikat log ke source berbasis commit itu
  dengan perubahan lokal, bukan image bersih yang identitasnya bisa dibuktikan
  hanya dari baris log. `rate_hz`, divider, dan nilai dithering adalah state
  software, bukan pengukuran clock fisik.

### Penilaian solusi buffer/feedback dari catatan Gemini

> Editor terakhir: Codex (GPT-6), 2026-12-18.

### Hasil audit source rate-matching (baca-saja, 2026-12-18)

> Editor terakhir: Codex (GPT-6), 2026-12-18.

- Descriptor OUT di `firmware/src/usb_descriptors.h` menyatakan endpoint
  Adaptive dan data; `firmware/tusb_config.h` menonaktifkan explicit feedback.
- FIFO OUT TinyUSB berukuran 288 byte. Driver menyalin paket ke FIFO, lalu
  callback USB segera membaca paket itu dan mengubahnya menjadi frame ring
  aplikasi. Karena update feedback `FIFO_COUNT` terjadi sebelum callback,
  mode tersebut mengukur isi FIFO sesaat, bukan tren ring aplikasi.
- I2S mengubah divider saat rate host berubah, tetapi tidak menyesuaikan laju
  terus-menerus berdasarkan level ring. Secara arsitektur, koreksi clock lokal
  berbasis occupancy lebih langsung cocok dengan endpoint Adaptive saat ini.
  Pilihan lain adalah asynchronous sink + explicit feedback ke host; ini
  memerlukan perubahan descriptor/endpoint. Belum ada implementasi yang dipilih.
- Slope parser adalah regresi atas titik tengah `ring_fill_min/max` tiap
  jendela RUN. Tren log mendukung dugaan ring menyusut, tetapi estimasi ppm
  bukan pengukuran frekuensi clock atau fill rata-rata kontinu.

- Prefill membantu saat stream baru mulai; FIFO/ring yang lebih besar menambah
  toleransi terhadap lubang data host. Keduanya tidak menghapus drift rata-rata
  yang terus menguras ring.
- Panduan feedback TinyUSB/Espressif yang mengatur FIFO ke sekitar 50% merujuk
  FIFO software EP OUT TinyUSB. Proyek juga memiliki ring aplikasi 4096 frame
  dengan prefill 1536 frame; feedback internal FIFO tidak otomatis melihat
  ring aplikasi bila paket segera dipindah ke ring tersebut.
- `AUDIO_FEEDBACK_METHOD_FIFO_COUNT` adalah opsi, bukan solusi otomatis.
  Audit harus memastikan FIFO mana yang diukur, kapan aplikasi membacanya,
  bagaimana nilai rate berubah, dan apakah loop host stabil pada sistem operasi
  target. Format feedback tidak boleh disimpulkan universal dari catatan Gemini;
  cocokkan UAC2/full-speed, descriptor, versi TinyUSB vendored, dan quirk host.
- Saran reset stream setelah idle 100 ms adalah heuristik, bukan aturan UAC
  universal. Rate 88,2/96 kHz memiliki payload PCM24 packed yang secara hitungan
  di bawah batas 1023 B/frame full-speed, tetapi dukungan descriptor, buffer,
  feedback, dan I2S belum ada/terverifikasi di proyek ini.

**Rencana teknis belum diputuskan:** audit source sudah selesai; berikutnya
bandingkan trim laju I2S lokal berbasis isi ring dengan migrasi ke explicit
feedback. Perubahan endpoint/descriptor atau timing I2S memerlukan persetujuan
pengguna. Belum ada patch rate-matching.

### Asumsi desain
- USB host mengirim paket isochronous setiap 1 ms; prefill `1536` frame (~32 ms) dan kapasitas total `4096` frame (~85,3 ms) ditujukan untuk memberi headroom terhadap jeda data. Ketahanan nyata terhadap pola jitter host masih perlu diuji di perangkat.
- Estimasi trim nominal sekitar 125 ppm dan penggunaan divider 6250/6251 adalah perencanaan dari laporan pengguna, belum diuji atau diterapkan.
- Perkiraan sideband sekitar `-50` hingga `-60 dB` pada nada 10 kHz akibat dithering per blok 1 ms adalah perkiraan kasar, bukan pengukuran; dampak aktual belum terverifikasi.

### Klaim yang TIDAK dapat diverifikasi saat ini
- Perilaku nyata host Windows/Linux/Android (pola paket `44/45` frame, perilaku `SET_CUR` saat streaming, dan perilaku `suspend/resume`).
- Stabilitas PLL PCM5102A terhadap dithering divider PIO saat streaming musik nyata dan perubahan rate tanpa menghentikan clock.
- Jitter BCK/LRCK aktual, kualitas audio/noise floor, dan level tegangan keluaran (tidak ada logic analyzer atau osiloskop).
- Selisih laju relatif ring sekitar 125 ppm dihitung dari penurunan fill yang dilaporkan pengguna. Sumber selisih clock (host atau Pico), variasi jangka panjang, dan hubungan kausal dengan lubang USB belum terverifikasi independen; kualitas audio juga belum dilaporkan.
- Kompatibilitas Android OTG.
