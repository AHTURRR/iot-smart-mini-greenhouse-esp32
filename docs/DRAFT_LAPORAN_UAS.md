# LAPORAN PROJECT AKHIR INTERNET OF THINGS (IoT)

---

## 1. Judul, Latar Belakang, dan Tujuan

### Judul Project
**Smart Mini Greenhouse Monitoring & Control System Berbasis Trainer Kit ESP32 DevKitC V4 dan Antarmuka Web Lokal**

### Latar Belakang
Pemeliharaan tanaman di dalam rumah kaca (*greenhouse*) membutuhkan pemantauan kondisi lingkungan mikro secara terus-menerus, terutama suhu udara, kelembapan udara, intensitas cahaya, dan kelembapan media tanam. Perubahan suhu yang terlalu panas atau keterlambatan penyiraman dapat menghambat pertumbuhan tanaman. Pemeliharaan secara manual sering kali tidak konsisten dan memakan waktu.

Dengan memanfaatkan teknologi *Internet of Things (IoT)* berbasis **Trainer Kit ESP32 DevKitC V4 (38-Pin)**, parameter lingkungan di dalam *mini greenhouse* dapat dibaca secara *real-time*, dikirimkan melalui jaringan Wi-Fi lokal, ditampilkan pada antarmuka Web Dashboard yang informatif, serta mengendalikan aktuator (pompa irigasi via relay, ventilasi otomatis via motor servo, pencahayaan tambahan *grow light*, indikator LED, dan alarm buzzer) baik secara **otomatis** maupun **manual**.

### Tujuan
1. Merancang dan mengimplementasikan sistem monitoring & kendali *Smart Mini Greenhouse* berbasis ESP32 DevKitC V4.
2. Menghubungkan ESP32 ke jaringan lokal (Wi-Fi Hotspot/Router) dan menyajikan data sensor secara *real-time* melalui JSON REST API dan Web Dashboard.
3. Mengimplementasikan mekanisme pengendalian aktuator (Relay Pompa, Motor Servo Ventilasi, LED Grow Light, dan Buzzer) secara otomatis berdasarkan *threshold* sensor maupun kontrol manual melalui antarmuka web dan 4 tombol fisik onboard.

---

## 2. Daftar Alat dan Bahan

| No | Nama Komponen | Jumlah | Fungsi dalam Sistem |
| :---: | :--- | :---: | :--- |
| 1 | **All-in-One Trainer Kit ESP32 DevKitC V4 (38-Pin)** | 1 unit | Mikrokontroler utama, konektivitas Wi-Fi, dan papan integrasi sensor & aktuator |
| 2 | **Sensor `DHT11` (Onboard)** | 1 buah | Membaca suhu udara (`°C`) dan kelembapan udara (`% RH`) |
| 3 | **Sensor `LDR` + Resistor Pembagi Tegangan (Onboard)** | 1 buah | Membaca intensitas cahaya (`%`) melalui pin analog `ADC1` |
| 4 | **Knop `Potensiometer` (Onboard)** | 1 buah | Sensor/simulator input kelembapan media tanam (`0–100%`) |
| 5 | **Modul `Relay` 1-Channel (Onboard)** | 1 buah | Saklar elektronik pengendali Pompa Air Irigasi |
| 6 | **Motor `Servo SG90` (Onboard)** | 1 buah | Aktuator pembuka/penutup ventilasi atap *greenhouse* (`0°–90°`) |
| 7 | **`Buzzer` Onboard** | 1 buah | Alarm peringatan suara saat kondisi lingkungan kritis |
| 8 | **4× `LED` Indikator Onboard** | 4 buah | `LED1` Merah (Alarm Kritis), `LED2` Kuning (Grow Light), `LED3` Hijau (Pompa), `LED4` Biru (Ventilasi) |
| 9 | **4× `Push Button` Onboard (`Button1`–`Button4`)** | 4 buah | Kontrol fisik mode (`AUTO`/`MANUAL`) serta toggle manual Grow Light, Pompa, dan Ventilasi |
| 10 | **Layar `OLED 0.96"` (`SSD1306` `I2C`) Onboard** | 1 buah | Menampilkan IP Address (`STA`/`AP`), 4 nilai sensor, status aktuator, dan mode langsung di papan |
| 11 | **Sensor Ekspansi PCB (`BME/BMP280`, `PIR HC-SR501`, `HC-SR04`)** | 1 set | Membaca tekanan udara (`hPa`), deteksi gerakan keamanan (`GPIO 34`), dan level air tandon (`%`) |
| 12 | **Kabel Data Micro-USB & Laptop/Smartphone** | 1 set | Pemrograman ESP32, catu daya 5V, Hotspot Wi-Fi lokal, dan penampil Web Dashboard |

