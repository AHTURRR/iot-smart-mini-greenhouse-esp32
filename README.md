# Smart Mini Greenhouse Monitoring & Control System (ESP32)

Project Akhir UAS Internet of Things (IoT) berbasis **Development Board IoT ESP32 DevKitC V4 (Starter IoT)** dengan antarmuka **Web Dashboard** lokal (berjalan tanpa memerlukan koneksi internet).

---

## Struktur Project

```text
Project_IoT_2/
├── firmware/
│   └── smart_greenhouse_esp32/
│       └── smart_greenhouse_esp32.ino                # Program ESP32 + HTTP Web Server + REST API
├── web-dashboard/
│   ├── index.html                                    # Antarmuka Web Dashboard (Monitoring, Kontrol & Simulator)
│   ├── style.css                                     # Desain UI responsif tema Greenhouse
│   └── app.js                                        # Logika polling API ESP32, grafik Canvas offline, & Mode Simulasi
├── docs/
│   ├── assets/                                       # Foto board, diagram blok, flowchart, & screenshot UI
│   ├── PANDUAN_BOARD_DAN_PINOUT.md                   # Cara cek GPIO board Trainer Kit ESP32 V4 & setup Arduino IDE
│   ├── PANDUAN_PRESENTASI_UAS.md                     # Skrip demo live, pembagian peran, & FAQ penguji UAS
│   ├── PRD_SMART_GREENHOUSE.md                       # Product Requirements Document (PRD)
│   ├── DRAFT_LAPORAN_UAS.md                          # Draft laporan lengkap sesuai syarat tugas UAS
│   ├── generate_report_docx.py                       # Script generator diagram & laporan Word (.docx)
│   ├── Laporan_Project_Akhir_IoT_Smart_Greenhouse.docx
│   ├── Laporan_Project_Akhir_IoT_Smart_Greenhouse_Final.docx
│   ├── desain_3d_interaktif.html                     # Viewer 3D: meja simulasi tanaman kecil & rangkaian breadboard/jumper
│   ├── PROPOSAL_IMPLEMENTASI_LAPANGAN.md             # Proposal prototipe awal (Trainer Kit + breadboard + jumper, tanpa servo)
│   ├── generate_proposal_docx.py                     # Generator gambar 3D & dokumen Word proposal
│   └── Proposal_Prototipe_Awal_Smart_Greenhouse.docx
├── PRD.md                                        # PRD v2.0 (konsep final: penyiraman otomatis, tanpa servo)
└── README.md
```

---

## Cara Menggunakan

### 1. Uji Coba Antarmuka Web Dashboard (Langsung di Browser)
Anda dapat langsung melihat dan menguji seluruh fungsi antarmuka **sebelum** mengunggah program ke ESP32:
1. Buka file [web-dashboard/index.html](web-dashboard/index.html) langsung di browser (Chrome / Edge).
2. Pastikan berada di **Mode Simulasi (Tanpa Alat)**.
3. Coba tombol skenario preset (*Kondisi Ideal*, *Siang Terik*, *Malam Hari*, *Tanah Kering*, *Kondisi Kritis*) atau geser slider sensor untuk melihat perubahan status banner, grafik *real-time*, dan respons aktuator otomatis/manual.

