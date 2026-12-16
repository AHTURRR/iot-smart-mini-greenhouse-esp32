# REKAP DATA & BUKTI — SMART GREENHOUSE (KELOMPOK 2 – INF2541)

Dokumen ini disusun sebagai rekap terpisah seluruh data, temuan kode, referensi harga pasar Indonesia, identifikasi bukti visual, dan status pengujian untuk melengkapi bagian-bagian kosong pada laporan **"Pemantauan Iklim Mikro dan Kendali Penyiraman Tanaman Pot Berbasis ESP32 dan Dasbor Web Lokal"**.

> **Kepatuhan Instruksi Kerja:** Tidak ada berkas laporan akhir (`.docx` maupun `DRAFT_LAPORAN_UAS.md`), kode firmware, dasbor, API, atau konfigurasi alat yang diubah. Seluruh angka berasal dari berkas aktual ruang kerja dan sumber publik yang diverifikasi langsung, dengan pemisahan tegas antara **perilaku terprogram di kode**, **hasil simulasi/rancangan**, dan **hasil uji perangkat fisik**.

---

## 0. Ringkasan Audit Ruang Kerja & Perbedaan Versi Dokumen vs Kode Aktual

1. **Berkas Laporan Target (`INF2541`) Tidak Ditemukan di Folder Lokal:**
   - Pencarian pada folder proyek (`Project_IoT_2/`), `Downloads`, `Documents`, `Desktop`, dan `OneDrive` (termasuk isi file `.docx`) menghasilkan **0 berkas** yang memuat kode mata kuliah `INF2541`, judul persis *"Pemantauan Iklim Mikro dan Kendali Penyiraman Tanaman Pot..."*, maupun `Tabel 3.1`–`Tabel 4.6`.
   - Berkas dokumentasi yang tersedia di ruang kerja adalah:
     - `docs/Laporan_Project_Akhir_IoT_Smart_Greenhouse_Final.docx` & `docs/DRAFT_LAPORAN_UAS.md` (draft laporan versi `v1.0`/`v2.0`)
     - `C:\Users\Advan Workplus\Downloads\Laporan_Project_Akhir_IoT_Smart_Greenhouse.docx` (versi awal `v1.0`)
     - `docs/PROPOSAL_IMPLEMENTASI_LAPANGAN.md` & `docs/Proposal_Prototipe_Awal_Smart_Greenhouse_Final.docx`
     - `PRD.md` (`v3.1`), `docs/PRD_SMART_GREENHOUSE.md`, `docs/PANDUAN_BOARD_DAN_PINOUT.md`, `docs/PANDUAN_PRESENTASI_UAS.md`
2. **Perbedaan Penting antara Acuan Prompt (`v2.0`) dan Kode ESP32 Terakhir (`fc1a368` + revisi lokal `17 Des 2026`):**
   - **Servo & Tombol Biru (`Button4`):** Pada commit `v2.0` (`2901fe7`), `ENABLE_SERVO = false` dan `Button4` (`GPIO 12`) hanya men-toggle `LED4` Biru (`GPIO 27`). Namun pada firmware terbaru di ruang kerja (`firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino`), **`ENABLE_SERVO = true`** dan `Button4` mengendalikan **Servo SG90 (`GPIO 23`, `165° ↔ 45°`) sekaligus `LED4` Biru**.
   - **Ambang Kelembapan Tanah & Siklus Siram:** Acuan prompt `UF-03`/`UF-05`/`Tabel 4.6` memakai batas **`< 40%` / `>= 40%`** (`2901fe7`), sedangkan firmware ruang kerja saat ini memakai profil **`CABAI`** (`minSoil = 30%`, `stopSoil = 45%`), dan pada board aktif terpantau profil **`SUKULEN`** (`Eff: 20–35%` tersimpan di NVS), dengan siklus **`Pulse & Soak` terbaru `1 detik ON / 10 detik jeda resap`** (`PULSE_ON_MS = 1000UL`, `PULSE_SOAK_MS = 10000UL`).
   - **Interval Pembaruan Dasbor:** Target laporan/prompt dan interval log `Serial` memakai **`2 detik`**, sedangkan kode dasbor aktual (`web-dashboard/app.js` baris 4) melakukan polling `/api/status` setiap **`POLL_INTERVAL_MS = 1000 ms` (`1 detik`)**, dengan akuisisi cepat ESP32 **`250 ms`** dan `DHT11` **`2000 ms`**.
3. **Status Perangkat Fisik Saat Penangkapan Data (`17 Desember 2026, 02:19–02:35 WIB`):**
   - **Serial `COM13` (`115200 baud`) TERHUBUNG & AKTIF:**
     - **Sesi 1 (`02:19:24–02:19:38`):** Merekam **8 baris `[SENSOR]` beruntun** dalam kondisi diam (`Mode: MANUAL`, **Suhu `28,5 °C`**, **RH `75,0 %`**, **VPD `0,97 kPa`**, **Cahaya `56–57 %`**, **Air `51 %`**, **Tanah `0 %` / `Raw 3147–3152`**).
     - **Sesi 2 (`02:32:46–02:35:46`):** Merekam mode **`AUTO`** aktif (`Air 0%–93%`, `Cahaya 55–89%`, `Suhu 28,5–29,3 °C`, `RH 71,0–77,0%`, `Tanah 0%` / `Raw 3101–3185`), memverifikasi proteksi air `< 15%` (`Air 0%/8% -> Pump:OFF`, `Air 78% -> Pump:ON`) dan siklus pulse `1s ON / 10s OFF` (`02:33:52.436 ON -> 02:33:54.436 OFF`).
   - **Wi-Fi STA & Cloud Vercel:** Log Serial ESP32 menampilkan `[WIFI-EVT] Hotspot terputus! Reason=201 (201=SSID tdk ketemu)` (router lokal `YUYUN YUNIARTI` berjalan di pita `5 GHz`), dan `GET https://iot-smart-mini-greenhouse-esp32.vercel.app/api/status` mengembalikan `"connected": false`, `"cloudOnline": false`, `"hasData": false`.
   - **Keterbatasan Sesi:** PC tetap terhubung ke internet `5 GHz` sehingga tidak berpindah ke AP `SmartGreenhouse-ESP32` (`192.168.4.1`). Oleh karena itu **Tabel 4.4**, sisi **Serial `UF-07`**, serta proteksi air & pulse `AUTO` pada **`UF-03`** sudah terisi data nyata `COM13`, sementara `UF-01`, `UF-02`, `UF-04`–`UF-06`, `UF-08`, sisi grafik browser `UF-07`, `Tabel 4.5`–`4.6`, serta tangkapan layar UI (`4.2`–`4.6`) tetap bertanda jujur **`Belum diuji`** / **`Bukti belum lengkap`**.

---

## 1. Kontribusi Anggota & Observasi Awal (Bab I & Gambar 1.1)

