# Proposal Prototipe Awal — Smart Mini Greenhouse pada Tanaman Kecil
## Trainer Kit ESP32 + Breadboard + Kabel Jumper (Tanpa Servo)

---

## Bab I. Konsep & Tujuan

Prototipe awal ini **tidak memakai perangkat industri**. Yang dipakai hanya perangkat IoT yang sudah ada (Trainer Kit ESP32 V4), diperluas dengan **kabel jumper** dan **breadboard** agar sensor dan aktuator bisa dijangkaukan ke **tanaman kecil** di atas meja. **Servo tidak dipasang** dulu (`ENABLE_SERVO = false` di firmware); suhu tinggi cukup ditandai **LED4 biru (GPIO 27)** dan **Buzzer/LED1** saat kritis.

Firmware dan Web Dashboard yang ada tetap dipakai (AUTO/MANUAL, threshold NVS, proteksi level air, akses dari HP via `http://192.168.4.1`).

> **Catatan jujur:** Desain 3D hanyalah ilustrasi konsep. Rangkaian belum diuji pada perangkat fisik di lingkungan ini; uji dan kalibrasi di meja Anda.

## Bab II. Perangkat

| Kelompok | Komponen | Keterangan |
| :--- | :--- | :--- |
| **Sudah ada (Trainer Kit)** | ESP32, OLED, LED1–4, Button1–4, Buzzer, LDR, Relay biru, DHT11, HC-SR04, potensiometer | Dipakai apa adanya |
| **Dipindah via jumper** | DHT11, HC-SR04 | Jika modul bisa dicabut dari soket, cabut lalu sambung jumper. Jika tersolder, letakkan board dekat tanaman. |
| **Tidak dipasang** | Servo SG90 (GPIO 23) | `ENABLE_SERVO = false` |
| **Tambahan murah** | Breadboard, kabel jumper (M-M, M-F, F-F), pot kecil + tanaman, gelas/botol 15–20 cm | |
| **Opsional** | Probe soil moisture (kapasitif), pompa celup mini 5V + selang, 1 LED + resistor 220 Ω | Estimasi tambahan ± Rp 35.000–85.000 (harga indikatif) |

## Bab III. Tabel Sambungan Kabel Jumper

| Fungsi | Pin ESP32 | Sambungan |
| :--- | :---: | :--- |
| Suhu & RH (DHT11) | GPIO 32 | VCC → 3.3V, GND → GND, DATA → GPIO 32 |
| Cahaya (LDR) | GPIO 39 | Tetap di board |
| Kelembapan tanah | GPIO 34 (atau pot GPIO 35) | Probe: VCC → 3.3V, GND → GND, AOUT → GPIO 34 |
| Level air (HC-SR04) | Trig 5 / Echo 18 | VCC → 5V, GND → GND; dipasang di bibir gelas menghadap air |
| Pompa mini 5V | GPIO 19 (Relay) | 5V → COM, NO → pompa (+), pompa (−) → GND |
| Grow light tambahan | GPIO 2 | GPIO 2 → resistor 220 Ω → LED (+), LED (−) → GND |
| Servo | GPIO 23 | **Dikosongkan** |

**Penyesuaian kecil:**
- Memakai probe di **GPIO 34**: ubah `#define PIN_POT_SOIL 35` menjadi `34` (PIR otomatis nonaktif). Probe kapasitif biasanya nilainya **tinggi saat kering**, jadi set `POT_INVERTED true`.
- Rentang level air firmware 3–18 cm dari sensor ke permukaan air; cocok untuk gelas/botol sekitar 15–20 cm.
- Pompa kecil boleh dari pin 5V board; jika board reset saat pompa nyala, gunakan powerbank terpisah dengan GND yang disatukan.
- Dashboard masih menampilkan "servo 0°"; ini normal.

## Bab IV. Desain 3D

- Meja simulasi: ![Prototipe](./assets/desain_3d_prototipe_tanaman_kecil.png)
- Rangkaian breadboard & jumper: ![Wiring](./assets/desain_3d_wiring_breadboard_jumper.png)
- Model interaktif 360°: [desain_3d_interaktif.html](./desain_3d_interaktif.html)

## Bab V. Skenario Uji

1. **Cahaya:** tutup LDR → cahaya < 35% → LED2 (grow light) menyala.
2. **Penyiraman:** tancapkan probe ke tanah kering (< 40%) → relay klik, LED3 hijau, pompa menyiram pot; tanah basah → pompa mati.
3. **Proteksi air:** air gelas < 15% → pompa dicegah menyala.
4. **Suhu tinggi (tanpa servo):** hangatkan DHT11 > 31 °C → LED4 biru menyala; suhu ≥ 33 °C atau suhu tinggi + tanah kering → Buzzer + LED1 (KRITIS).
5. **Pantau dari HP:** sambung ke Wi-Fi `SmartGreenhouse-ESP32` (sandi `12345678`), buka `http://192.168.4.1`.
