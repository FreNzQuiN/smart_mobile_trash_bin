# Smart Mobile Trash Bin — Firmware ESP32

Firmware untuk prototipe tempat sampah roda empat berbasis ESP32: kendali gerak dari dashboard Blynk, pengereman otomatis dengan HC-SR04, pencatatan masukan sampah dengan sensor IR, dan pemantauan kapasitas dengan load cell + HX711.

![susunan_board.png](susunan_board.png)

Berkas utama: `smart_mobile_trash_bin.ino` (satu berkas, siap dibuka di Arduino IDE).

Kredensial: `secrets.h` di folder sketch, sudah disertakan dan tinggal diisi (bagian 5.6); `secrets.example.h` adalah templatnya. File itu tidak ikut ter-push karena sudah ada di `.gitignore`. Token di paket ini sudah pernah beredar bersama berkas sketch, jadi **regenerate token** sebelum dipakai atau diserahkan (bagian 5.5).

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

Kalau upload gagal di 921600 (umum pada board ber-chip CH340), turunkan ke **460800**. Paket ini dikompilasi pada board package **2.0.17** (753.989 byte flash, 45.192 byte RAM); jalur 3.x memakai `ledcAttach` dan membutuhkan Blynk ≥ 1.3.5.

## 2. Peta pin

| Komponen | Pin modul | GPIO ESP32 | Catatan |
| --- | --- | --- | --- |
| L298N | ENA | 25 | PWM kecepatan motor kanan |
| L298N | IN1 | 26 | Arah motor kanan |
| L298N | IN2 | 27 | Arah motor kanan |
| L298N | IN3 | 14 | Arah motor kiri |
| L298N | IN4 | 13 | Arah motor kiri |
| L298N | ENB | 33 | PWM kecepatan motor kiri |
| HC-SR04 | TRIG | 5 | Output 3,3 V, aman. GPIO5 pin strapping; efeknya hanya satu pulsa TRIG liar saat boot (tidak berbahaya) |
| HC-SR04 | ECHO | 18 | **Wajib pembagi tegangan** 1 kΩ + 2 kΩ (keluaran ECHO 5 V). Kalau tidak mau bergantung pada resistor yang bisa lepas, pakai **HC-SR04P / RCWL-1601** yang bekerja di 3,3 V sehingga pembagi tidak diperlukan |
| Sensor IR KY-032 | OUT | 35 | Input-only tanpa pull-up internal. Digital **aktif-LOW**: LOW = ada objek. Beri daya **3,3 V** agar OUT tidak melebihi 3,6 V |
| Sensor IR KY-032 | EN | — | **Jumper EN tetap terpasang**; jangan disambung ke GPIO — penerima 38 kHz bisa jenuh bila EN terus HIGH |
| HX711 | DT / DOUT | 32 | Masukan digital |
| HX711 | SCK | 4 | Output digital |
| Buzzer | + | 19 | Buzzer aktif (bukan passive) |
| LED hijau | anoda | 21 | Resistor 220–330 Ω ke GND |
| LED kuning | anoda | 22 | Resistor 220–330 Ω ke GND |
| LED merah | anoda | 23 | Resistor 220–330 Ω ke GND |

Pin yang tidak dipakai: GPIO 34–39 hanya masukan (hanya 35 yang dipakai), GPIO 6–11 flash internal, GPIO 16–17 flash/PSRAM pada modul WROVER, GPIO 0/2/12/15 strapping yang memengaruhi mode boot dan tegangan flash sehingga dihindari untuk keluaran.

GPIO 4 dan GPIO 5 juga pin strapping, dan keduanya justru terpakai (SCK HX711 dan TRIG). Efeknya hanya beberapa clock/pulsa liar saat boot dan tidak berbahaya, tetapi jangan memasang pull-down kuat di kedua pin itu.

## 3. Rangkaian daya

