# Panduan Presentasi & Demonstrasi UAS
## Smart Mini Greenhouse Monitoring & Control System (ESP32 DevKitC V4)

Dokumen ini disusun sebagai panduan praktis bagi kelompok agar sesi **Presentasi & Demonstrasi Live (14 – 26 Desember 2026)** berjalan lancar, terstruktur, dan siap menghadapi pertanyaan dosen penguji.

---

## 1. Pembagian Peran Tim Presentasi (3 Anggota)

| Peran | Fokus Penjelasan & Tugas Saat Demo |
| :--- | :--- |
| **Anggota 1 — Presenter Arsitektur & Firmware** | Menjelaskan latar belakang, rancangan arsitektur ESP32 DevKitC V4, pemetaan GPIO pada papan PCB, cara kerja *non-blocking* (`millis()`), dan melakukan aksi demo fisik di papan board (tutup LDR, putar Potensiometer, hangatkan DHT11, tekan `Button1–4`). |
| **Anggota 2 — Operator Web Dashboard & Jaringan** | Menjelaskan topologi Wi-Fi lokal (`WIFI_AP_STA`: Hotspot + Access Point Fallback `SmartGreenhouse-ESP32`), REST API JSON, serta mengoperasikan Web Dashboard di proyektor (menunjukkan perubahan status banner, grafik, Preview OLED, Event Log, tombol `MANUAL`, pengaturan *threshold*, dan tombol **`📥 Unduh Log CSV`**). |
| **Anggota 3 — Moderator & Dokumentasi Hasil Uji** | Membuka dan menutup presentasi, menjelaskan kesesuaian dengan rubrik penilaian UAS, membacakan ringkasan tabel pengujian (`TC-01` s.d. `TC-07`), serta mengarahkan sesi tanya-jawab. |

---

## 2. Checklist Persiapan 5 Menit Sebelum Maju

1. **Catu Daya & Board:** Sambungkan papan **All-in-One Trainer Kit ESP32 V4** ke laptop menggunakan kabel Micro-USB. Pastikan **`Button4` (`GPIO 12`)** tidak tertekan saat menyalakan daya.
2. **Cek Layar OLED 0.96" (`I2C`):** Pastikan layar OLED di kanan-atas board menyala dan menampilkan `SMART GREENHOUSE V4` beserta IP Address (`STA` atau `AP: 192.168.4.1`).
3. **Koneksi Jaringan Laptop:**
   - **Opsi A (Utama):** Nyalakan Hotspot HP sesuai `WIFI_SSID` di firmware; sambungkan laptop ke Hotspot yang sama.
   - **Opsi B (Anti-Gagal Demo):** Jika Hotspot kelas padat/bermasalah, langsung sambungkan Wi-Fi laptop ke SSID **`SmartGreenhouse-ESP32`** (sandi **`12345678`**).
4. **Buka Web Dashboard:** Buka file [web-dashboard/index.html](../web-dashboard/index.html) di Chrome/Edge, klik **`Live ESP32 (Wi-Fi Lokal)`**, masukkan IP dari layar OLED (atau klik tombol **`AP: 192.168.4.1`**), lalu pastikan badge berubah menjadi **`TERHUBUNG KE ESP32`**.
5. **Siapkan Mode Cadangan:** Pastikan slider di **Panel Simulator Demo** tetap berfungsi sebagai cadangan darurat apabila board mengalami kendala fisik.

---

## 3. Skenario Demo Live Langkah-demi-Langkah (`±5 Menit`)

1. **TC-01 & TC-02 — Koneksi & Pembaruan Berkala (45 detik):**
   - Tunjukkan layar **OLED 0.96"** di papan PCB yang menampilkan IP & data sensor yang sama persis dengan **Preview Layar OLED** di Web Dashboard.
   - Diamkan `6` detik agar dosen melihat angka **Pembaruan Terakhir (`HH:MM:SS`)** dan titik grafik bertambah otomatis tiap `2` detik, sekaligus tunjukkan **Bar Telemetri Ekspansi** (`BME/BMP280`, `HC-SR04`, `PIR GPIO 34`).
2. **TC-03 — Uji Pencahayaan Otomatis (`LDR 39` → `LED2 Kuning`):**
   - Tutup sensor **LDR** dengan jari hingga nilai cahaya `< 35%`.
   - Tunjukkan **`LED2` Kuning (`GPIO 2`)** menyala di board, banner web menjadi **`GROW LIGHT AKTIF - Cahaya Kurang`**, dan **Event Log** mencatat aktivasi *Grow Light*.