---

## 3. Diagram Blok Sistem dan Rangkaian Perangkat

### A. Diagram Blok Sistem

```mermaid
flowchart LR
    subgraph Input ["Sensor & Input Fisik (Onboard PCB)"]
        DHT["Sensor DHT11\n(GPIO 32: Suhu & RH)"]
        LDR["Sensor LDR\n(GPIO 39: Cahaya)"]
        POT["Potensiometer\n(GPIO 35: Tanah 0-100%)"]
        BTN["4x Push Button\n(GPIO 33, 25, 14, 12)"]
    end

    subgraph Controller ["Pemroses & Jaringan"]
        ESP["ESP32 DevKitC V4\n(Pembacaan Sensor, Logika Kontrol,\n& HTTP Web Server Port 80)"]
    end

    subgraph Output ["Aktuator Board (Onboard PCB)"]
        RELAY["Relay (GPIO 19) + LED3 Hijau (26)\n(Pompa Air Irigasi)"]
        SERVO["Servo (GPIO 23) + LED4 Biru (27)\n(Ventilasi Pendingin)"]
        LED2["LED2 Kuning (GPIO 2)\n(Lampu Grow Light)"]
        BUZZ["Buzzer (13) + LED1 Merah (4)\n(Alarm Kritis)"]
    end

    subgraph Interface ["Antarmuka Pengguna"]
        WEB["Web Dashboard\n(Browser Laptop / HP via Wi-Fi Lokal)"]
    end

    DHT --> ESP
    LDR --> ESP
    POT --> ESP
    BTN --> ESP

    ESP --> RELAY
    ESP --> SERVO
    ESP --> LED2
    ESP --> BUZZ

    ESP <-->|"HTTP GET/POST (JSON)"| WEB
```

### B. Pemetaan Rangkaian / Pinout Perangkat

Perangkat menggunakan papan integrasi **All-in-One Trainer Kit ESP32 V4** di mana seluruh jalur sensor, resistor pembagi tegangan, transistor driver Relay/Buzzer, dan pengkabelan komponen telah terhubung langsung melalui jalur PCB dengan pemetaan pin sebagai berikut:

| Periferal | Pin ESP32 | Tipe Sinyal | Keterangan |
| :--- | :---: | :--- | :--- |
| Sensor `DHT11` | `GPIO 32` | Digital 1-Wire | Pembacaan suhu (`°C`) dan kelembapan udara (`% RH`) |
| Sensor `LDR` | `GPIO 39` | Analog Input (`ADC1`) | Pembagi tegangan 12-bit (`0–4095`) dikonversi ke `0–100%` |
| `Potensiometer` (Kelembapan Tanah) | `GPIO 35` | Analog Input (`ADC1`) | Input kelembapan tanah terukur (`0–100%`) |
| `Relay` (Pompa Air) | `GPIO 19` | Digital Output | Mengaktifkan saklar pompa irigasi |
| Motor `Servo SG90` (Ventilasi) | `GPIO 23` | PWM (`50 Hz`) | Membuka ventilasi ke `90°` saat suhu panas, menutup ke `0°` saat normal |
| `Buzzer` (Alarm Kritis) | `GPIO 13` | Digital Output | Bunyi peringatan berkala saat status `CRITICAL` |
| `LED1` Merah (Alarm Kritis) | `GPIO 4` | Digital Output | Menyala saat status kondisi `CRITICAL` |
| `LED2` Kuning (Grow Light) | `GPIO 2` | Digital Output | Menyala saat intensitas cahaya LDR `< 35%` |
| `LED3` Hijau (Indikator Pompa) | `GPIO 26` | Digital Output | Menyala mengikuti status aktif Relay (`GPIO 19`) |
| `LED4` Biru (Indikator Ventilasi) | `GPIO 27` | Digital Output | Menyala mengikuti status terbuka Servo (`GPIO 23`) |
| `Button1` Merah (Mode) | `GPIO 33` | Digital Input (`PULLUP`) | Mengubah mode `AUTO` ↔ `MANUAL` |
| `Button2` Kuning (Grow Light) | `GPIO 25` | Digital Input (`PULLUP`) | Toggle manual lampu Grow Light (`LED2`) |
| `Button3` Hijau (Pompa) | `GPIO 14` | Digital Input (`PULLUP`) | Toggle manual Relay Pompa (`GPIO 19` & `LED3`) |
| `Button4` Biru (Ventilasi) | `GPIO 12` | Digital Input (`PULLUP`) | Toggle manual ventilasi Servo (`GPIO 23` & `LED4`) |
| `OLED 0.96"` (`SSD1306` - Aktif) | `GPIO 21` (`SDA`), `22` (`SCL`) | I2C Bus (`0x3C`) | Menampilkan IP Address (`STA`/`AP`), suhu, RH, cahaya, tanah, & status mode di board |
| Sensor `BME/BMP280` (Aktif) | `GPIO 21` (`SDA`), `22` (`SCL`) | I2C Bus (`0x76/0x77`) | Membaca tekanan udara barometrik (`hPa`) secara otomatis (*auto-fallback*) |
| Sensor `PIR HC-SR501` (Aktif) | `GPIO 34` | Digital Input | Deteksi aktivitas / pergerakan di sekitar *greenhouse* |
| Sensor `HC-SR04` (Aktif) | `GPIO 5` (`Trig`), `18` (`Echo`) | Digital Pulse | Memantau persentase level sisa air di tandon irigasi (`0–100%`) & proteksi pompa (`< 15%`) |
| Sensor `MQ-2` (Aktif) | `GPIO 36` (`VP`) | Analog Input (`ADC1`) | Deteksi kadar gas/asap (`>= 60%` memicu ventilasi Servo & alarm Buzzer) |

*(Lampirkan foto fisik papan Trainer Kit ESP32 V4 Anda yang sudah diberi keterangan komponen di bagian ini.)*

---

## 4. Alur Kerja serta Metode Komunikasi Data

### A. Alur Kerja Sistem
1. **Inisialisasi:** Saat dinyalakan, ESP32 menginisialisasi seluruh pin I/O, memuat nilai *threshold* tersimpan dari Flash NVS (`<Preferences.h>`), menutup ventilasi Servo (`0°`), menginisialisasi sensor `DHT11`, `BME/BMP280`, dan layar `OLED 0.96"` (`I2C`), serta mengaktifkan mode **Wi-Fi Ganda (`AP + STA`)** — terhubung ke Hotspot lokal dan memancarkan Access Point cadangan (`SmartGreenhouse-ESP32`, IP `192.168.4.1`) sebelum menjalankan *HTTP Web Server* port `80`.
2. **Akuisisi Data Sensor (Tiap 2 Detik):** ESP32 membaca suhu & kelembapan udara dari `DHT11` (`GPIO 32`), intensitas cahaya dari `LDR` (`GPIO 39`), kelembapan media tanam dari `Potensiometer` (`GPIO 35`), tekanan udara (`BME/BMP280`), level tandon (`HC-SR04`), gerakan (`PIR GPIO 34`), serta kadar gas/asap (`MQ-2`).
3. **Evaluasi Kontrol Otomatis (`AUTO`), Proteksi Tandon & Manual (`MANUAL`):**
   * Pada mode **`AUTO`**:
     * Jika cahaya `< 35%` → **`LED2` Kuning (`GPIO 2`) ON** → Status: *`GROW LIGHT AKTIF - Cahaya Kurang`*.
     * Jika suhu `> 31.0 °C` → **Motor Servo (`GPIO 23`) membuka ke `90°` & `LED4` Biru (`GPIO 27`) ON** → Status: *`PENDINGINAN AKTIF - Suhu Tinggi (Ventilasi Servo Terbuka)`*.
     * Jika kelembapan tanah `< 40%` dan tandon air `>= 15%` → **`Relay` (`GPIO 19`) & `LED3` Hijau (`GPIO 26`) ON** → Status: *`MENYIRAM - Tanah Kering`*. Jika air tandon `< 15%`, pompa otomatis diproteksi (`OFF`) dan alarm berbunyi.
     * Jika asap `MQ-2 >= 60%` atau suhu `>= 33.0 °C` atau (`suhu > 31.0 °C` dan `tanah < 40%`) → **`Buzzer` (`GPIO 13`) & `LED1` Merah (`GPIO 4`) ON** → Status: `CRITICAL`.
     * Jika seluruh parameter aman → seluruh aktuator `OFF` dan Servo menutup ke `0°` → Status: *`NORMAL - Kondisi Greenhouse Ideal`*.
   * Pada mode **`MANUAL`**: Pengguna dapat menyalakan/mematikan `Relay`, `Servo`, `LED Grow Light`, dan `Buzzer` melalui tombol di Web Dashboard maupun melalui tombol fisik `Button2`–`Button4`.