1. Dua sel 18650 seri (7,4 V) masuk ke terminal daya L298N (+12 V dan GND), lewat **saklar** dan **sekring 5 A**. Pakai sel protected atau BMS 2S; sel tanpa proteksi bisa over-discharge atau memanas saat terjadi hubung singkat.
2. Terminal 5 V L298N **tidak** dipakai untuk ESP32; gunakan buck mini 5 V dari 7,4 V ke pin `VIN`/`5V` ESP32 agar tidak brownout saat motor start.
3. **Setel keluaran buck ke 5,0 V dengan multimeter sebelum menyambung VIN.** Banyak modul buck dikirim pada tegangan acak; 12 V ke VIN merusak board seketika.
4. **Jangan menyambung USB dan baterai bersamaan.** Dua sumber 5 V bertemu di VIN dan mengacaukan rangkaian auto-reset. Upload selalu dengan daya baterai mati.
5. Semua GND disatukan di satu titik: negatif baterai ke terminal GND L298N. Buck dan ESP32 mengambil GND dari titik itu, bukan dari rail breadboard yang dilewati arus motor.
6. Tambahkan kapasitor elektrolit 470–1000 µF pada jalur 5 V dekat ESP32 dan 100 nF di VIN; ini yang menahan brownout saat motor start dan saat Wi-Fi memancar.
7. HC-SR04 diberi 5 V (bukan 3,3 V) agar stabil; HX711 dan sensor IR KY-032 diberi 3,3 V agar level sinyalnya aman untuk ESP32.
8. Jumper **ENA/ENB** (dua jumper 2-pin) dilepas supaya PWM dari ESP32 bekerja. Jumper **5V-EN** (3-pin, di dekat terminal daya) **tetap terpasang**; kalau dilepas, logika L298N tidak mendapat daya.
9. Pasang resistor **10 kΩ dari ENA dan ENB ke GND**, dan sebaiknya juga dari IN1–IN4 ke GND. Tanpa ini, saat ESP32 reset atau boot GPIO14 (IN3) ber-pull-up internal sementara IN4 melayang, sehingga roda kiri bisa menyentak.
10. Opsional: pin RATE pada HX711 dihubungkan ke VCC untuk 80 sampel/detik (respons berat lebih cepat).

## 3.1. Merakit tanpa solder

Breadboard dan kabel dupont cukup untuk sinyal, tetapi tidak untuk daya motor dan tidak untuk load cell.

| Bagian | Dupont cukup? | Cara yang aman |
| --- | --- | --- |
| ESP32, HC-SR04, KY-032, pin logika L298N | Ya | Dupont female, lalu kunci dengan lem tembak atau cable tie |
| Daya baterai, motor, buck | Tidak | Terminal sekrup L298N / buck, kabel 0,75–1 mm² |
| HX711 (VCC, DT, SCK, GND) | Tidak | Header male yang disisipkan lalu dilem tembak, atau HX711 versi terminal sekrup |
| Load cell (4 kabel) | Tidak | 4 buah Wago 221-412, terminal sekrup 4-pin, atau solder |
| LED | Tidak | Modul LED 5 mm berkaki dupont, atau breadboard + resistor 220–330 Ω |
| Pembagi ECHO | Tidak | Modul pembagi, atau ganti ke HC-SR04P 3,3 V |

- Arus motor tidak boleh lewat breadboard atau dupont: kontak breadboard sekitar 1 A, sedangkan arus start 2–3 A per kanal. Baterai dan motor hanya ke terminal sekrup.
- Pin 3V3 di DevKit v1 hanya satu dan GND dua. Pasang rail 3,3 V dan rail GND di breadboard; jangan menumpuk dua dupont pada satu pin.
- Kunci setiap konektor yang menggantung. Chassis 4WD bergetar, dan dupont yang longgar adalah penyebab error paling sering pada rakitan tanpa solder.
- Pull-up 10 kΩ dari OUT KY-032 ke 3,3 V bersifat **opsional**. Modul ini umumnya sudah punya pull-up sendiri; tambahan ini hanya pengaman agar GPIO35 tidak melayang bila kabel OUT lepas. Aman dipasang walau modul sudah punya pull-up (nilainya paralel menjadi ~5 kΩ). Cara cek: dengan modul berdaya 3,3 V dan tanpa objek, ukur OUT terhadap GND — tegangan stabil ~3,3 V berarti jalur sudah ditarik HIGH.

