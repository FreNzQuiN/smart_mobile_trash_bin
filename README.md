# Smart Mobile Trash Bin — Firmware ESP32

Firmware untuk prototipe tempat sampah roda empat berbasis ESP32: kendali gerak dari dashboard Blynk, pengereman otomatis dengan HC-SR04, pencatatan masukan sampah dengan sensor IR, dan pemantauan kapasitas dengan load cell + HX711.

![susunan_board.png](susunan_board.png)

Berkas utama: `smart_mobile_trash_bin.ino` (satu berkas, siap dibuka di Arduino IDE).

Kredensial: `secrets.h`, dibuat dengan menyalin `secrets.example.h` (bagian 5.6). File itu tidak ikut ter-push karena sudah ada di `.gitignore`.

Gambar susunan board: `susunan_board.png` — tampak atas chassis dengan posisi tiap modul dan tabel koneksi bernomor. Sumbernya `susunan_board.html` bila perlu diubah (buka di browser, ubah teks, cetak ulang).

## 1. Kebutuhan perangkat lunak

| Kebutuhan | Versi / keterangan |
| --- | --- |
| Arduino IDE | 2.x |
| Board package ESP32 | `esp32` by Espressif. Kode mendukung core 2.x (`ledcSetup`) maupun 3.x (`ledcAttach`) secara otomatis |
| Library Blynk | *Blynk* by Volodymyr Shymanskyy, **versi ≥ 1.3.5** (wajib bila memakai board package 3.x) |
| Library HX711 | *HX711 Arduino Library* by Bogdan Necula, **versi ≥ 0.7.4** (dibutuhkan oleh `wait_ready_timeout`) |
| Akun Blynk | Blynk IoT (Blynk.Cloud), bukan Blynk Legacy |

Setelan Arduino IDE sebelum upload: Board **ESP32 Dev Module**, Upload Speed **921600**, Flash Size **4MB**, Partition Scheme **Default**, Port COM yang muncul saat board dicolok. Kalau board tidak muncul, pasang driver CH340 atau CP210x sesuai chip USB di board.

## 2. Peta pin

| Komponen | Pin modul | GPIO ESP32 | Catatan |
| --- | --- | --- | --- |
| L298N | ENA | 25 | PWM kecepatan motor kiri |
| L298N | IN1 | 26 | Arah motor kiri |
| L298N | IN2 | 27 | Arah motor kiri |
| L298N | IN3 | 14 | Arah motor kanan |
| L298N | IN4 | 13 | Arah motor kanan |
| L298N | ENB | 33 | PWM kecepatan motor kanan |
| HC-SR04 | TRIG | 5 | Output 3,3 V, aman. GPIO5 pin strapping, efeknya hanya satu pulsa TRIG liar saat boot (tidak berbahaya) |
| HC-SR04 | ECHO | 18 | **Wajib pembagi tegangan** 1 kΩ + 2 kΩ (keluaran ECHO 5 V) |
| Sensor IR FC-51 | OUT | 35 | Masukan saja (input-only). Beri daya **3,3 V** agar OUT tidak melebihi 3,6 V. Aktif LOW: LOW = ada objek |
| HX711 | DT / DOUT | 32 | Masukan digital |
| HX711 | SCK | 4 | Output digital |
| Buzzer | + | 19 | Buzzer aktif (bukan passive) |
| LED hijau | anoda | 21 | Resistor 220–330 Ω ke GND |
| LED kuning | anoda | 22 | Resistor 220–330 Ω ke GND |
| LED merah | anoda | 23 | Resistor 220–330 Ω ke GND |

Pin yang tidak dipakai: GPIO 34–39 hanya masukan (dipakai untuk sensor IR), GPIO 6–11 flash internal, GPIO 16–17 flash/PSRAM pada modul WROVER, GPIO 0/2/12/15 strapping yang memengaruhi mode boot dan tegangan flash sehingga dihindari untuk keluaran.

## 3. Rangkaian daya

1. Dua sel 18650 seri (7,4 V) masuk ke terminal daya L298N (+12 V dan GND).
2. Terminal 5 V L298N **tidak** dipakai untuk ESP32; gunakan buck mini 5 V dari 7,4 V ke pin `VIN`/`5V` ESP32 agar tidak brownout saat motor start.
3. Semua GND disatukan: baterai, L298N, buck, ESP32, HC-SR04, HX711, sensor IR.
4. HC-SR04 diberi 5 V (bukan 3,3 V) agar stabil; HX711 dan sensor IR FC-51 diberi 3,3 V agar level sinyalnya aman untuk ESP32.
5. Jumper ENA/ENB pada L298N dilepas supaya PWM dari ESP32 bekerja.
6. Opsional: pin RATE pada HX711 dihubungkan ke VCC untuk 80 sampel/detik (respons berat lebih cepat).