3. **TC-04 — Uji Irigasi Otomatis (`Potensiometer 35` → `Relay 19` + `LED3 Hijau`):**
   - Putar knop **Potensiometer** ke kiri hingga kelembapan tanah `< 40%`.
   - Dengarkan bunyi *"KLIK"* dari **Relay Biru (`GPIO 19`)**, tunjukkan **`LED3` Hijau (`GPIO 26`)** menyala, dan status menjadi **`MENYIRAM - Tanah Kering`**.
4. **TC-05 & TC-06 — Uji Suhu Panas & Kondisi Kritis (`DHT11 32` → `Servo 23` + `Buzzer 13`):**
   - Hembuskan udara hangat / dekatkan tangan hangat ke **DHT11 (`GPIO 32`)** hingga suhu `> 31.0 °C` (atau turunkan sementara batas *Suhu Maks* di form **Threshold** menjadi `29.0 °C` agar cepat memicu saat ruangan ber-AC!).
   - Tunjukkan **Motor Servo SG90 (`GPIO 23`)** membuka ventilasi ke `90°`, **`LED4` Biru (`GPIO 27`)** menyala, lalu gabungkan dengan tanah `< 40%` hingga banner berubah **Merah (`KRITIS`)**, **`LED1` Merah** menyala, dan **`Buzzer`** berbunyi *beep*.
5. **TC-07 — Uji Kontrol Manual (Web & Tombol Fisik) + Ekspor CSV:**
   - Klik **`MANUAL`** di Web Dashboard (atau tekan **`Button1` Merah `GPIO 33`**), nyalakan/matikan **Pompa (`Button3`)**, **Servo (`Button4`)**, dan **Grow Light (`Button2`)**.
   - Terakhir, klik tombol **`📥 Unduh Log CSV`** untuk membuktikan data rekaman sensor dapat diekspor menjadi `log_smart_greenhouse.csv`, dan tunjukkan bahwa nilai **Threshold** tetap tersimpan di **Flash NVS ESP32** (`<Preferences.h>`) meskipun board di-*reset*.
   - *(Nilai Plus Simulator)*: Tunjukkan slider **Level Tandon Air (`< 15%`)** yang otomatis memutus pompa (*Low-Water Cut-Off*) serta slider **Gas/Asap `MQ-2` (`>= 60%`)** dan toggle **Gerakan `PIR`**.

---

## 4. Daftar Tanya-Jawab (FAQ) Penguji UAS

1. **T: Mengapa semua sensor analog (`LDR`, `Potensiometer`, `Soil Moisture`) dipasang di pin GPIO 34, 35, dan 39?**
   - **J:** Karena pada mikrokontroler ESP32, blok **`ADC2`** dinonaktifkan otomatis oleh driver Wi-Fi saat Wi-Fi aktif. Pin `GPIO 34, 35, 39` termasuk blok **`ADC1`**, sehingga tetap stabil dibaca ketika HTTP Web Server Wi-Fi berjalan.
2. **T: Bagaimana jika jaringan Wi-Fi atau Hotspot mati saat alat dipakai di lapangan?**
   - **J:** Firmware memakai mode ganda **`WIFI_AP_STA`**. Meskipun koneksi ke Hotspot/Router (`STA`) terputus, ESP32 tetap memancarkan **Access Point cadangan (`SmartGreenhouse-ESP32`)** pada IP tetap `192.168.4.1`, dan tombol fisik `Button1–4` serta layar OLED di papan tetap berjalan mandiri.
3. **T: Mengapa menggerakkan Servo menggunakan pulsa PWM manual (`moveServoAngle`) dan bukan library `ESP32Servo`?**
   - **J:** Pembangkitan pulsa 50 Hz (`500–2400 µs`) selama 25 siklus hanya saat sudut target berubah (`0° ↔ 90°`) mencegah konflik timer antar-versi ESP32 Arduino Core (2.x vs 3.x) sekaligus menghilangkan dengungan/getaran (*jitter*) pada micro servo SG90.
4. **T: Mengapa file HTML dashboard (`index.html`) yang dibuka langsung dari folder laptop (`file://`) bisa mengambil data dari ESP32?**
   - **J:** Karena seluruh endpoint REST API pada firmware ESP32 mengirimkan header **CORS (`Access-Control-Allow-Origin: *`)** dan menangani preflight **`HTTP OPTIONS (204)`**, sehingga browser mengizinkan komunikasi lintas-asal tanpa server tambahan.
5. **T: Apa fungsi `Button4` pada `GPIO 12` tidak boleh ditekan saat boot?**
   - **J:** `GPIO 12` merupakan pin *strapping* (`MTDI`) yang menentukan tegangan flash internal ESP32 saat proses *booting* atau *upload*. Selama tombol tidak ditekan saat reset/upload, pin aman dipakai sebagai input digital `INPUT_PULLUP`.