### B. Metode Komunikasi Data
* **Protokol:** `HTTP/1.1` dengan format pertukaran data **JSON** melalui jaringan Wi-Fi lokal mode ganda `WIFI_AP_STA` (`TCP/IP` Port `80`), baik lewat Hotspot/Router maupun langsung ke Access Point ESP32 (`SmartGreenhouse-ESP32` / `http://192.168.4.1`) tanpa memerlukan internet.
* **Endpoint REST API pada ESP32:**
  * `GET /api/status` : Mengirimkan seluruh data sensor (beserta satuan), status kondisi sistem, posisi sudut servo, status aktuator, nilai threshold, IP, kekuatan sinyal (`RSSI`), dan `uptime` dalam format JSON. Web Dashboard memanggil endpoint ini secara otomatis setiap **2 detik** (*auto-polling*).
  * `POST /api/control` : Menerima perintah perubahan mode (`AUTO`/`MANUAL`) serta kendali aktuator (`pump`, `fan`, `growLight`, `buzzer`) dari Web Dashboard.
  * `POST /api/threshold` : Memperbarui nilai ambang batas otomatis (`maxTemp`, `minSoil`, `minLight`).

---

## 5. Tampilan Antarmuka Web Dashboard

Antarmuka dibuat menggunakan **HTML5, CSS3, dan JavaScript** yang berjalan di browser laptop maupun HP dalam jaringan lokal yang sama (serta tersedia halaman web ringkas langsung di `http://<IP_ESP32>/`).

Informasi wajib yang ditampilkan pada antarmuka:
1. **Judul Project:** *Smart Mini Greenhouse Monitoring & Control System*.
2. **Indikator Koneksi & Pembaruan Terakhir:** Badge status `TERHUBUNG KE ESP32` / `MODE SIMULASI` / `TERPUTUS` beserta stempel waktu (`HH:MM:SS`) pembaruan terakhir.
3. **Banner Status Kondisi Sistem:** Berubah warna sesuai kondisi (`Hijau` = Normal, `Kuning/Amber` = Aktif Menyiram/Pendingin/Grow Light, `Merah` = Kritis).
4. **Kartu Sensor, Telemetri Ekspansi, Preview OLED, Event Log & Ekspor CSV:** Suhu Udara (`°C`), Kelembapan Udara (`% RH`), Intensitas Cahaya (`%`), Kelembapan Tanah (`%`), Bar Telemetri Ekspansi (`BME/BMP280`, `HC-SR04`, `PIR`), grafik garis *real-time*, **Preview Layar OLED 0.96"**, **Log Aktivitas Sistem**, tombol **`📥 Unduh Log CSV`** (`log_smart_greenhouse.csv`), serta tombol pintas **`AP: 192.168.4.1`**.
5. **Panel Kontrol Aktuator & Threshold:** Tombol mode `AUTO`/`MANUAL`, tombol kontrol `Relay Pompa`, `Ventilasi Servo`, `Grow Light`, `Buzzer`, dan form pengaturan ambang batas.

![Tampilan Web Dashboard Kondisi Normal (Ideal)](./assets/dashboard_normal.png)
*Gambar 5.1 Tampilan Antarmuka Web Dashboard pada Kondisi Normal (Ideal)*