## 4. Jalur kabel, penomoran, dan cek muat

**Aturan jalur.**

1. Daya dan sinyal dipisah: jalur 7,4 V dan 5 V menyusuri satu sisi pelat, kabel sinyal di sisi lain. Jangan diikat jadi satu bundel.
2. Kabel motor dijauhkan dari kabel load cell. PWM motor menginduksi noise ke sinyal timbangan yang hanya beberapa milivolt; kalau harus bersilangan, potong tegak lurus, jangan sejajar.
3. Setiap ujung kabel diberi label nomor baris tabel ditambah nama pin, misalnya `1-TRIG`, `5-IN3`, `8-GND`. Pakai label kertas dilapisi selotip bening atau heatshrink, di kedua ujung.
4. Warna konsisten: merah 7,4 V, oranye 5 V, hitam GND, hijau atau kuning untuk sinyal.
5. Kabel diikat dengan cable tie ke pelat, tetapi sisakan loop lemas 3–5 cm di titik yang bergerak: roda, dan terutama wadah di atas load cell.

**Kabel load cell tidak boleh menahan wadah.** Setiap tarikan kabel ikut terbaca sebagai berat, sehingga bacaan bisa melenceng puluhan gram. Ikat kabel HX711 ke pelat, biarkan bagian menuju load cell menggantung lemas, dan jangan pernah mengikatnya bersama kabel motor.

**Perkiraan panjang kabel.**

| Koneksi | Panjang | Catatan |
| --- | --- | --- |
| HC-SR04 ke ESP32 | 30 cm | 3 kabel, ikut sisi depan |
| FC-51 ke ESP32 | 30 cm | dari mulut wadah, sisakan loop |
| HX711 ke ESP32 | 15 cm | jauhkan dari kabel motor |
| Load cell ke HX711 | 20 cm | jangan tegang, lihat catatan di atas |
| L298N ke ESP32 | 20 cm | 6 kabel, dibundel rapi |
| Buck ke ESP32 | 15 cm | |
| Baterai ke L298N | 20 cm | kabel 1 mm² karena arus motor |
| Baterai ke buck | 20 cm | 0,5 mm² cukup |
| Motor ke L298N | 15 cm tiap sisi | kabel 0,75 mm² |
| LED dan buzzer ke ESP32 | 25 cm | menuju dinding belakang |

**Cek muat.** Pelat chassis 4WD umumnya 20×15 cm = 300 cm². Modul yang benar-benar duduk di pelat: L298N 43×43 mm (18,5 cm²), ESP32 55×28 mm (15,4 cm²), HX711 34×21 mm (7,1 cm²), buck mini 22×17 mm (3,7 cm²), holder 2×18650 78×40 mm (31,2 cm²), dan load cell 75×13 mm (9,8 cm²). Total sekitar 86 cm² atau 29 % pelat. HC-SR04, FC-51, buzzer, dan LED tidak dihitung karena dipasang di tepi depan, mulut wadah, dan dinding belakang.

Sisanya sekitar 214 cm² untuk wadah, jadi dasar wadah maksimal sekitar 14×14 cm dan praktis 12–13 cm setelah diberi jarak antar modul. Kalau wadah yang diinginkan lebih besar, tambahkan dek kedua di atas komponen atau pakai chassis yang lebih besar — jangan memaksakan semuanya di satu pelat.

## 5. Persiapan Blynk

Yang dipakai adalah **Blynk IoT** di `blynk.cloud`, bukan Blynk Legacy. Sketch memakai token statis, jadi Blynk.Edgent dan provisioning Wi-Fi tidak diperlukan.

**5.1 Akun dan Developer Mode**

1. Daftar di `https://blynk.cloud` (email dan password), lalu konfirmasi email.
2. Klik foto profil di kanan atas, buka **My Profile**, aktifkan **Developer Mode**. Tanpa ini menu **Developer Zone** tidak muncul.

**5.2 Buat template**

1. **Developer Zone → My Templates → + New Template**.
2. Name: `Smart Mobile Trash Bin`. Hardware: **ESP32**. Connection Type: **WiFi**. Simpan.
3. Buka template tersebut, catat **Template ID** (format `TMPLxxxxxxx`) yang tampil di bagian atas halaman.