### 2. Upload Program ke Board ESP32 DevKitC V4
1. Ikuti panduan instalasi library (`DHT sensor library` & `Adafruit Unified Sensor`) serta verifikasi label GPIO PCB di [docs/PANDUAN_BOARD_DAN_PINOUT.md](docs/PANDUAN_BOARD_DAN_PINOUT.md). *(Layar OLED 0.96" I2C berjalan langsung memakai library `Wire.h` bawaan ESP32).*
2. Buka [firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino](firmware/smart_greenhouse_esp32/smart_greenhouse_esp32.ino).
3. *(Opsional)* Ganti `WIFI_SSID` dan `WIFI_PASSWORD` dengan **Hotspot HP / Wi-Fi Lokal** Anda. Jika dibiarkan atau hotspot tidak tersedia, ESP32 otomatis memancarkan **Access Point Fallback** (`SmartGreenhouse-ESP32`, sandi `12345678`, IP `192.168.4.1`).
4. Upload ke board ESP32, lalu lihat **IP Address ESP32** langsung pada **Layar OLED 0.96"** di board atau di **Serial Monitor (`115200` baud)**.

### 3. Hubungkan Web Dashboard ke ESP32 Asli
1. Hubungkan laptop/HP ke jaringan Hotspot yang sama dengan ESP32, **atau** sambungkan langsung ke Wi-Fi **`SmartGreenhouse-ESP32`** (sandi `12345678`).
2. Buka [web-dashboard/index.html](web-dashboard/index.html), klik **Live ESP32 (Wi-Fi Lokal)**, masukkan IP dari layar OLED (atau klik tombol pintas **`AP: 192.168.4.1`**), lalu klik **Hubungkan**.
3. Gunakan tombol **`📥 Unduh Log CSV`** pada panel grafik kapan saja untuk mengunduh rekaman data pengujian (`log_smart_greenhouse.csv`).
4. *(Alternatif)* Anda juga bisa membuka langsung `http://<IP_ESP32>/` atau `http://192.168.4.1/` dari browser HP untuk mengakses halaman web ringkas di memori ESP32.

### 4. Prototipe Awal: Tanaman Kecil + Breadboard + Kabel Jumper (Tanpa Servo)
1. Buka [docs/desain_3d_interaktif.html](docs/desain_3d_interaktif.html) di browser. Tersedia 2 tampilan: **Meja Simulasi Tanaman Kecil** dan **Rangkaian Breadboard & Kabel Jumper**.
2. Baca proposal: [docs/PROPOSAL_IMPLEMENTASI_LAPANGAN.md](docs/PROPOSAL_IMPLEMENTASI_LAPANGAN.md) atau versi Word `docs/Proposal_Prototipe_Awal_Smart_Greenhouse.docx`.
3. Servo dimatikan lewat `#define ENABLE_SERVO false` di firmware.
4. *Catatan:* gambar 3D adalah ilustrasi konsep; rangkaian belum diuji pada perangkat fisik.

---

## Checklist Demonstrasi UAS (Sesuai Soal Project Akhir)

- [ ] **Koneksi Jaringan & OLED Onboard:** ESP32 memancarkan AP cadangan (`SmartGreenhouse-ESP32` / `192.168.4.1`) sekaligus terhubung ke Hotspot lokal (`LED3 Hijau` berkedip 2x), layar **OLED 0.96" (`GPIO 21/22`)** menampilkan IP & nilai sensor, dan badge web menunjukkan `TERHUBUNG KE ESP32`.
- [ ] **Pembacaan Sensor Berubah:**
  - Tutup sensor **LDR (`GPIO 39`)** dengan jari → persentase cahaya turun (`< 35%`) → **`LED2` Kuning (`GPIO 2` - Grow Light)** menyala.
  - Putar knop **Potensiometer (`GPIO 35`)** ke nilai `< 40%` → **`Relay` (`GPIO 19` - Pompa Air)** berbunyi *"klik"* + **`LED3` Hijau (`GPIO 26`)** menyala.
  - Dekatkan sumber hangat / hembuskan napas ke **DHT11 (`GPIO 32`)** → suhu naik `> 31.0 °C` → **Motor `Servo SG90` (`GPIO 23`)** membuka ventilasi ke `90°` + **`LED4` Biru (`GPIO 27`)** menyala.
  - Buat suhu `>= 33.0 °C` (atau suhu `> 31.0 °C` & tanah `< 40%`) → **`Buzzer` (`GPIO 13`)** berbunyi *beep* + **`LED1` Merah (`GPIO 4`)** menyala dan status web menjadi `KRITIS`.
- [ ] **Data Terkirim & Status Sesuai:** Nilai sensor + satuan, Bar Telemetri Ekspansi (`BME280`, `HC-SR04`, `PIR 34`, `MQ-2`, `OLED`), banner *Status Kondisi Sistem*, posisi sudut Servo (`0°`/`90°`), *Preview OLED*, *Event Log*, serta *Waktu Pembaruan Terakhir* diperbarui otomatis tiap 2 detik.
- [ ] **Kendali Aktuator, Proteksi & Penyimpanan NVS:** Mode `AUTO` merespons sensor secara otomatis (termasuk proteksi pompa saat tandon `< 15%` & alarm asap `MQ-2 >= 60%`), perubahan *Threshold* tersimpan permanen di **Flash NVS (`Preferences`)**, dan Mode `MANUAL` mengendalikan aktuator lewat Web maupun `Button1–Button4`.

