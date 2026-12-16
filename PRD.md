# Product Requirements Document (PRD)
## Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32, Web Lokal, & Cloud Hybrid

---

## 1. Identitas Dokumen & Ringkasan Eksekutif

| Atribut | Keterangan |
| :--- | :--- |
| **Judul Project** | Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse Berbasis ESP32 |
| **Tema (Poin B.1 Soal)** | Penyiraman tanaman otomatis + monitoring iklim mikro mini greenhouse |
| **Versi Dokumen** | `v3.1` *(Implementasi Aktual: Servo SG90 Responsif, Stabilisasi ADC/Wi-Fi, & Hybrid Cloud Vercel)* |
| **Konteks** | Project Akhir UAS Internet of Things (IoT) |
| **Bentuk Pengerjaan** | Kelompok |
| **Batas Pengumpulan** | 13 Desember 2026 (https://forms.gle/zSMZjjftbosrUN1Q6) |
| **Jadwal Presentasi** | 14 – 26 Desember 2026 |
| **Platform** | ESP32 DevKitC V4 pada All-in-One Trainer Kit ESP32 V4 (chip USB-Serial `CH9102`) |
| **Antarmuka Lokal** | Web Dashboard GZIP PROGMEM tertanam di ESP32 (`http://192.168.4.1/`, `http://greenhouse.local/`, atau IP STA port `80`) |
| **Antarmuka Cloud** | Web Dashboard Vercel (`https://iot-smart-mini-greenhouse-esp32.vercel.app/`) dengan penyimpanan state Redis |

### Ringkasan Eksekutif
Sistem ini merupakan prototipe **Mini Greenhouse** skala meja berbasis **ESP32 DevKitC V4** yang memantau **5 parameter inti** (kelembapan tanah, level air wadah, suhu udara, kelembapan udara, dan intensitas cahaya), mengendalikan **pompa irigasi** secara otomatis (*Pulse & Soak* 1 detik siram / 5 detik resap + proteksi air habis), menyalakan **Grow Light** saat kurang cahaya, mengaktifkan **alarm kritis**, serta membuka/menutup **atap berengsel menggunakan Servo SG90 (`60°` tutup ↔ `0°` buka)**.

Berbeda dari rancangan awal `v2.0` (yang sempat menonaktifkan servo dan hanya mengandalkan mode simulasi lokal), versi aktual **`v3.1`** menerapkan tiga peningkatan utama berdasarkan hasil pengembangan dan uji perangkat keras nyata:
1. **Integrasi Servo SG90 Responsif (`GPIO 23`):** Atap otomatis membuka (`0°`, arah putar balik dari titik awal tutup `60°`) saat suhu DHT11 melebihi batas maksimum (`> maxTemp`, default `31.0 °C`) dan menutup (`60°`) saat suhu turun (`<= maxTemp - 0.5 °C`), selaras dengan `LED4` Biru (`GPIO 27`). Pada mode `MANUAL`, sudut atap (`60°–0°`) dapat dikendalikan instan secara *real-time* melalui slider di dashboard maupun `Button4`.
2. **Prinsip Data Nyata (*Anti-Gimmick*):** Mode simulasi browser dinonaktifkan; bila tidak ada data masuk dari ESP32 (`OFFLINE`), seluruh tombol kontrol dan slider otomatis terkunci (`disabled`) dan pembacaan tampil `--`.
3. **Arsitektur *Hybrid Edge + Cloud* & Stabilisasi Perangkat Keras:** Tetap beroperasi penuh secara lokal melalui Access Point mandiri `SmartGreenhouse-ESP32` (`192.168.4.1`) dan `mDNS` (`greenhouse.local`) tanpa ketergantungan internet, sekaligus mendukung sinkronisasi ke Vercel Cloud untuk pemantauan dan kendali jarak jauh.

---

## 2. Latar Belakang, Rumusan Masalah, Tujuan & Cakupan

### A. Latar Belakang
Penyiraman tanaman secara manual sering terlambat, berlebihan, atau terlewat, sehingga media tanam terlalu kering atau justru tergenang. Pada skala rumah kaca mini, suhu berlebih dan pencahayaan kurang juga menghambat pertumbuhan tanaman. Dengan menggabungkan pembacaan sensor aktual, aktuasi otomatis yang aman terhadap gangguan listrik pompa, serta pemantauan berbasis web lokal dan cloud, kondisi tanaman dapat dijaga lebih konsisten dan mudah didemonstrasikan.

### B. Rumusan Masalah
1. Bagaimana membaca 5 parameter lingkungan tanaman (kelembapan tanah, level air wadah, suhu udara, kelembapan udara, dan cahaya) secara akurat menggunakan ESP32 DevKitC V4 meskipun terdapat gangguan *noise* motor pompa?
2. Bagaimana merancang mekanisme penyiraman otomatis yang tidak membanjiri pot kecil, aman dari osilasi nyala-mati cepat (*chattering*), dan terlindung saat air wadah habis (`< 15%`)?
3. Bagaimana mengintegrasikan kendali atap Servo SG90 berbasis suhu serta menyediakan antarmuka Web yang dapat diakses secara lokal (`192.168.4.1`) maupun jarak jauh (Vercel) dengan koneksi Wi-Fi `WIFI_AP_STA` yang stabil?

### C. Tujuan
1. Membangun prototipe mini greenhouse terintegrasi yang menghubungkan 5 sensor inti, 4 kelompok aktuator + servo atap, layar OLED, tombol fisik, dan Web Dashboard.
2. Menerapkan irigasi *closed-loop Pulse & Soak* (`1 detik` siram / `5 detik` resap) dengan *ADC blanking*, filter median + EMA, dan verifikasi kenaikan kelembapan tanah.
3. Menggerakkan panel atap kardus ringan menggunakan Servo SG90 (`GPIO 23`) melalui PWM hardware **LEDC `50 Hz`** secara otomatis saat suhu panas (`> maxTemp`) maupun manual `60°–0°`.
4. Menjaga keterhubungan jaringan lokal tanpa internet (`WIFI_AP_STA` + Captive Portal + mDNS) sekaligus mendukung sinkronisasi Cloud Vercel dengan mekanisme *failure backoff*.
5. Mendokumentasikan seluruh perubahan, temuan *debugging* perangkat keras/firmware, dan hasil verifikasi sebagai landasan penyusunan laporan UAS.

### D. Gambaran Sistem dan Alur Penggunaan
Prototipe menggunakan **All-in-One Trainer Kit ESP32 V4**, breadboard/kabel jumper untuk menjangkau objek tanaman, satu pot tanaman kecil, wadah air mini (tinggi nominal `16 cm`), pompa celup mini `5V`, serta maket rangka/kardus mini greenhouse dengan panel atap berengsel yang digerakkan oleh Servo SG90 (`60°–0°`).

Alur kerja sistem:
1. Saat ESP32 menyala, sistem langsung mengaktifkan Access Point **`SmartGreenhouse-ESP32`** (`192.168.4.1`) pada mode `WIFI_AP_STA` sambil mencoba tersambung ke hotspot 2.4 GHz yang dikonfigurasi (`WIFI_SSID`) tanpa memblokir akses lokal.
2. Sensor cepat (Tanah `GPIO 34`, LDR `GPIO 39`, HC-SR04 `GPIO 5/18`) dibaca tiap **`250 ms`**, sedangkan `DHT11` (`GPIO 32`) dibaca tiap **`2000 ms`** agar pembacaan lambat DHT11 tidak menghambat respons sistem.
3. Pada mode **`AUTO`**:
   - **Irigasi *Pulse & Soak*:** Jika kelembapan tanah stabil di bawah `effectiveMinSoil` selama `3` pembacaan beruntun dan air wadah `>= 15%`, pompa menyala **`1 detik`** (`PULSING`) lalu mati **`5 detik`** (`SOAKING`) hingga tanah mencapai `effectiveStopSoil`.
   - **Pencahayaan:** Jika intensitas cahaya `< minLight` dan kuota jam terang harian belum tercapai, `LED2` Kuning (*Grow Light*) menyala.
   - **Atap & Suhu Tinggi:** Jika suhu DHT11 `> maxTemp` (`31.0 °C`), `LED4` Biru menyala dan Servo SG90 membuka atap ke **`0°`**; saat suhu turun ke `<= maxTemp - 0.5 °C`, `LED4` padam dan atap menutup ke **`60°`**.
4. Pada mode **`MANUAL`**: Operator mengendalikan Pompa, *Grow Light*, Atap Servo (`60°–0°` via slider/tombol `BUKA/TUTUP`), dan *Buzzer* langsung dari Web Dashboard maupun `Button1–4` fisik. Proteksi pompa kering (`< 15%`) tetap aktif memblokir pompa.

### E. Batas dan Asumsi Prototipe
- Tinggi wadah nominal `16 cm` (`TANK_DIST_EMPTY_MM = 160`, `TANK_DIST_FULL_MM = 0`) bersifat acuan awal; persentase level air sebenarnya bergantung pada kalibrasi jarak aktual HC-SR04 (`Set Penuh` / `Set Kosong` di NVS).
- Kalibrasi default probe kelembapan tanah (`SOIL_ADC_DRY = 2900`, `SOIL_ADC_WET = 2560`) dikalibrasi agar kondisi tanah yang secara visual/raba sudah lembap (sebelumnya terbaca `16–20%` pada rentang lama `2900–1200`) langsung terbaca `80–100%`; bila jenis media tanam atau probe berubah, gunakan kalibrasi *Zero-Code* di dashboard.
- Rangka maket kardus dan engsel lakban/plastik hanya untuk simulasi meja ringan dalam ruangan, tidak tahan hujan atau terpaan angin luar ruang.
- Penggerak atap dan pompa `5V` disarankan memakai catu `5V` eksternal yang memadai dengan *common `GND`* apabila penarikan arus menyebabkan *brownout reset* (`Reset Reason: 15`) pada port USB laptop.

### F. Cakupan (*Scope*)
| Kategori | Isi |
| :--- | :--- |
| **Goals (Dalam Cakupan)** | 5 sensor inti (Tanah `GPIO 34`, HC-SR04, DHT11, LDR), pompa via relay (`GPIO 19` + `LED3`), Servo SG90 atap (`GPIO 23` + `LED4`), Grow Light (`LED2`), alarm (`Buzzer` + `LED1`), profil tanaman & VPD, Edge ML ringan (regresi linear + Z-score), kalibrasi NVS, Web Dashboard offline (`192.168.4.1`) + Cloud Hybrid Vercel, OLED 8 baris, dan 4 tombol fisik. |
| **Non-Goals (Dikeluarkan)** | Sensor onboard `PIR HC-SR501` (`GPIO 34` dialihkan ke probe tanah), `MQ-2` (`GPIO 36`), `BME280`, dan `7-segment`. Tidak mengklaim kendali iklim presisi skala industri. |
| **Anti-Goals** | Tidak menggunakan data simulasi fiktif di dashboard (*controls locked* saat `OFFLINE`); setiap perubahan dan kegagalan uji dicatat jujur apa adanya. |

---

## 3. Matriks Kepatuhan terhadap Soal Project Akhir UAS

| Butir Soal | Persyaratan | Pemenuhan dalam Sistem |
| :--- | :--- | :--- |
| **A** | Sistem IoT ESP32: baca sensor, kirim lewat jaringan, tampil di web/Android | ESP32 DevKitC V4 + 5 sensor inti + Web Dashboard lokal (`:80`) & Cloud Vercel |
| **B.1** | ESP32 + tema (penyiraman tanaman otomatis) | Penyiraman tanaman otomatis + monitoring & atap otomatis mini greenhouse |
| **B.2** | Terhubung jaringan lokal; internet tidak wajib | Mode ganda `WIFI_AP_STA`: AP mandiri `SmartGreenhouse-ESP32` (`192.168.4.1`) + STA hotspot 2.4 GHz + `mDNS` (`greenhouse.local`) |
| **B.3** | Antarmuka web/Android, data tampil dan update otomatis | Dashboard polling `/api/status` otomatis tiap `1 detik` tanpa reload |
| **B.4** | Aktuator: jelaskan mekanisme otomatis/lewat antarmuka | Pompa (relay), Servo atap `60°–0°`, Grow light, indikator suhu (`LED4`), alarm; `AUTO` berbasis sensor & `MANUAL` via web/tombol |
| **B.5** | Judul, nilai + satuan, status sistem, waktu update/indikator koneksi | Header judul, 5 kartu sensor + satuan, banner status berwarna (`NORMAL`/`ACTIVE`/`CRITICAL`/`OFFLINE`), jam pembaruan & badge koneksi |
| **C.1** | Prototipe berfungsi | Trainer Kit ESP32 V4 + breadboard/jumper + probe tanah + servo atap + pot & wadah air |
| **C.2** | Kode ESP32 + web | `firmware/smart_greenhouse_esp32/*`, `web-dashboard/*`, `api/*` |
| **C.3** | Laporan 6 butir | `docs/DRAFT_LAPORAN_UAS.md` (diselaraskan dengan PRD `v3.1`) |
| **D.1–D.5** | Demo koneksi, sensor berubah, data tampil, status sesuai, aktuator bekerja | Test case `TC-01` s.d. `TC-12` (Bagian 10) |

---

## 4. Spesifikasi Perangkat Keras & Penyesuaian Trainer Kit

### A. Pemetaan Pin GPIO pada Trainer Kit ESP32 V4 (38-Pin)

| Komponen | Pin GPIO | Peran & Keterangan Implementasi |
| :--- | :---: | :--- |
| **ESP32 DevKitC V4** | — | Pengendali utama, Wi-Fi `WIFI_AP_STA`, HTTP Web Server (`:80`), Hardware LEDC PWM |
| **Probe Soil Moisture** | **`34`** (`ADC1_CH6`) | Sensor kelembapan tanah 3-kabel di soket bekas `PIR` (`VCC → 3.3V/5V`, `AOUT → GPIO 34`, `GND → GND`, `POT_INVERTED = true`) |
| **Sensor `DHT11`** | **`32`** | Suhu udara (`°C`) & kelembapan udara (`% RH`) |
| **Sensor `LDR`** | **`39`** (`ADC1`) | Intensitas cahaya relatif (`%`) |
| **Ultrasonik `HC-SR04`** | **Trig `5`, Echo `18`** | Level air wadah (`%`, kalibrasi jarak penuh/kosong di NVS) |
| **Relay 5V + `LED3` Hijau** | **`19`** / **`26`** | Saklar pompa air irigasi (`RELAY_ACTIVE_LOW = false`) + indikator pompa aktif |
| **`LED2` Kuning** | **`2`** | Lampu *Grow Light* / indikator cahaya kurang *(strapping pin: jangan ditarik HIGH saat boot)* |
| **Servo `SG90`** | **`23`** | Penggerak atap mini greenhouse (`60°` tutup ↔ `0°` buka) memakai LEDC hardware PWM `50 Hz` (`14-bit`) |
| **`LED4` Biru** | **`27`** | Indikator suhu tinggi / atap terbuka (`selaras dengan status buka atap Servo GPIO 23`) |
| **`LED1` Merah + `Buzzer`** | **`4`** / **`13`** | Alarm kondisi kritis (kedip/bunyi putus-putus tiap `450 ms`) |
| **`Button1–4`** | **`33` / `25` / `14` / `12`** | `Btn1`: Mode `AUTO`/`MANUAL`, `Btn2`: Grow Light, `Btn3`: Pompa, `Btn4`: Buka/Tutup Atap & `LED4` (`GPIO 12` tidak boleh ditekan saat upload/boot) |
| **OLED 0.96" `SSD1306`** | **`SDA 21`, `SCL 22`** | Tampilan lokal 8 baris (`I2C 400 kHz`, alamat `0x3C`, timeout `50 ms`) |
| **Potensiometer Onboard** | `35` (`ADC1`) | Cadangan Mode B darurat jika probe tanah `GPIO 34` dilepas (`PIN_POT_SOIL = 35`) |

### B. Komponen Tambahan & Catatan Daya
- **Penyesuaian fisik pada Trainer Kit:** Kabel bawaan di bawah board menuju `PIR` (`GPIO 34`) dilepas agar pin `GPIO 34` (`ADC1` — aman dipakai bersama Wi-Fi) bebas digunakan oleh modul *Soil Moisture* 3 kabel. Kabel sinyal **Servo SG90** tetap masuk ke **`GPIO 23`** (`PIN_ROOF_SERVO`).
- **Catu Daya Servo & Pompa:** Jangan memberi daya servo atau pompa dari pin `3V3` ESP32. Saat melakukan *flashing* lewat USB laptop (`CH9102`), cabut sementara jalur `5V` beban motor (servo/pompa) agar proses *erase flash* tidak mengalami drop tegangan. Saat operasi penuh dengan pompa dan servo aktif bersamaan, gunakan suplai `5V` eksternal (powerbank/adaptor `5V`) dengan jalur **`GND` digabungkan** ke `GND` ESP32.

### C. Komponen Onboard yang Dinonaktifkan
| Komponen | Alasan |
| :--- | :--- |
| `PIR HC-SR501` (`GPIO 34`) | Dilepas agar pin `ADC1` `GPIO 34` dipakai oleh probe *Soil Moisture*. |
| `MQ-2` (`GPIO 36`), `BME280` | Di luar cakupan penyiraman tanaman & pemantauan iklim mikro dasar. |
| `7-segment` | Digantikan oleh layar OLED 0.96" (`SSD1306`) yang memuat 8 baris informasi lengkap. |

---

## 5. Arsitektur Sistem & Skema Sambungan

### A. Diagram Blok

```mermaid
flowchart LR
    subgraph Tanaman["Area Tanaman & Wadah Air"]
        SOIL["Probe Soil Moisture (GPIO 34)"]
        DHT["DHT11 Suhu & RH (GPIO 32)"]
        SONAR["HC-SR04 Level Air (Trig 5 / Echo 18)"]
        PUMP["Pompa Mini 5V + Selang"]
        SERVO["Servo SG90 (GPIO 23)"]
        ROOF["Atap Berengsel 60°–0°"]
    end
    subgraph Board["Trainer Kit ESP32 DevKitC V4"]
        LDR["LDR Cahaya (GPIO 39)"]
        ESP["ESP32: Dual-Rate Scheduler, NVS, LEDC 50Hz, Web Server :80"]
        RELAY["Relay 5V (GPIO 19) + LED3"]
        LED2["LED2 Grow Light (GPIO 2)"]
        LED4["LED4 Suhu Tinggi (GPIO 27)"]
        BUZZ["Buzzer + LED1 (GPIO 13 / 4)"]
        OLED["OLED 0.96 I2C (21 / 22)"]
        BTN["Button1–4 (33/25/14/12)"]
    end
    WEB_LOCAL["Web Dashboard Lokal (192.168.4.1 / greenhouse.local)"]
    CLOUD["Vercel Cloud API + Redis"]
    WEB_CLOUD["Web Dashboard Jarak Jauh (HTTPS)"]

    SOIL --> ESP
    DHT --> ESP
    SONAR --> ESP
    LDR --> ESP
    BTN --> ESP
    ESP --> RELAY --> PUMP
    ESP --> LED2
    ESP --> LED4
    ESP --> SERVO --> ROOF
    ESP --> BUZZ
    ESP --> OLED
    ESP <-->|"Wi-Fi AP/Lokal HTTP JSON"| WEB_LOCAL
    ESP <-->|"HTTPS POST /api/ingest (4d)"| CLOUD <-->|"Polling / Kontrol"| WEB_CLOUD
```

### B. Skema Sambungan Kabel Jumper

| Fungsi | Pin ESP32 | Sambungan Aktual |
| :--- | :---: | :--- |
| Probe Soil Moisture (3 kabel) | `GPIO 34` | `VCC → 3.3V/5V`, `GND → GND`, `AOUT → GPIO 34` |
| Servo Atap SG90 (3 kabel) | `GPIO 23` | Sinyal (Oranye/Kuning) → `GPIO 23`, `VCC` (Merah) → `5V` memadai/eksternal, `GND` (Cokelat) → `GND` bersama ESP32 |
| DHT11 | `GPIO 32` | Terpasang di Trainer Kit / perpanjangan `VCC 3.3V`, `GND`, `DATA → GPIO 32` |
| HC-SR04 | `Trig 5` / `Echo 18` | `VCC → 5V`, `GND → GND` |
| Pompa Mini via Relay | `GPIO 19` | `5V` (disarankan eksternal saat beban berat) → `COM`, `NO → Pompa (+)`, `Pompa (−) → GND` bersama |
| Grow Light & Indikator | `2`, `26`, `27`, `4`, `13` | `LED2`, `LED3`, `LED4`, `LED1`, dan `Buzzer` onboard Trainer Kit |

### C. Aturan Teknis Wajib
1. Semua sensor analog wajib berada pada **`ADC1`** (`GPIO 32–39`); `ADC2` tidak dapat dibaca saat Wi-Fi aktif.
2. Saat proses *Upload* atau boot, **`Button4` (`GPIO 12`) tidak boleh ditekan**, dan untuk flashing board berbasis `CH9102` gunakan **Upload Speed `115200`** serta lepas sementara beban `5V` Servo/Pompa bila terjadi gagal erase/upload.
3. Batasi sudut gerak servo (`ROOF_CLOSED_DEG = 60`, `ROOF_OPEN_DEG = 0`) sesuai jarak mekanik engsel kardus agar tuas tidak menabrak rangka.

---

## 6. Kebutuhan Fungsional (Sesuai Firmware Aktual)

### FR-01 Akuisisi Data *Dual-Rate* & Penstabilan Pembacaan
- **Tugas Cepat (`FAST_SENSOR_INTERVAL_MS = 250 ms`):**
  - `LDR` (`GPIO 39`) & `Soil` (`GPIO 34`): masing-masing dibaca dengan *fast trimmed-mean* (`5` sampel jeda `30 µs`, buang min & max, rata-rata `3` sampel tengah).
  - **Penstabilan Khusus Sensor Tanah (Anti-EMI & Voltage Sag):**
    - Pembacaan ADC tanah **dibekukan sementara** selama `pumpState == true` dan selama `PUMP_ADC_BLANK_MS = 900 ms` setelah relay berpindah agar penurunan tegangan `5V` akibat motor pompa tidak terbaca sebagai lonjakan kelembapan palsu.
    - Hasil bacaan melewati **buffer median 3-slot**, lalu diperhalus dengan **Low-Pass EMA Filter (`alpha = 0.25`: `(soilAdcEma * 3 + medianSoilAdc) / 4`)**.
    - Kalibrasi default firmware (`SOIL_CAL_VERSION = 2`): `SOIL_ADC_DRY = 2900` (`0%`), `SOIL_ADC_WET = 2560` (`100%`) dengan `POT_INVERTED = true`.
  - **`HC-SR04` (`Trig 5 / Echo 18`):** 1 ping per siklus (`250 ms`) ke ring buffer median 3-slot (`SONAR_TIMEOUT_US = 15000 µs` ≈ `2.5 m`), toleransi `MAX_TANK_FAIL_STREAK = 6` (`1.5 detik`) sebelum ditandai `N/A`.
- **Tugas Lambat (`DHT_INTERVAL_MS = 2000 ms`):**
  - `DHT11` (`GPIO 32`) dibaca setiap `2000 ms` sesuai batas fisik sensor `0.5 Hz`, dengan toleransi `MAX_DHT_FAIL_STREAK = 3` sebelum `dhtValid = false`.

| Data | Satuan | Sumber & Laju Baca |
| :--- | :---: | :--- |
| Kelembapan tanah | `%` (`0–100`) | Probe `GPIO 34` (`250 ms`, Median 3 + EMA + Blanking `900 ms`) |
| Level air wadah | `%` (`0–100`) | `HC-SR04` (`250 ms`, 1 ping/siklus ke Median 3) |
| Intensitas cahaya | `%` (`0–100`) | `LDR` `GPIO 39` (`250 ms`, 5-sample *trimmed mean*) |
| Suhu udara | `°C` | `DHT11` `GPIO 32` (`2000 ms`) |
| Kelembapan udara | `% RH` | `DHT11` `GPIO 32` (`2000 ms`) |

### FR-02 Kendali Otomatis (`AUTO`), Profil Tanaman, & VPD Adaptif
Ambang batas dan hasil kalibrasi disimpan permanen di Flash NVS (`Preferences` namespace `"greenhouse"`).

| Profil | Mulai Siram (`minSoil`) | Berhenti Siram (`stopSoil`) | Suhu Maks (`maxTemp`) | Cahaya Min (`minLight`) | Kuota Terang/Hari |
| :--- | :---: | :---: | :---: | :---: | :---: |
| `SELADA` (Sayur Daun) | `55%` | `72%` | `29.0 °C` | `45%` | `14.0 jam` |
| `CABAI` *(Default)* | `30%` | `45%` | `31.0 °C` | `35%` | `12.0 jam` |
| `SUKULEN` (Kaktus) | `20%` | `35%` | `34.0 °C` | `30%` | `10.0 jam` |

**Perhitungan Agronomi `VPD` (*Vapor Pressure Deficit*, `kPa`) dari `DHT11` (Rumus Tetens):**
- `SVP = 0.6108 * exp((17.27 * T) / (T + 237.3))` dan `VPD = SVP * (1 - RH/100)`.
- `VPD > 1.5 kPa` (`HIGH_STRESS`): ambang siram efektif dinaikkan **`+5%`**.
- `VPD < 0.4 kPa` (`LOW_HUMID`): ambang siram efektif diturunkan **`-3%`**.
- `0.4 – 1.5 kPa` (`IDEAL`) atau saat `DHT11` `N/A`: offset `0%`.

**Aturan Otomasi (`isAutoMode == true`):**
1. **Konfirmasi Kering/Basah (`SOIL_CONFIRM_STREAK = 3`):** Status `drySoilLatched` hanya berubah setelah `3` pembacaan beruntun (`~750 ms`) di luar fase `IRR_PULSING` dan di luar masa jeda `pumpBlankUntilMs`.
2. **Penyiraman *Closed-Loop Pulse & Soak* + *Fault Lock*:** Saat `drySoilLatched == true` dan `tankLevel >= 15%` (`!lowTankAlert`), pompa menyiram singkat **`1 detik` (`PULSE_ON_MS = 1000 ms`)** lalu menunggu air meresap **`5 detik` (`PULSE_SOAK_MS = 5000 ms`)** hingga tanah mencapai `>= effectiveStopSoil`. Jika setelah `3` siklus (`MAX_NO_GAIN_PULSES = 3`) kelembapan tanah tidak naik minimal **`+3%` (`MIN_SOIL_GAIN_PCT = 3`)**, pompa dikunci (`IRR_FAULT`) dengan alarm `Selang lepas / pompa buntu / probe tidak meresap`.
3. **Proteksi Pompa Kering:** Jika `tankValid && tankLevel < 15%` (`HYST_TANK_PCT = 3%`, pulih di `>= 18%`), pompa dipaksa `OFF` di mode `AUTO` maupun `MANUAL`.
4. **Grow Light & Kuota Cahaya:** `lightPercent < threshMinLight` (`HYST_LIGHT_PCT = 3%`) menyalakan `LED2` Kuning, kecuali `lightRestActive == true` (kuota jam terang harian habis).
5. **Atap Servo SG90 & Indikator Suhu Tinggi:** Jika `dhtValid && temperatureC > threshMaxTemp` (default `31.0 °C`, mati saat `<= threshMaxTemp - 0.5 °C`), `highTempLatched` aktif → **`LED4` Biru ON** dan **Servo SG90 membuka atap ke `0°` (`ROOF_OPEN_DEG`)**; ketika suhu kembali sejuk, `LED4` OFF dan **Servo menutup ke `60°` (`ROOF_CLOSED_DEG`)**.
6. **Alarm Kritis (`LED1` Merah + `Buzzer`):** Aktif saat `irrFaultLatched`, atau `lowTankAlert` (terutama saat tanah kering), atau `temperatureC >= threshMaxTemp + 2.0 °C` (`>= 33.0 °C` pada default `CABAI`), atau `(highTempLatched && drySoilLatched)`.

### FR-02B Edge Machine Learning Ringan (Berjalan Lokal di ESP32)
1. **Prediksi Waktu Kering (*Online Linear Regression*):** Menyimpan *sliding window* `20` sampel kelembapan tanah (`ML_SAMPLE_INTERVAL_MS = 3000 ms`, jendela 60 detik) untuk menghitung kemiringan (`%/menit`), tren (`KALIBRASI`, `SUDAH_KERING`, `MENGERING`, `MEMBASAH`, `STABIL`), dan estimasi `timeToDryMin`.
2. **Deteksi Anomali Sensor (*Z-Score*):** `|zScore| >= 3.0` disertai lompatan `>= 15%` memicu status anomali selama `15 detik` (mendeteksi probe tercabut/korsleting).

### FR-02C Analitik & Kalibrasi *Zero-Code* NVS
- **Plant Health Score (`0–100`, Grade `A–D`) & Saran:** Dihitung real-time dari kesesuaian 5 sensor serta status fault/anomali.
- **Statistik Pemakaian Air:** Menghitung `wateringCount`, `pumpSecTotal`, estimasi volume (`~18 mL/detik`), dan sisa siklus siram (`estCyclesLeft`).
- **Kalibrasi *Zero-Code* dari Web (NVS):** Tombol `Set Kering (0%)`, `Set Basah (100%)`, `Reset Default` untuk tanah (`calibSoil`), `Set Penuh (100%)`, `Set Kosong (0%)`, `Reset Default` untuk wadah air (`calibTank`), serta **`Set Tutup`, `Set Buka`, `Reset Default` untuk Servo Atap (`calibRoof`, rentang bebas `0°–180°`)**, semuanya tersimpan permanen di NVS.

### FR-03 & FR-03A Kendali Manual & Servo Atap Kalibrasi Bebas (`0°–180°`)
- Mode `MANUAL` diaktifkan lewat dashboard (klik mode `MANUAL` atau langsung mengoperasikan salah satu aktuator/slider) maupun via `Button1–4` fisik.
- **Kendali Servo SG90 (`GPIO 23`) Hybrid via Hardware LEDC PWM (`50 Hz`, `14-bit`):**
  - Mode **Otomatis (`AUTO`) & Tombol Default (`BUKA/TUTUP`, `Button4`):** Servo bergerak **naik/turun secara perlahan** (`ROOF_STEP_DEG = 1°` setiap `ROOF_STEP_INTERVAL_MS = 20 ms`) antara titik kalibrasi NVS `roofClosedDeg` ↔ `roofOpenDeg` (default awal `60° ↔ 0°`, mendukung arah naik maupun turun secara otomatis).
  - Mode **Slider Manual (`Sudut Atap` `0°–180°` via `roofDeg`):** Servo bergerak **instan (*real-time*)** langsung menuju sudut mana pun di rentang `0°–180°` (`throttle 60 ms`) agar mudah menyetel titik tutup dan buka fisik lalu menyimpannya lewat `Set Tutup` / `Set Buka`, kemudian PWM ditahan `ROOF_HOLD_MS = 450 ms` dan `ledcDetach`.
  - Memilih mode `AUTO` kembali (`Button1` atau tombol `AUTO` di Web) mengaktifkan ulang `roofAutoMode = true`.

### FR-04 Status Kondisi Sistem
| Prioritas | Kondisi | Level | Teks status |
| :-: | :--- | :---: | :--- |
| 1 | `irrFaultLatched` (mode AUTO) | `CRITICAL` | `ANOMALI IRIGASI - Cek Selang / Pompa / Probe` |
| 2 | `drySoilLatched && lowTankAlert` | `CRITICAL` | `KRITIS - Tanah Kering & Air Habis` |
| 3 | `severeTemp` atau `(highTempLatched && drySoilLatched)` | `CRITICAL` | `KRITIS - Suhu Panas & Tanah Kering` |
| 4 | `lowTankAlert` | `CRITICAL` | `KRITIS - Air Wadah Hampir Habis (<15%)` |
| 5 | `drySoilLatched && (growLightState \|\| lowLightLatched)` | `ACTIVE` | `MENYIRAM & GROW LIGHT AKTIF` |
| 6 | `drySoilLatched` | `ACTIVE` | `MENYIRAM - Tanah Kering` |
| 7 | `highTempLatched` | `ACTIVE` | `SUHU TINGGI - Peringatan Aktif` |
| 8 | `growLightState` | `ACTIVE` | `GROW LIGHT AKTIF - Cahaya Kurang` |
| 9 | `lightRestActive` | `NORMAL` | `FASE GELAP - Istirahat Fotosintesis` |
| 10 | `MANUAL` dengan aktuator aktif | `ACTIVE` | `KONTROL MANUAL AKTIF` |
| 11 | Semua parameter ideal | `NORMAL` | `NORMAL - Tanaman Terpantau Baik` |

### FR-05 Alur Logika Aktual

```mermaid
flowchart TD
    A["Scheduler Dual-Rate: cepat tiap 250 ms, DHT11 tiap 2000 ms"] --> B{"Mode AUTO?"}
    B -- "Tidak (MANUAL)" --> M["Aktuator & Servo 60-0° ikut Web/Cloud/Btn1-4 (Proteksi air <15% tetap blokir pompa)"]
    B -- "Ya (AUTO)" --> C{"Tanah stabil 3x < effectiveMinSoil?"}
    C -- "Ya & Air >=15%" --> E["Pulse & Soak: Pompa 1d ON -> 5d OFF (ADC blank 900ms) s.d. >= stopSoil / Fault 3x"]
    C -- "Air <15%" --> F["Pompa OFF + Alarm Air Habis"]
    C -- "Lembap >= stopSoil" --> G["Pompa OFF"]
    E --> H{"Cahaya < minLight & belum kuota?"}
    F --> H
    G --> H
    H -- "Ya" --> I["LED2 Grow Light ON"]
    H -- "Tidak" --> J["LED2 OFF"]
    I --> K{"Suhu > maxTemp (histeresis 0.5°C)?"}
    J --> K
    K -- "Ya" --> L["LED4 Biru ON + Servo Atap Buka 0° (LEDC 50Hz)"]
    K -- "Tidak" --> N["LED4 Biru OFF + Servo Atap Tutup 60°"]
    L --> O["Hitung Health Score, Edge ML, & Status Kritis"]
    N --> O
    M --> O
    O --> P["Update OLED, HTTP REST API (:80), & Cloud Sync (4d saat tidak pulse)"]
```

---

## 7. Jaringan Lokal, Cloud Hybrid, & Kontrak REST API

### A. Arsitektur Wi-Fi `WIFI_AP_STA` & Optimasi Kestabilan
Berdasarkan temuan langsung pada board ESP32 DevKitC V4 (`Core 4.0.0`):
- **Instant AP + Background STA:** `connectToWiFi()` langsung menyalakan mode `WIFI_AP_STA` dan Access Point **`SmartGreenhouse-ESP32`** (sandi `12345678`, IP **`192.168.4.1`**, Channel default **`6`**) dengan Captive Portal DNS sejak detik ke-0 tanpa menghapus kalibrasi RF di flash (`WiFi.persistent(false)`).
- **Penanganan Bug Kestabilan Radio:**
  - `WiFi.setSleep(false)` dan `WiFi.setTxPower(WIFI_POWER_17dBm)` dipanggil **setelah** `WiFi.mode(...)` agar benar-benar diterima oleh driver Wi-Fi Core `4.0.0`.
  - `WiFi.setAutoReconnect(false)` digunakan untuk mencegah driver memindai 13 channel terus-menerus saat hotspot tidak ada (yang sebelumnya membuat koneksi AP ke HP ikut putus); digantikan *background retry* terkontrol tiap **`15 detik`** (`WIFI_STA_RETRY_MS`) **hanya bila** `cachedApClients == 0` dan `irrPhase != IRR_PULSING`.
  - Penyelarasan channel AP ke channel hotspot (`startCleanAccessPoint(staCh)`) hanya dipanggil bila **`staCh != currentApChannel`** agar klien yang sedang tersambung ke AP tidak tertendang putus setiap kali STA terhubung ulang.
  - Ditambahkan `onWiFiEventHandler` (`ARDUINO_EVENT_WIFI_STA_DISCONNECTED`) untuk mencetak kode penyebab putus Wi-Fi (`Reason=...`) serta log `esp_reset_reason()` di Serial `115200` baud.
- **mDNS & Cloud Hybrid (Vercel):**
  - Mendukung akses lokal **`http://greenhouse.local/`** (`MDNS.begin("greenhouse")`).
  - Jika terhubung internet (`WIFI_SSID`), ESP32 mengirim `POST /api/ingest` (HTTPS TLS `setHandshakeTimeout(2)`, HTTP timeout `1500 ms`) ke `CLOUD_BASE_URL` setiap **`4000 ms`**, **dilewati saat `IRR_PULSING` atau masa `pumpBlankUntilMs`**, serta mengambil antrean perintah `pendingControl` dan `pendingThreshold`. Jika gagal 3x berturut-turut, aktif *backoff* `30 detik` agar layanan lokal tetap responsif.
- **Anti-Cache Aset Lokal (`192.168.4.1`):**
  - Endpoint `/`, `/style.css`, dan `/app.js` pada web server ESP32 seluruhnya menggunakan **`Cache-Control: no-cache`** (GZIP PROGMEM) dan *query cache-buster* (`?v=6`) agar pembaruan antarmuka langsung terbaca tanpa tertahan cache browser.

### B. Endpoint REST API ESP32 (Port `80`) & Vercel Serverless (`/api/*`)

| Method | Endpoint | Fungsi | Parameter / Payload |
| :---: | :--- | :--- | :--- |
| GET | `/`, `/index.html` | Dashboard Web GZIP PROGMEM | — |
| GET | `/api/status` | Status penuh (sensor, aktuator, agronomi, ML, irigasi, analitik, edge) | — |
| GET | `/api/debug` | Ringkasan teks diagnostik (ADC, VPD, alasan pompa, pin, heap) | — |
| POST/GET | `/api/control` | Ubah mode atau aktuator | `mode`, `pump`, `fan`, `growLight`, `buzzer`, `roofOpen`, `roofMode`, `roofDeg` (`0–180`), `resetFault` |
| POST/GET | `/api/threshold` | Ubah ambang, profil, atau kalibrasi NVS | `profile`, `maxTemp`, `minSoil`, `stopSoil`, `minLight`, `maxLightHours`, `calibSoil`, `calibTank`, `calibRoof` |
| POST | `/api/ingest` *(Cloud)* | Terima telemetri dari ESP32 & kirim `pendingControl`/`pendingThreshold` | JSON state + header opsional `X-Device-Key` |

> Catatan kompatibilitas: kunci JSON `fan` dipertahankan bersama `roofOpen`, `roofAuto`, dan `roofDeg` agar tombol kontrol suhu (`LED4` Biru `GPIO 27`) dan Servo Atap (`GPIO 23`) tetap sinkron di API lokal maupun Cloud Vercel.

### C. Contoh Respons `GET /api/status` (Struktur Aktual)
```json
{
  "project": "Sistem Penyiraman Tanaman Otomatis & Mini Greenhouse",
  "device": "Trainer Kit ESP32 DevKitC V4",
  "connected": true,
  "ip": "192.168.4.1",
  "apIp": "192.168.4.1",
  "apSsid": "SmartGreenhouse-ESP32",
  "oledActive": true,
  "rssi": 0,
  "uptimeSeconds": 182,
  "freeHeap": 218400,
  "mode": "AUTO",
  "alertLevel": "ACTIVE",
  "systemStatus": "MENYIRAM - Tanah Kering",
  "dhtValid": true,
  "tankValid": true,
  "soilPin": 34,
  "sensors": { "temperature": 29.4, "humidity": 64.0, "light": 72, "soil": 32, "tankLevel": 85, "lowTankAlert": false, "rawLdr": 2949, "rawSoil": 2791, "rawTankMm": 24 },
  "actuators": { "pump": true, "fan": false, "growLight": false, "buzzer": false, "roofOpen": false, "roofAuto": true, "roofDeg": 60, "roofClosedDeg": 60, "roofOpenDeg": 0 },
  "thresholds": { "maxTemp": 31.0, "minSoil": 30, "stopSoil": 45, "minLight": 35, "maxLightHours": 12.0 },
  "agronomy": { "profile": "CABAI", "vpd": 1.48, "vpdZone": "IDEAL", "vpdOffset": 0, "effectiveMinSoil": 30, "effectiveStopSoil": 45, "lightHours": 0.12, "maxLightHours": 12.0, "lightRestActive": false },
  "ml": { "samples": 20, "slopePerMin": -0.45, "timeToDryMin": 0.0, "trend": "SUDAH_KERING", "zScore": -0.21, "anomaly": false, "anomalyReason": "NORMAL" },
  "irrigation": { "phase": "PULSING", "pulseCount": 1, "maxPulses": 3, "phaseRemainSec": 1, "soilGain": 0, "fault": false, "faultReason": "NORMAL" },
  "analytics": { "healthScore": 84, "healthGrade": "B", "advice": "Tanah kering, penyiraman aktif", "wateringCount": 1, "pumpSecTotal": 1, "waterEstMl": 18, "estCyclesLeft": 14, "soilAdcDry": 2900, "soilAdcWet": 2560, "tankFullMm": 0, "tankEmptyMm": 160 },
  "edge": { "mdns": "greenhouse.local", "mdnsActive": true, "apClients": 1, "cloudBackoff": false, "offlineReady": true }
}
```

---

## 8. Spesifikasi Antarmuka

### A. Web Dashboard (Lokal & Cloud Vercel)
1. **Header & Koneksi:** Judul project, badge koneksi (`TERHUBUNG KE ESP32` / `TERHUBUNG (CLOUD)` / `MENGHUBUNGKAN` / `TERPUTUS`), IP/RSSI, pembaruan otomatis tiap **`1 detik`**, serta pilihan tema terang/gelap.
2. **Banner Status & Kartu 5 Sensor:** Kelembapan tanah (kartu utama dengan sumber `GPIO 34`), level air wadah, suhu udara, kelembapan udara, dan cahaya, ditambah strip Agronomi (`VPD`, profil aktif), Edge ML (`Time-to-Dry`, `Z-Score`), serta *Plant Health Score*.
3. **Panel Kendali Aktuator (`Kendali Aktuator Board`):**
   - Otomatis **terkunci (`is-locked` / `disabled`)** bila `OFFLINE` / belum ada data masuk.
   - Mode `AUTO` / `MANUAL`, Pompa Irigasi (dengan status `PULSING`/`RESAP`/`CUT-OFF`/`FAULT` + tombol `Reset Anomali`), *Grow Light*, **Atap Servo SG90 & Suhu Tinggi** (tombol `BUKA`/`TUTUP` + slider **`Sudut Atap` `60°–0°`** *real-time*), Alarm Kritis, 1-Klik Profil Tanaman, Form Threshold, dan Kalibrasi *Zero-Code* NVS.
4. **Grafik Canvas Lokal, OLED Mirror, Event Log, & Ekspor CSV.**

### B. OLED 0.96" `SSD1306` (8 Baris)
Menampilkan profil aktif, IP aktif, mDNS/AP/RSSI, kelembapan tanah & level air, suhu/RH/VPD, cahaya & skor kesehatan, status aktuator baris ke-7 (`P:<pmp> G:<grw> R:<sudut_atap>`), serta baris ke-8 (`MODE | ALERT | AP:<klien>`).

### C. Kontrol Fisik (`Button1–4`)
- `Button1` (`GPIO 33`): Toggle `AUTO` ↔ `MANUAL` (kembali ke `AUTO` mengaktifkan ulang `roofAutoMode` dan mereset fault).
- `Button2` (`GPIO 25`): Toggle *Grow Light* (`LED2`).
- `Button3` (`GPIO 14`): Toggle Pompa (`Relay 19` + `LED3`).
- `Button4` (`GPIO 12`): Toggle Atap Servo (`60°` ↔ `0°`) bersama `LED4` Biru (`MANUAL`).

---

## 9. Kebutuhan Non-Fungsional
| Aspek | Persyaratan |
| :--- | :--- |
| Kemandirian | Berjalan 100% lokal di `192.168.4.1` / `greenhouse.local` tanpa CDN/internet; Cloud Vercel bersifat opsional pelengkap jarak jauh |
| Kesegaran data | Akuisisi sensor cepat `250 ms`, DHT11 `2000 ms`, refresh Web Dashboard `1000 ms` |
| Responsivitas | Non-blocking (`millis()`), hardware LEDC `50 Hz` untuk servo tanpa jitter atau loop blocking |
| Kompatibilitas | Chrome/Safari Android, iOS, dan desktop (`no-cache` JS/CSS + `touch-action: pan-y` pada slider) |
| Keandalan | Threshold & kalibrasi tersimpan di Flash NVS; AP lokal selalu aktif sejak detik ke-0 |
| Keamanan perangkat | Proteksi air `< 15%`, proteksi *fault-lock* 3x siram tanpa kenaikan tanah, catu beban terpisah + common `GND` |

---

## 10. Rencana Pengujian & Checklist Pengumpulan

### A. Skenario Uji (`TC-01` s.d. `TC-12`)

| ID | Butir | Prosedur | Kriteria Lulus |
| :-: | :-: | :--- | :--- |
| **TC-01** | D.1 | Nyalakan ESP32; cek OLED, `SmartGreenhouse-ESP32` (`192.168.4.1`), & hotspot bila aktif | AP langsung aktif; dashboard `TERHUBUNG`; jika hotspot 2.4 GHz aktif, ESP32 mendapat IP & sinkron ke Vercel |
| **TC-02** | D.3 | Diamkan dashboard selama 10 detik saat terhubung | Jam pembaruan, grafik, dan hitungan sampel ML bertambah tiap 1–3 detik |
| **TC-03** | D.2 | Uji probe `GPIO 34` dari udara/tanah kering ke media lembap | Nilai tanah naik ke `80–100%` pada media lembap tanpa lonjakan liar |
| **TC-04** | D.2, D.5 | Tanah `< effectiveMinSoil` dengan air `>= 15%` | Setelah 3 bacaan stabil, pompa menyiram bertahap `1 detik ON / 5 detik OFF` tanpa osilasi cepat, lalu berhenti di `>= effectiveStopSoil` |
| **TC-05** | D.2, D.5 | Turunkan level air `< 15%` saat tanah kering | Pompa dipaksa `OFF`, buzzer + `LED1` aktif, status kritis air habis |
| **TC-06** | D.2, D.5 | Tutup LDR hingga `< minLight` (`35%`) | `LED2` Kuning menyala, status `GROW LIGHT AKTIF - Cahaya Kurang` |
| **TC-07** | D.2, D.5 | Hangatkan DHT11 hingga `> 31.0 °C`, lalu dinginkan `<= 30.5 °C` | Saat `> 31 °C`: `LED4` Biru ON & **Servo membuka atap ke `0°`**; saat `>= 33 °C` (atau `> 31 °C` + tanah kering): alarm kritis aktif; saat sejuk: `LED4` OFF & **atap menutup ke `60°`** |
| **TC-08** | D.4, B.4 | Uji mode `MANUAL` untuk Pompa, Grow Light, & Buzzer lewat Web/tombol | Aktuator merespons seketika; status Web sesuai kondisi fisik |
| **TC-09** | D.4, D.5 | Geser slider `Sudut Atap` (`60°–0°`) dan klik `BUKA/TUTUP` / `Button4` di mode `MANUAL` | Servo SG90 langsung bergerak responsif ke derajat target tanpa jeda lambat maupun bergetar |
| **TC-10** | D.5 | Buat `DHT11` gagal baca (`N/A`) sementara | Sistem menandai `dhtValid = false`, `VPD` aman (`0%` offset), atap tidak membuka paksa karena pembacaan error |
| **TC-11** | D.5 | Simulasikan 3 siklus siram tanpa kenaikan tanah (`probe` di udara) | Sistem mengunci pompa (`IRR_FAULT` / `FAULT-LOCK`) agar air tidak meluap, dapat dipulihkan lewat `Reset Anomali` |
| **TC-12** | D.5 | Uji simultan Servo SG90 + Pompa `5V` menggunakan catu `5V` eksternal | ESP32 tidak mengalami `Reset Reason: 15` (*brownout*) dan koneksi Wi-Fi tidak putus |

### B. Checklist Pengumpulan

| Butir | Item | Berkas |
| :-: | :--- | :--- |
| C.1 | Prototipe berfungsi | Trainer Kit + breadboard/jumper + probe tanah + servo atap + pot & gelas air |
| C.2 | Kode ESP32 | [smart_greenhouse_esp32.ino](firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino), [web_dashboard_assets.h](firmware/smart_greenhouse_esp32/web_dashboard_assets.h) |
| C.2 | Kode web & Cloud API | [index.html](web-dashboard/index.html), [style.css](web-dashboard/style.css), [app.js](web-dashboard/app.js), [api/](api/) |
| C.3 | Laporan: judul, latar, tujuan | [DRAFT_LAPORAN_UAS.md](docs/DRAFT_LAPORAN_UAS.md) |
| C.3 | Alat dan bahan; diagram blok dan rangkaian | Bagian 4–5 dokumen ini |
| C.3 | Alur kerja dan komunikasi data | Bagian 6–7 dokumen ini |
| C.3 | Tampilan antarmuka | Screenshot Web Dashboard (`192.168.4.1` & Vercel) |
| C.3 | Hasil pengujian dan kesimpulan | Hasil `TC-01`–`TC-12` & catatan troubleshooting Bagian 11 |

---

## 11. Log Perubahan, Akar Masalah, & Status Uji Terkini (Landasan Laporan UAS)

Bagian ini merangkum seluruh kendala teknis nyata yang ditemui selama pengembangan dan pengujian hingga kondisi terakhir (`commit 7cba328`) sebagai bahan analisis di Bab Pengujian & Pembahasan Laporan UAS.

### A. Masalah Nyata yang Ditemukan & Solusinya

| No | Masalah yang Dialami | Akar Masalah (*Root Cause*) | Solusi yang Diimplementasikan |
| :-: | :--- | :--- | :--- |
| **1** | Dashboard sempat menampilkan data simulasi saat perangkat tidak mengirim data | Fallback simulasi di frontend menutupi kondisi ESP32 mati/terputus | Mode simulasi dihapus; saat `OFFLINE`, nilai menjadi `--` dan seluruh panel kontrol terkunci (`is-locked`) |
| **2** | Kabel servo bawah board Trainer Kit dicabut untuk dipakai *Soil Moisture* 3 kabel | Soket `PIR` (`GPIO 34`) dialihkan menjadi probe tanah, lalu Servo `GPIO 23` diintegrasikan ulang terpisah | Probe menggunakan `GPIO 34` (`ADC1`) dengan `POT_INVERTED = true`, Servo SG90 menggunakan `GPIO 23` secara terpisah |
| **3** | Media tanam sudah lembap (`16–20%` skala lama) namun pompa terus menyiram | Rentang `SOIL_ADC_WET` lama (`1200`) terlalu jauh untuk probe kapasitif pada tanah nyata | Dikalibrasi ulang (`SOIL_ADC_DRY = 2900`, `SOIL_ADC_WET = 2560`, `SOIL_CAL_VERSION = 2`) sehingga titik lembap terbaca `80–100%`, plus kalibrasi *Zero-Code* di Web |
| **4** | Pompa menyala-mati cepat terus-menerus saat tanah kering ekstrem | Rentang kalibrasi sempit (`340` hitungan ADC) terpengaruh *voltage sag* / EMI motor pompa `5V` sehingga pembacaan melompat melewati `stopSoil` lalu turun lagi tiap `250 ms` | Ditambahkan *ADC blanking* selama pompa aktif + `900 ms` pasca-relay, filter median 3-slot + EMA (`alpha = 0.25`), konfirmasi `3` bacaan berturut-turut, dan siklus *Pulse & Soak* `1s ON / 5s OFF` |
| **5** | ESP32 lama tersambung dan sering lepas dari Wi-Fi | `WiFi.disconnect(true, true)` + blokir boot 7s, `setAutoReconnect(true)` memicu scan 13-channel terus-menerus di single radio `WIFI_AP_STA`, SoftAP di-restart tiap STA nyambung meski channel sama, dan `setTxPower` dipanggil sebelum `WiFi.mode` (ditolak Core `4.0.0`) | Boot langsung `WIFI_AP_STA`, `setSleep(false)` & `setTxPower(17dBm)` sesudah `mode()`, `setAutoReconnect(false)` diganti retry terkontrol `15s` saat AP kosong, restart AP hanya jika `staCh != currentApChannel`, tambah `onWiFiEventHandler` & `esp_reset_reason()` |
| **6** | Gagal upload `0x13` dan putus di tengah flash (`5.8%` / `No more data to read`) | Chip USB-UART **`CH9102`** (`driver 2.1.2025.7`) tidak stabil di baud `921600`, beban `5V` servo menyebabkan drop saat *erase flash*, dan pasca-upload `--before no-reset` kadang tetap di `boot:0x3` | Turunkan **Upload Speed ke `115200`**, lepas sementara `5V` beban saat flashing, gunakan tahan `BOOT` + tekan `EN` bila muncul `0x13`, dan tekan `EN` 1x pasca-upload |
| **7** | Kontrol slider servo di `192.168.4.1` tidak aktif, lalu sempat bergerak terlalu pelan | `Cache-Control: max-age=3600` menahan `app.js` lama di browser, dan *ramping* awal `1°/25ms` (~2,25 detik) terasa lambat | Terapkan `Cache-Control: no-cache` + `?v=6`, *live throttle* slider `60 ms`, dan PWM hardware **LEDC `50 Hz` (`14-bit`)** langsung ke derajat target |

### B. Status Verifikasi Terakhir (Jujur & Terukur)
- **Terverifikasi sukses di perangkat lunak & proses flashing:**
  - Pengecekan statis JavaScript (`node --check`) dan sintaks C++ (`braceDepth: 0`, `parenDepth: 0`) lulus.
  - Kompilasi `arduino-cli` (`ESP32 Arduino Core 4.0.0`) lulus: `1.271.427` bytes (`97%` Flash), `56.572` bytes (`17%` RAM dinamis).
  - Flashing ke ESP32 via `COM13` pada `115200` baud lulus **`100%` (`Hash of data verified`)**.
  - Endpoint Cloud Vercel (`https://iot-smart-mini-greenhouse-esp32.vercel.app/`) aktif (`HTTP 200`, UI servo & Redis backend aktif).
  - Uji cek serial singkat pada `COM13` dan scan Wi-Fi Windows sebelumnya mengonfirmasi `SmartGreenhouse-ESP32` aktif di `Channel 6`, OLED I2C `0x3C` aktif, dan pembacaan `Tanah (GPIO 34)`, `Air (HC-SR04)`, serta `Cahaya (LDR)` berjalan (`DHT11` sempat tampil `N/A` saat pengujian singkat tanpa pengecekan kabel/modul lanjutan).
- **Perlu dilengkapi saat demo meja (untuk isi tabel hasil uji laporan):**
  - Pengisian hasil uji fungsional aktual **`TC-01` s.d. `TC-12`** menggunakan rangkaian penuh di atas meja (termasuk memastikan pembacaan `DHT11` valid serta uji ketahanan daya Servo SG90 + Pompa `5V`).