**5.3 Buat 12 datastream**

Buka template → tab **Datastreams** → **+ New Datastream → Virtual Pin**, lalu isi satu per satu sesuai tabel. Nama bebas, yang wajib sama adalah nomor Virtual Pin dan tipenya.

| Virtual Pin | Nama | Tipe | Min–Max | Widget di mobile |
| --- | --- | --- | --- | --- |
| V0 | Jarak | Integer | 0–200 | Value Display, satuan cm |
| V1 | Status | String | — | Label |
| V2 | Maju | Integer | 0–1 | Button mode PUSH |
| V3 | Mundur | Integer | 0–1 | Button mode PUSH |
| V4 | Belok Kiri | Integer | 0–1 | Button mode PUSH |
| V5 | Belok Kanan | Integer | 0–1 | Button mode PUSH |
| V6 | Berhenti | Integer | 0–1 | Button mode PUSH |
| V7 | Berat | Double | 0–5000 | Value Display, satuan gram |
| V8 | Kapasitas | Double | 0–100 | Gauge, satuan % |
| V9 | Jumlah Setoran | Integer | 0–10000 | Value Display |
| V10 | Status Sampah | String | — | Label |
| V11 | Status Kapasitas | String | — | Label |

Kalau tipe datastream tidak cocok dengan yang dikirim sketch, server membuang nilainya tanpa pesan error, jadi tampilan akan diam di nol.

**5.4 Buat event `bin_full`**

Template → tab **Events & Notifications** → **Edit Template** → **+ Create Event**.

1. Name: `Bin penuh`, Event code: `bin_full`, Type: **Warning**.
2. Aktifkan notifikasi push (dan email bila mau), simpan.
3. Saat ditanya apakah menerapkan ke perangkat aktif, pilih **Update active device**.

Kode event harus sama persis dengan yang ada di sketch, kalau tidak notifikasi tidak pernah terkirim.

**5.5 Buat device dan ambil Auth Token**

1. **Devices → + New Device**, pilih template `Smart Mobile Trash Bin`, beri nama misalnya `Bin-01`, simpan.
2. Setelah dibuat, Blynk menampilkan **Template ID** dan **Auth Token**. Keduanya bisa dilihat lagi kapan pun di **Devices → (nama device) → Developer Tools**.

**5.6 Isi sketch lalu upload**

Kredensial tidak ditulis di dalam sketch, melainkan di file `secrets.h` yang tidak ikut ter-push.

1. Di folder sketch, salin `secrets.example.h` menjadi `secrets.h` (Windows: `copy secrets.example.h secrets.h`).
2. Buka `secrets.h` dan isi `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`, `WIFI_SSID`, `WIFI_PASS`.
3. Sketch memanggil `#if __has_include("secrets.h")`, jadi tanpa file itu program tetap kompilasi memakai placeholder di dalam `.ino` — tetapi tidak akan pernah terhubung. `secrets.h` sudah terdaftar di `.gitignore`, sehingga token dan password tidak masuk repo.
4. Gunakan jaringan **2,4 GHz** — ESP32 tidak bisa terhubung ke Wi-Fi 5 GHz, jadi hotspot ponsel juga harus diatur ke 2,4 GHz.
5. Upload, buka Serial Monitor 115200. Sketch ini menyambung tanpa memblokir program, jadi tulisan `Menghubungkan ke Blynk...` boleh muncul beberapa kali sebelum perangkat online.

**5.7 Susun dashboard di aplikasi Blynk**

1. Pasang aplikasi **Blynk IoT**, login dengan akun yang sama, lalu aktifkan Developer Mode di aplikasi.
2. Pilih template `Smart Mobile Trash Bin` → **Mobile Dashboard** → **Edit**, lalu tambahkan widget sesuai kolom terakhir tabel di 5.3.
3. Untuk V2–V6 pilih widget **Button**, lalu di setelan widget ubah **Mode** menjadi **PUSH**. Mode ini penting: bin bergerak selama tombol ditahan dan berhenti saat dilepas. Tombol Berhenti (V6) menghentikan gerak tanpa menunggu tombol arah dilepas.
4. Kembali ke daftar device, tambahkan `Bin-01` ke dashboard aplikasi.

**5.8 Tanda berhasil**

