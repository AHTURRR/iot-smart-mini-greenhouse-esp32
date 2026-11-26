# PROPOSAL PROJECT AKHIR INTERNET OF THINGS (IoT)
## Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32 dan Antarmuka Web Lokal

| Informasi Proposal | Keterangan |
| :--- | :--- |
| **Judul Project** | Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32 dan Antarmuka Web Lokal |
| **Tema (Poin B.1 Soal)** | Penyiraman Tanaman Otomatis & Monitoring Iklim Mikro Mini Greenhouse |
| **Acuan Spesifikasi** | [PRD.md](../PRD.md) (`v2.0` — Prototipe Awal Tanpa Servo, Alat Minimal) |
| **Bentuk Pengerjaan** | Kelompok (`[Isi Nama Kelompok / NIM]`) |
| **Batas Pengumpulan** | 13 Desember 2026 (https://forms.gle/zSMZjjftbosrUN1Q6) |
| **Jadwal Presentasi** | 14 – 26 Desember 2026 |
| **Platform Utama** | All-in-One Trainer Kit ESP32 DevKitC V4 + Breadboard & Kabel Jumper |

> **Catatan Kejujuran Teknis:** Gambar 3D pada proposal ini adalah ilustrasi konsep berbasis `PRD.md` v2.0 (bukan gambar teknik CAD berskala), estimasi biaya tambahan bersifat indikatif, dan rangkaian fisik belum diuji pada perangkat nyata di lingkungan ini sehingga pengujian serta kalibrasi akan dilakukan pada tahap perakitan meja.

---

## BAB I. PENDAHULUAN

### 1.1 Latar Belakang
Pemeliharaan tanaman secara konvensional umumnya dilakukan berdasarkan perkiraan jadwal penyiraman, bukan berdasarkan kondisi aktual kelembapan media tanam. Akibatnya, tanaman sering mengalami kekeringan ketika penyiraman terlambat, atau justru kelebihan air ketika media tanam masih basah. Selain kelembapan tanah, faktor iklim mikro seperti suhu udara, kelembapan udara, intensitas cahaya, dan ketersediaan air pada wadah penyiraman turut menentukan kesehatan tanaman.

Di sisi lain, implementasi prototipe IoT pada lingkungan praktikum sering terkendala oleh **minimnya ketersediaan perangkat keras tambahan**. Oleh karena itu, proposal ini merancang sebuah prototipe **Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse** yang memaksimalkan perangkat **All-in-One Trainer Kit ESP32 DevKitC V4** yang sudah dimiliki, lalu diperluas secara praktis menggunakan **breadboard eksternal** dan **kabel jumper** agar sensor dan aktuator dapat menjangkau **satu pot tanaman kecil** dan **satu wadah air mini (`15–20 cm`)** di atas meja. Data dikirim melalui **Wi-Fi lokal tanpa wajib koneksi internet** sehingga dapat dipantau dan dikendalikan dari browser HP maupun laptop.

### 1.2 Rumusan Masalah
1. Bagaimana membaca 5 parameter inti di sekitar tanaman (kelembapan tanah, level air wadah, suhu udara, kelembapan udara, dan intensitas cahaya) menggunakan ESP32 DevKitC V4 dengan rangkaian sederhana berbasis breadboard dan kabel jumper?
2. Bagaimana merancang mekanisme penyiraman otomatis berdasarkan kelembapan tanah sekaligus menerapkan proteksi pompa kering apabila air wadah hampir habis (`< 15%`)?
3. Bagaimana mengirimkan data sensor secara berkala dan menyediakan kendali aktuator (`AUTO`/`MANUAL`) melalui antarmuka Web lokal di HP/laptop tanpa bergantung pada internet?

### 1.3 Tujuan Project
1. Membangun prototipe penyiraman tanaman otomatis berbasis kelembapan tanah dan ketersediaan level air wadah menggunakan ESP32.
2. Menyajikan 5 nilai sensor beserta satuannya, status kondisi sistem, dan waktu pembaruan terakhir melalui antarmuka Web yang memperbarui data otomatis tiap `2 detik`.
3. Menyediakan mekanisme pengendalian aktuator (Pompa Irigasi via Relay, *Grow Light*, Indikator Suhu Tinggi, dan Alarm Kritis) secara **otomatis (`AUTO`)** maupun **manual (`MANUAL`)** lewat Web dan 4 tombol fisik onboard.
4. Memenuhi seluruh kriteria teknis, demonstrasi, dan kelengkapan laporan Project Akhir UAS IoT.

### 1.4 Batasan Cakupan (*Scope* — Sesuai `PRD.md` v2.0)
* **Masuk Cakupan (*In-Scope / Goals*):** 5 parameter inti (`Kelembapan Tanah %`, `Level Air Wadah %`, `Suhu Udara °C`, `Kelembapan Udara % RH`, `Intensitas Cahaya %`), otomasi penyiraman via `Relay (GPIO 19) + LED3`, proteksi pompa kering (`< 15%`), `LED2 Grow Light`, indikator peringatan suhu tinggi `LED4 Biru`, alarm `Buzzer + LED1`, kendali `AUTO/MANUAL`, penyimpanan *threshold* permanen di `Flash NVS`, layar `OLED 0.96"`, serta Web Dashboard lokal multi-perangkat.
* **Di Luar Cakupan (*Non-Goals*):**
  * **Motor Servo SG90 (`GPIO 23`) tidak digunakan** (`ENABLE_SERVO = false`) karena prototipe awal belum memakai rangka rumah kaca berjendela mekanis; indikasi suhu tinggi diwakili oleh `LED4 Biru (GPIO 27)` dan alarm kritis `Buzzer + LED1`.
  * **Sensor `PIR` (`GPIO 34`), `MQ-2` (`GPIO 36`), dan `BME280` tidak dimasukkan ke alur utama** agar fokus sistem tajam pada penyiraman tanaman dan pin **`GPIO 34` (`ADC1`)** bebas digunakan oleh probe *Soil Moisture*.
* **Prinsip Anti-Gimmick (*Anti-Goals*):** Tidak ada kartu sensor atau tombol aktuator pada Web Dashboard maupun laporan yang perangkat fisiknya tidak berfungsi saat demonstrasi, dan sistem tidak bergantung pada internet/cloud eksternal.

---

## BAB II. KESESUAIAN DENGAN KETENTUAN & RUBRIK PENILAIAN UAS

Seluruh rancangan proposal ini disusun untuk memenuhi 100% ketentuan pada dokumen **Soal Project Akhir Internet of Things (IoT)**:

| Butir Soal | Ketentuan pada Dokumen Soal | Implementasi pada Proposal Ini |
| :---: | :--- | :--- |
| **A** | Sistem IoT berbasis ESP32: baca sensor, kirim lewat jaringan, tampil di Web/Android | ESP32 DevKitC V4 + 5 parameter inti + Web Dashboard responsif (HP & Laptop) |
| **B.1** | Perangkat utama ESP32 & tema project bebas (termasuk *penyiraman tanaman otomatis*) | Fokus pada **Penyiraman Tanaman Otomatis & Mini Greenhouse** |
| **B.2** | Terhubung jaringan lokal (hotspot/router); internet tidak wajib | Mode ganda `WIFI_AP_STA`: Hotspot HP/Router + Access Point mandiri `SmartGreenhouse-ESP32` (`192.168.4.1`) |
| **B.3** | Antarmuka Web/Android memperbarui data sensor secara otomatis | *Auto-polling* `GET /api/status` setiap **2 detik** (tanpa *reload* halaman) |
| **B.4** | Mekanisme pengendalian aktuator otomatis & lewat antarmuka | Mode `AUTO` berbasis sensor & proteksi air + Mode `MANUAL` via Web & `Button1–4` |
| **B.5** | Minimal memuat judul, nilai+satuan, status kondisi sistem, & waktu pembaruan/koneksi | Header judul, 5 kartu nilai+satuan, banner status warna dinamis, jam pembaruan terakhir & badge koneksi |
| **C.1–C.3** | Prototipe berfungsi, kode ESP32 & Web, serta laporan 6 butir wajib | Prototipe meja + `smart_greenhouse_esp32.ino` + `web-dashboard/` + laporan UAS lengkap |
| **D.1–D.5** | Demo koneksi, perubahan sensor, tampil di web, status sesuai, aktuator bekerja | Dipetakan langsung pada 8 skenario uji **`TC-01` s.d. `TC-08`** (Bab VI) |

### Strategi Pencapaian Bobot Penilaian UAS (Total 100%)
* **Keberfungsian perangkat, sensor, dan aktuator (`25%`):** Memangkas komponen yang tidak relevan agar seluruh sensor yang tampil benar-benar merespons objek nyata di meja demo.
* **Integrasi jaringan dan pengiriman data (`25%`):** Menggunakan `WIFI_AP_STA` (Hotspot + AP Cadangan `192.168.4.1`) agar tetap anti-putus meskipun sinyal hotspot ruang kelas tidak stabil.
* **Kesesuaian rancangan dengan tujuan (`15%`) & Kemudahan antarmuka (`15%`):** Tampilan Web Dashboard responsif untuk HP masing-masing, *offline-first* tanpa CDN, dengan banner status yang mudah dibaca.
* **Kelengkapan laporan & kode (`10%`) & Presentasi/demonstrasi (`10%`):** Seluruh berkas PRD, skema 3D, kode, dan skenario demo `TC-01`–`TC-08` disiapkan terstruktur.

---

## BAB III. RANCANGAN PERANGKAT KERAS, ALAT MINIMAL & PENGKABELAN

### 3.1 Komponen Inti yang Sudah Tersedia (Trainer Kit ESP32 V4)

| No | Komponen | Pin ESP32 | Fungsi dalam Sistem |
| :-: | :--- | :---: | :--- |
| 1 | **ESP32 DevKitC V4 (38-Pin)** | — | Mikrokontroler utama, logika `AUTO`/`MANUAL`, NVS, & HTTP Web Server Port `80` |
| 2 | **Sensor `DHT11`** | `GPIO 32` | Membaca suhu udara (`°C`) & kelembapan udara (`% RH`) di dekat daun tanaman |
| 3 | **Sensor `LDR`** | `GPIO 39` (`ADC1`) | Membaca intensitas cahaya (`0–100%`) |
| 4 | **Sensor Ultrasonik `HC-SR04`** | `Trig 5`, `Echo 18` | Membaca level sisa air pada wadah (`3–18 cm` → `100%–0%`) |
| 5 | **Modul `Relay 5V` (`COM/NO`)** | `GPIO 19` | Saklar elektronik pengendali pompa air penyiraman |
| 6 | **`LED3` Hijau** | `GPIO 26` | Indikator visual pompa air aktif (mengikuti status Relay) |
| 7 | **`LED2` Kuning** | `GPIO 2` | Indikator / lampu *Grow Light* saat cahaya `< 35%` |
| 8 | **`LED4` Biru** | `GPIO 27` | Indikator peringatan suhu tinggi (`> 31 °C`, pengganti Servo) |
| 9 | **`Buzzer` & `LED1` Merah** | `GPIO 13` / `4` | Alarm kondisi kritis (air habis saat kering atau suhu ekstrem) |
| 10 | **`Button1–Button4`** | `33, 25, 14, 12` | Kontrol fisik lokal (`AUTO/MANUAL`, Grow Light, Pompa, Indikator Suhu) |
| 11 | **Layar `OLED 0.96"` (`SSD1306`)** | `SDA 21`, `SCL 22` | Menampilkan IP aktif, IP AP, nilai sensor, aktuator, dan mode langsung di alat |
| 12 | **`Potensiometer` Onboard** | `GPIO 35` (`ADC1`) | Cadangan/simulator kelembapan tanah untuk **Mode B Darurat** |

### 3.2 Komponen Tambahan Sederhana & Dua Mode Kesiapan Alat (Strategi Hemat Biaya)

| Komponen Tambahan | Jumlah | Estimasi Indikatif | Keterangan |
| :--- | :---: | :---: | :--- |
| **Breadboard (`400`/`830` titik)** | 1 buah | Sudah ada / `± Rp 15.000` | Pusat distribusi daya `3.3V`, `5V`, `GND`, & sinyal jumper |
| **Kabel Jumper (`M-M`, `M-F`, `F-F`)** | 1 set | Sudah ada / `± Rp 15.000` | Memperpanjang akses sensor ke pot tanaman & gelas air |
| **Pot Kecil + Tanaman Asli Mini** | 1 set | `± Rp 10.000` | Objek uji nyata (misal cabai/selada/tanaman hias kecil) |
| **Gelas / Botol Air (`15–20 cm`)** | 1 buah | Memanfaatkan wadah yang ada | Wadah air mini tempat `HC-SR04` & pompa celup |
| **Probe *Capacitive Soil Moisture*** *(Mode A)* | 1 buah | `± Rp 15.000` | Mengukur kelembapan tanah pot nyata pada `GPIO 34` |
| **Pompa Celup Mini `DC 5V` + Selang** *(Opsional Mode A)* | 1 set | `± Rp 20.000–30.000` | Menyiram nyata melalui saklar `COM–NO` Relay `GPIO 19` |
| **1× LED + Resistor `220 Ω`** *(Opsional)* | 1 set | `± Rp 2.000` | *Grow light* tambahan pada Breadboard mengarah ke pot |
| **Perkiraan Total Belanja Tambahan** | — | **`± Rp 35.000 – Rp 85.000`** *(Mode A)* / **`Rp 0`** *(Mode B)* | Harga indikatif, perlu diverifikasi saat pembelian |

**Dua Opsi Kesiapan Alat (`PRD.md` Bagian 4.B):**
* **Mode A (Lengkap — Disarankan):** Menggunakan probe *Soil Moisture* di `GPIO 34` dan pompa celup mini `5V` di dalam gelas air sehingga tanah basah/kering dan aliran air penyiraman terlihat nyata 100%.
* **Mode B (Darurat — 0 Belanja Alat):** Jika probe tanah & pompa belum tersedia, kelembapan tanah menggunakan `Potensiometer GPIO 35`, aktuasi pompa dibuktikan melalui bunyi klik `Relay (GPIO 19)` + `LED3 Hijau`, sementara `DHT11` dan `HC-SR04` tetap diperpanjang ke pot tanaman kecil dan gelas air asli.

### 3.3 Komponen Trainer Kit yang Dinonaktifkan Sementara
* **`Servo SG90` (`GPIO 23`)**: Dikosongkan (`ENABLE_SERVO = false`), indikasi suhu tinggi dialihkan ke `LED4 Biru`.
* **`PIR` (`GPIO 34`)**: Dilepas agar pin analog `GPIO 34` dapat dipakai oleh probe *Soil Moisture*.
* **`MQ-2` (`GPIO 36`), `BME280`, & `7-Segment`**: Tidak digunakan pada alur utama karena di luar fokus penyiraman tanaman dan display sudah diwakili layar `OLED 0.96"`.

### 3.4 Skema Sambungan Kabel Jumper & Breadboard (Pin-ke-Pin)

| Fungsi | Pin ESP32 | Jalur Sambungan via Breadboard & Kabel Jumper |
| :--- | :---: | :--- |
| **Suhu & RH (`DHT11`)** | `GPIO 32` | `VCC → Rel 3.3V`, `GND → Rel GND`, `DATA → GPIO 32` (diletakkan dekat daun) |
| **Kelembapan Tanah (Probe)** | `GPIO 34` *(atau Pot `35`)* | `VCC → Rel 3.3V`, `GND → Rel GND`, `AOUT → GPIO 34` (set `PIN_POT_SOIL 34`, `POT_INVERTED true`) |
| **Intensitas Cahaya (`LDR`)** | `GPIO 39` | Tetap terpasang pada PCB Trainer Kit (`ADC1`) |
| **Level Air (`HC-SR04`)** | `Trig 5`, `Echo 18` | `VCC → Rel 5V`, `GND → Rel GND`, `Trig → GPIO 5`, `Echo → GPIO 18` (di bibir gelas air) |
| **Pompa Mini `5V` (via Relay)** | `GPIO 19` | `+5V → Terminal COM Relay`, `Terminal NO Relay → Pompa (+)`, `Pompa (−) → Rel GND` |
| **Grow Light Tambahan** | `GPIO 2` | `GPIO 2 → Resistor 220 Ω → LED (+)`, `LED (−) → Rel GND` |
| **Servo (`SG90`)** | `GPIO 23` | **Tidak dipasang / dikosongkan** (`ENABLE_SERVO = false`) |

**Aturan Teknis Kritis (`PRD.md` Bagian 5.C):**
1. Seluruh sensor analog wajib berada pada **`ADC1` (`GPIO 32–39`)** karena `ADC2` nonaktif saat Wi-Fi ESP32 bekerja.
2. Jika pompa celup `5V` menyebabkan ESP32 *reset* saat menyala, pisahkan catu daya `+5V` pompa menggunakan *powerbank/charger* terpisah pada rel Breadboard, **namun kabel `GND` wajib disatukan** dengan `GND` ESP32.
3. Jangan menekan **`Button4` (`GPIO 12` — pin *strapping*)** saat *boot* atau *upload* program.

---

## BAB IV. DESAIN 3D RANGKAIAN PERANGKAT IoT

Visualisasi 3D berikut dirancang langsung berdasarkan `PRD.md` v2.0 dan tersedia pula dalam bentuk model 3D interaktif yang dapat diputar 360°, di-*zoom*, dan diuji skenarionya (`TC-04`–`TC-07`) melalui browser di [desain_3d_interaktif.html](./desain_3d_interaktif.html).

1. **Rangkaian Utuh Perangkat IoT — Mode A (Lengkap):**
   ![Desain 3D Rangkaian Utuh Mode A](./assets/desain_3d_prototipe_tanaman_kecil.png)
2. **Skema 3D Pengkabelan Pin-ke-Pin Breadboard & Kabel Jumper:**
   ![Skema 3D Pengkabelan Breadboard dan Jumper](./assets/desain_3d_wiring_breadboard_jumper.png)
3. **Konfigurasi Mode B Darurat (0 Belanja Alat Tambahan):**
   ![Desain 3D Mode B Darurat](./assets/desain_3d_mode_darurat_prd.png)

---

## BAB V. LOGIKA SISTEM, JARINGAN LOKAL & ANTARMUKA PENGGUNA

### 5.1 Akuisisi Data & Aturan Otomasi (`PRD.md` Bagian 6)
ESP32 membaca 5 parameter inti setiap **`2000 ms` (2 detik)** dengan rata-rata 5 sampel pembacaan ADC: **Kelembapan Tanah (`%`)**, **Level Air Wadah (`%`)**, **Suhu Udara (`°C`)**, **Kelembapan Udara (`% RH`)**, dan **Intensitas Cahaya (`%`)**.

Nilai ambang batas awal tersimpan permanen pada **Flash NVS (`<Preferences.h>`)**: `minSoil = 40%`, `maxTemp = 31.0 °C`, `minLight = 35%`, dan batas air minimum tetap `15%`.

* **Mode `AUTO`:**
  1. **Penyiraman Otomatis:** Jika `soil < minSoil` **DAN** `tankLevel >= 15%` → `Relay (GPIO 19)` ON + `LED3 Hijau` ON (menyiram pot).
  2. **Proteksi Pompa Kering:** Jika `tankLevel < 15%` → pompa otomatis dikunci `OFF`, dan jika tanah kering maka `Buzzer + LED1 Merah` berbunyi.
  3. **Pencahayaan Tanaman:** Jika `light < minLight` → `LED2 Kuning` (*Grow Light*) ON.
  4. **Peringatan Suhu Tinggi (Tanpa Servo):** Jika `temp > maxTemp` → `LED4 Biru` ON.
  5. **Alarm Kondisi Kritis:** Jika `(soil < minSoil && tankLevel < 15%)` **ATAU** `temp >= maxTemp + 2.0 °C` **ATAU** `(temp > maxTemp && soil < minSoil)` → `Buzzer (GPIO 13)` + `LED1 Merah (GPIO 4)` ON.
* **Mode `MANUAL`:** Pengguna mengambil alih pompa, *grow light*, indikator suhu, dan *buzzer* lewat antarmuka Web maupun `Button1–Button4` (proteksi air habis tetap menjaga keamanan pompa).

### 5.2 Prioritas Status Kondisi Sistem (Pemenuhan Poin B.5 Soal)

| Prioritas | Kondisi Pemicu | Level | Teks Status Sistem |
| :-: | :--- | :---: | :--- |
| 1 | Tanah kering (`< minSoil`) & air wadah habis (`< 15%`) | `CRITICAL` | `KRITIS - Tanah Kering & Air Habis` |
| 2 | Suhu ekstrem (`>= maxTemp + 2°C`) atau (suhu tinggi & tanah kering) | `CRITICAL` | `KRITIS - Suhu Panas & Tanah Kering` |
| 3 | Tanah kering & cahaya kurang | `ACTIVE` | `MENYIRAM & GROW LIGHT AKTIF` |
| 4 | Tanah kering (air cukup) | `ACTIVE` | `MENYIRAM - Tanah Kering` |
| 5 | Suhu udara di atas `maxTemp` | `ACTIVE` | `SUHU TINGGI - Peringatan Aktif` |
| 6 | Cahaya di bawah `minLight` | `ACTIVE` | `GROW LIGHT AKTIF - Cahaya Kurang` |
| 7 | Mode `MANUAL` dengan aktuator menyala | `ACTIVE` | `KONTROL MANUAL AKTIF` |
| 8 | Seluruh parameter berada pada rentang ideal | `NORMAL` | `NORMAL - Tanaman Terpantau Baik` |

### 5.3 Jaringan Lokal Tanpa Internet & Antarmuka Pengguna (`PRD.md` Bagian 7 & 8)
* **Topologi Jaringan (`WIFI_AP_STA`):** ESP32 terhubung ke Hotspot HP/Router lokal sekaligus memancarkan Access Point mandiri **`SmartGreenhouse-ESP32`** (sandi `12345678`, IP **`192.168.4.1`**) sehingga tidak membutuhkan internet.
* **REST API HTTP Port `80` (JSON + CORS):** `GET /` (halaman ringkas tertanam untuk buka cepat dari HP), `GET /api/status` (polling 2 detik), `POST/GET /api/control` (`mode`, `pump`, `fan` [indikator LED4], `growLight`, `buzzer`), dan `POST/GET /api/threshold` (`maxTemp`, `minSoil`, `minLight`).
* **Antarmuka Ganda:**
  1. **Web Dashboard HP/Laptop (*Offline-First*):** Menampilkan judul project, 5 kartu sensor + satuan, banner status berwarna, jam *Pembaruan Terakhir* & badge koneksi, grafik *real-time*, *Event Log*, ekspor CSV, kontrol `AUTO`/`MANUAL`, form ubah *threshold*, serta mode simulasi.
  2. **Layar `OLED 0.96"` Lokal (8 Baris):** Menampilkan IP aktif, IP AP, suhu, RH, cahaya, tanah, status aktuator, serta mode & level status langsung di atas meja.

---

## BAB VI. RENCANA PENGUJIAN, JADWAL & PENUTUP

### 6.1 Rencana Pengujian & Demonstrasi UAS (`TC-01`–`TC-08`)

| ID Uji | Poin Soal | Prosedur Pengujian di Meja Demo | Kriteria Keberhasilan (*Pass Criteria*) |
| :-: | :---: | :--- | :--- |
| **TC-01** | `D.1` | Nyalakan Hotspot & ESP32; cek layar OLED dan Web Dashboard | ESP32 memperoleh IP lokal, dashboard `TERHUBUNG`, AP `SmartGreenhouse-ESP32` aktif |
| **TC-02** | `D.3` | Amati antarmuka Web selama 10 detik tanpa *refresh* manual | Jam *Pembaruan Terakhir* & grafik bertambah otomatis setiap 2 detik |
| **TC-03** | `D.2` | Tancapkan probe ke tanah kering lalu siram hingga lembap *(atau putar Pot di Mode B)* | Nilai kelembapan tanah (`%`) berubah nyata di OLED & layar HP |
| **TC-04** | `D.2, D.5` | Buat tanah kering (`< 40%`) saat air gelas cukup (`>= 15%`) | Relay klik ON, `LED3` hijau menyala, pompa menyiram pot, status `MENYIRAM - Tanah Kering`; berhenti saat basah |
| **TC-05** | `D.2, D.5` | Kurangi air gelas hingga `< 15%` saat tanah kering | Pompa terkunci `OFF` (proteksi), `Buzzer + LED1` aktif, status `KRITIS - Tanah Kering & Air Habis` |
| **TC-06** | `D.2, D.5` | Tutup sensor `LDR` hingga cahaya `< 35%` | `LED2` kuning (*Grow Light*) menyala, status `GROW LIGHT AKTIF - Cahaya Kurang` |
| **TC-07** | `D.2, D.5` | Hangatkan `DHT11` hingga `> 31 °C` lalu `>= 33 °C` | `LED4` biru menyala (tanpa Servo); saat `>= 33 °C` alarm `Buzzer + LED1` aktif (`KRITIS`) |
| **TC-08** | `D.4, B.4` | Ubah ke mode `MANUAL`, tekan tombol di Web HP & `Button2–4` | Aktuator merespons langsung dan status antarmuka cocok dengan kondisi fisik perangkat |

### 6.2 Jadwal Pelaksanaan & Target Penyelarasan (Menuju 13 Desember 2026)

| Tahap | Kegiatan Utama | Target Luaran |
| :---: | :--- | :--- |
| **1** | Finalisasi konsep, `PRD.md` v2.0, desain 3D, dan proposal | `PRD.md`, `desain_3d_interaktif.html`, & Proposal `.docx` *(selesai)* |
| **2** | Penyelarasan firmware ESP32, Web Dashboard, & draf laporan ke `PRD.md` v2.0 | Kode `.ino`, `web-dashboard/`, & `DRAFT_LAPORAN_UAS.md` seragam tanpa Servo/PIR/MQ-2 |
| **3** | Perakitan prototipe meja (Trainer Kit + Breadboard + Jumper + Pot & Gelas Air) & kalibrasi | Prototipe fisik berjalan stabil (Mode A atau Mode B) |
| **4** | Eksekusi uji `TC-01`–`TC-08`, dokumentasi screenshot & foto, lalu pengumpulan | Pengumpulan via Google Form sebelum **13 Desember 2026** & presentasi **14–26 Desember 2026** |

### 6.3 Penutup
Dengan memfokuskan rancangan pada **Penyiraman Tanaman Otomatis dan Pemantauan Iklim Mikro Mini Greenhouse tanpa Servo**, prototipe ini dapat dibangun secara hemat dengan perangkat yang tersedia, mudah didemonstrasikan pada objek tanaman nyata, serta memenuhi seluruh komponen penilaian Project Akhir UAS Internet of Things (IoT).