## 4. Jalur kabel, penomoran, dan cek muat

**Aturan jalur.**

1. Daya dan sinyal dipisah: jalur 7,4 V dan 5 V menyusuri satu sisi pelat, kabel sinyal di sisi lain. Jangan diikat jadi satu bundel.
2. Kabel motor dijauhkan dari kabel load cell. PWM motor menginduksi noise ke sinyal timbangan yang hanya beberapa milivolt; kalau harus bersilangan, potong tegak lurus, jangan sejajar.
3. Setiap ujung kabel diberi label nomor baris tabel ditambah nama pin, misalnya `1-TRIG`, `5-IN3`, `8-GND`. Pakai label kertas dilapisi selotip bening atau heatshrink, di kedua ujung.
4. Warna konsisten: merah 7,4 V, oranye 5 V, hitam GND, hijau atau kuning untuk sinyal.
5. Kabel diikat dengan cable tie ke pelat, tetapi sisakan loop lemas 3–5 cm di titik yang bergerak: roda, dan terutama wadah di atas load cell.

**Kabel load cell tidak boleh menahan wadah.** Setiap tarikan kabel ikut terbaca sebagai berat, sehingga bacaan bisa melenceng puluhan gram. Ikat kabel HX711 ke pelat, biarkan bagian menuju load cell menggantung lemas, dan jangan pernah mengikatnya bersama kabel motor.

**Dudukan load cell.** Bar 75 mm bekerja sebagai cantilever: ujung tetap dibaut ke pelat atau bracket, ujung bebas menopang platform wadah, dan arah panah pada badan sel menunjukkan arah beban. Wadah hanya boleh menyentuh platform — kalau menempel dinding, kabel, atau badan ESP32, sebagian berat lolos dan bacaan melenceng. Beban juga harus berada di atas ujung bebas: wadah 12×12 cm yang digeser 2 cm saja sudah mengubah bacaan. Kalau wadah lebih besar atau beban tidak simetris, pakai empat sel + summing board, bukan satu bar.

**Perkiraan panjang kabel.**

| Koneksi | Panjang | Catatan |
| --- | --- | --- |
| HC-SR04 ke ESP32 | 30 cm | 3 kabel, ikut sisi depan |
| KY-032 ke ESP32 | 30 cm | dari mulut wadah, sisakan loop |
| HX711 ke ESP32 | 15 cm | jauhkan dari kabel motor |
| Load cell ke HX711 | 20 cm | jangan tegang, lihat catatan di atas |
| L298N ke ESP32 | 20 cm | 6 kabel, dibundel rapi |
| Buck ke ESP32 | 15 cm | |
| Baterai ke L298N | 20 cm | kabel 1 mm² karena arus motor |
| Baterai ke buck | 20 cm | 0,5 mm² cukup |
| Motor ke L298N | 15 cm tiap sisi | kabel 0,75 mm² |
| LED dan buzzer ke ESP32 | 25 cm | menuju dinding belakang |

**Cek muat.** Pelat chassis 4WD umumnya 20×15 cm = 300 cm². Modul yang benar-benar duduk di pelat: L298N 43×43 mm (18,5 cm²), ESP32 55×28 mm (15,4 cm²), HX711 34×21 mm (7,1 cm²), buck mini 22×17 mm (3,7 cm²), holder 2×18650 78×40 mm (31,2 cm²), dan load cell 75×13 mm (9,8 cm²). Total sekitar 86 cm² atau 29 % pelat. HC-SR04, KY-032, buzzer, dan LED tidak dihitung karena dipasang di tepi depan, mulut wadah, dan dinding belakang.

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
| V0 | Jarak | Integer | 0–500 | Value Display, satuan cm |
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