Serial Monitor menampilkan `Menghubungkan ke Blynk...` lalu perangkat berstatus online di aplikasi, V0 menampilkan jarak, dan menekan Maju menggerakkan roda. Kalau perangkat tetap offline, periksa berurutan: token salah atau milik device lain, Wi-Fi 5 GHz, dan Template ID tidak cocok dengan template device.

## 6. Kalibrasi load cell

1. Ubah `const bool CALIBRATION_MODE = false;` menjadi `true`, upload, buka Serial Monitor 115200.
2. Letakkan bin dalam keadaan kosong, catat nilai `raw` yang stabil (contoh 812345).
3. Letakkan beban yang sudah diketahui, misalnya 500 gram, catat nilai `raw` baru (contoh 460123).
4. Hitung `CALIBRATION_FACTOR = (raw_beban − raw_kosong) / berat_gram` → `(460123 − 812345) / 500 = −704,4`.
5. Isi konstanta `CALIBRATION_FACTOR` dengan hasil tersebut, kembalikan `CALIBRATION_MODE` ke `false`, lalu upload ulang **dengan bin kosong** karena sketch melakukan tare otomatis saat boot.
6. Verifikasi dengan beban 100, 250, 500, 1000 gram dan bandingkan dengan timbangan referensi.

## 7. Logika yang diterapkan

**Keselamatan gerak (HC-SR04).** Satu pengukuran dilakukan setiap 60 ms, lalu nilai tengah dari tiga bacaan valid terakhir dipakai sebagai jarak (median filter), sehingga satu bacaan liar tidak menggeser keputusan rem. Jangkauan ukur efektif ±2 m (batas waktu gema 12 ms), jauh di atas kebutuhan rem 40 cm.

| Jarak efektif | Aksi |
| --- | --- |
| > 40 cm | LED hijau, motor kecepatan 100 %, status `Normal` |
| 28–40 cm | LED kuning, buzzer beep lambat, motor 50 %, status `Waspada` |
| < 28 cm | LED merah, motor direm aktif, buzzer beep cepat, status `Rintangan` |

Rem dipertahankan selama rintangan masih terdeteksi. Pada L298N, IN1 dan IN2 sama-sama HIGH membuat kedua keluaran berada pada potensial yang sama, sehingga motor tidak menarik arus walaupun ditahan lama; ini yang membuat bin tetap diam tanpa menguras baterai. Rem dilepas lagi setelah jarak melewati 33 cm (histeresis 5 cm) supaya bin tidak berkedip berhenti-jalan saat berhenti tepat di ambang. Perintah arah dari dashboard tetap tersimpan, sehingga bin melanjutkan perjalanan setelah rintangan hilang; tekan Berhenti untuk membatalkannya. Perintah **Mundur tetap dijalankan** walau rintangan terdeteksi, karena mundur adalah satu-satunya cara keluar dari posisi berhenti di depan rintangan.

Ambang rem sengaja dipasang di 28 cm, bukan 20 cm: dengan kecepatan 50 % di zona waspada, bin masih meluncur beberapa sentimeter setelah rem, sehingga jarak berhenti tercatat sekitar 23–26 cm — memenuhi target Tabel 3.7 ("berhenti sebelum 20 cm dari rintangan", 0 tabrakan). Tabel 3.3 menulis "< 20 cm", jadi nilai ini 8 cm lebih awal; ubah `DIST_BRAKE_CM` bila ingin persis mengikuti Tabel 3.3.

Jika gema ultrasonik tidak kembali selama 500 ms, jarak dianggap 200 cm dan riwayat bacaan dikosongkan, sehingga bin tidak terkunci berhenti karena sensor gagal baca dan bacaan baru sesudahnya tidak tercampur data lama. Ruang terbuka di atas 2 m memang tidak menghasilkan gema, jadi kondisi itu bukan kerusakan; V0 menampilkan 200 cm pada keadaan tersebut. Konsekuensinya, sensor yang mati total tidak bisa dibedakan dari ruang kosong dan tidak memicu alarm sendiri (lihat bagian 9).

**Deteksi masukan sampah (IR).** Perubahan status hanya diakui setelah sinyal bertahan 500 ms. Hitungan bertambah satu kali pada transisi "tidak ada objek → ada objek", sehingga objek yang diam di depan sensor tidak dihitung berulang. Status `Sampah masuk` bertahan 3 detik di dashboard.

**Kapasitas (load cell).** Berat dibaca setiap 120 ms dan dihaluskan dengan filter eksponensial (bobot 20 % per sampel). Nilai di bawah 5 gram dianggap nol.

