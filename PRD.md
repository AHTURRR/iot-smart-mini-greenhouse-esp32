# Product Requirements Document (PRD)
## Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32 dan Antarmuka Web Lokal

---

## 1. Identitas Dokumen & Ringkasan Eksekutif

| Atribut | Keterangan |
| :--- | :--- |
| **Judul Project** | Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32 dan Antarmuka Web Lokal |
| **Tema (Poin B.1 soal)** | Penyiraman tanaman otomatis + monitoring iklim mikro mini greenhouse |
| **Versi Dokumen** | `v3.0` (prototipe mini greenhouse dengan atap servo) |
| **Konteks** | Project Akhir UAS Internet of Things (IoT) |
| **Bentuk Pengerjaan** | Kelompok |
| **Batas Pengumpulan** | 13 Desember 2026 (https://forms.gle/zSMZjjftbosrUN1Q6) |
| **Jadwal Presentasi** | 14 – 26 Desember 2026 |
| **Platform** | ESP32 DevKitC V4 pada All-in-One Trainer Kit ESP32 V4 |
| **Antarmuka** | Web Dashboard lokal (HTML/CSS/JS offline) + web server tertanam di ESP32 (port 80) |

### Ringkasan Eksekutif
Sistem ini menjadi prototipe mini greenhouse: ESP32 memantau kelembapan tanah, level air, suhu, kelembapan udara, dan cahaya; mengendalikan pompa; serta membuka/menutup atap mini dengan servo. Atap bergerak otomatis berdasarkan intensitas cahaya LDR atau dikendalikan manual dari dashboard. Data dapat dipantau lewat Wi-Fi lokal dari HP/laptop tanpa internet.

Prototipe menggunakan Trainer Kit, breadboard, satu pot kecil, wadah air setinggi sekitar 16 cm, pompa mini, dan rangka mini greenhouse dengan atap berengsel yang digerakkan servo. Sistem dapat didemokan lebih dahulu dalam mode simulasi melalui indikator dan dashboard.

---

## 2. Latar Belakang, Rumusan Masalah, Tujuan & Cakupan

### A. Latar Belakang
Penyiraman manual sering terlambat, berlebihan, atau terlupa, sehingga tanaman layu atau pompa/air terbuang. Penyiraman berbasis kondisi nyata tanah (bukan jadwal) lebih tepat, dan jaringan Wi-Fi lokal membuat sistem bisa dipantau tanpa internet.

### B. Rumusan Masalah
1. Bagaimana membaca kelembapan tanah, level air, suhu, kelembapan udara, dan cahaya di sekitar tanaman memakai ESP32?
2. Bagaimana menyirami otomatis hanya saat perlu, sekaligus melindungi pompa dari kondisi air habis?
3. Bagaimana menampilkan data dan mengendalikan sistem dari HP/laptop lewat Wi-Fi lokal tanpa internet?

### C. Tujuan
1. Membuat miniatur greenhouse yang menunjukkan bagaimana sensor, pengendali, dashboard, dan aktuator bekerja sebagai satu sistem IoT.
2. Menyiram media tanam kecil berdasarkan kelembapan tanah dengan pulsa singkat, jeda resap, dan perlindungan saat air wadah rendah.
3. Menggerakkan atap mini menggunakan servo agar paparan cahaya dapat diatur otomatis berdasarkan LDR serta secara manual dari dashboard.
4. Memantau lima parameter lingkungan dari web lokal dan OLED serta menyediakan mode AUTO/MANUAL.
5. Menyediakan prototipe edukasi yang bisa diuji per komponen dan didemokan tanpa layanan internet.

### D. Gambaran Sistem dan Alur Penggunaan
Prototipe merepresentasikan greenhouse skala meja, bukan greenhouse produksi. Satu pot berada di dalam rangka ringan; probe ditanam di media, DHT11 ditempatkan dekat tanaman, LDR menghadap area cahaya yang masuk, dan HC-SR04 menghadap permukaan air di wadah. Pompa mengambil air dari wadah dan menyalurkannya melalui selang ke pot. Servo membuka atau menutup panel atap berengsel.

Alur kerjanya:
1. ESP32 mulai membaca sensor dan membuat jaringan Wi-Fi lokal. Pengguna membuka dashboard dari HP/laptop melalui alamat ESP32.
2. Dashboard menampilkan nilai sensor, waktu pembaruan, mode operasi, status air, status pompa, dan status atap. OLED memberi ringkasan di perangkat.
3. Pada AUTO, kelembapan tanah memicu pompa hanya jika tanah melewati ambang kering dan air cukup. Pompa menyala selama 1 detik, lalu OFF selama 5 detik agar air meresap dan sensor dapat membaca perubahan sebelum pulsa berikutnya.
4. Pada AUTO atap, LDR menentukan permintaan buka/tutup dengan dua ambang yang memiliki histeresis. Servo hanya bergerak ke posisi target, bukan berputar terus-menerus.
5. Pada MANUAL, operator menguji aktuator dari dashboard atau tombol yang tersedia. Proteksi air rendah tetap memblokir pompa; perintah atap tetap dibatasi sudutnya.
6. Jika sensor gagal dibaca, sistem menandai datanya tidak valid dan menghindari keputusan otomatis berisiko berdasarkan nilai yang hilang.

### E. Batas dan Asumsi Prototipe
- Tinggi wadah nominal 16 cm adalah tinggi fisik wadah. Persentase level air harus dikalibrasi berdasarkan jarak aktual HC-SR04 ke permukaan saat penuh dan saat batas minimum; tinggi wadah saja tidak menentukan jarak sensor.
- Persentase kelembapan tanah merupakan hasil kalibrasi probe pada media yang dipakai. Angka tersebut indikator relatif untuk pot ini, bukan pengukuran kadar air universal.
- LDR membaca intensitas relatif di lokasi pemasangan. Ambang buka/tutup perlu ditentukan dengan mencoba kondisi cahaya nyata; logika ini tidak mengukur kebutuhan fotosintesis secara presisi.
- Servo mengatur panel atap ringan untuk demonstrasi. Rangka tidak tahan hujan/angin dan prototipe bukan perangkat luar ruang.
- Simulasi tanpa pompa/servo nyata hanya boleh menyatakan status perintah atau indikator LED; jangan menyebut gerakan atau aliran air fisik telah terjadi.

### D. Cakupan
| Kategori | Isi |
| :--- | :--- |
| **Goals (dalam cakupan)** | Lima parameter sensor, pompa via relay, atap mini bergerak via servo, grow light (LED2), indikator suhu tinggi (LED4), alarm, mode AUTO/MANUAL, konfigurasi tersimpan NVS, dashboard web dan OLED. |
| **Non-Goals (sengaja dikeluarkan)** | PIR, MQ-2, dan BME280. Prototipe meja ini tidak mengklaim kendali suhu presisi atau ketahanan cuaca. |
| **Anti-Goals** | Tidak boleh ada angka, kartu, atau tombol di dashboard/laporan yang perangkat fisiknya tidak dipakai saat demo. Tidak mengklaim hasil uji lapangan yang belum dilakukan. |

---

## 3. Matriks Kepatuhan terhadap Soal Project Akhir UAS

| Butir Soal | Persyaratan | Pemenuhan dalam Sistem |
| :--- | :--- | :--- |
| **A** | Sistem IoT ESP32: baca sensor, kirim lewat jaringan, tampil di web/Android | ESP32 + 5 sensor inti + web dashboard via Wi-Fi lokal |
| **B.1** | ESP32 + tema (penyiraman tanaman otomatis) | Tema persis disebut dalam soal |
| **B.2** | Terhubung jaringan lokal; internet tidak wajib | Mode `WIFI_AP_STA`: hotspot HP + AP mandiri `SmartGreenhouse-ESP32` (`192.168.4.1`) |
| **B.3** | Antarmuka web/Android, data tampil dan update otomatis | Web dashboard polling `/api/status` tiap 2 detik |
| **B.4** | Aktuator: jelaskan mekanisme otomatis/lewat antarmuka | Pompa (relay), servo atap, grow light, indikator suhu, alarm; AUTO berbasis sensor dan MANUAL via web/tombol |
| **B.5** | Judul, nilai + satuan, status sistem, waktu update/indikator koneksi | Header judul, 5 kartu sensor + satuan, banner status berwarna, jam "Pembaruan Terakhir" + badge koneksi |
| **C.1** | Prototipe berfungsi | Trainer Kit + breadboard + pot tanaman + gelas air |
| **C.2** | Kode ESP32 + web | `firmware/.../smart_greenhouse_esp32.ino`, `web-dashboard/` |
| **C.3** | Laporan 6 butir | `docs/DRAFT_LAPORAN_UAS.md` dan `.docx` |
| **D.1–D.5** | Demo koneksi, sensor berubah, data tampil, status sesuai, aktuator bekerja | Test case `TC-01`–`TC-08` (Bagian 10) |
| **E** | Bobot: 15 / 25 / 25 / 15 / 10 / 10 = 100% | Lihat tabel sasaran di bawah |

| Aspek Penilaian | Bobot | Strategi |
| :--- | :---: | :--- |
| Kesesuaian rancangan dengan tujuan | 15% | Satu cerita jelas: penyiraman otomatis; fitur di luar konteks dikeluarkan |
| Keberfungsian perangkat, sensor, aktuator | 25% | Semua sensor yang tampil terukur nyata; relay/pompa menyiram pot |
| Integrasi jaringan dan pengiriman data | 25% | Wi-Fi lokal + AP cadangan, REST JSON, update 2 detik |
| Fungsi dan kemudahan antarmuka | 15% | Dashboard responsif HP, banner status, kontrol AUTO/MANUAL |
| Kelengkapan laporan dan kode | 10% | PRD, panduan, laporan, kode terdokumentasi |
| Presentasi dan demonstrasi | 10% | Skenario uji bisa dipicu di meja dalam hitungan detik |

---

## 4. Spesifikasi Perangkat Keras

### A. Komponen Inti dari Trainer Kit ESP32 V4 (sudah tersedia)

| Komponen | Pin GPIO | Peran |
| :--- | :---: | :--- |
| ESP32 DevKitC V4 | — | Pengendali, Wi-Fi, web server |
| DHT11 | 32 | Suhu (°C) dan kelembapan udara (% RH) di dekat daun |
| LDR | 39 (ADC1) | Intensitas cahaya (%) |
| HC-SR04 | Trig 5, Echo 18 | Level air wadah (%) |
| Relay 5V | 19 | Saklar pompa (terminal COM/NO) |
| LED3 hijau | 26 | Indikator pompa aktif |
| LED2 kuning | 2 | Grow light / indikator cahaya kurang |
| LED4 biru | 27 | Indikator suhu tinggi (pengganti servo) |
| Servo SG90 eksternal | GPIO 23 | Membuka dan menutup atap mini greenhouse |
| LED1 merah + Buzzer | 4 / 13 | Alarm kondisi kritis |
| Button1–4 | 33 / 25 / 14 / 12 | Mode AUTO/MANUAL, grow light, pompa, indikator suhu |
| OLED 0.96" SSD1306 | SDA 21, SCL 22 | Tampilan lokal: IP, sensor, status |
| Potensiometer | 35 (ADC1) | Pengganti sensor tanah (mode darurat) |

### B. Komponen Tambahan Prototipe (sederhana)

| Komponen | Jumlah | Keterangan |
| :--- | :---: | :--- |
| Breadboard | 1 | Pusat percabangan 3.3V, 5V, GND, sinyal |
| Kabel jumper (M-M, M-F, F-F) | secukupnya | Memperpanjang sensor ke tanaman |
| Pot kecil + tanaman kecil | 1 | Objek yang dipantau |
| Gelas/botol air 15–20 cm | 1 | Wadah air; HC-SR04 di bibir gelas |
| Probe soil moisture (kapasitif) | 1 | Ke GPIO 34 |
| Pompa celup mini 5V + selang | 1 (opsional) | Dihubungkan lewat COM-NO relay |
| LED + resistor 220 Ω | 1 (opsional) | Grow light tambahan di GPIO 2 |
| Servo SG90 + engsel/linkage | 1 | Penggerak atap ringan |
| Catu 5 V untuk servo | 1 | Disarankan terpisah dari ESP32; GND disatukan |
| Rangka mini greenhouse | 1 | Rangka ringan dengan atap berengsel |

**Dua mode kesiapan alat**
- **Mode A (lengkap):** probe tanah di GPIO 34 + pompa mini. Penyiraman nyata.
- **Mode B (darurat, tanpa belanja):** potensiometer GPIO 35 sebagai sensor tanah; relay berbunyi klik dan LED3 menyala sebagai bukti aktuator pompa.

### C. Komponen yang Dinonaktifkan
| Komponen | Alasan |
| :--- | :--- |
| Servo SG90 (GPIO 23) | Digunakan untuk atap; LED4 tetap menjadi indikator suhu tinggi. |
| PIR (GPIO 34) | Tidak relevan; pin dipakai probe tanah. |
| MQ-2 (GPIO 36), BME280 | Di luar konteks penyiraman. |
| 7-segment | Digantikan OLED. |

---

## 5. Arsitektur Sistem & Skema Sambungan

### A. Diagram Blok

```mermaid
flowchart LR
    subgraph Tanaman["Area Tanaman (via kabel jumper)"]
        SOIL["Probe Tanah (GPIO 34)"]
        DHT["DHT11 (GPIO 32)"]
        SONAR["HC-SR04 (GPIO 5 / 18)"]
        PUMP["Pompa Mini 5V + Selang"]
    end
    subgraph Board["Trainer Kit ESP32 V4"]
        LDR["LDR (GPIO 39)"]
        ESP["ESP32: AUTO/MANUAL, NVS, Web Server :80"]
        RELAY["Relay (GPIO 19) + LED3"]
        LED2["LED2 Grow Light (GPIO 2)"]
        LED4["LED4 Suhu Tinggi (GPIO 27)"]
        BUZZ["Buzzer + LED1 (GPIO 13 / 4)"]
        OLED["OLED (GPIO 21 / 22)"]
        BTN["Button1-4"]
    end
    WEB["Web Dashboard di HP / Laptop"]
    SOIL --> ESP
    DHT --> ESP
    SONAR --> ESP
    LDR --> ESP
    BTN --> ESP
    ESP --> RELAY
    RELAY --> PUMP
    ESP --> LED2
    ESP --> LED4
    ESP --> SERVO[Servo GPIO 23]
    SERVO --> ROOF[Atap berengsel mini greenhouse]
    ESP --> BUZZ
    ESP --> OLED
    ESP <-->|"Wi-Fi lokal, HTTP JSON"| WEB
```

### B. Skema Sambungan Kabel Jumper

| Fungsi | Pin ESP32 | Sambungan |
| :--- | :---: | :--- |
| DHT11 | GPIO 32 | VCC 3.3V, GND, DATA ke GPIO 32 |
| Probe tanah | GPIO 34 | VCC 3.3V, GND, AOUT ke GPIO 34 |
| HC-SR04 | Trig 5 / Echo 18 | VCC 5V, GND |
| Pompa mini | GPIO 19 (relay) | 5V ke COM, NO ke pompa (+), pompa (−) ke GND |
| Grow light | GPIO 2 | Resistor 220 Ω ke LED (+), LED (−) ke GND |
| Servo atap | GPIO 23 (sinyal) | Servo V+ dari catu 5 V yang memadai; GND servo dan ESP32 disatukan |
| LDR | GPIO 39 | Tetap di board |

### C. Aturan Teknis
1. Semua sensor analog wajib di **ADC1** (GPIO 32–39); ADC2 tidak bisa dipakai saat Wi-Fi aktif.
2. Memakai probe di GPIO 34: set `PIN_POT_SOIL` ke `34`. Probe kapasitif umumnya bernilai tinggi saat kering, jadi set `POT_INVERTED true`.
3. Kalibrasi wadah air 16 cm: ukur jarak sensor ke permukaan saat penuh dan kosong; simpan titik penuh/kosong dari dashboard. Jarak sensor tidak selalu sama dengan tinggi wadah jika sensor dipasang di atas bibir wadah.
4. Jangan memberi daya servo dari pin 3V3 ESP32. Gunakan catu 5 V dengan arus memadai untuk servo dan satukan GND; uji mekanisme tanpa beban terlebih dahulu.
5. Batasi sudut servo secara mekanis dan di firmware agar atap tidak menekan rangka. Gunakan linkage ringan, hindari jari pada engsel, dan jangan paksa servo mencapai mechanical stop.
6. Jika pompa atau servo membuat ESP32 reset, pisahkan catu beban dan satukan GND dengan board.
7. Jangan menekan Button4 (GPIO 12, pin strapping) saat upload atau boot.

### D. Desain 3D
- [Meja rangkaian utuh Mode A](docs/assets/desain_3d_prototipe_tanaman_kecil.png)
- [Skema pengkabelan pin-ke-pin breadboard & jumper](docs/assets/desain_3d_wiring_breadboard_jumper.png)
- [Mode B darurat tanpa belanja alat](docs/assets/desain_3d_mode_darurat_prd.png)
- [Viewer 3D interaktif](docs/desain_3d_interaktif.html)

> Gambar 3D adalah ilustrasi konsep, bukan gambar teknik berskala.

---

## 6. Kebutuhan Fungsional

### FR-01 Akuisisi Data
Sensor dibaca setiap **2000 ms** (analog dirata-rata 5 sampel). Data dan satuan:

| Data | Satuan | Sumber |
| :--- | :---: | :--- |
| Kelembapan tanah | % (0–100) | Probe GPIO 34 (atau potensiometer GPIO 35) |
| Level air wadah | % (0–100) | HC-SR04 |
| Suhu udara | °C | DHT11 |
| Kelembapan udara | % RH | DHT11 |
| Intensitas cahaya | % (0–100) | LDR |

### FR-02 Kendali Otomatis (AUTO), Profil Tanaman & VPD Adaptif (Opsi 1)
Threshold awal tersimpan permanen di Flash NVS (`<Preferences.h>`). Pengguna dapat memilih **1-Klik Profil Tanaman** dari Web Dashboard:

| Profil | Mulai Siram (`minSoil`) | Berhenti Siram (`stopSoil`) | Suhu Maks (`maxTemp`) | Cahaya Min (`minLight`) | Kuota Terang/Hari |
| :--- | :---: | :---: | :---: | :---: | :---: |
| `SELADA` (Sayur Daun) | `55%` | `72%` | `29.0 °C` | `45%` | `14.0 jam` |
| `CABAI` *(Default)* | `40%` | `60%` | `31.0 °C` | `35%` | `12.0 jam` |
| `SUKULEN` (Kaktus) | `20%` | `35%` | `34.0 °C` | `30%` | `10.0 jam` |

**Perhitungan Agronomi `VPD` (*Vapor Pressure Deficit*, `kPa`) dari `DHT11` (Rumus Tetens):**
- `SVP = 0.6108 * exp((17.27 * T) / (T + 237.3))` dan `VPD = SVP * (1 - RH/100)`.
- `VPD > 1.5 kPa` (*Stres Transpirasi*): ambang siram efektif dinaikkan **`+5%`** (`effectiveMinSoil = minSoil + 5`).
- `VPD < 0.4 kPa` (*Udara Lembap*): ambang siram diturunkan **`-3%`** agar akar tidak terlalu basah.
- `0.4 – 1.5 kPa` (*Zona Ideal*): memakai ambang normal (`0%`).

**Aturan otomasi:**
1. **Penyiraman *Closed-Loop* (*Pulse & Soak*) + *Self-Diagnostic*:** Saat `soil < effectiveMinSoil` **dan** `tankLevel >= 15%`, pompa menyiram bertahap (**5 detik `PULSING`** → **5 detik `SOAKING` / jeda resap**) hingga `soil >= effectiveStopSoil`. Jika setelah **3 siklus berturut-turut** kelembapan tanah tidak naik minimal **`+3%`**, sistem otomatis mengunci pompa (**`FAULT-LOCK`**) dan membunyikan alarm **`ANOMALI IRIGASI - Cek Selang / Pompa / Probe`** (bisa di-reset lewat tombol **`Reset Anomali`** di HP atau ganti mode).
2. **Proteksi pompa kering:** `tankLevel < 15%` → pompa dipaksa OFF, alarm aktif.
3. **Grow light & Fase Cahaya Harian:** `light < minLight` → LED2 ON, **kecuali** akumulasi jam terang 24 jam sudah mencapai kuota profil (`lightRestActive = true` agar tanaman punya fase gelap istirahat).
4. **Atap otomatis:** saat mode AUTO, cahaya di bawah ambang buka yang dapat diatur (`roofOpenBelow`, nilai awal 35%) membuka atap ke sudut terbatas yang dikonfigurasi; cahaya di atas ambang tutup (`roofCloseAbove`, nilai awal 45%) menutup atap. Selisih ambang mencegah servo bolak-balik ketika nilai LDR berfluktuasi. Jika sensor cahaya tidak valid, servo mempertahankan posisi terakhir dan dashboard menandai sensor tidak tersedia.
5. **Prioritas keselamatan:** atap memiliki posisi aman saat boot (tertutup, setelah servo diinisialisasi) dan batas sudut terbuka/tertutup yang dapat dikonfigurasi. Manual override dari dashboard mengalihkan kontrol atap ke MANUAL sampai pengguna memilih AUTO kembali. Data sensor suhu tetap ditampilkan; aksi atap berbasis cahaya pada versi prototipe, bukan klaim ventilasi suhu.
4. **Suhu tinggi:** `temperature > maxTemp` → LED4 ON.
5. **Alarm kritis:** `(soil < effectiveMinSoil dan tankLevel < 15%)`, atau `temperature >= maxTemp + 2`, atau `(temperature > maxTemp dan soil < effectiveMinSoil)` → Buzzer + LED1 ON.

### FR-02B Edge Machine Learning Ringan (Opsi 2 — Berjalan Offline di ESP32)
1. **Prediksi Waktu Kering (*Online Linear Regression*):** ESP32 menyimpan *sliding window* 20 sampel terakhir kelembapan tanah (tiap 3 detik = jendela 60 detik), menghitung laju pengeringan (`%/menit`) dengan *Ordinary Least Squares*, lalu memprediksi sisa waktu menuju batas siram (`timeToDryMin`) beserta tren (`MENGERING`, `MEMBASAH`, `STABIL`, `SUDAH_KERING`).
2. **Deteksi Anomali Sensor (*Z-Score*):** Sebelum memasukkan sampel baru, ESP32 menghitung `zScore = (soilNow - mean) / max(stdDev, 2.0)`. Jika `|zScore| >= 3.0` dan perubahan mendadak `>= 15%`, sistem memicu peringatan **`ANOMALI PROBE`** (*drop* atau lonjakan mendadak akibat probe tercabut/kabel longgar) dan mencatatnya di Event Log & CSV.

### FR-02C Analitik Kesehatan Tanaman & Kalibrasi Zero-Code dari HP (Opsi 3)
1. **Plant Health Score (`0–100` / Grade `A–D`) & Saran Otomatis:** ESP32 menghitung skor kondisi tanaman secara *real-time* dari kesesuaian 5 sensor + status anomali/fault, disertai rekomendasi tindakan bahasa manusia di layar HP.
2. **Statistik Irigasi & Prediksi Cadangan Air:** Menghitung otomatis jumlah penyiraman (`wateringCount`), total durasi pompa aktif (`detik`), estimasi volume air terpakai (`~18 mL/detik`), serta estimasi sisa siklus siram dari level air wadah (`HC-SR04`), semuanya ikut terekam pada ekspor **CSV**.
3. **Kalibrasi Probe Tanah *Zero-Code* 2-Tombol (NVS):** Pengguna cukup menekan tombol **`Set Kering (0%)`** dan **`Set Basah (100%)`** langsung dari HP (`POST /api/threshold?calibSoil=dry|wet|reset`); nilai `adcDry` dan `adcWet` langsung tersimpan permanen di Flash NVS tanpa *compile/upload* ulang kode Arduino.

### FR-03 Kendali Manual
Mode MANUAL dipilih dari web atau Button1. Pompa, grow light, indikator suhu, dan buzzer mengikuti perintah pengguna (web atau Button2–4) hingga kembali ke AUTO. Proteksi pompa kering tetap berlaku.

### FR-03A Kendali Atap Mini Greenhouse
- Servo GPIO 23 menggerakkan atap ringan melalui engsel/linkage. Dashboard menampilkan mode atap (`AUTO`/`MANUAL`) dan status (`TERBUKA`, `TERTUTUP`, `BERGERAK`).
- Pada AUTO, LDR memakai dua ambang dengan histeresis: cahaya rendah meminta atap terbuka agar cahaya masuk; cahaya tinggi meminta atap tertutup untuk mengurangi paparan langsung. Ambang awal 35%/45% perlu dikalibrasi pada miniatur.
- Dashboard menyediakan tombol Buka, Tutup, dan AUTO. Perintah manual menahan posisi target sampai AUTO diaktifkan kembali.
- Batasi sudut buka/tutup dan beri jeda minimum antarperintah. Jika LDR tidak valid, pertahankan posisi terakhir. Uji servo tanpa beban sebelum memasang atap ringan.

### FR-04 Status Kondisi Sistem

| Prioritas | Kondisi | Level | Teks status |
| :-: | :--- | :---: | :--- |
| 1 | Tanah kering dan air habis | `CRITICAL` | KRITIS - Tanah Kering & Air Habis |
| 2 | Suhu ≥ maxTemp+2 atau (suhu tinggi dan tanah kering) | `CRITICAL` | KRITIS - Suhu Panas & Tanah Kering |
| 3 | Tanah kering dan cahaya kurang | `ACTIVE` | MENYIRAM & GROW LIGHT AKTIF |
| 4 | Tanah kering | `ACTIVE` | MENYIRAM - Tanah Kering |
| 5 | Suhu tinggi | `ACTIVE` | SUHU TINGGI - Peringatan Aktif |
| 6 | Cahaya kurang | `ACTIVE` | GROW LIGHT AKTIF - Cahaya Kurang |
| 7 | MANUAL dengan aktuator menyala | `ACTIVE` | KONTROL MANUAL AKTIF |
| 8 | Semua normal | `NORMAL` | NORMAL - Tanaman Terpantau Baik |

### FR-05 Alur Logika

```mermaid
flowchart TD
    A["Mulai: baca sensor tiap 2 detik"] --> B{"Mode AUTO?"}
    B -- "Tidak" --> M["Aktuator mengikuti perintah web / tombol"]
    B -- "Ya" --> C{"Tanah < minSoil?"}
    C -- "Ya" --> D{"Air >= 15%?"}
    D -- "Ya" --> E["Pompa ON + LED3"]
    D -- "Tidak" --> F["Pompa OFF + alarm air habis"]
    C -- "Tidak" --> G["Pompa OFF"]
    E --> H{"Cahaya < minLight?"}
    F --> H
    G --> H
    H -- "Ya" --> I["LED2 Grow Light ON"]
    H -- "Tidak" --> J["LED2 OFF"]
    I --> K{"Suhu > maxTemp?"}
    J --> K
    K -- "Ya" --> L["LED4 ON"]
    K -- "Tidak" --> N["LED4 OFF"]
    L --> O["Hitung status + alarm kritis"]
    N --> O
    M --> O
    O --> P["Perbarui OLED dan JSON API"]
```

---

## 7. Jaringan Lokal & Kontrak REST API

### A. Topologi & Ketahanan Edge-Resilient (Opsi 4)
- **Mode** `WIFI_AP_STA` (STA-First → Pure AP Fallback): terhubung ke hotspot/router lokal sekaligus memancarkan AP cadangan `SmartGreenhouse-ESP32` (sandi `12345678`, IP `192.168.4.1`) lengkap dengan Captive Portal DNS.
- **Akses Tanpa Hafal IP (`mDNS`):** mendukung **`http://greenhouse.local/`** di jaringan lokal, disertai kartu cetak meja demo ([kartu_akses_demo_meja.html](docs/kartu_akses_demo_meja.html)).
- **Cloud Failure Backoff (Anti-Macet):** jika sinkronisasi Cloud Vercel gagal 3× berturut-turut saat internet mati, ESP32 otomatis menunda percobaan Cloud 30 detik agar layanan lokal, OLED, dan 4 tombol fisik tetap 100% responsif.
- **Tanpa internet & tanpa HP:** seluruh otomasi, layar OLED 8 baris (Profil, VPD, Plant Health Score, status Pulse/Soak/Fault), 4 tombol fisik, dan penyimpanan Flash NVS berjalan mandiri.
- **CORS** aktif (`Access-Control-Allow-Origin: *`, handler `OPTIONS`) agar file lokal dapat memanggil API.

### B. Endpoint (port 80)

| Method | Endpoint | Fungsi | Parameter |
| :---: | :--- | :--- | :--- |
| GET | `/` | Halaman ringkas tertanam | — |
| GET | `/api/status` | Seluruh data sensor, aktuator, threshold, status | — |
| POST/GET | `/api/control` | Ubah mode atau aktuator | `mode`, `pump`, `fan`, `growLight`, `buzzer` |
| POST/GET | `/api/threshold` | Ubah threshold | `maxTemp` (15–50), `minSoil` (5–95), `minLight` (5–95) |

> Catatan kompatibilitas: kunci JSON `fan` dipertahankan agar dashboard tetap kompatibel; pada prototipe ini berarti **indikator suhu tinggi (LED4)**, bukan kipas/servo.

### C. Contoh Respons `GET /api/status`
```json
{
  "project": "Smart Mini Greenhouse",
  "connected": true,
  "ip": "192.168.43.105",
  "rssi": -54,
  "uptimeSeconds": 182,
  "mode": "AUTO",
  "alertLevel": "ACTIVE",
  "systemStatus": "MENYIRAM - Tanah Kering",
  "sensors": {
    "temperature": 29.4,
    "humidity": 64.0,
    "light": 72,
    "soil": 32,
    "tankLevel": 85,
    "lowTankAlert": false
  },
  "actuators": { "pump": true, "fan": false, "growLight": false, "buzzer": false },
  "thresholds": { "maxTemp": 31.0, "minSoil": 40, "minLight": 35 }
}
```

---

## 8. Spesifikasi Antarmuka

### A. Web Dashboard (HP & Laptop, offline-first)
1. **Header:** judul project, badge koneksi (`TERHUBUNG KE ESP32` / `MODE SIMULASI` / `TERPUTUS`), IP dan RSSI, jam **Pembaruan Terakhir** (update tiap 2 detik).
2. **Banner status** berwarna: hijau `NORMAL`, kuning `ACTIVE`, merah `CRITICAL`.
3. **Kartu sensor + satuan:** kelembapan tanah (ditonjolkan), level air, suhu, kelembapan udara, cahaya, masing-masing dengan batas ambang.
4. **Grafik real-time** (canvas lokal, 25 titik terakhir), **Event Log**, ekspor **CSV**.
5. **Panel kontrol:** AUTO/MANUAL, pompa, grow light, indikator suhu, buzzer, form threshold.
6. **Mode simulasi** untuk uji tanpa perangkat.
7. Tersedia juga halaman ringkas tertanam di `http://192.168.4.1/`.

### B. OLED 0.96" (8 baris)
IP aktif, IP AP, suhu, kelembapan udara, cahaya dan tanah, status pompa/grow light, mode dan level status.

### C. Kontrol Fisik
Button1 mode AUTO/MANUAL; Button2 grow light; Button3 pompa; Button4 indikator suhu (MANUAL).

---

## 9. Kebutuhan Non-Fungsional
| Aspek | Persyaratan |
| :--- | :--- |
| Kemandirian | Berjalan penuh tanpa internet/CDN |
| Kesegaran data | Refresh otomatis 2 detik |
| Responsivitas | Kode non-blocking (`millis()`), web tetap hidup saat aktuator bekerja |
| Kompatibilitas | Chrome/Safari di Android, iOS, laptop |
| Keandalan | Threshold tersimpan NVS; AP cadangan selalu aktif |
| Keamanan perangkat | Proteksi pompa kering; GND bersama; pompa tidak ditenagai dari GPIO |
| Keterbatasan | Prototipe tanpa autentikasi; jaringan lokal tepercaya saja |

---

## 10. Rencana Pengujian & Checklist Pengumpulan

### A. Test Case (memetakan butir D soal)

| ID | Butir | Prosedur | Kriteria lulus |
| :-: | :-: | :--- | :--- |
| TC-01 | D.1 | Nyalakan hotspot dan ESP32; cek OLED dan dashboard | ESP32 dapat IP; dashboard `TERHUBUNG`; AP `SmartGreenhouse-ESP32` aktif |
| TC-02 | D.3 | Diamkan 10 detik | Jam pembaruan dan grafik bertambah tiap 2 detik |
| TC-03 | D.2 | Tancapkan probe ke tanah kering, lalu siram | Nilai tanah turun/naik sesuai kondisi nyata |
| TC-04 | D.2, D.5 | Tanah < 40% dengan air cukup | Relay klik, LED3 menyala, pompa menyiram; status `MENYIRAM - Tanah Kering`; berhenti saat tanah basah |
| TC-05 | D.2, D.5 | Kurangi air gelas hingga < 15% saat tanah kering | Pompa tidak menyala, buzzer + LED1 aktif, status kritis air habis |
| TC-06 | D.2, D.5 | Tutup LDR | Cahaya < 35%, LED2 menyala |
| TC-07 | D.2, D.5 | Hangatkan DHT11 hingga > 31 °C | LED4 menyala, status suhu tinggi; ≥ 33 °C atau suhu tinggi + tanah kering → alarm kritis |
| TC-08 | D.4, B.4 | MANUAL lalu kendalikan aktuator melalui web/tombol | Aktuator merespons; tampilan web sama dengan kondisi fisik |
| TC-09 | D.2, D.5 | Ubah cahaya LDR melewati ambang buka/tutup | Servo menggerakkan atap sesuai ambang tanpa bolak-balik di sekitar ambang |
| TC-10 | D.4, B.4 | Tekan Buka/Tutup atap dalam mode MANUAL | Atap mengikuti perintah dalam batas sudut dan dashboard menampilkan status benar |
| TC-11 | D.5 | Buat pembacaan LDR tidak valid | Servo mempertahankan posisi terakhir dan sensor ditandai tidak valid |
| TC-12 | D.5 | Uji servo tanpa beban lalu dengan atap ringan | ESP32 tidak reset; servo/linkage bergerak bebas tanpa tertahan |

### B. Checklist Pengumpulan

| Butir | Item | Berkas |
| :-: | :--- | :--- |
| C.1 | Prototipe berfungsi | Trainer Kit + breadboard + pot + gelas air |
| C.2 | Kode ESP32 | [smart_greenhouse_esp32.ino](firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino) |
| C.2 | Kode web | [index.html](web-dashboard/index.html), [style.css](web-dashboard/style.css), [app.js](web-dashboard/app.js) |
| C.3 | Laporan: judul, latar, tujuan | [DRAFT_LAPORAN_UAS.md](docs/DRAFT_LAPORAN_UAS.md) |
| C.3 | Alat dan bahan; diagram blok dan rangkaian | Bagian 4–5 dokumen ini |
| C.3 | Alur kerja dan komunikasi data | Bagian 6–7 |
| C.3 | Tampilan antarmuka | Screenshot dashboard |
| C.3 | Hasil pengujian dan kesimpulan | Hasil `TC-01`–`TC-08` (diisi setelah uji fisik) |

---

## 11. Status Implementasi & Langkah Berikutnya

> **Jujur soal status:** dokumen ini adalah **spesifikasi target v2.0**. Firmware, dashboard, dan laporan yang sudah ada masih berbasis v1.0 (masih memuat servo, PIR, MQ-2, BME280, serta teks status lama). Belum ada uji pada perangkat fisik.

| Pekerjaan penyelarasan | Berkas |
| :--- | :--- |
| Sederhanakan data inti, ganti teks status, bersihkan OLED/web tertanam dari servo/PIR/MQ-2 | `firmware/.../smart_greenhouse_esp32.ino` |
| Tonjolkan kartu tanah dan level air; ubah kartu servo menjadi indikator suhu tinggi; ringkas simulator | `web-dashboard/*` |
| Selaraskan judul, diagram, alat bahan, dan laporan Word | `docs/DRAFT_LAPORAN_UAS.md`, `docs/generate_report_docx.py` |
| Isi hasil uji TC-01–TC-08 setelah rangkaian dicoba | Laporan |