Kalau tipe datastream tidak cocok dengan yang dikirim sketch, server membuang nilainya tanpa pesan error, jadi tampilan akan diam di nol. Kalau device sudah dibuat dengan V0 0–200, ubah batas atasnya ke **500**; nilai di atas batas dibuang server.

**5.4 Buat event `bin_full`**

Template → tab **Events & Notifications** → **Edit Template** → **+ Create Event**.

1. Name: `Bin penuh`, Event code: `bin_full`, Type: **Warning**.
2. Aktifkan notifikasi push (dan email bila mau), simpan.
3. Saat ditanya apakah menerapkan ke perangkat aktif, pilih **Update active device**.

Kode event harus sama persis dengan yang ada di sketch, kalau tidak notifikasi tidak pernah terkirim.

**5.5 Buat device dan ambil Auth Token**

1. **Devices → + New Device**, pilih template `Smart Mobile Trash Bin`, beri nama misalnya `Bin-01`, simpan.
2. Setelah dibuat, Blynk menampilkan **Template ID** dan **Auth Token**. Keduanya bisa dilihat lagi kapan pun di **Devices → (nama device) → Developer Tools**.
3. Token yang ada di paket ini sudah pernah beredar bersama berkas sketch. Buka **Developer Tools → Regenerate Token**, lalu isi `secrets.h` dengan token baru. Placeholder di `.ino` sengaja dikosongkan.

**5.6 Isi sketch lalu upload**

Kredensial tidak ditulis di dalam sketch, melainkan di file `secrets.h` yang tidak ikut ter-push.

1. Buka `secrets.h` di **folder sketch** (satu folder dengan `smart_mobile_trash_bin.ino`). Kalau file itu belum ada — misalnya pada paket yang dibagikan tanpa kredensial — salin `secrets.example.h` menjadi `secrets.h` di folder yang sama. `#include "secrets.h"` hanya menemukan file di folder itu; file di folder induk tidak terbaca.
2. Isi `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`, `WIFI_SSID`, `WIFI_PASS`.
3. Sketch memanggil `#if __has_include("secrets.h")`, jadi tanpa file itu program tetap kompilasi memakai placeholder di dalam `.ino` — tetapi tidak akan pernah terhubung. `secrets.h` sudah terdaftar di `.gitignore`, sehingga token dan password tidak masuk repo. Sebelum paket dibagikan, hapus `secrets.h` dan sisakan `secrets.example.h`; penerima menyalinnya menjadi `secrets.h` lalu mengisi token miliknya sendiri.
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

**Sebelum kalibrasi.** Load cell harus sudah terpasang seperti bagian 4, wadah kosong, dan tidak ada yang menempel selain platform. Warna kabel load cell berbeda antar pabrikan; kalau `raw` sama sekali tidak berubah saat beban dinaikkan, tukar A+ dan A−. Kalau `raw` **bertambah** saat beban dinaikkan, faktor kalibrasi menjadi positif. Firmware mengabaikan bacaan di luar 0–5000 g, jadi sel yang kabelnya lepas tidak akan memicu "Hampir penuh" palsu.

## 7. Logika yang diterapkan

**Keselamatan gerak (HC-SR04).** Satu pengukuran dilakukan setiap 60 ms, lalu nilai tengah dari tiga bacaan valid terakhir dipakai sebagai jarak (median filter), sehingga satu bacaan liar tidak menggeser keputusan rem. Jangkauan ukur efektif sampai ±4 m (batas waktu gema 30 ms ≈ 5 m, jadi seluruh jangkauan sensor tercakup), jauh di atas kebutuhan rem 40 cm.

| Jarak efektif | Aksi |
| --- | --- |
| > 40 cm | LED hijau, motor kecepatan 100 %, status `Normal` |
| 28–40 cm | LED kuning, buzzer beep lambat, motor 50 %, status `Waspada` |
| < 28 cm | LED merah, motor direm aktif, buzzer beep cepat, status `Rintangan` |