| Berat isi | Status | Indikator |
| --- | --- | --- |
| 0–500 g | `Kosong` | LED hijau |
| 500–1000 g | `Terisi sebagian` | LED kuning |
| > 1000 g | `Hampir penuh` | LED merah, buzzer berkala, event `bin_full` |

Event `bin_full` hanya dikirim sekali setiap kali ambang terlewati; pengiriman berikutnya baru terjadi setelah berat turun di bawah 950 gram (histeresis 50 gram) agar tidak membanjiri kuota event Blynk (100 event per perangkat per hari).

**Prioritas indikator.** Rintangan > waspada jarak > bin penuh > terisi sebagian > normal. Saat bin bergerak dan ada rintangan dekat, warna LED mengikuti kondisi jarak.

**Komunikasi.** Dashboard diperbarui tiap 2 detik bila perangkat terhubung, sehingga latensi tampilan masih di bawah target 5 detik. Setiap `Blynk.virtualWrite` dihitung satu pesan oleh server, jadi tujuh nilai per 2 detik memakai sekitar 3,5 pesan/detik. Wi-Fi dan Blynk disambung ulang otomatis tiap 10 detik; percobaan sambung memblokir sketch sampai 5 detik, dan selama itu motor sudah direm lebih dulu serta seluruh perintah gerak diabaikan sampai koneksi kembali. Selama koneksi hidup, perintah terakhir yang diterima dipertahankan sampai tombol dilepas, sehingga aplikasi yang tertutup saat tombol masih ditahan tidak memicu rem otomatis; rem rintangan tetap menjadi pengaman terakhirnya.

## 8. Pemetaan ke rencana pengujian (Tabel 3.7)

| No | Pengujian | Bagian yang diuji | Cara membaca hasil |
| --- | --- | --- | --- |
| 1 | Akurasi HC-SR04 | `readUltrasonicCm()` + `medianDistance()` | Bandingkan V0 atau Serial dengan meteran pada 10/25/50/100 cm |
| 2 | Rem otomatis | `serviceDistance()` + `serviceMotion()` | Arahkan bin ke kardus 10 kali, catat jarak berhenti dan tabrakan |
| 3 | Deteksi masukan sampah | `serviceTrashInput()` | Masukkan objek 10 kali, cocokkan V9 dengan jumlah setoran |
| 4 | Akurasi load cell | `serviceWeight()` + kalibrasi | Bandingkan V7 dengan timbangan referensi |
| 5 | Notifikasi bin penuh | `serviceFullNotification()` | Catat waktu dari 1000 gram terlampaui sampai push masuk |
| 6 | Latensi dashboard | `serviceDashboard()` | Bandingkan perubahan nilai di lapangan dengan tampilan ponsel |
| 7 | Uji terpadu | seluruh sketch | Jalankan skenario lengkap tanpa hambatan fatal |

## 9. Batasan

- Nilai ambang jarak dan berat adalah nilai usulan pada laporan; ubah pada blok konstanta di bagian atas sketch setelah kalibrasi.
- Beban di atas 1000 gram ditampilkan sebagai 100 % kapasitas, karena 1000 gram dipakai sebagai titik penuh.
- Sketch mengasumsikan area datar dan beban motor L298N sesuai kapasitas driver (2 A per kanal); jangan memberi beban tanjakan berat.
- Tare otomatis saat boot berarti bin harus kosong ketika dinyalakan, atau berat awal akan terbaca sebagai nol.
- Kuota akun Blynk gratis: 100.000 pesan perangkat per bulan, dan setiap `virtualWrite` dihitung satu pesan. Dengan tujuh nilai per 2 detik, kuota itu habis setelah sekitar 8 jam pemakaian per bulan; untuk demo dan pengujian singkat tidak menjadi masalah, tetapi untuk pemakaian harian perlu memperbesar `DASHBOARD_INTERVAL_MS` (misalnya 5000, masih di batas latensi 5 detik) atau memakai paket berbayar.
- Sensor IR FC-51 harus diberi 3,3 V atau memakai pembagi tegangan pada OUT; memberi 5 V pada FC-51 membuat GPIO35 menerima sekitar 5 V yang melebihi batas aman ESP32 (3,6 V).
- Kerusakan sensor ultrasonik tidak terdeteksi otomatis: kabel ECHO yang lepas terbaca sama dengan ruang kosong, sehingga pengereman otomatis berhenti bekerja tanpa alarm. Periksa V0 di dashboard sebelum demo — nilai yang tetap 200 cm padahal ada objek di depan berarti sensor bermasalah.
