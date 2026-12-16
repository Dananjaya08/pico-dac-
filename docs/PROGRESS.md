# Progres dan Roadmap

## Snapshot

- **Phase 0 — Bootstrap dokumentasi dan tata kerja: selesai.**
- Firmware bring-up tahap 1 dan dukungan enumerasi USB tahap 2 tersedia.
- Perangkat audio Playback, port COM, echo CDC, serta format 44.1/48 kHz
  dilaporkan terlihat oleh pengguna pada tahap 2; belum diverifikasi independen.
- Firmware bring-up tahap 1: **lulus di perangkat (laporan pengguna dari log
  UART), GP15 belum dites**.
- Build Pico SDK tahap 1: **lulus**; lihat hasil build di
  [firmware/README.md](../firmware/README.md).
- Nada uji I2S 48 kHz tahap 3a (`main` @ `29d5dda`, setelah perbaikan
  `42eabe9ba4613594a850f936cc2743d4e0d89208`): **lulus di perangkat (laporan
  pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**.
  Pada `fw/stage3b-usb-audio`, audio USB ke DAC dan perpindahan I2S 44,1/48
  kHz **terbuild**. Audio stereo tanpa gangguan terdengar **terverifikasi
  perangkat (laporan pengguna)**; pengujian firmware dengan ring 4096/pre-fill
  1536 dan 44,1 kHz **belum dites** dengan identitas firmware terkonfirmasi.
- Tahap OLED + tombol pada branch `fw/stage-oled-buttons` (`134aca4` /
  commit kode `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`): **lulus di
  perangkat (laporan pengguna)** pada 2026-12-10 (bukan pengukuran dengan
  alat; lihat rincian di bawah dan [firmware/README.md](../firmware/README.md)).
- Verifikasi perangkat RP2350, pinout, dan wiring dengan alat ukur: **belum
  dilakukan** (pengguna melaporkan wiring OLED `GP6`/`GP7` dan tombol
  `GP10`–`GP13` berfungsi pada tes tahap OLED + tombol).
- Dokumen ini memisahkan status desain, build, dan tes perangkat; klaim
  perangkat diberi label laporan pengguna atau belum diverifikasi.

### Temuan playback USB 44,1 kHz (laporan pengguna, 2026-12-10)

Pemutaran musik 44,1 kHz melalui Android USB exclusive dilaporkan tersendat.
Pengguna merekam log UART sekitar 400 detik, dimulai pada 44,1 kHz dan berakhir
pada 48 kHz; isi log belum diverifikasi independen. Pada kode `e724ceb`, USB
menerima 44,1/48 kHz, tetapi I2S tetap memakai divider 48 kHz setelah boot dan
`SET_CUR` belum mengganti clock I2S. Ketidakcocokan laju ini adalah hipotesis
berdasarkan kode, bukan penyebab yang dibuktikan oleh log. Jalur I2S 44,1 kHz
belum didukung pada baseline `e724ceb`. Implementasi pergantian divider I2S saat `SET_CUR`
terbuild pada `8864689`, tetapi belum dites di perangkat. Jika menguji build
baseline tanpa perubahan itu, `usb_rx_bytes/s` sekitar `264600` dan 2–3
underrun per detik adalah tanda yang diharapkan, bukan hasil yang sudah
diamati.

### Status audio USB ke DAC tahap 3b (2026-12-16)

- **Drain USB 48 kHz — terverifikasi perangkat (laporan pengguna):**
  288000 B/s, tanpa ukuran paket aneh. Pola selisih clock ditafsirkan sekitar
  125 ppm dan ring turun sekitar 6 frame/s; asalnya dari clock host atau Pico
  **belum diketahui**.
- **Audio keluaran — terverifikasi perangkat (laporan pengguna):** Spotify,
  Mornye, dan tes kanal web terdengar dengan kiri/kanan benar, tanpa letupan
  atau dropout terdengar.
- **Log 390 detik dari firmware `7767e53` — terverifikasi perangkat (laporan
  pengguna):** 9 underrun; 6 berjarak sekitar 49–57 detik dan dikaitkan
  dengan drift, 3 bertepatan dengan lubang data host 17–18 ms. Ring lama 384
  frame hanya menahan sekitar 8 ms. Ini bukan bukti untuk firmware buffer
  yang lebih baru.
- **Ring 4096 frame/pre-fill 1536 frame (~32 ms pada 48 kHz) — terbuild**
  pada `8864689`, tetapi **belum dites** di perangkat dengan firmware yang
  identitasnya terkonfirmasi. Log dengan `ring_fill_max=384–433` dan underrun
  sekitar 54 detik kemungkinan berasal dari firmware lama, sehingga tidak
  dipakai untuk menilai buffer baru.
- **44,1 kHz — terbuild** pada `8864689`, tetapi **belum dites** di
  perangkat. Playback Android exclusive yang tersendat adalah laporan pada
  firmware tanpa dukungan I2S 44,1 kHz; ketidakcocokan I2S 48 kHz adalah
  hipotesis dari kode baseline.
- **Atenuasi `OUTPUT_ATTEN=-20 dB` — terverifikasi perangkat (laporan
  pengguna):** Windows 100% dilaporkan belum terlalu keras. Pertahankan
  atenuasi sampai ada pengganti volume.
- Belum ada trim laju 125 ppm, HID volume, atau endpoint feedback.

## Roadmap

1. Riset port: SDK/stack USB, PIO I2S, DMA, clocking, debug, dan validasi
   pinout/wiring — **sebagian dikerjakan** untuk enumerasi USB dan nada uji
   48 kHz; riset jalur audio USB/DSP serta verifikasi pinout/wiring tetap
   tertunda.
2. Bring-up USB UAC2 + CDC: perangkat audio Playback, port COM, echo CDC,
   serta format 44.1/48 kHz **dilaporkan terlihat oleh pengguna; belum
   diverifikasi independen**. Audio mengalir, Android, 88.2/96 kHz, dan
   feedback **belum diuji**.
3. Audio 48 kHz dari USB ke PCM5102A melalui PIO I2S (tahap 3b) —
   implementasi **terbuild** dan audio tanpa gangguan terdengar
   **terverifikasi perangkat (laporan pengguna)**. Tes ring 4096/pre-fill
   1536 dengan firmware terkonfirmasi dan tes 44,1 kHz **belum dites**.
   Nada mandiri I2S
   tahap 3a pada branch eksperimen berstatus **lulus di perangkat (laporan
   pengguna): nada kiri 1 kHz dan kanan 2 kHz, tes 10 menit tanpa underrun**
   (pengukuran dengan alat belum dilakukan).
4. DSP biquad float pada M33; ukur budget dan worst-case di perangkat —
   **belum dikerjakan**.
5. CDC + app: state dan kontrol tanpa desinkronisasi dengan kontrol lokal —
   **belum dikerjakan**.
6. OLED dan tombol: driver I2C1 OLED, 4 tombol debounced, dan layar uji
   pada branch `fw/stage-oled-buttons` — **lulus di perangkat (laporan
   pengguna)**. Tombol tekan lama (long press), UX antarmuka menu lengkap, dan
   paritas profil dengan aplikasi — **belum dikerjakan / belum diuji**.
7. Evaluasi 88.2/96 kHz setelah USB, FIFO/buffer, clock, dan DSP terukur —
   **belum dikerjakan**.
8. Riset HID Consumer Control untuk volume host — **belum dikerjakan**.
9. Sinkronisasi revisi (`rev`), `get_status`, ACK echo, paritas profil, dan
   `set_all` sebagai protokol v2; belum ada perubahan perilaku protokol —
   **belum dikerjakan**.

### Urutan pekerjaan DSP

1. Smoothing gain — **belum dikerjakan**.
2. Smoothing PEQ dengan crossfade dua rantai filter dan state terpisah —
   **belum dikerjakan**.
3. Smoothing transisi preset — **belum dikerjakan**.
4. Limiter dan pembacaan puncak — **belum dikerjakan**.
5. Mode bypass — **belum dikerjakan**.
6. Tes DSP di PC — **belum dikerjakan**.
7. Filter digital — **belum dikerjakan; ditunda**.

## Status bring-up

1. Bring-up tahap 1 (clock dan UART): **lulus di perangkat (laporan pengguna
   dari log UART), GP15 belum dites**.
2. Bring-up tahap 2 (USB UAC2 + CDC): perangkat audio Playback, port COM,
   echo CDC, dan format 44.1/48 kHz **dilaporkan terlihat pengguna pada
   2026-12-08; belum diverifikasi independen**. Log UART tidak dapat
   dipastikan.
3. Bring-up tahap 3a (nada uji mandiri I2S, 48 kHz) pada branch
   `fw/stage3a-i2s-tone`, commit `42eabe9ba4613594a850f936cc2743d4e0d89208`:
   **lulus di perangkat (laporan pengguna): nada kiri 1 kHz dan kanan 2 kHz,
   tes 10 menit tanpa underrun**.
   - **Laporan pengguna 2026-12-09 (bukan pengukuran dengan alat)** setelah
     flash build `42eabe9`:
     - Tes telinga: kiri 1 kHz dan kanan 2 kHz (tidak tertukar lagi;
       **terkonfirmasi pengguna**).
     - Tes 10 menit: log UART disimpan ke file lewat skrip serial 600 detik;
       hitungan pengguna mencatat `602` baris status dengan `txstall=0`, `0`
       baris dengan `txstall >= 1`, dan `602` baris `dma_blocks=1000/s`.
       `txstall` adalah penghitung kumulatif sejak boot
       (`firmware/src/i2s_tone.c` baris 161–165: membaca bit `TXSTALL` milik
       PIO `FDEBUG`, membersihkannya, menambah penghitung), jadi `0` berarti
       tidak ada peristiwa FIFO kosong selama run.
   - **Riwayat uji awal sebelum perbaikan `42eabe9` (2026-12-09):** log UART
     ~62 detik (`i2s_rate=48000 Hz`, `dma_blocks=1000/s`, `max_irq_us=1` dan
     `10` pada detik pertama setelah boot, `txstall=0`, `fifo_words=8`
     konstan, `tone_active=1`), log USB (`mount`, `set_interface`,
     `GET_RANGE 44100,48000`, `SET rate 48000`), temuan awal kiri-kanan
     tertukar (~2002 Hz kiri, ~990 Hz kanan lewat dua IEM/mikrofon dua HP
     dan aplikasi spektrum), serta kalibrasi aplikasi spektrum (referensi
     1/2 kHz juga terbaca 990/2002 Hz pada resolusi ~1%; pergeseran berasal
     dari aplikasi, bukan clock DAC).
   - **Tetap BELUM dilakukan:** level keluaran, timing I2S terukur (tidak ada
     logic analyzer atau osiloskop), jitter, akurasi frekuensi puluhan ppm,
     kualitas audio, Android, dan audio dari USB ke DAC (tahap 3b, belum
     dikerjakan).

4. Tahap OLED + tombol pada branch `fw/stage-oled-buttons` (`134aca4` / commit
   kode `29ad9e84c76061b0f02e0cb49eb2a06852e5540f`): **lulus di perangkat
   (laporan pengguna)**.
   - **Laporan pengguna 2026-12-10 (bukan pengukuran dengan alat):**
     - Log UART saat boot: `"I2C1 scan (0x08-0x77, SDA=GP6, SCL=GP7): 0x3C"`
       dan `"OLED SSD1306/SSD1315 initialized at 0x3C"`. Wiring OLED `SDA=GP6`
       dan `SCL=GP7` berfungsi.
     - Tombol `UP` (`GP10`), `DOWN` (`GP11`), `OK` (`GP12`), `BACK` (`GP13`):
       setiap tekan dan lepas menghasilkan satu event `press` dan satu event
       `release` di UART, tanpa event ganda akibat pantulan.
     - Selama OLED dan tombol aktif, baris status I2S tetap `txstall=0`,
       `dma_blocks=1000/s` (dua jendela `1003/s` dan `997/s` yang saling
       meniadakan adalah jitter batas jendela log), `max_irq_us=1`,
       `tone_active=1`.
     - `oled_flush_max_us=3489` (flush satu halaman 128 byte pada I2C 400 kHz,
       kira-kira 3,5 ms). Flush memblokir loop utama sekitar 3,5 ms per
       halaman dan harus dipertimbangkan saat tahap 3b menambah beban di loop
       utama.
     - Pengguna melaporkan `"semua berjalan dengan baik"`. Layar menampilkan
       judul dan indikator tombol: **teks tegak**.
   - **Tetap BELUM dilakukan:** tes lama (jam-jaman) OLED dan tombol bersamaan
     dengan audio USB, Android, tombol tekan lama (long press), antarmuka
     menu, dan audio dari USB ke DAC (tahap 3b).

## Tes perangkat yang tertunda

- Verifikasi fisik board, pinout, wiring, level tegangan, dan koneksi PCM5102A
  dengan alat ukur — **belum dilakukan dengan alat ukur** (wiring OLED
  `GP6`/`GP7` dan tombol `GP10`–`GP13` dilaporkan berfungsi oleh pengguna pada
  2026-12-10).
- Tes lama (jam-jaman) OLED dan tombol bersamaan dengan audio USB, skenario
  tanpa OLED di `0x3C`, tombol tekan lama (long press), dan antarmuka menu —
  **belum dilakukan / belum diuji**.
- Level keluaran, timing I2S terukur (tidak ada logic analyzer atau
  osiloskop), jitter, akurasi frekuensi puluhan ppm, kualitas audio, dan echo
  CDC saat I2S aktif — **belum dilakukan / belum diuji**.
- Tes firmware terkonfirmasi untuk buffer 4096/pre-fill 1536, audio 44,1 kHz,
  dan perpindahan rate — **belum dites**. Pengujian Android pada firmware
  baru, 88.2/96 kHz, dan endpoint feedback — **belum dikerjakan**.
- Penolakan rate di luar 44.1/48 kHz dan verifikasi independen event USB
  (`mount`, `set_interface`, `GET_RANGE 44100,48000`, `SET rate 48000`
  dilaporkan terlihat di log UART 2026-12-09 oleh pengguna) — **belum
  dikonfirmasi secara independen / penolakan rate belum diuji**.
- Streaming 48 kHz sambil memantau `rx_delta`/counter penerimaan, underrun,
  cushion output, dan kualitas audio — **belum dikerjakan**.
- Perubahan state bersamaan dari CDC/app dan kontrol OLED; pastikan state
  konsisten serta ukur dampak suara — **belum dikerjakan**.
- Ukur waktu DSP dan beban CPU untuk konfigurasi terberat —
  **belum dikerjakan**.
- Uji perubahan sample rate, reconnect host, dan perilaku setelah preset
  disimpan/dimuat — **belum dikerjakan**.
- Evaluasi 88.2/96 kHz hanya setelah tahap dasar selesai dan disetujui —
  **belum dikerjakan**.
- Uji HID volume hanya jika riset endpoint/PID/host menyatakan layak —
  **belum dikerjakan**.