Rem dipertahankan selama rintangan masih terdeteksi. Pada L298N, IN1 dan IN2 sama-sama HIGH membuat kedua keluaran berada pada potensial yang sama, sehingga motor tidak menarik arus walaupun ditahan lama; ini yang membuat bin tetap diam tanpa menguras baterai. Rem dilepas lagi setelah jarak melewati 33 cm (histeresis 5 cm) supaya bin tidak berkedip berhenti-jalan saat berhenti tepat di ambang. Perintah arah dari dashboard tetap tersimpan, sehingga bin melanjutkan perjalanan setelah rintangan hilang; tekan Berhenti untuk membatalkannya. Perintah **Mundur tetap dijalankan** walau rintangan terdeteksi, karena mundur adalah satu-satunya cara keluar dari posisi berhenti di depan rintangan. Perintah Berhenti (V6) dan lepasnya tombol arah menurunkan duty lebih dulu (**800 ms**) lalu mengerem aktif, sehingga bin tidak menggelinding di lantai miring dan roda tidak menerima hentakan penuh.

Ambang rem sengaja dipasang di 28 cm, bukan 20 cm: dengan kecepatan 50 % di zona waspada, bin masih meluncur beberapa sentimeter setelah rem, sehingga jarak berhenti tercatat sekitar 23–26 cm — memenuhi target Tabel 3.7 ("berhenti sebelum 20 cm dari rintangan", 0 tabrakan). Tabel 3.3 menulis "< 20 cm", jadi nilai ini 8 cm lebih awal; ubah `DIST_BRAKE_CM` bila ingin persis mengikuti Tabel 3.3.

**Jarak tidak diketahui.** Gema yang tidak kembali dalam 500 ms tidak lagi dianggap "200 cm aman". Firmware menandai jarak sebagai tidak diketahui, mengosongkan riwayat bacaan, dan **menolak maju serta belok** sampai ada tiga bacaan valid berturut-turut; perintah **Mundur tetap dijalankan** karena sensor depan tidak punya kewenangan atas arah belakang. Selama 5 detik pertama setelah nyala keadaan ini belum dianggap gangguan; sesudah itu ketiga LED berkedip, V1 menampilkan `Cek kabel ECHO/TRIG`, dan V0 menampilkan 500. Aturan ini menangkap kabel ECHO yang lepas saat boot maupun saat berjalan. Konsekuensinya bin berhenti bila benar-benar tidak ada permukaan di depan dalam ±4 m — itu batas fisik sensor, bukan kerusakan.

**Deteksi masukan sampah (IR).** Perubahan status hanya diakui setelah sinyal bertahan 500 ms. Hitungan bertambah satu kali pada transisi "tidak ada objek → ada objek", sehingga objek yang diam di depan sensor tidak dihitung berulang. Status `Sampah masuk` bertahan 6,5 detik — lebih panjang dari interval dashboard 5 detik supaya status itu selalu sempat dikirim satu kali. Modul KY-032 memakai IR termodulasi 38 kHz dan punya dua trimmer; atur **trimmer jarak** sampai LED modul menyala hanya saat tangan berada 3–5 cm di depan mata sensor. Jangkauan bawaan 2–40 cm terlalu jauh untuk mulut wadah, dan jangan mengarahkan sensor ke dinding atau lantai.

**Kapasitas (load cell).** Berat dibaca setiap 120 ms dan dihaluskan dengan filter eksponensial (bobot 20 % per sampel). Nilai di bawah 5 gram dianggap nol.

| Berat isi | Status | Indikator |
| --- | --- | --- |
| 0–500 g | `Kosong` | LED hijau |
| 500–1000 g | `Terisi sebagian` | LED kuning |
| > 1000 g | `Hampir penuh` | LED merah, buzzer berkala, event `bin_full` |