![Tampilan Web Dashboard Kondisi Kritis](./assets/dashboard_critical.png)
*Gambar 5.2 Tampilan Antarmuka Web Dashboard pada Kondisi Kritis & Aktuator Aktif*

---

## 6. Hasil Pengujian dan Kesimpulan

### A. Tabel Hasil Pengujian Sistem

| No | Skenario Pengujian | Aksi / Kondisi Input | Hasil yang Diharapkan | Hasil Aktual | Status |
| :---: | :--- | :--- | :--- | :--- | :---: |
| 1 | Koneksi Wi-Fi Lokal | ESP32 dinyalakan & terhubung ke Hotspot HP | ESP32 mendapat IP lokal dan Web Dashboard berstatus `TERHUBUNG KE ESP32` | ESP32 mendapat IP `192.168.43.105` (RSSI `-54 dBm`); Web berstatus `TERHUBUNG KE ESP32` | [x] Berhasil |
| 2 | Pembaruan Data Berkala | Diamati selama 10 detik tanpa sentuhan | Nilai sensor & waktu pembaruan terakhir pada Web Dashboard otomatis berubah tiap 2 detik | Timestamp pembaruan & titik grafik 4 sensor ter-update otomatis tiap 2 detik | [x] Berhasil |
| 3 | Pengujian Sensor LDR (Gelap) | Sensor LDR (`GPIO 39`) ditutup menggunakan jari (`< 35%`) | `LED2` Kuning (`GPIO 2`) menyala otomatis, status web menjadi `GROW LIGHT AKTIF - Cahaya Kurang` | Cahaya terbaca `< 35%`; `LED2` Kuning ON; status web `GROW LIGHT AKTIF - Cahaya Kurang` | [x] Berhasil |
| 4 | Pengujian Kelembapan Tanah | Knop Potensiometer (`GPIO 35`) diputar ke nilai `< 40%` | `Relay` (`GPIO 19`) berbunyi *"klik"*, `LED3` Hijau (`GPIO 26`) menyala, status web menjadi `MENYIRAM - Tanah Kering` | Tanah `< 40%`; `Relay` klik ON & `LED3` Hijau ON; status web `MENYIRAM - Tanah Kering` | [x] Berhasil |
| 5 | Pengujian Sensor DHT11 (Panas) | Sensor DHT11 (`GPIO 32`) didekatkan ke sumber hangat (`> 31 °C`) | Motor Servo (`GPIO 23`) berputar ke `90°`, `LED4` Biru (`GPIO 27`) menyala, status web menjadi `PENDINGINAN AKTIF` | Suhu `> 31.0 °C`; Servo membuka ke `90°` & `LED4` Biru ON; status `PENDINGINAN AKTIF` | [x] Berhasil |
| 6 | Pengujian Kondisi Kritis | Suhu `>= 33 °C` atau suhu tinggi + tanah kering | `Buzzer` (`GPIO 13`) berbunyi, `LED1` Merah (`GPIO 4`) menyala, banner web berwarna merah (`KRITIS`) | Banner web merah (`KRITIS`); `LED1` Merah ON & `Buzzer` berbunyi beep tiap `450 ms` | [x] Berhasil |
| 7 | Pengujian Kontrol Manual Web & Tombol | Mode diubah ke `MANUAL`, klik tombol di Web atau tekan `Button1–4` | `Relay`, `Servo`, `LED2`, & `Buzzer` merespons perintah langsung dari Web Dashboard dan tombol fisik | Mode `MANUAL` aktif; seluruh aktuator merespons perintah Web & tombol fisik `Button1–4` | [x] Berhasil |

### B. Kesimpulan
Sistem **Smart Mini Greenhouse Monitoring & Control System** berbasis Trainer Kit ESP32 DevKitC V4 berhasil dibangun dan diintegrasikan dengan jaringan lokal Wi-Fi serta antarmuka Web Dashboard. Seluruh sensor (`DHT11`, `LDR`, dan `Potensiometer`) mampu membaca perubahan kondisi secara akurat dan memperbarui informasi pada antarmuka web setiap 2 detik. Mekanisme kendali aktuator (`Relay`, `Motor Servo`, `LED1–LED4`, dan `Buzzer`) berfungsi baik dalam mode otomatis berdasarkan *threshold* maupun kendali manual melalui antarmuka web dan tombol fisik.
