# Protokol Kontrol CDC-ACM

Dokumen ini mencatat perilaku protokol pada sumber legacy, bukan spesifikasi
baru untuk firmware RP2350. Perintah, framing, rentang, clamp, dan kekurangan
di bawah disalin/adaptasi dari
[PROTOCOL legacy](legacy-esp32/PROTOCOL.md), ref lama
`origin/docs/handover` @ `d11856e40899a23312e91b52867ac1351074e4a9`.
Tidak ada perilaku protokol yang diubah atau diimplementasikan oleh dokumen ini.

## Transport dan framing yang tercatat

- Host mengirim satu request JSON per baris, diakhiri `\n` atau `\r`.
  Firmware mengabaikan baris kosong. Respons adalah satu baris JSON kompak
  yang diakhiri `\n`.
- Buffer request legacy berukuran 512 byte termasuk terminator NUL. Firmware
  hanya menampung maksimal 511 byte JSON per baris; byte tambahan sebelum
  terminator diabaikan.
- Firmware tidak menggunakan request ID. Host harus menunggu satu response
  sebelum mengirim request berikutnya.
- CDC virtual COM menggunakan USB bulk; baud yang diberikan host bukan baud
  fisik dan bukan batas throughput USB.

### Bagian yang bergantung pada ESP32-S3

Pada sumber lama, CDC berjalan pada USB native OTG ESP32-S3 (GPIO 19/20),
terpisah dari UART CH343 untuk log/flash. `sdkconfig` memilih UART console
115200 baud dan tidak mengaktifkan USB CDC console; detail jalur console ini
adalah konfigurasi ESP, bukan framing JSON. Parser dipanggil melalui task CDC
FreeRTOS pada rancangan lama. Jangan menganggap pin, task, `sdkconfig`, atau
perilaku SDK tersebut berlaku pada RP2350.

Sumber: [KNOWLEDGE legacy](legacy-esp32/KNOWLEDGE.md), sumber lama L12;
[PROTOCOL legacy](legacy-esp32/PROTOCOL.md), L7–11; [ARCHITECTURE legacy](legacy-esp32/ARCHITECTURE.md), L7–15
(`d11856e`).

## State lengkap

Request:

```json
{"cmd":"get_state"}
```

Response memuat sample rate aktif `sr`, field `bits` yang dikirim sebagai
konstanta 24 oleh handler firmware legacy (bukan hasil pembacaan kedalaman bit
aktif perangkat), status stream, volume/mute efektif, preset aktif, preamp,
stage, dan 15 objek PEQ. Bentuk satu elemen:

```json
{
  "ok": true,
  "sr": 48000,
  "bits": 24,
  "streaming": true,
  "vol_db": -6.0,
  "mute": 0,
  "preset": 0,
  "preset_name": "Flat",
  "preamp": 0.0,
  "stage": {"en": true, "width": 1.25, "crossfeed": 0.3},
  "peq": [
    {"b": 0, "t": 0, "f": 100, "g": 0, "q": 1, "en": false}
  ]
}
```

Array `peq` pada response nyata berisi indeks `b=0..14`; contoh di atas hanya
menampilkan bentuk satu elemen. `sr` berasal dari status sample-rate firmware.
`vol_db` adalah mean level efektif kiri/kanan setelah gain master dan kanal
digabungkan. `mute` bernilai 1 bila master mute atau kedua kanal mute. `streaming`
menunjukkan alternate setting audio aktif, bukan bukti paket OUT tiba atau
audio terdengar; log legacy menggunakan `rx_delta` untuk memeriksa penerimaan.
Sesudah `load_preset`, firmware legacy membalas state lengkap.

## Perintah dan respons yang tercatat

Semua request dikirim sebagai satu JSON line. ACK sederhana adalah
`{"ok":true}`; error berbentuk `{"ok":false,"err":"..."}`.

### `set_peq`

`band` wajib dan harus berada pada indeks 0–14. `type`, `freq`, `gain`, `q`,
dan `en` opsional pada firmware; field yang tidak dikirim mempertahankan nilai
saat ini. Aplikasi lama mengirim semua field agar nilai target eksplisit.

```json
{"cmd":"set_peq","band":2,"type":0,"freq":120,"gain":3.5,"q":1.2,"en":true}
```

ACK: `{"ok":true}`.

### `set_preamp`

```json
{"cmd":"set_preamp","gain":-3.0}
```

ACK: `{"ok":true}`. Jika `gain` tidak numeric:
`{"ok":false,"err":"missing_gain"}`.

### `set_stage`

```json
{"cmd":"set_stage","en":true,"width":1.25,"crossfeed":0.30}
```

Field `en`, `width`, dan `crossfeed` opsional; field yang tidak dikirim
mempertahankan nilai lama. ACK: `{"ok":true}`.

### `list_presets`

```json
{"cmd":"list_presets"}
```

Response legacy memberi `active` dan daftar sepuluh slot, ID 0–9:

```json
{"ok":true,"active":0,"presets":[{"id":0,"name":"Flat"},{"id":1,"name":"Preset 1"}]}
```

Contoh hanya menyingkat daftar.

### `load_preset`

```json
{"cmd":"load_preset","id":1}
```

Berhasil: response dengan bentuk state lengkap seperti `get_state`. Error:
`invalid_preset_id` atau `nvs_load_failed`.

### `save_preset`