### 1.1 Tabel Kontribusi Anggota (Target: 5 Anggota, Total 100%)
* **Temuan di Ruang Kerja:** **Bukti belum tersedia** untuk kelima anggota maupun pembagian persentase kontribusi yang disepakati.
  * `docs/Laporan_Project_Akhir_IoT_Smart_Greenhouse_Final.docx` (tabel pada paragraf `P5`) hanya memuat **3 baris placeholder kosong**: `[Isi Nama Anggota 1–3]`, `[Isi NIM 1–3]`, dengan peran contoh `[Ketua / Firmware & Hardware]`, `[Web Dashboard & Pengujian]`, `[Dokumentasi & Laporan]`.
  * `docs/PANDUAN_PRESENTASI_UAS.md` (baris 10–14) hanya mencantumkan **3 peran contoh demo presentasi** (*Anggota 1 — Presenter Arsitektur & Firmware*, *Anggota 2 — Operator Web Dashboard & Jaringan*, *Anggota 3 — Moderator & Dokumentasi Hasil Uji*).
  * `C:\Users\Advan Workplus\Downloads\Lembar_Pengesahan IoT Fix.pdf` memuat 3 nama mahasiswa (`Riska Yuliyanti`, `Abdul Muhis`, `Ahmad Turmudi`), namun berkas tersebut untuk proposal lain berjudul *"GLAGORA: Smart Biomass Management..."*, **bukan** daftar 5 anggota kelompok proyek Smart Greenhouse `INF2541`.
* **Tabel Siap Isi (Perlu Konfirmasi & Pengisian Kelompok):**

| No | Nama Mahasiswa | NIM | Pekerjaan Nyata yang Dilakukan | Porsi (%) | Status Data |
| :-: | :--- | :--- | :--- | :-: | :--- |
| 1 | *[Isi Nama Anggota 1]* | *[Isi NIM 1]* | *[Contoh/Perlu konfirmasi: Firmware ESP32, wiring & kalibrasi sensor]* | *[Isi %]* | Perlu konfirmasi |
| 2 | *[Isi Nama Anggota 2]* | *[Isi NIM 2]* | *[Contoh/Perlu konfirmasi: Antarmuka Web Dashboard & API]* | *[Isi %]* | Perlu konfirmasi |
| 3 | *[Isi Nama Anggota 3]* | *[Isi NIM 3]* | *[Contoh/Perlu konfirmasi: Perakitan pot/wadah/pompa & uji fisik]* | *[Isi %]* | Perlu konfirmasi |
| 4 | *[Isi Nama Anggota 4]* | *[Isi NIM 4]* | *[Isi kontribusi nyata anggota 4]* | *[Isi %]* | Bukti belum tersedia |
| 5 | *[Isi Nama Anggota 5]* | *[Isi NIM 5]* | *[Isi kontribusi nyata anggota 5]* | *[Isi %]* | Bukti belum tersedia |
| **Total** | — | — | **Wajib diperiksa agar berjumlah tepat `100%`** | **`100%`** | **Perlu verifikasi** |

### 1.2 Bab I (Observasi / Wawancara) & Gambar 1.1
* **Temuan di Ruang Kerja:** **Bukti belum tersedia.** Seluruh bagian latar belakang di `DRAFT_LAPORAN_UAS.md` (baris 10–13), `PROPOSAL_IMPLEMENTASI_LAPANGAN.md` (baris 20–23), `PRD.md` (baris 33–34), dan `Laporan_Project_Akhir_IoT_Smart_Greenhouse_Final.docx` (`P14`–`P16`) masih berupa narasi umum mengenai perawatan tanaman konvensional tanpa catatan observasi atau wawancara nyata. Tidak ditemukan foto awal lokasi/wawancara untuk `Gambar 1.1`.
* **Kolom Siap Isi & Panduan Pengambilan Data Bab I / Gambar 1.1:**

| Butir Data Bab I / Gambar 1.1 | Status Saat Ini | Isian Kelompok | Panduan Singkat Pengambilan |
| :--- | :--- | :--- | :--- |
| **Lokasi Observasi / Wawancara** | Bukti belum tersedia | *[Isi alamat/tempat]* | Kunjungi 1 pelaku perawat tanaman pot/mini greenhouse (rumah/kebun/lab). |
| **Tanggal Observasi / Wawancara** | Bukti belum tersedia | *[DD/MM/YYYY]* | Catat tanggal & jam kunjungan sebenarnya. |
| **Peran Pengguna / Narasumber** | Bukti belum tersedia | *[Misal: Pemilik tanaman / pengelola]* | Catat nama/inisial dan peran perawat tanaman. |
| **Cara & Frekuensi Pengecekan/Penyiraman** | Bukti belum tersedia | *[Misal: Manual 2x sehari pakai gayung, raba tanah]* | Tanyakan cara cek tanah dan berapa kali menyiram per hari/minggu. |
| **Satu Kendala Terukur** | Bukti belum tersedia | *[Misal: Terlewat siram saat pergi ±2 hari / air meluap ±X kali]* | Minta angka nyata (durasi terlambat, jumlah pot layu, atau waktu yang habis). |
| **Dampak ke Tanaman / Pekerjaan** | Bukti belum tersedia | *[Misal: Daun menguning/layu, penyiraman tidak konsisten]* | Catat akibat langsung dari kendala terukur tersebut. |
| **Foto Awal / Dokumentasi Wawancara (`Gambar 1.1`)** | Bukti belum tersedia | *[Nama berkas foto asli]* | Ambil 1 foto asli kondisi pot/cara penyiraman awal (atau foto bersama narasumber). |

---

## 2. Harga Komponen & Jumlah Barang (Acuan Tabel 3.1)