Event `bin_full` hanya dikirim sekali setiap kali ambang terlewati; pengiriman berikutnya baru terjadi setelah berat turun di bawah 950 gram (histeresis 50 gram) agar tidak membanjiri kuota event Blynk (100 event per perangkat per hari).

**Prioritas indikator.** Jarak tidak diketahui > rintangan > waspada jarak > bin penuh > terisi sebagian > normal. Saat bin bergerak dan ada rintangan dekat, warna LED mengikuti kondisi jarak.

**Komunikasi.** Dashboard diperbarui tiap 5 detik bila perangkat terhubung, sehingga latensi rata-rata 2,5 detik dan maksimal 5 detik — masih di batas target 5 detik. Setiap `Blynk.virtualWrite` dihitung satu pesan oleh server, jadi tujuh nilai per 5 detik memakai sekitar 1,4 pesan/detik. Wi-Fi dan Blynk disambung ulang otomatis tiap 10 detik; percobaan sambung memblokir sketch sampai 5 detik, dan selama itu motor sudah direm lebih dulu serta seluruh perintah gerak diabaikan sampai koneksi kembali. Selama koneksi hidup, perintah terakhir yang diterima dipertahankan sampai tombol dilepas, sehingga aplikasi yang tertutup saat tombol masih ditahan tidak memicu rem otomatis; rem rintangan tetap menjadi pengaman terakhirnya. Serial Monitor menampilkan baris `[status]` tiap 5 detik (jarak, berat, perintah, kecepatan, RSSI, status Blynk, heap bebas) serta `REM @` / `LEPAS REM @` setiap kali keadaan rem berubah.

## 8. Pemetaan ke rencana pengujian (Tabel 3.7)

Sebelum tabel ini, jalankan **uji boot**: nyalakan bin dengan objek 30 cm di depan sensor. Ketiga LED harus berhenti berkedip setelah tiga bacaan valid, dan tombol Maju baru menggerakkan roda sesudahnya. Cabut kabel ECHO lalu nyalakan ulang untuk memastikan maju dan belok benar-benar ditolak.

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
- Kuota akun Blynk gratis: 100.000 pesan perangkat per bulan, dan setiap `virtualWrite` dihitung satu pesan. Dengan tujuh nilai per 5 detik (1,4 pesan/detik = 5.040 per jam), kuota habis setelah sekitar **19 jam 50 menit** pemakaian terus-menerus per bulan — untuk demo singkat tidak menjadi masalah. Dengan interval 2 detik angkanya 3,5 pesan/detik dan habis dalam ~8 jam; interval dapat diubah lewat `DASHBOARD_INTERVAL_MS`, dengan batas latensi 5 detik.
- Sensor IR KY-032 harus diberi 3,3 V; memberi 5 V membuat OUT mendekati 5 V dan melebihi batas aman GPIO35 (3,6 V). Jumper EN dibiarkan terpasang.
- Jarak depan yang tidak diketahui menahan maju dan belok, tetapi firmware tetap tidak bisa membedakan sensor mati dari ruang kosong di luar jangkauan sensor (±4 m). Di ruang sebesar itu bin berhenti sampai ada permukaan yang memantulkan gema; V0 menampilkan 500 pada keadaan ini.
- Rem L298N hanya bertahan selama board mendapat daya. Untuk parkir di tanjakan, matikan daya setelah bin diam atau ganjal rodanya.
- Rangkaian daya tanpa sekring atau BMS hanya layak untuk demo di atas meja. Untuk pemakaian nyata tambahkan sekring 5 A, sel protected, dan saklar (bagian 3).
- Breadboard tidak dirancang untuk arus motor. Kalau arus motor lewat breadboard, kontak memanas dan tegangan turun; sambungkan baterai dan motor langsung ke terminal sekrup.
- Dudukan load cell yang salah (wadah menempel dinding, beban di luar ujung bebas) memberi bacaan yang tampak wajar tetapi salah. Kalibrasi ulang setiap kali dudukan berubah.