```json
{"cmd":"save_preset","id":1,"name":"Harman IEM"}
```

`name` opsional; tanpa nama, state DSP aktif disimpan. Response berhasil:
`{"ok":true}`. Error: `invalid_preset_id` atau `nvs_save_failed`. Implementasi
legacy menulis NVS flash (`nvs_set_blob` lalu `nvs_commit`); itu rincian
implementasi ESP, bukan pilihan backend RP2350.

### `get_screen`

```json
{"cmd":"get_screen"}
```

Response berisi `ok` dan `fb`, framebuffer 1024 byte yang dikodekan menjadi
2048 karakter hex:

```json
{"ok":true,"fb":"<2048 karakter hex>"}
```

Jika alokasi gagal, error `oom`.

### `key`

```json
{"cmd":"key","k":1}
```

ACK untuk nilai `k` numeric; jika tidak ada/numeric, error `missing_k`. Kode
UI legacy: 1=UP, 2=DOWN, 3=OK, 4=BACK.

### `flip`

```json
{"cmd":"flip","m":0}
```

ACK untuk nilai `m` numeric; jika tidak ada/numeric, error `missing_m`. Mode
OLED legacy: 0=A1/C8, 1=A0/C0, 2=A1/C0, 3=A0/C8.

### Error umum

- JSON malformed: `invalid_json`
- Field `cmd` tidak ada/tidak string: `missing_cmd`
- Perintah tidak dikenal: `unknown_cmd`
- Indeks PEQ/preset salah: `invalid_band` / `invalid_preset_id`

## Rentang aplikasi, validasi, dan clamp legacy

| Nilai | Rentang input aplikasi/dokumen | Yang benar-benar dicek/clamp firmware legacy |
|---|---:|---|
| Band index | Integer 0–14 | Memeriksa nilai numeric `valueint` 0–14; pecahan tidak ditolak eksplisit. Aplikasi seharusnya mengirim integer. |
| Filter type | 0=Peaking, 1=Low Shelf, 2=High Shelf, 3=Low Pass, 4=High Pass | Tidak ada validasi enum; cast ke `uint8_t`. Tipe tidak dikenal menghasilkan identitas di `calc_rbj_biquad`. |
| Frequency | 20–20.000 Hz | Tidak divalidasi CDC; biquad clamp `15..0.45×fs`. |
| Gain PEQ | −12..+12 dB | Tidak divalidasi CDC; biquad clamp −15..+15 dB. Untuk peaking/shelf, `abs(gain)<0.05 dB` menghasilkan identitas. |
| Q | 0,3..10 | Tidak divalidasi CDC; biquad clamp 0,2..15. |
| Preamp | −18..+6 dB | Setter DSP clamp −18..+6 dB. |
| Stage width | 0..1,6 | Runtime DSP clamp 0..1,6. |
| Stage crossfeed | 0..0,6 | Runtime DSP clamp 0..0,6. |
| Preset id | Integer 0..9 | `valueint` diperiksa terhadap sepuluh slot; aplikasi seharusnya mengirim integer. |

`calc_rbj_biquad` memulai dari koefisien identitas. Band disabled, `fs=0`,
atau tipe tidak dikenal membuat fungsi kembali tanpa membentuk filter baru.
Clamp membatasi nilai finite di luar rentang; `clampf` tidak men-sanitize
NaN. `set_peq` menyimpan angka input, ACK tidak menggemakan nilai yang
dinormalisasi, dan `get_state` mengembalikan preset target—bukan salinan
koefisien runtime setelah clamp.

Sumber rentang dan implementasi: [PROTOCOL legacy](legacy-esp32/PROTOCOL.md),
sumber lama bagian Rentang L148–165; kode
`main/dsp_engine.c` dan `main/cdc_protocol.c` pada ref lama
`9240558f211a155c56daa7fc0d1ed9b4d0aabc27`.

## Kekurangan API yang tercatat

- Tidak ada perintah batch untuk memperbarui semua band secara atomik.
- Tidak ada revision ID atau request ID; satu request dipasangkan ke response
  berikutnya.
- ACK `set_peq` tidak menggemakan nilai yang disimpan/diclamp; host perlu
  membaca ulang `get_state` bila perlu rekonsiliasi.
- `cdc_protocol.c` tidak memvalidasi rentang frekuensi, gain, Q, tipe enum,
  preamp, atau stage; hanya beberapa field wajib/indeks yang dicek.
- `list_presets` hanya memberi ID dan nama; `load_preset` memberi state lengkap.
- Volume host tidak diubah oleh command JSON; volume/mute dikendalikan melalui
  UAC2 Feature Unit.
- Dampak `save_preset` saat playback belum diukur pada sumber legacy.

## Rencana v2 — belum diimplementasikan

Butir berikut adalah daftar rencana, bukan perilaku protokol saat ini dan
bukan persetujuan untuk mengubah format CDC:

- revision ID (`rev`);
- command `get_status`;
- ACK yang menggemakan nilai yang benar-benar diterapkan;
- paritas profil agar klien dapat mengetahui profil/kemampuan perangkat;
- command batch `set_all`.

Sumber daftar kekurangan saat ini: [PROTOCOL legacy](legacy-esp32/PROTOCOL.md),
sumber lama L169–174 (`d11856e`). Semua butir v2 di atas **rencana, belum
diimplementasikan**.