### 2.1 Identifikasi Papan Latih Terpadu & Audit Isi Paket (Baris 2–10 + HC-SR04 & OLED)
Berdasarkan inspeksi langsung foto papan PCB asli pada [docs/assets/board_trainer_kit_esp32_v4.jpg](file:///c:/Users/Advan%20Workplus/Downloads/Project_IoT_2/docs/assets/board_trainer_kit_esp32_v4.jpg) serta dokumentasi pada `DRAFT_LAPORAN_UAS.md` (baris 24–38), `PANDUAN_BOARD_DAN_PINOUT.md` (baris 11–31), dan `Laporan_Project_Akhir_IoT_Smart_Greenhouse_Final.docx` (`P28`–`P36`):
* **Identitas Papan Latih:** **All-in-One IoT Trainer Kit ESP32 DevKitC V4 (38-Pin)** dengan PCB hitam berlabel silkscreen `ThingSpeak` dan `Arduino`, tertanam modul `ESP-32D` (38-Pin), tombol `Boot`/`EN`, jack DC, saklar `Power ON/OFF`, header ekspansi, serta komponen tersolder/terpasang di papan.
* **Audit Komponen Paket Papan Latih (Tidak Dihitung Dua Kali):**

| Baris Acuan | Komponen | Bukti pada Foto `board_trainer_kit_esp32_v4.jpg` & Dokumen | Status Paket |
| :-: | :--- | :--- | :--- |
| 1 | Papan latih + `ESP32 DevKitC V4` (38 pin) | Tampak modul `ESP-32D` 38-pin tertanam di soket PCB berlabel `ThingSpeak` / `Arduino` | Paket utama |
| 2 | `DHT11` | Tampak PCB biru berlabel `Temperature & Humidity Sensor` terpasang di sisi kiri atas PCB (`GPIO 32`) | **Termasuk paket** |
| 3 | `LDR` dan `R2` | Tampak komponen fotoresistor `LDR` di atas kanan `Boot`/tombol merah + resistor pembagi tegangan di PCB (`GPIO 39`) | **Termasuk paket** |
| 4 | Potensiometer | Tampak knop potensiometer putar hitam di atas PCB dengan label `GND | 35 | 3V3` | **Termasuk paket** |
| 5 | Relai 5 V satu kanal | Tampak modul relai biru `SONGLE SRD-05VDC-SL-C` + terminal sekrup hijau 3-pin (`GPIO 19`) | **Termasuk paket** |
| 6 | Servo `SG90` | Tampak micro servo biru `SG90` terpasang di pojok kanan atas di atas header `Servo G | 5V | 23` | **Termasuk paket** |
| 7 | Buzzer aktif | Tampak buzzer hitam bertutup stiker `REMOVE SEAL AFTER WASHING` di pojok kiri bawah (`GPIO 13`) | **Termasuk paket** |
| 8 | 4× LED 5 mm | Tampak `LED1` (merah, `4`), `LED2` (kuning, `2`), `LED3` (hijau, `26`), `LED4` (biru, `27`) beserta resistor `R6–R9` | **Termasuk paket** |
| 9 | 4× Tombol tekan (`Push Button`) | Tampak 4 tombol berurutan vertikal di kiri: merah (`33`), kuning (`25`), hijau (`14`), biru (`12`) | **Termasuk paket** |
| 10 | Kabel USB (`Micro-USB`) | Tidak terlihat kabel tercolok di foto [board_trainer_kit_esp32_v4.jpg](file:///c:/Users/Advan%20Workplus/Downloads/Project_IoT_2/docs/assets/board_trainer_kit_esp32_v4.jpg) | **Perlu konfirmasi** *(apakah ikut kotak kit atau kabel pribadi)* |
| Tambahan di PCB | `HC-SR04` Ultrasonik | Tampak modul ultrasonik 2 transduser terpasang di kanan bawah PCB bertanda `C-SR04` | **Termasuk paket** *(terlihat pada foto & tercatat di `DRAFT_LAPORAN_UAS.md:36`)* |
| Tambahan di PCB | `OLED 0,96"` I2C (`SSD1306`) | Tampak layar OLED biru/hitam bertanda pin `GND VDD SCK SDA` terpasang di kanan papan | **Termasuk paket** *(terlihat pada foto & tercatat di `DRAFT_LAPORAN_UAS.md:35`)* |
| Tambahan lain di PCB | `PIR HC-SR501`, `BME/BMP280`, `MQ-2`, `7-Segment` 2-digit | Semuanya tampak terpasang di PCB pada foto; di `PRD.md` (`v3.1`) `PIR` dicabut untuk probe tanah (`GPIO 34`), lainnya dinonaktifkan | **Termasuk paket** *(tidak dihitung ulang)* |

### 2.2 Tabel Pembanding Harga Pasar Ritel Indonesia (Tanggal Akses: `17 Desember 2026`)
*Catatan metodologi harga:* Seluruh harga di bawah merupakan **harga normal eceran tanpa promo/diskon, tanpa voucher, dan tanpa ongkos kirim**, hasil verifikasi langsung pada halaman produk toko daring Indonesia yang dapat diakses publik. Halaman Tokopedia/Shopee/Lazada yang memerlukan login/pembatasan bot dan situs `Blibli`/`Monotaro` yang mengembalikan `403`/`timeout` tidak dipakai sebagai angka penentu tanpa pembuktian langsung — kekurangan jumlah penjual independen (< 3) ditandai jujur pada kolom sumber.

| Barang | Spesifikasi | Jumlah | Status Paket | Harga Lama (Rp) | Kisaran Pasar Normal (Rp) | Harga Acuan / Median (Rp) | Subtotal 1 Pot (Rp) | Sumber Ritel Terverifikasi (`17 Des 2026`) |
| :--- | :--- | :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| **Papan Latih Terpadu ESP32 (`All-in-One`)** | PCB `ThingSpeak` + ESP32 DevKitC V4 38-Pin + DHT11, LDR+R2, Pot, Relay 5V 1-ch, Servo SG90, Buzzer, 4 LED, 4 Button, OLED 0,96", HC-SR04 | 1 unit | Paket utama *(bawaan tdk dihitung 2x)* | 250.000 | 324.500 – 875.000 *(pembanding starter/trainer kit)* | **449.000** *(atau `250.000` jika pakai nilai pengadaan lama)* | **250.000** *(lama)* / **449.000** *(pasar pembanding)* | Papan persis berlabel `ThingSpeak` tdk dijual bebas eceran; pembanding terdekat: (1) CNC Store Bandung *Starter Kit ESP32 lepas* Rp324.500 (`https://cncstorebandung.com/product/kit-esp32-module-kit-starter-kit-for-esp32-esp-32s-wifi-module/`); (2) Akademi Robotik *Modul IoT Basic ESP32* Rp449.000 (`https://akademirobotik.com/produk`); (3) Teknolab Store *Trainer Kit IoT ESP32* Rp875.000 (ringkasan `teknolabstore.biz.id`, halaman detil tdk terbuka). |
| **Sensor Tanah Kapasitif** | Capacitive Soil Moisture Sensor Module `v1.2 / v2.0` (`3.3–5.5V` analog, anti-korosi) | 1 buah *(dipakai bergantian)* | Beli terpisah | 25.000 | 13.500 *(1 sumber langsung)*; rentang marketplace 8.500–25.000 | **13.500** *(sementara, 1 sumber)* | **13.500** | Terverifikasi 1 sumber langsung: **CNC Store Bandung** Rp13.500 (`https://cncstorebandung.com/product/capacitive-soil-sensor-tanah-hygrometer-humidity-moisture-module/`). *(Sumber marketplace Lazada/Shopee/Tokopedia tdk terbuka langsung; masih kurang 2 penjual langsung sebanding).* |
| **Pompa Air Celup Mini** | Mini Submersible Water Pump `DC 3–5V` (`USB/2-kabel`, ~120–240 L/jam) | 1 buah | Beli terpisah | *(gabung dgn selang+wadah 35.000)* | 17.000 – 30.600 | **27.900** *(median 3 penjual)* | **27.900** | **3 penjual independen terverifikasi:** (1) **CNC Store Bandung** Rp17.000 (`https://cncstorebandung.com/product/mini-pump-motor-dc-submersible-vertical-dc-5v-usb-adaptor/`); (2) **JakartaNotebook** *Taffware PUM525 5V* harga normal Rp27.900 (promo Rp12.000 diabaikan) (`https://www.jakartanotebook.com/p/taffware-pompa-air-celup-multifungsi-aquarium-submersible-pump-5v-3w-pum525-black`); (3) **Digiware Store** *240L/H* Rp30.600 (`https://digiwarestore.com/id/other-appliances/mini-submersible-water-pump-dc-3v-5v-240l-h-713509.html`). |
| **Selang Air Bening** | Selang bening pompa mini/akuarium (`1/4"` atau `5/16"`, eceran `1 meter`) | 1 meter | Beli terpisah | *(masuk paket 35.000)* | 5.000 – 9.000 | **7.000** *(nilai tengah 2 penjual satuan)* | **7.000** | **2 penjual satuan 1m terverifikasi:** (1) **CNC Store Bandung** varian `1/4"` Rp5.000 (`5/16"` Rp5.800, `8x10mm` Rp9.000) (`https://cncstorebandung.com/product/selang-pompa-submersible-motor-dc-vertical-herizontal-mini-micro-kecil-1-meter/`); (2) **Toco.id** *Buana Hose 5/16" 1m* Rp9.000 (`https://toco.id/listing/selang-aquarium-bening-516-inch-1-meter-buana-hose-tebal-selang-air-selang-tanam-516-inch-buana-hose-selang-air-akuarium-bening-1-meter-1772006534329-b0bd`). *(Pembanding non-satuan: Goodplant PE 5mm 10m = Rp20.000/10m. Kurang 1 penjual eceran 1m ke-3).* |
| **Wadah Air Mini** | Toples / kotak kontainer plastik transparan kapasitas `±1.000 mL` (`1 L`, tinggi `15–20 cm`) | 1 buah | Beli terpisah | *(masuk paket 35.000)* | Belum terverifikasi *(ringkasan pasar ~7.900–13.300/pcs)* | **Belum terverifikasi** | **0** *(belum terhitung)* | Blibli `403`, Monotaro `timeout`, dan listing Toco.id `TOPLES TABUNG 1.000 ML` Rp24.010 adalah **harga per pack** (bukan satuan 1 pcs). Perlu 3 sumber harga satuan terbuka atau nota minimarket/toko plastik lokal. |
| **Pot Tanaman Kecil** | Pot plastik / pot tawon diameter `12 cm` | 1 buah *(uji 3 pot: 3 buah)* | Beli terpisah | *(gabung dgn tanah 20.000)* | 3.500 *(1 sumber satuan)* | **3.500** *(sementara, 1 sumber)* | **3.500** | **1 penjual satuan terverifikasi:** **BibitBunga.com** *Pot MDN 12 cm Putih Mirip Tawon* Rp3.500/pcs (`https://bibitbunga.com/product/pot-mdn-12-cm-putih-mirip-tawon-12cm-tanaman-hias-bunga-plastik-kecil/`). *(Temuan Toco.id Rp31.800 & Rp35.500 adalah harga paket/lusinan; kurang 2 penjual satuan eceran).* |
| **Media Tanam Siap Pakai** | Tanah subur organik / campuran sekam kemasan `1 kg` | 1 kg *(uji 3 pot: 3 kg)* | Beli terpisah | *(gabung dgn pot 20.000)* | 5.000 – 22.798 | **12.000** *(median 3 penjual)* | **12.000** | **3 penjual independen kemasan 1 kg terverifikasi:** (1) **BibitBunga.com** *Media Tanam Tanah Subur 1kg* Rp5.000 (`https://bibitbunga.com/product/media-tanam-tanah-subur-organik-1kg-1-kg-tanaman-sayuran-buah-hias-pot/`); (2) **Goodplant.co.id** *Sekam Bakar 1 kg* Rp12.000 (`https://store.goodplant.co.id/produk/sekam-bakar/`); (3) **Toco.id** *Media Tanam Organik Repack 1 Kg* Rp22.798 (`https://toco.id/listing/media-tanam-organik-tanah-subur-kemasan-repack-1-kg-media-tanam-tanah-subur-bebas-jamur-1777967732542-e139`). |
| **Kabel Data Micro-USB** | Kabel daya & pemrograman ESP32 | 1 helai | **Perlu konfirmasi** | — | — | **Belum dicek terpisah** | **Perlu konfirmasi** | Tidak tampak terpasang pada foto board; konfirmasi apakah bawaan paket papan latih atau milik pribadi. |

### 2.3 Rekap Perhitungan Estimasi Pasar (1 Pot vs 3 Pot) & Pemisahan Nota Aktual
1. **Pengeluaran Aktual Berdasarkan Nota Pembelian:** **Bukti belum tersedia** (belum ada berkas nota/kuitansi belanja kelompok di ruang kerja).
2. **Subtotal Sementara Komponen Tambahan Terpisah (Tanpa Papan Latih, Belum Menghitung `Wadah Air Mini 1 L` & `Kabel USB`):**
   * **Estimasi Awal `1 Pot` (komponen tambahan):** `Rp13.500` (sensor) `+ Rp27.900` (pompa) `+ Rp7.000` (selang) `+ Rp3.500` (1 pot) `+ Rp12.000` (1 kg tanah) = **`Rp63.900`** *(vs harga lama komponen tambahan = `Rp80.000`)*.
   * **Estimasi Uji `3 Pot` memakai `1 Sensor Tanah` bergantian (komponen tambahan):** tambah `+2 pot` (`2 × Rp3.500 = Rp7.000`) dan `+2 kg media tanam` (`2 × Rp12.000 = Rp24.000`), sehingga total sementara = `Rp63.900 + Rp31.000` = **`Rp94.900`**.
   * **Selisih Uji 3 Pot vs 1 Pot:** **`+Rp31.000`** *(berdasarkan harga acuan pasar; jika memakai harga lama `Rp20.000/pot+tanah`, selisihnya `+Rp40.000`)*.
3. **Total Keseluruhan Sementara (Termasuk Papan Latih, Belum Menghitung `Wadah Air Mini 1 L`):**
   * Dengan **nilai papan latih lama (`Rp250.000`)**:
     * `1 Pot` = `Rp250.000 + Rp63.900` = **`Rp313.900`** *(selisih `-Rp16.100` dari `Rp330.000` karena wadah air belum terhitung)*.
     * `3 Pot` = `Rp250.000 + Rp94.900` = **`Rp344.900`** *(selisih `+Rp31.000` vs 1 pot)*.
   * Dengan **median harga pasar pembanding kit/trainer ritel (`Rp449.000`)**:
     * `1 Pot` = `Rp449.000 + Rp63.900` = **`Rp512.900`** *(subtotal sementara, belum termasuk wadah air)*.
     * `3 Pot` = `Rp449.000 + Rp94.900` = **`Rp543.900`** *(subtotal sementara, belum termasuk wadah air)*.

---

## 3. Data Teknis Bab III (Tabel 3.2, Bagian 3.5, Bagian 3.6)

### 3.1 Tabel 3.2 — Pinout `HC-SR04` dan `OLED 0,96"`
Diverifikasi langsung dari `firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino` dan label PCB pada `docs/assets/board_trainer_kit_esp32_v4.jpg`:

| Periferal | Nama Pin pada Modul / PCB | Pin GPIO ESP32 | Antarmuka & Parameter di Firmware | Sumber Kode / Foto |
| :--- | :--- | :--- | :--- | :--- |
| **Sensor Ultrasonik `HC-SR04`** | `TRIG`, `ECHO` *(plus `VCC 5V`, `GND`)* | `TRIG` = **`GPIO 5`**, `ECHO` = **`GPIO 18`** | Digital pulse (`OUTPUT` / `INPUT`), `pulseIn(..., HIGH, 15000 µs)`, 1 ping per `250 ms` ke median 3-slot | `smart_greenhouse_esp32.ino:100–101, 672–680, 2230–2232` |
| **Layar `OLED 0,96"` (`SSD1306`)** | Pada modul terpasang di foto: `1: GND`, `2: VDD`, `3: SCK`, `4: SDA` *(silkscreen PCB bawah modul: `5V`, `GND`, `SCL`, `SDA`)* | `SDA` = **`GPIO 21`**, `SCL` = **`GPIO 22`** | **`I2C`** (`Wire.begin(21, 22)`), alamat **`0x3C`**, clock **`400 kHz`**, timeout **`50 ms`**, resolusi `128×64` (8 baris teks) | `smart_greenhouse_esp32.ino:74–76, 441–466`; `board_trainer_kit_esp32_v4.jpg` |

### 3.2 Bagian 3.5 — Fungsi Tombol Biru (`Button4` / `GPIO 12`) Setelah Perubahan Servo
Terdapat **dua kondisi bersejarah dalam repositori Git** yang harus disesuaikan dengan firmware mana yang kelompok gunakan saat menyusun Bab III:
1. **Kondisi Saat Servo Dinonaktifkan (`PRD v2.0`, contoh commit `2901fe7`):**
   - `#define ENABLE_SERVO false` — servo `GPIO 23` tidak dipakai.
   - `PIN_BTN4_TEMP` (`GPIO 12`, Button4 Biru) tetap difungsikan sebagai **tombol manual indikator suhu tinggi**: menekan `Button4` memindahkan sistem ke `MANUAL` (`isAutoMode = false`), membalik `fanState = !fanState`, dan menyalakan/mematikan **`LED4` Biru (`GPIO 27`)** saja (`Serial`: `"[BTN4-12] Indikator Suhu LED4 manual -> ON/OFF"`). Jadi **tombol biru tetap difungsikan untuk toggle `LED4` Biru (indikator suhu), bukan mati total**.
2. **Kondisi Firmware Terakhir Saat Ini (`smart_greenhouse_esp32.ino`, commit `fc1a368`):**
   - `#define ENABLE_SERVO true` — Servo SG90 (`GPIO 23`) diaktifkan kembali untuk menggerakkan atap mini greenhouse (`165°` tutup ↔ `45°` buka penuh).
   - Pada `handlePhysicalButtons()` baris `1383–1391`:
     ```cpp
     if (isButtonPressedEdge(btnTemp, now)) {
       isAutoMode = false;
       roofAutoMode = false;
       fanState = !fanState;
       moveRoofServo(fanState ? roofOpenDeg : roofClosedDeg);
       ...
     }
     ```
   - `Button4` (`GPIO 12`) aktif menggerakkan **Servo atap (`GPIO 23`) `BUKA`/`TUTUP` secara perlahan (`1°/20ms`) sekaligus menyalakan/mematikan `LED4` Biru (`GPIO 27`)**.
   - **Catatan perangkat keras penting (`GPIO 12`):** `PIN_BTN4_TEMP = GPIO 12` adalah pin *boot strapping* (`MTDI`), sehingga tidak boleh ditekan saat boot atau upload program (`smart_greenhouse_esp32.ino:118`, `PRD.md:181`).

### 3.3 Bagian 3.6 — Ambang Air, Satuan, Besaran yang Dibaca, dan Kondisi Pemblokiran Pompa
Diverifikasi dari `smart_greenhouse_esp32.ino` baris `102–104`, `136`, `672–712`, `1215–1221`, dan `1266–1273`:
* **Besaran Fisik yang Dibaca vs Satuan Turunan (JANGAN TERTUKAR):**
  * Besaran mentah yang diukur oleh `HC-SR04` (`rawTankMm`) adalah **jarak vertikal dari muka sensor di bibir wadah ke permukaan air** dalam satuan **milimeter (`mm`)**, dihitung dari waktu pantul `durationUs`: `distMm = (durationUs * 1715UL) / 10000UL`.
  * Semakin **kecil** jarak `rawTankMm` berarti air semakin **penuh** (`TANK_DIST_FULL_MM = 0 mm` = default penuh `100%`), dan semakin **besar** jarak berarti air semakin **habis** (`TANK_DIST_EMPTY_MM = 160 mm` = `16 cm` = default kosong `0%`), dengan kata lain **tinggi air di wadah = tinggi wadah (`tankEmptyMm`) − jarak terukur (`rawTankMm`)**, bukan `rawTankMm` itu sendiri.
  * Dari jarak median 3 ping tersebut, sistem memetakan secara terbalik ke persentase volume/level air wadah (`tankLevel`, satuan **`%`**, `0–100`): `tankLevel = map(constrain(medianMm, fullMm, emptyMm), emptyMm, fullMm, 0, 100)`.
* **Ambang Pemblokiran & Histeresis:**
  * **Ambang batas bawah air (`THRESH_MIN_TANK`):** **`15%`** (baris `102`).
  * **Deadband histeresis (`HYST_TANK_PCT`):** **`3%`** (baris `136`), sehingga alarm air habis **aktif** jika `tankValid && tankLevel < 15%`, dan baru **pulih (mati)** bila `tankLevel >= 18%` (`15 + 3%`, baris `1217–1221`).
* **Kondisi Tepat Saat Pompa Diblokir:**
  * Pada baris `1267–1269`: `if (lowTankAlert || (isAutoMode && irrFaultLatched)) { pumpState = false; }`.
  * Pompa (`Relay GPIO 19` + `LED3 Hijau GPIO 26`) dipaksa **`OFF`** baik pada mode **`AUTO` maupun `MANUAL`** tepat ketika **`tankValid == true` dan `tankLevel < 15%`** (atau saat status `lowTankAlert` masih terkunci di rentang histeresis `15%–17%`).
  * Catatan pengaman bila sensor terputus (`baris 704–710` & `1215–1216`): jika `HC-SR04` gagal baca `6` kali beruntun (`1,5 detik`), `tankValid` menjadi `false`, `tankLevel = 0`, tetapi `lowTankAlert` diset `false` sehingga pompa tidak terkunci mati karena kabel sonar lepas (tampilan menunjukkan `N/A` / `SENSOR N/A`).

---

## 4. Foto dan Tangkapan Layar Bab IV (`4.2` – `4.6`)

| Nomor | Kebutuhan Bukti | Berkas yang Ditemukan di Proyek | Evaluasi Jujur & Status Kelayakan Bukti Fisik |
| :---: | :--- | :--- | :--- |
| **4.2** | Foto alat terpasang memperlihatkan papan, sensor, pot, wadah, pompa, dan selang | `docs/assets/board_trainer_kit_esp32_v4.jpg` *(dan ilustrasi 3D konseptual `desain_3d_*.png` yang **tidak boleh dipakai**)* | **Bukti belum lengkap.** `board_trainer_kit_esp32_v4.jpg` adalah foto nyata PCB Trainer Kit di atas laptop, tetapi **tidak memperlihatkan pot tanaman, probe tanah tertancap, wadah air, pompa celup, dan selang terpasang**. Wajib ambil foto baru perangkat terangkai utuh. |
| **4.3** | Dasbor laptop kondisi normal (4 nilai sensor, waktu, grafik, mode) | `docs/assets/dashboard_normal.png` | **Tidak valid untuk firmware terbaru / perlu pengambilan ulang.** Gambar menunjukkan UI versi lama (`26 Nov 2026`, `21.58.28`, IP `192.168.43.105`, masih menampilkan `Panel Simulator Demo`, `BME280/PIR/MQ-2`, `Servo 90°`) dan tidak berpasangan dengan foto perangkat nyata saat ini. |
| **4.4** | Dasbor ponsel kondisi kritis (nilai pemicu, peringatan, status keluaran) | `docs/assets/dashboard_critical.png` | **Bukti belum tersedia (untuk tampilan ponsel & firmware terbaru).** `dashboard_critical.png` adalah tangkapan layar resolusi desktop versi lama (`26 Nov 2026`), bukan layar ponsel dan bukan UI terbaru. |
| **4.5** | Respons `/api/status` dan kartu sensor pada siklus pembaruan yang sama | `—` | **Bukti belum lengkap.** Saat pengecekan (`17 Des 2026, 02:19 WIB`), Serial `COM13` sudah aktif, namun Hotspot `"ESP32"` belum tersambung (`Reason=201`) sehingga Cloud Vercel `/api/status` masih mengembalikan `hasData: false` dan pasangan respons `/api/status` + tangkapan kartu web saat alat online belum diambil. |
| **4.6** | Pengaturan ambang sebelum & sesudah perubahan berikut respons dasbor | `—` | **Bukti belum tersedia.** Belum ada tangkapan layar/log JSON sebelum & sesudah perubahan threshold pada perangkat nyata. |

---

## 5. Delapan Pengujian Fungsional (`UF-01` s.d. `UF-08`) — Tabel 4.2 & 4.3

*Catatan perbedaan ambang di prompt vs kode:* Kolom kondisi masukan mengikuti daftar wajib `UF-01`–`UF-08` pada prompt (ambang tanah `40%`, interval target `2 detik`), sekaligus mencatat perilaku terprogram di `smart_greenhouse_esp32.ino` terbaru (default `CABAI` `minSoil = 30%`, `stopSoil = 45%`, `Pulse & Soak 1s ON / 10s OFF`, `Servo GPIO 23`, polling web `1000 ms`, dan pada perangkat aktif tersimpan profil NVS `SUKULEN` `Eff: 20–35%`). Dari dua sesi penangkapan langsung `COM13` (`17 Des 2026, 02:19 & 02:32–02:33 WIB`), **sisi Serial `UF-07` dan proteksi air `< 15%` + pulse pompa `AUTO` pada `UF-03` sudah terekam nyata (`Bukti belum lengkap`)**, sedangkan **6 skenario lainnya (`UF-01`, `UF-02`, `UF-04`, `UF-05`, `UF-06`, `UF-08`) berstatus `Belum diuji`**.

| ID | Kondisi Masukan & Parameter Diamati | Perilaku Terprogram di Kode (Bukan Hasil Uji Fisik) | Hasil Aktual Dasbor / Serial | Hasil Fisik Relevan | Status | Lokasi Bukti |
| :-: | :--- | :--- | :--- | :--- | :---: | :--- |
| **UF-01** | Koneksi ESP32 & 4 nilai sensor + satuan pada dasbor | `WIFI_AP_STA` langsung aktifkan AP `SmartGreenhouse-ESP32` (`192.168.4.1`) & mDNS `greenhouse.local`; `app.js` mem-poll `/api/status` dan menampilkan Suhu (`°C`), RH (`% RH`), Cahaya (`%`), Tanah (`%`), + Air (`%`). | *Serial `COM13` terbaca (`28,5°C`, `75,0%`, `56–57%`, `0%`, `51%`); tampilan web & Cloud Vercel (`hasData: false`) belum terhubung* | *Perangkat hidup di `COM13`, belum terhubung ke HP/Hotspot `ESP32`* | **Belum diuji** *(web)* | Log `COM13` `02:19:24` |
| **UF-02** | `LED2` Kuning saat cahaya `< 35%` dan saat kembali `>= 35%` | `threshMinLight = 35`, `HYST_LIGHT_PCT = 3` (`ON` saat `lightPercent < 35`, `OFF` saat `>= 38%` selama `!lightRestActive`). Menggerakkan `PIN_LED2_YELLOW` (`GPIO 2`). | *Saat diam di `56–57%`, Grow Light sesuai kondisi normal (>= 35%); belum diuji menutup sensor `< 35%`* | *Belum diuji* | **Belum diuji** | Bukti belum tersedia |
| **UF-03** | Pompa, relai, `LED3` Hijau & aliran air saat tanah `< 40%`, `>= 40%`, serta pengaman air `< 15%` | **Catatan:** Di firmware `v2.0` (`2901fe7`) batasnya `< 40%` / `>= 43%`; di firmware terbaru ruang kerja default `CABAI` memakai `< 30%` / `>= 45%` (+ VPD) dengan siram *Pulse & Soak* **`1s ON / 10s OFF`** (`Relay 19` + `LED3 26`), dan dipaksa `OFF` bila `tankValid && tankLevel < 15%` (`pulih >= 18%`). | **Terekam di Serial `COM13` (`02:32:52–02:33:54`, `Mode:AUTO`):** saat `Air: 0%` (`02:32:52`, `02:33:06`) & `Air: 8%` (`02:33:24`) pompa terkunci **`Pump:OFF`**; saat `Air` pulih ke `78%` (`02:33:26`) pompa **`Pump:ON`**; saat `Air: 49%` teramati siklus **`Pump:ON` (`02:33:52.436`) → `Pump:OFF` (`02:33:54.436`)**. *(Kondisi tanah `>= 40%`, `LED3`, aliran air fisik & UI web belum diuji)* | *Proteksi `< 15%` & trigger `AUTO` terverifikasi via `COM13`; cek fisik selang/pot lembap menyusul* | **Bukti belum lengkap** | Log `COM13` `02:32:52–02:33:54` |
| **UF-04** | `LED4` Biru pada `31 °C` dan `> 31 °C` setelah Wi-Fi tersambung | `threshMaxTemp = 31.0`, `HYST_TEMP_C = 0.5`: pada `31.0 °C` kondisi `temperatureC > 31.0` masih `false` (`LED4 OFF`); baru `ON` saat `> 31.0 °C` (`31.1 °C+`) dan mati di `<= 30.5 °C` (`GPIO 27`) serta membuka Servo atap (`GPIO 23`). | *Baseline terukur `28,5 °C` (di bawah `31 °C`); belum diuji pemanasan ke `31 °C` & `> 31 °C`* | *Belum diuji* | **Belum diuji** | Bukti belum tersedia |
| **UF-05** | Pesan kritis, `LED1` Merah & buzzer saat suhu `>= 33 °C`, lalu suhu `32 °C` & tanah `< 40%` | `severeTemp` aktif jika `temperatureC >= 33.0` (`maxTemp + 2.0`), atau `highTempLatched && drySoilLatched` (`> 31 °C` & tanah kering `< effectiveMinSoil`). Memicu `alertLevel = "CRITICAL"`, `LED1` Merah (`GPIO 4`) `ON`, `Buzzer` (`GPIO 13`) beep tiap `450 ms`. | *Belum diuji* | *Belum diuji* | **Belum diuji** | Bukti belum tersedia |
| **UF-06** | Perpindahan `AUTO`/`MANUAL` serta kendali lampu & pompa dari dasbor dan tombol fisik | `POST /api/control` maupun `Button1` (`33`), `Button2` (`25`), `Button3` (`14`) langsung mengubah mode dan `growLightState` (`GPIO 2`) / `pumpState` (`GPIO 19` + `26`). Di `MANUAL`, pompa tetap terblokir jika air `< 15%`. | *Belum diuji* | *Belum diuji* | **Belum diuji** | Bukti belum tersedia |
| **UF-07** | Waktu pembaruan & grafik selama `10 detik` setelah pembacaan awal | `Serial` mencetak telemetri tiap **`2000 ms` (`2 detik`)**, sedangkan `app.js:4` memakai `POLL_INTERVAL_MS = 1000 ms` (`1 detik`) untuk pembaruan kartu & `history` grafik (maks `25` titik). | **Serial `COM13` (`02:19:24.466`–`02:19:34.460`):** 6 paket berurutan stabil dengan $\overline{\Delta t} = \mathbf{1,999\text{ detik}}$ *(sisi grafik & polling `1s` web belum diambil)* | *Alat mengirim stabil tiap `2 d` di UART USB* | **Bukti belum lengkap** | Tabel `UF-07` di bawah *(log `COM13`)* |
| **UF-08** | Nilai satu ambang sebelum diubah, saat diubah, saat dipulihkan + respons keluaran `AUTO` | `POST /api/threshold` menyimpan ke NVS (`Preferences "greenhouse"`) via `saveThresholdsToNvs()` lalu `evaluateSystemLogic()` langsung mengevaluasi ulang keluaran `AUTO`. | *Belum diuji* | *Belum diuji* | **Belum diuji** | Bukti belum tersedia |

### Rekap Status Pengujian (`Total = 8`) & Analisis Sementara
* **Berhasil:** `0`
* **Gagal:** `0`
* **Belum diuji:** `6` (`UF-01`, `UF-02`, `UF-04`, `UF-05`, `UF-06`, `UF-08`)
* **Bukti belum lengkap:** `2` (`UF-03` — proteksi air `< 15%` & siklus `Pulse ON/OFF` mode `AUTO` sudah terekam di `COM13`, namun uji tanah `>= 40%`, `LED3` fisik, & aliran air belum selesai; `UF-07` — interval `Serial COM13` `1,999 d` sudah terukur nyata, namun bukti grafik & polling `1 d` pada tampilan Dasbor Web belum diambil)
* **Total (tanpa menghitung ganda):** **`8`**
* **Catatan sementara hasil capture `COM13` (`02:19` & `02:32–02:33`):** Pada mode `AUTO`, proteksi `lowTankAlert` (`Air 0% / 8% -> Pump:OFF`, `Air 78% -> Pump:ON`) dan siklus pulse `1s ON / 10s OFF` berjalan konsisten (`02:33:52.436 ON -> 02:33:54.436 OFF`). Namun `GPIO 34` masih membaca `Raw 3101–3185` (`0%`), `Cahaya 58–89%` (belum `< 35%`), dan `Suhu 28,5 °C` (belum `> 31 °C`).

#### Data Terukur Interval Pembaruan `UF-07` (10 Detik via Serial `COM13` — `17 Des 2026`)
> *Catatan keterbukaan:* Pengukuran ini diambil dari stempel waktu komputer saat menerima baris `[SENSOR]` dari port serial `COM13` (`2 detik` per paket), **bukan** dari tangkapan grafik browser (`1 detik`).

| Pembacaan Ke- | Waktu Pembaruan (`HH:MM:SS`) | Selisih dari Waktu Sebelumnya ($\Delta t$, detik) | Nilai Suhu / RH / Cahaya / Tanah (`Raw`) / Air pada Log Serial |
| :-: | :---: | :---: | :--- |
| 0 *(awal)* | `02:19:24.466` | — | `28,5 °C` / `75,0 %` / `56 %` / `0 %` (`Raw 3147`) / `51 %` |
| 1 | `02:19:26.460` | `1,994` | `28,5 °C` / `75,0 %` / `56 %` / `0 %` (`Raw 3147`) / `51 %` |
| 2 | `02:19:28.461` | `2,001` | `28,5 °C` / `75,0 %` / `57 %` / `0 %` (`Raw 3148`) / `51 %` |
| 3 | `02:19:30.461` | `2,000` | `28,5 °C` / `75,0 %` / `57 %` / `0 %` (`Raw 3147`) / `51 %` |
| 4 | `02:19:32.460` | `1,999` | `28,5 °C` / `75,0 %` / `57 %` / `0 %` (`Raw 3148`) / `51 %` |
| 5 | `02:19:34.460` | `2,000` | `28,5 °C` / `75,0 %` / `57 %` / `0 %` (`Raw 3152`) / `51 %` |
| **Rata-rata $\Delta t$** | — | **`1,999 detik`** *(sesuai target laporan `2 detik`; sisi web `app.js` `1 detik` belum diambil)* | *Data lanjutan `02:19:36.461` & `02:19:38.460` juga stabil `2,000 d` (`28,5°C / 75,0% / 57% / 0% Raw 3152`)* |

---

## 6. Tabel 4.4–4.6 & Rekap Angka untuk Bab V

### 6.1 Tabel 4.4 — Variasi Lima Pembacaan Terpisah (Kondisi Ruangan & Posisi Sama)
*Catatan:* Lima pembacaan di bawah ditangkap langsung sebagai 5 paket Serial `COM13` terpisah (`17 Desember 2026, 02:19:24–02:19:32 WIB`) pada kondisi alat diam di ruangan yang sama (juga tersedia 3 paket lanjutan s.d. `02:19:38`: `28,5 °C`, `75,0 % RH`, `57 %`, `0 %` dengan `Raw 3152`, `Air 51 %`).

| No | Waktu (`HH:MM:SS`) | Suhu (`°C`) | Kelembapan Udara (`% RH`) | Cahaya (`%`) | Kelembapan Tanah (`%`) | Perubahan Kondisi Lingkungan Selama Ukur |
| :-: | :---: | :-: | :-: | :-: | :-: | :--- |
| 1 | `02:19:24` | `28,5` | `75,0` | `56` | `0` *(Raw `3147`)* | Diam di meja ruangan (`Air: 51%`, `VPD: 0,97 kPa`, `MANUAL`, `SUKULEN`) |
| 2 | `02:19:26` | `28,5` | `75,0` | `56` | `0` *(Raw `3147`)* | Kondisi ruangan stabil, tanpa sentuhan |
| 3 | `02:19:28` | `28,5` | `75,0` | `57` | `0` *(Raw `3148`)* | Cahaya naik `1%`, suhu/RH tetap |
| 4 | `02:19:30` | `28,5` | `75,0` | `57` | `0` *(Raw `3147`)* | Kondisi ruangan stabil |
| 5 | `02:19:32` | `28,5` | `75,0` | `57` | `0` *(Raw `3148`)* | Kondisi ruangan stabil |
| **Min / Maks** | — | `28,5 / 28,5` | `75,0 / 75,0` | `56 / 57` | `0 / 0` *(Raw `3147 / 3148`)* | — |
| **Rentang ($\text{Maks} - \text{Min}$)** | — | **`0,0 °C`** | **`0,0 % poin`** | **`1 % poin`** | **`0 % poin`** *(Raw Δ `1`)* | **Terukur via Serial `COM13` (`17 Des 2026`); tangkapan layar UI web menyusul** |

### 6.2 Tabel 4.5 — Uji Latensi Lima Perintah (`Acuan Waktu Sama`)
*Catatan:* Jangan memasukkan angka target `2 detik` sebagai hasil latensi. Hitung $\text{Latensi} = t_{\text{tampil}} - t_{\text{tekan}}$ memakai jam yang sama (misal perekaman layar HP/laptop + stopwatch atau log terminal/browser dengan milidetik).

| No | Perintah yang Ditekan (Web / Fisik) | Waktu Tekan ($t_{\text{tekan}}$) | Waktu Status Berubah di Dasbor ($t_{\text{tampil}}$) | Latensi ($t_{\text{tampil}} - t_{\text{tekan}}$) |
| :-: | :--- | :---: | :---: | :---: |
| 1 | *[Misal: Klik/Tekan Pompa ON di MANUAL]* | `[ ]` | `[ ]` | `[ detik]` |
| 2 | *[Misal: Klik/Tekan Pompa OFF]* | `[ ]` | `[ ]` | `[ detik]` |
| 3 | *[Misal: Klik/Tekan Grow Light ON]* | `[ ]` | `[ ]` | `[ detik]` |
| 4 | *[Misal: Klik/Tekan Grow Light OFF]* | `[ ]` | `[ ]` | `[ detik]` |
| 5 | *[Misal: Ubah Mode MANUAL → AUTO]* | `[ ]` | `[ ]` | `[ detik]` |
| **Rata-rata Latensi** | — | — | — | **`[ detik]`** *(bandingkan dengan interval terukur Tabel UF-07)* |

### 6.3 Tabel 4.6 — Uji Tiga Pot Berbeda (1 Sensor Kapasitif Bergantian, Kedalaman Sama)
*Syarat wajib uji:* Mode `AUTO`, air wadah tersedia (`>= 15%`), suhu ruangan `<= 31 °C`, cahaya `>= 35%`, catat nilai tanah **sebelum pompa menyiram mengubah kondisi tanah**. Jika ingin menyesuaikan tepat dengan aturan prompt (`< 40%` ON, `>= 40%` OFF), ubah dulu batas *Tanah Min* di dasbor ke `40%` sebelum uji agar tidak memakai `30%` default `CABAI`.

| Kondisi Pot | Kelembapan Tanah Aktual (`%`) | Keadaan Relai (`ON/OFF`) | `LED3` Hijau (`ON/OFF`) | Aliran Air (`Mengalir/Tidak`) | Status Dasbor | Kesesuaian vs Aturan (`< 40%` / `>= 40%`) | Penyimpangan & Pemeriksaan Ulang |
| :--- | :---: | :---: | :---: | :---: | :--- | :---: | :--- |
| **Pot Kering** | `[ ]%` | `[ ]` | `[ ]` | `[ ]` | `[ ]` | `[Sesuai / Tidak]` | *[Belum diuji]* |
| **Pot Lembap** | `[ ]%` | `[ ]` | `[ ]` | `[ ]` | `[ ]` | `[Sesuai / Tidak]` | *[Belum diuji]* |
| **Pot Basah** | `[ ]%` | `[ ]` | `[ ]` | `[ ]` | `[ ]` | `[Sesuai / Tidak]` | *[Belum diuji]* |
| **Rekap Kesesuaian** | — | — | — | — | — | **`[.../3 sesuai]`** | **Status: Belum diuji** |

### 6.4 Rekap Angka Siap Rujuk untuk Bab V (Tanpa Menulis Kesimpulan)
| Parameter Bab V | Nilai Terukur | Sumber Rujukan |
| :--- | :--- | :--- |
| Rentang 5x bacaan Suhu (`Maks − Min`) | **`0,0 °C`** (`28,5 °C` tetap, Serial `COM13` `17 Des 2026`) | Tabel 4.4 |
| Rentang 5x bacaan Kelembapan Udara (`Maks − Min`) | **`0,0 % poin`** (`75,0 % RH` tetap, Serial `COM13`) | Tabel 4.4 |
| Rentang 5x bacaan Cahaya (`Maks − Min`) | **`1 % poin`** (`56 %` s.d. `57 %`, Serial `COM13`) | Tabel 4.4 |
| Rentang 5x bacaan Tanah (`Maks − Min`) | **`0 % poin`** (`0 %` / `Raw 3147–3148`, di atas `SOIL_ADC_DRY 2900`) | Tabel 4.4 |
| Interval pembaruan aktual rata-rata ($\Delta t$) | **`1,999 detik`** *(via Serial `COM13` `02:19:24–02:19:34`; grafik web `app.js` `1 d` belum diambil)* | UF-07 |
| Rata-rata latensi perintah | `[Belum diuji]` | Tabel 4.5 |
| Jumlah UF berhasil dari 8 skenario | `0 / 8` *(6 `Belum diuji`, 2 `Bukti belum lengkap` [`UF-03`, `UF-07`])* | Tabel 4.2 & 4.3 |
| Jumlah respons pompa sesuai dari 3 pot | `0 / 3` *(masih `Belum diuji`)* | Tabel 4.6 |
| Catatan ringkas variasi sensor & kendali `AUTO`/`MANUAL` | *Pada kondisi diam (`17 Des 2026 02:19 WIB`), `DHT11`, `LDR`, dan `HC-SR04` (`Air 51%`) stabil; `GPIO 34` membaca `Raw 3147–3152` (`0%` karena `> SOIL_ADC_DRY 2900`, perlu celup & kalibrasi basah/kering sebelum uji `Tabel 4.6`).* | `smart_greenhouse_esp32.ino:656–756` & log `COM13` |

---

## 7. Daftar Tindakan yang Masih Harus Dilakukan Pengguna / Kelompok

1. **Lengkapi Identitas & Kontribusi 5 Anggota:** Isi nama, NIM, pekerjaan nyata masing-masing dari 5 anggota, dan pastikan total persentase tepat `100%` (bagian 1.1).
2. **Lengkapi Data Observasi Awal & `Gambar 1.1`:** Lakukan/rekam observasi wawancara (lokasi, tanggal, peran, frekuensi siram, 1 kendala terukur, dampak) dan ambil foto awalnya (bagian 1.2).
3. **Konfirmasi Nota & Lengkapi 3 Sumber Harga Barang yang Kurang:**
   - Serahkan nota pembelian aktual bila ada, dan konfirmasi apakah **kabel Micro-USB** termasuk paket papan latih.
   - Tambahkan cek harga satuan **Wadah Air Mini `1 L` (3 sumber)**, **1 sumber tambahan Selang `1 m`**, serta **2 halaman produk terbuka masing-masing untuk Sensor Tanah Kapasitif dan Pot `12 cm`** (atau cek harga toko lokal terdekat).
4. **Konfirmasi Versi Sistem untuk Bab III & Ambang Uji:** Putuskan apakah laporan akhir mengikuti rancangan `v2.0` (tanpa servo, `minSoil = 40%`, polling `2 detik`) atau versi terbaru `fc1a368` (Servo atap aktif `165°↔45°`, `CABAI minSoil = 30%`, polling `1 detik`) — **jangan ubah kode jika tidak disengaja**, atau atur ambang sementara ke `40%` lewat form dasbor saat mengambil data `UF-03` dan `Tabel 4.6`.
5. **Ambil Foto & Tangkapan Layar Nyata (`4.2` – `4.6`):**
   - **4.2:** Foto perangkat lengkap terpasang (papan PCB, sensor tertancap di pot, wadah air, pompa celup, dan selang) — **jangan pakai gambar ilustrasi 3D**.
   - **4.3 & 4.4:** Screenshot laptop kondisi normal dan screenshot **ponsel** kondisi kritis saat benar-benar tersambung ESP32.
   - **4.5 & 4.6:** Simpan respons JSON `GET /api/status` bersamaan dengan screenshot kartu sensor, lalu screenshot sebelum/sesudah perubahan ambang di dasbor.
6. **Eksekusi Pengujian Fisik Meja Lanjutan (`UF-01`–`UF-08` & `Tabel 4.5`–`4.6`):**
   - Nyalakan **Hotspot HP `SSID "ESP32"` (sandi `"88888888"`)** agar ESP32 tersambung ke Cloud Vercel *(atau hubungkan HP/laptop ke Wi-Fi AP `SmartGreenhouse-ESP32` → `http://192.168.4.1/`)* sehingga data web & `/api/status` juga bisa ditangkap langsung.
   - Pastikan wadah air cukup (`>= 15%`, saat ini terbaca `51%`) dan **kalibrasi probe tanah dulu** (`Set Kering` / `Set Basah` di dasbor) karena `Raw` saat ini `3147–3152` (`0%` pada batas `2900`).
   - Setelah itu jalankan uji kontrol & threshold (`UF-01`–`UF-06`, `UF-08`), isi **Tabel 4.5** (5 latensi perintah), dan **Tabel 4.6** (uji 3 pot kering, lembap, basah bergantian dengan 1 sensor kapasitif pada kedalaman sama). *(Catatan: jadwal siram di firmware aktif sekarang adalah **1 detik ON / 10 detik jeda resap**).*
