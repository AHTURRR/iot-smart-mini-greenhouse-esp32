/**
 * ============================================================================
 * SMART MINI GREENHOUSE MONITORING & CONTROL SYSTEM
 * ============================================================================
 * Target Hardware : All-in-One Trainer Kit ESP32 DevKit V4 (38-Pin)
 * Tujuan          : Project Akhir / UAS Internet of Things (IoT)
 *
 * Pemetaan Komponen Terintegrasi pada PCB Board Anda:
 * - DHT11 (Suhu & RH Udara)          -> GPIO 32
 * - LDR (Intensitas Cahaya)          -> GPIO 39 (ADC1)
 * - Potensiometer (Simulasi Tanah)   -> GPIO 35 (ADC1)
 * - Relay Biru (Pompa Air Irigasi)   -> GPIO 19
 * - Motor Servo SG90 (Ventilasi)     -> GPIO 23
 * - Buzzer (Alarm Kondisi Kritis)    -> GPIO 13
 * - LED1 Merah (Alarm Kritis)        -> GPIO 4
 * - LED2 Kuning (Lampu Grow Light)   -> GPIO 2
 * - LED3 Hijau (Indikator Pompa)     -> GPIO 26
 * - LED4 Biru (Indikator Ventilasi)  -> GPIO 27
 * - Button1 Merah (Mode AUTO/MANUAL) -> GPIO 33
 * - Button2 Kuning (Toggle LED2)     -> GPIO 25
 * - Button3 Hijau (Toggle Relay)     -> GPIO 14
 * - Button4 Biru (Toggle Servo/Fan)  -> GPIO 12
 * - Layar OLED 0.96" SSD1306 (I2C)   -> SDA GPIO 21, SCL GPIO 22
 * - Sensor BME/BMP280 (I2C)        -> SDA GPIO 21, SCL GPIO 22 (Tekanan hPa)
 * - Sensor Gerak PIR HC-SR501      -> GPIO 34
 * - Ultrasonik HC-SR04 (Tandon)    -> Trig GPIO 5, Echo GPIO 18
 * - Sensor Gas & Asap MQ-2 (ADC1)  -> GPIO 36 (VP)
 * - Wi-Fi Mode Ganda (AP + STA)      -> Hotspot Lokal + AP Fallback (192.168.4.1)
 * - Penyimpanan Threshold NVS      -> Preferences (Flash ESP32)
 *
 * Library Wajib (Install lewat Arduino Library Manager):
 * - "DHT sensor library" by Adafruit
 * - "Adafruit Unified Sensor" by Adafruit
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Preferences.h>
#include <DHT.h>

// ============================================================================
// 1. KONFIGURASI WI-FI JARINGAN LOKAL & ACCESS POINT FALLBACK (AP + STA)
// ============================================================================
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Access Point cadangan otomatis aktif (IP tetap: 192.168.4.1)
const char* AP_SSID       = "SmartGreenhouse-ESP32";
const char* AP_PASSWORD   = "12345678"; // Minimal 8 karakter

// ============================================================================
// 2. KONFIGURASI PIN GPIO SESUAI PCB TRAINER KIT ESP32 V4
// ============================================================================
#define PIN_OLED_SDA      21   // I2C SDA -> Layar OLED 0.96" SSD1306 & BME/BMP280
#define PIN_OLED_SCL      22   // I2C SCL -> Layar OLED 0.96" SSD1306 & BME/BMP280
#define OLED_I2C_ADDR     0x3C
#define BMP280_ADDR_1     0x76
#define BMP280_ADDR_2     0x77

#define PIN_PIR           34   // Sensor Gerak PIR HC-SR501 Onboard (5V | 34 | GND)
#define PIN_TRIG          5    // Pin Trigger Ultrasonik HC-SR04 (Level Tandon Air)
#define PIN_ECHO          18   // Pin Echo Ultrasonik HC-SR04 (Level Tandon Air)
#define PIN_MQ2           36   // Sensor Gas & Asap MQ-2 Onboard (GPIO 36 / VP - ADC1)
#define USE_MQ2_ADC       false // Ubah ke true jika pin analog MQ-2 terhubung ke GPIO 36
#define THRESH_MIN_TANK   15   // Batas minimum air tandon (%) untuk proteksi pompa
#define THRESH_MAX_SMOKE  60   // Batas bahaya kadar gas/asap MQ-2 (%)

#define PIN_DHT           32   // Sensor DHT22 di Wokwi (di alat asli ganti kembali ke DHT11)
#define DHT_TYPE          DHT22

#define PIN_LDR           39   // Sensor Cahaya LDR (ADC1)
#define PIN_POT_SOIL      35   // Knop Potensiometer sebagai Input Kelembapan Tanah (ADC1)

#define PIN_RELAY         19   // Relay Biru Onboard -> Pompa Air Irigasi
#define PIN_SERVO         23   // Motor Servo SG90 -> Ventilasi Atap Greenhouse
#define PIN_BUZZER        13   // Buzzer Onboard -> Alarm Kondisi Kritis

#define PIN_LED1_RED      4    // LED1 (Merah)  -> Indikator Alarm Kritis (bersama Buzzer)
#define PIN_LED2_YELLOW   2    // LED2 (Kuning) -> Lampu Grow Light (LDR gelap)
#define PIN_LED3_GREEN    26   // LED3 (Hijau)  -> Indikator Pompa Air (mengikuti Relay)
#define PIN_LED4_BLUE     27   // LED4 (Biru)   -> Indikator Pendingin/Ventilasi (mengikuti Servo)

#define PIN_BTN1_MODE     33   // Button1 (Merah)  -> Ganti Mode AUTO / MANUAL
#define PIN_BTN2_GROW     25   // Button2 (Kuning) -> Toggle Grow Light (LED2) di Mode MANUAL
#define PIN_BTN3_PUMP     14   // Button3 (Hijau)  -> Toggle Pompa Air (Relay + LED3) di Mode MANUAL
#define PIN_BTN4_FAN      12   // Button4 (Biru)   -> Toggle Ventilasi (Servo + LED4) di Mode MANUAL

// ============================================================================
// 3. OPSI POLARITAS & KALIBRASI SENSOR BOARD
// ============================================================================
// Ubah ke false jika modul relay aktif pada logika HIGH
#define RELAY_ACTIVE_LOW        false

// Ubah ke true jika LED onboard menyala saat diberi logika LOW
#define LED_ACTIVE_LOW          false

// Ubah ke false jika tombol fisik aktif saat ditekan ke 3.3V (bukan ke GND)
#define BUTTON_ACTIVE_LOW       true

// Ubah ke true jika nilai LDR terbalik (saat ditutup tangan angka justru naik)
#define LDR_INVERTED            false

// Ubah ke true jika putaran Potensiometer (kelembapan tanah) arahnya terbalik
#define POT_INVERTED            false

// true = gunakan Knop Potensiometer (GPIO 35) untuk demo kelembapan tanah real-time
// false = gunakan simulasi penguapan otomatis di firmware (cocok untuk testing tanpa potensiometer)
#define USE_POT_AS_SOIL_SENSOR  false

// Sudut Servo SG90 untuk jendela ventilasi greenhouse
#define SERVO_ANGLE_CLOSED      0
#define SERVO_ANGLE_OPEN        90

// ============================================================================
// 4. OBJEK & VARIABEL GLOBAL SISTEM
// ============================================================================
DHT dht(PIN_DHT, DHT_TYPE);
WebServer server(80);

// Data pembacaan sensor terkini
float temperatureC = 28.0;
float humidityAir  = 65.0;
int   lightPercent = 70;
int   soilMoisture = 60;
float pressureHpa  = 1012.5;
int   tankLevel    = 85;
bool  pirMotion    = false;
int   smokePercent = 8;
bool  smokeAlert   = false;
bool  lowTankAlert = false;
int   rawLdrAdc    = 0;
int   rawSoilAdc   = 0;
bool  dhtValid     = false;

Preferences prefs;

// Nilai internal simulasi (dipakai jika sensor eksternal/tandon belum terhubung)
float simulatedSoil = 62.0;
float simulatedTank = 85.0;
bool  bmpConnected  = false;
uint8_t bmpAddr     = BMP280_ADDR_1;

struct Bmp280Calib {
  uint16_t dig_T1;
  int16_t  dig_T2;
  int16_t  dig_T3;
  uint16_t dig_P1;
  int16_t  dig_P2;
  int16_t  dig_P3;
  int16_t  dig_P4;
  int16_t  dig_P5;
  int16_t  dig_P6;
  int16_t  dig_P7;
  int16_t  dig_P8;
  int16_t  dig_P9;
};
Bmp280Calib bmpCal;

// Ambang batas otomatis (Threshold) - bisa diubah dari Web Dashboard
float threshMaxTemp  = 31.0; // °C
int   threshMinSoil  = 40;   // %
int   threshMinLight = 35;   // %

// Mode Operasi & Status Aktuator
bool isAutoMode     = true;
bool pumpState      = false; // Relay (19) + LED3 Hijau (26)
bool fanState       = false; // Servo (23) + LED4 Biru (27)
bool growLightState = false; // LED2 Kuning (2)
bool buzzerState    = false; // Buzzer (13) + LED1 Merah (4)

int currentServoAngle = -1;
bool oledConnected = false;

// Status Kondisi Sistem (Poin B.5)
String systemStatus = "NORMAL - Kondisi Greenhouse Ideal";
String alertLevel   = "NORMAL"; // "NORMAL", "ACTIVE", "CRITICAL"

// Pewaktu non-blocking (millis)
unsigned long lastSensorReadMs = 0;
unsigned long lastBuzzerToggleMs = 0;
unsigned long lastSoilSimMs = 0;
bool buzzerTonePhase = false;

// Struktur debounce untuk 4 tombol fisik (Button1 - Button4)
struct DebouncedButton {
  uint8_t pin;
  int lastReading;
  int stableState;
  unsigned long lastChangeMs;
};

const unsigned long DEBOUNCE_DELAY_MS = 60;
DebouncedButton btnMode = { PIN_BTN1_MODE, HIGH, HIGH, 0 };
DebouncedButton btnGrow = { PIN_BTN2_GROW, HIGH, HIGH, 0 };
DebouncedButton btnPump = { PIN_BTN3_PUMP, HIGH, HIGH, 0 };
DebouncedButton btnFan  = { PIN_BTN4_FAN,  HIGH, HIGH, 0 };

// ============================================================================
// 5. HELPER OUTPUT PERANGKAT KERAS (RELAY, LED, BUZZER, SERVO, OLED I2C)
// ============================================================================
// Tabel font ASCII 5x7 (0x20 - 0x7E) untuk layar OLED 0.96" SSD1306 tanpa library eksternal
static const uint8_t FONT_5X7[][5] PROGMEM = {
  {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
  {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
  {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
  {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
  {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
  {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
  {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
  {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
  {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
  {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
  {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
  {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
  {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
  {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
  {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
  {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
  {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
  {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
  {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04},
  {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
  {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F},
  {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
  {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
  {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78},
  {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
  {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
  {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
  {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C},
  {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7F,0x00,0x00},
  {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08}
};

void oledSendCommand(uint8_t cmd) {
  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x00);
  Wire.write(cmd);
  Wire.endTransmission();
}

void oledDrawTextLine(uint8_t page, const char* text) {
  if (!oledConnected || page > 7) return;
  oledSendCommand(0xB0 | (page & 0x07));
  oledSendCommand(0x00);
  oledSendCommand(0x10);

  char lineBuf[22];
  size_t len = strlen(text);
  for (int i = 0; i < 21; i++) {
    char ch = (i < (int)len) ? text[i] : ' ';
    if (ch < 0x20 || ch > 0x7E) ch = ' ';
    lineBuf[i] = ch;
  }
  lineBuf[21] = '\0';

  for (int batch = 0; batch < 3; batch++) {
    Wire.beginTransmission(OLED_I2C_ADDR);
    Wire.write(0x40);
    for (int k = 0; k < 7; k++) {
      uint8_t idx = (uint8_t)(lineBuf[batch * 7 + k] - 0x20);
      for (int col = 0; col < 5; col++) {
        Wire.write(pgm_read_byte(&FONT_5X7[idx][col]));
      }
      Wire.write(0x00);
    }
    Wire.endTransmission();
  }

  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x40);
  Wire.write(0x00);
  Wire.write(0x00);
  Wire.endTransmission();
}

void initOledDisplay() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.beginTransmission(OLED_I2C_ADDR);
  if (Wire.endTransmission() != 0) {
    oledConnected = false;
    Serial.println("[INFO] Layar OLED 0.96\" (0x3C) tidak terdeteksi di I2C (SDA 21 / SCL 22).");
    return;
  }

  oledConnected = true;
  static const uint8_t initCmds[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
    0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
    0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
  };
  for (size_t i = 0; i < sizeof(initCmds); i++) {
    oledSendCommand(initCmds[i]);
  }
  Serial.println("[OK] Layar OLED 0.96\" SSD1306 I2C aktif (0x3C).");
  oledDrawTextLine(0, "SMART GREENHOUSE V4");
  oledDrawTextLine(1, "Memulai Jaringan...");
  for (uint8_t p = 2; p < 8; p++) {
    oledDrawTextLine(p, "");
  }
}

void updateOledDisplay() {
  if (!oledConnected) return;

  char line[22];
  bool staOk = (WiFi.status() == WL_CONNECTED);
  String activeIp = staOk ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  int servoDeg = (currentServoAngle < 0) ? 0 : currentServoAngle;

  oledDrawTextLine(0, "SMART GREENHOUSE V4");

  snprintf(line, sizeof(line), "IP: %s", activeIp.c_str());
  oledDrawTextLine(1, line);

  if (staOk) {
    snprintf(line, sizeof(line), "AP:192.168.4.1 %ddBm", WiFi.RSSI());
  } else {
    snprintf(line, sizeof(line), "AP: 192.168.4.1");
  }
  oledDrawTextLine(2, line);

  snprintf(line, sizeof(line), "Suhu : %.1f C", temperatureC);
  oledDrawTextLine(3, line);

  snprintf(line, sizeof(line), "Udara: %.1f %%RH", humidityAir);
  oledDrawTextLine(4, line);

  snprintf(line, sizeof(line), "Chya:%3d%% Tnh:%3d%%", lightPercent, soilMoisture);
  oledDrawTextLine(5, line);

  snprintf(line, sizeof(line), "Pmp:%-3s V:%2dd Grw:%-3s",
           pumpState ? "ON" : "OFF",
           servoDeg,
           growLightState ? "ON" : "OFF");
  oledDrawTextLine(6, line);

  snprintf(line, sizeof(line), "%-6s | %s",
           isAutoMode ? "AUTO" : "MANUAL",
           alertLevel.c_str());
  oledDrawTextLine(7, line);
}
void writeRelay(bool on) {
  int level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(PIN_RELAY, level);
}

void writeLed(uint8_t pin, bool on) {
  int level = LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(pin, level);
}

// Menggerakkan Motor Servo SG90 menggunakan pulsa PWM 50 Hz standar (tanpa library tambahan)
// Hanya mengirim pulsa ketika sudut berubah agar tidak bergetar dan tidak menghambat WebServer
void moveServoAngle(int targetAngle) {
  targetAngle = constrain(targetAngle, 0, 180);
  if (targetAngle == currentServoAngle) return;

  currentServoAngle = targetAngle;
  int pulseUs = map(targetAngle, 0, 180, 500, 2400);

  for (int cycle = 0; cycle < 25; cycle++) {
    digitalWrite(PIN_SERVO, HIGH);
    delayMicroseconds(pulseUs);
    digitalWrite(PIN_SERVO, LOW);
    delayMicroseconds(20000 - pulseUs);
    if (cycle % 5 == 0) {
      server.handleClient();
    }
  }
}

void applyHardwareOutputs() {
  writeRelay(pumpState);
  writeLed(PIN_LED3_GREEN, pumpState);      // LED3 (Hijau) mengikuti Relay Pompa
  writeLed(PIN_LED2_YELLOW, growLightState); // LED2 (Kuning) sebagai Grow Light
  writeLed(PIN_LED4_BLUE, fanState);        // LED4 (Biru) mengikuti Ventilasi Servo
  writeLed(PIN_LED1_RED, buzzerState);      // LED1 (Merah) menyala saat Alarm/Kritis

  moveServoAngle(fanState ? SERVO_ANGLE_OPEN : SERVO_ANGLE_CLOSED);

  if (!buzzerState) {
    buzzerTonePhase = false;
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void updateBuzzerPattern() {
  if (!buzzerState) {
    digitalWrite(PIN_BUZZER, LOW);
    return;
  }
  unsigned long now = millis();
  if (now - lastBuzzerToggleMs >= 450) {
    lastBuzzerToggleMs = now;
    buzzerTonePhase = !buzzerTonePhase;
    digitalWrite(PIN_BUZZER, buzzerTonePhase ? HIGH : LOW);
  }
}

// ============================================================================
// 6. PEMBACAAN SENSOR (DHT11, LDR, SOIL, BMP280, PIR, HC-SR04) & LOGIKA
// ============================================================================
void initBmp280() {
  uint8_t addrs[2] = { BMP280_ADDR_1, BMP280_ADDR_2 };
  bmpConnected = false;

  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(addrs[i]);
    if (Wire.endTransmission() == 0) {
      Wire.beginTransmission(addrs[i]);
      Wire.write(0xD0);
      Wire.endTransmission(false);
      Wire.requestFrom((int)addrs[i], 1);
      if (Wire.available()) {
        uint8_t chipId = Wire.read();
        if (chipId == 0x58 || chipId == 0x56 || chipId == 0x57 || chipId == 0x60) {
          bmpAddr = addrs[i];
          bmpConnected = true;
          break;
        }
      }
    }
  }

  if (!bmpConnected) {
    Serial.println("[INFO] Sensor BME/BMP280 tidak terdeteksi di I2C (0x76/0x77). Fallback tekanan aktif.");
    return;
  }

  // Baca 24 byte koefisien kalibrasi (0x88..0x9F)
  Wire.beginTransmission(bmpAddr);
  Wire.write(0x88);
  Wire.endTransmission(false);
  Wire.requestFrom((int)bmpAddr, 24);
  if (Wire.available() < 24) {
    bmpConnected = false;
    return;
  }
  uint8_t c[24];
  for (int i = 0; i < 24; i++) c[i] = Wire.read();

  bmpCal.dig_T1 = (uint16_t)(c[0] | (c[1] << 8));
  bmpCal.dig_T2 = (int16_t)(c[2] | (c[3] << 8));
  bmpCal.dig_T3 = (int16_t)(c[4] | (c[5] << 8));
  bmpCal.dig_P1 = (uint16_t)(c[6] | (c[7] << 8));
  bmpCal.dig_P2 = (int16_t)(c[8] | (c[9] << 8));
  bmpCal.dig_P3 = (int16_t)(c[10] | (c[11] << 8));
  bmpCal.dig_P4 = (int16_t)(c[12] | (c[13] << 8));
  bmpCal.dig_P5 = (int16_t)(c[14] | (c[15] << 8));
  bmpCal.dig_P6 = (int16_t)(c[16] | (c[17] << 8));
  bmpCal.dig_P7 = (int16_t)(c[18] | (c[19] << 8));
  bmpCal.dig_P8 = (int16_t)(c[20] | (c[21] << 8));
  bmpCal.dig_P9 = (int16_t)(c[22] | (c[23] << 8));

  // Konfigurasi mode normal (0xF5 & 0xF4)
  Wire.beginTransmission(bmpAddr);
  Wire.write(0xF5);
  Wire.write(0xA0);
  Wire.endTransmission();

  Wire.beginTransmission(bmpAddr);
  Wire.write(0xF4);
  Wire.write(0x27);
  Wire.endTransmission();

  Serial.printf("[OK] Sensor BME/BMP280 aktif di alamat I2C 0x%02X.\n", bmpAddr);
}

float readBmp280Pressure() {
  float fallbackHpa = 1012.5f - (temperatureC - 28.0f) * 0.35f;
  if (!bmpConnected) return fallbackHpa;

  Wire.beginTransmission(bmpAddr);
  Wire.write(0xF7);
  if (Wire.endTransmission(false) != 0) return fallbackHpa;
  Wire.requestFrom((int)bmpAddr, 6);
  if (Wire.available() < 6) return fallbackHpa;

  uint8_t d[6];
  for (int i = 0; i < 6; i++) d[i] = Wire.read();

  int32_t adc_P = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | ((int32_t)d[2] >> 4);
  int32_t adc_T = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | ((int32_t)d[5] >> 4);
  if (adc_P == 0x80000 || adc_T == 0x80000) return fallbackHpa;

  int32_t var1 = ((((adc_T >> 3) - ((int32_t)bmpCal.dig_T1 << 1))) * ((int32_t)bmpCal.dig_T2)) >> 11;
  int32_t var2 = (((((adc_T >> 4) - ((int32_t)bmpCal.dig_T1)) * ((adc_T >> 4) - ((int32_t)bmpCal.dig_T1))) >> 12) * ((int32_t)bmpCal.dig_T3)) >> 14;
  int32_t t_fine = var1 + var2;

  int64_t pVar1 = ((int64_t)t_fine) - 128000;
  int64_t pVar2 = pVar1 * pVar1 * (int64_t)bmpCal.dig_P6;
  pVar2 = pVar2 + ((pVar1 * (int64_t)bmpCal.dig_P5) << 17);
  pVar2 = pVar2 + (((int64_t)bmpCal.dig_P4) << 35);
  pVar1 = ((pVar1 * pVar1 * (int64_t)bmpCal.dig_P3) >> 8) + ((pVar1 * (int64_t)bmpCal.dig_P2) << 12);
  pVar1 = (((((int64_t)1) << 47) + pVar1)) * ((int64_t)bmpCal.dig_P1) >> 33;
  if (pVar1 == 0) return fallbackHpa;

  int64_t p = 1048576 - adc_P;
  p = (((p << 31) - pVar2) * 3125) / pVar1;
  pVar1 = (((int64_t)bmpCal.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
  pVar2 = (((int64_t)bmpCal.dig_P8) * p) >> 19;
  p = ((p + pVar1 + pVar2) >> 8) + (((int64_t)bmpCal.dig_P7) << 4);

  float hpa = (float)p / 25600.0f;
  if (hpa >= 800.0f && hpa <= 1150.0f) return hpa;
  return fallbackHpa;
}

void readSensors() {
  // 1) Baca DHT11 (Suhu & Kelembapan Udara) pada GPIO 32
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h)) {
    temperatureC = t;
    humidityAir  = h;
    dhtValid     = true;
  } else {
    dhtValid = false;
  }

  // 2) Baca LDR (Intensitas Cahaya 0 - 100%) pada GPIO 39
  long ldrSum = 0;
  for (int i = 0; i < 5; i++) {
    ldrSum += analogRead(PIN_LDR);
    delay(2);
  }
  rawLdrAdc = ldrSum / 5;

  int mappedLight = LDR_INVERTED
                      ? map(rawLdrAdc, 4095, 0, 0, 100)
                      : map(rawLdrAdc, 0, 4095, 0, 100);
  lightPercent = constrain(mappedLight, 0, 100);

  // 3) Baca Potensiometer sebagai Sensor Kelembapan Tanah (GPIO 35) atau Simulasi
  if (USE_POT_AS_SOIL_SENSOR) {
    long soilSum = 0;
    for (int i = 0; i < 5; i++) {
      soilSum += analogRead(PIN_POT_SOIL);
      delay(2);
    }
    rawSoilAdc = soilSum / 5;
    int mappedSoil = POT_INVERTED
                        ? map(rawSoilAdc, 4095, 0, 0, 100)
                        : map(rawSoilAdc, 0, 4095, 0, 100);
    soilMoisture = constrain(mappedSoil, 0, 100);
  } else {
    unsigned long now = millis();
    if (lastSoilSimMs == 0) lastSoilSimMs = now;
    float dtSec = (now - lastSoilSimMs) / 1000.0;
    lastSoilSimMs = now;

    if (pumpState) {
      simulatedSoil += 4.5 * dtSec;
    } else {
      float dryRate = (temperatureC > threshMaxTemp) ? 0.65 : 0.25;
      simulatedSoil -= dryRate * dtSec;
    }
    simulatedSoil = constrain(simulatedSoil, 15.0, 95.0);
    soilMoisture = (int)round(simulatedSoil);
    rawSoilAdc = map(soilMoisture, 0, 100, 0, 4095);
  }

  // 4) Baca sensor gerak PIR HC-SR501 (GPIO 34, jika tidak dipakai Soil Moisture)
  pirMotion = (PIN_POT_SOIL != 34) ? (digitalRead(PIN_PIR) == HIGH) : false;

  // 5) Baca tekanan udara barometrik BME/BMP280 (I2C 0x76/0x77)
  pressureHpa = readBmp280Pressure();

  // 6) Baca level air tandon via Ultrasonik HC-SR04 (Trig 5 / Echo 18) dengan auto-fallback
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long durationUs = pulseIn(PIN_ECHO, HIGH, 6000);
  if (durationUs > 100) {
    float distCm = (durationUs * 0.0343f) / 2.0f;
    int distMm = constrain((int)round(distCm * 10.0f), 30, 180);
    tankLevel = constrain(map(distMm, 180, 30, 0, 100), 0, 100);
    simulatedTank = (float)tankLevel;
  } else {
    if (pumpState) {
      simulatedTank -= 0.4f;
      if (simulatedTank < 20.0f) simulatedTank = 90.0f;
    }
    tankLevel = (int)round(simulatedTank);
  }

  // 7) Baca sensor Gas & Asap MQ-2 (GPIO 36 / VP - ADC1)
  if (USE_MQ2_ADC) {
    long mqSum = 0;
    for (int i = 0; i < 5; i++) {
      mqSum += analogRead(PIN_MQ2);
      delay(2);
    }
    smokePercent = constrain(map((int)(mqSum / 5), 0, 4095, 0, 100), 0, 100);
  } else {
    smokePercent = 8;
  }
}

void loadThresholdsFromNvs() {
  prefs.begin("greenhouse", true);
  threshMaxTemp  = prefs.getFloat("maxTemp", 31.0f);
  threshMinSoil  = prefs.getInt("minSoil", 40);
  threshMinLight = prefs.getInt("minLight", 35);
  prefs.end();
}

void saveThresholdsToNvs() {
  prefs.begin("greenhouse", false);
  prefs.putFloat("maxTemp", threshMaxTemp);
  prefs.putInt("minSoil", threshMinSoil);
  prefs.putInt("minLight", threshMinLight);
  prefs.end();
}

void evaluateSystemLogic() {
  bool highTemp   = (temperatureC > threshMaxTemp);
  bool drySoil    = (soilMoisture < threshMinSoil);
  bool lowLight   = (lightPercent < threshMinLight);
  bool severeTemp = (temperatureC >= (threshMaxTemp + 2.0));
  lowTankAlert    = (tankLevel < THRESH_MIN_TANK);
  smokeAlert      = (smokePercent >= THRESH_MAX_SMOKE);

  // Pada mode AUTO, seluruh aktuator dikendalikan otomatis oleh pembacaan sensor
  if (isAutoMode) {
    growLightState = lowLight;
    fanState       = (highTemp || smokeAlert);
    pumpState      = (drySoil && !lowTankAlert);
    buzzerState    = (severeTemp || (highTemp && drySoil) || smokeAlert || (drySoil && lowTankAlert));
  }

  // Penentuan Status Kondisi Sistem & Alert Level (Poin B.5)
  if (smokeAlert) {
    alertLevel = "CRITICAL";
    systemStatus = "BAHAYA ASAP / GAS TERDETEKSI (MQ-2) - Ventilasi & Alarm Aktif";
  } else if (drySoil && lowTankAlert) {
    alertLevel = "CRITICAL";
    systemStatus = "PERINGATAN TANDON HABIS (<15%) - Pompa Diproteksi (Off)";
  } else if (severeTemp || (highTemp && drySoil)) {
    alertLevel = "CRITICAL";
    systemStatus = "KRITIS - Suhu Panas & Tanah Kering";
  } else if (drySoil && lowLight) {
    alertLevel = "ACTIVE";
    systemStatus = "MENYIRAM & GROW LIGHT AKTIF - Tanah Kering & Cahaya Kurang";
  } else if (drySoil) {
    alertLevel = "ACTIVE";
    systemStatus = "MENYIRAM - Tanah Kering";
  } else if (highTemp) {
    alertLevel = "ACTIVE";
    systemStatus = "PENDINGINAN AKTIF - Suhu Tinggi (Ventilasi Servo Terbuka)";
  } else if (lowLight) {
    alertLevel = "ACTIVE";
    systemStatus = "GROW LIGHT AKTIF - Cahaya Kurang";
  } else {
    alertLevel = "NORMAL";
    systemStatus = "NORMAL - Kondisi Greenhouse Ideal";
  }

  if (!isAutoMode && (pumpState || fanState || growLightState || buzzerState) && alertLevel == "NORMAL") {
    alertLevel = "ACTIVE";
    systemStatus = "KONTROL MANUAL AKTIF - Kondisi Lingkungan Ideal";
  }

  applyHardwareOutputs();
  updateOledDisplay();
}

// ============================================================================
// 7. PENANGANAN 4 TOMBOL FISIK ONBOARD (BUTTON 1 - BUTTON 4)
// ============================================================================
bool isButtonPressedEdge(DebouncedButton& btn) {
  unsigned long now = millis();
  int reading = digitalRead(btn.pin);

  if (reading != btn.lastReading) {
    btn.lastChangeMs = now;
  }
  btn.lastReading = reading;

  if ((now - btn.lastChangeMs) > DEBOUNCE_DELAY_MS) {
    if (reading != btn.stableState) {
      btn.stableState = reading;
      int activeState = BUTTON_ACTIVE_LOW ? LOW : HIGH;
      if (btn.stableState == activeState) {
        return true;
      }
    }
  }
  return false;
}

void handlePhysicalButtons() {
  // Button1 (GPIO 33 - Merah): Ganti Mode AUTO <-> MANUAL
  if (isButtonPressedEdge(btnMode)) {
    isAutoMode = !isAutoMode;
    Serial.printf("[BTN1-33] Mode diubah ke: %s\n", isAutoMode ? "AUTO" : "MANUAL");
    evaluateSystemLogic();
  }

  // Button2 (GPIO 25 - Kuning): Toggle Grow Light (LED2)
  if (isButtonPressedEdge(btnGrow)) {
    isAutoMode = false;
    growLightState = !growLightState;
    Serial.printf("[BTN2-25] Grow Light manual -> %s\n", growLightState ? "ON" : "OFF");
    evaluateSystemLogic();
  }

  // Button3 (GPIO 14 - Hijau): Toggle Pompa Air (Relay + LED3)
  if (isButtonPressedEdge(btnPump)) {
    isAutoMode = false;
    pumpState = !pumpState;
    Serial.printf("[BTN3-14] Pompa Relay manual -> %s\n", pumpState ? "ON" : "OFF");
    evaluateSystemLogic();
  }

  // Button4 (GPIO 12 - Biru): Toggle Ventilasi (Servo + LED4)
  if (isButtonPressedEdge(btnFan)) {
    isAutoMode = false;
    fanState = !fanState;
    Serial.printf("[BTN4-12] Ventilasi Servo manual -> %s\n", fanState ? "OPEN" : "CLOSED");
    evaluateSystemLogic();
  }
}

// ============================================================================
// 8. HELPER PARSING REQUEST & PEMBUAT JSON RESPONSE
// ============================================================================
void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

bool extractParamValue(const String& key, String& outValue) {
  if (server.hasArg(key)) {
    outValue = server.arg(key);
    return true;
  }
  if (server.hasArg("plain")) {
    String body = server.arg("plain");
    String searchKey = "\"" + key + "\"";
    int idx = body.indexOf(searchKey);
    if (idx < 0) return false;

    int colonIdx = body.indexOf(':', idx + searchKey.length());
    if (colonIdx < 0) return false;

    int start = colonIdx + 1;
    while (start < (int)body.length() && (body[start] == ' ' || body[start] == '\t')) {
      start++;
    }
    if (start >= (int)body.length()) return false;

    if (body[start] == '"') {
      int endQuote = body.indexOf('"', start + 1);
      if (endQuote > start) {
        outValue = body.substring(start + 1, endQuote);
        return true;
      }
    } else {
      int endIdx = start;
      while (endIdx < (int)body.length() && body[endIdx] != ',' && body[endIdx] != '}' && body[endIdx] != ' ') {
        endIdx++;
      }
      outValue = body.substring(start, endIdx);
      outValue.trim();
      return true;
    }
  }
  return false;
}

bool parseBoolStr(const String& val) {
  String v = val;
  v.toLowerCase();
  return (v == "true" || v == "1" || v == "on");
}

String buildStatusJson() {
  bool staConnected = (WiFi.status() == WL_CONNECTED);
  String activeIp = staConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();

  String json = "{";
  json += "\"project\":\"Smart Mini Greenhouse Monitoring & Control System\",";
  json += "\"device\":\"Trainer Kit ESP32 DevKit V4 (38-Pin)\",";
  json += "\"connected\":true,";
  json += "\"ip\":\"" + activeIp + "\",";
  json += "\"apIp\":\"" + WiFi.softAPIP().toString() + "\",";
  json += "\"apSsid\":\"" + String(AP_SSID) + "\",";
  json += "\"oledActive\":" + String(oledConnected ? "true" : "false") + ",";
  json += "\"rssi\":" + String(staConnected ? WiFi.RSSI() : 0) + ",";
  json += "\"uptimeSeconds\":" + String(millis() / 1000) + ",";
  json += "\"mode\":\"" + String(isAutoMode ? "AUTO" : "MANUAL") + "\",";
  json += "\"alertLevel\":\"" + alertLevel + "\",";
  json += "\"systemStatus\":\"" + systemStatus + "\",";
  json += "\"dhtValid\":" + String(dhtValid ? "true" : "false") + ",";
  json += "\"soilSource\":\"" + String(USE_POT_AS_SOIL_SENSOR ? "EXTERNAL_ADC" : "SIMULATED") + "\",";
  json += "\"servoAngle\":" + String(currentServoAngle < 0 ? 0 : currentServoAngle) + ",";
  json += "\"sensors\":{";
    json += "\"temperature\":" + String(temperatureC, 1) + ",";
    json += "\"humidity\":" + String(humidityAir, 1) + ",";
    json += "\"light\":" + String(lightPercent) + ",";
    json += "\"soil\":" + String(soilMoisture) + ",";
    json += "\"pressure\":" + String(pressureHpa, 1) + ",";
    json += "\"tankLevel\":" + String(tankLevel) + ",";
    json += "\"pirMotion\":" + String(pirMotion ? "true" : "false") + ",";
    json += "\"smoke\":" + String(smokePercent) + ",";
    json += "\"lowTankAlert\":" + String(lowTankAlert ? "true" : "false") + ",";
    json += "\"rawLdr\":" + String(rawLdrAdc) + ",";
    json += "\"rawSoil\":" + String(rawSoilAdc);
  json += "},";
  json += "\"actuators\":{";
    json += "\"pump\":" + String(pumpState ? "true" : "false") + ",";
    json += "\"fan\":" + String(fanState ? "true" : "false") + ",";
    json += "\"growLight\":" + String(growLightState ? "true" : "false") + ",";
    json += "\"buzzer\":" + String(buzzerState ? "true" : "false");
  json += "},";
  json += "\"thresholds\":{";
    json += "\"maxTemp\":" + String(threshMaxTemp, 1) + ",";
    json += "\"minSoil\":" + String(threshMinSoil) + ",";
    json += "\"minLight\":" + String(threshMinLight);
  json += "}";
  json += "}";
  return json;
}

// ============================================================================
// 9. HANDLER ENDPOINT WEB SERVER
// ============================================================================
void handleOptions() {
  sendCorsHeaders();
  server.send(204);
}

void handleRoot() {
  sendCorsHeaders();
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Mini Greenhouse - ESP32</title>
  <style>
    body { font-family: system-ui, sans-serif; background: #0f172a; color: #e2e8f0; margin: 0; padding: 20px; }
    .wrap { max-width: 720px; margin: 0 auto; }
    .card { background: #1e293b; border-radius: 12px; padding: 16px; margin-bottom: 14px; border: 1px solid #334155; }
    h1 { margin: 0 0 6px; font-size: 1.35rem; color: #4ade80; }
    .status { padding: 10px 14px; border-radius: 8px; font-weight: 600; margin: 12px 0; background: #064e3b; color: #a7f3d0; }
    .status.ACTIVE { background: #78350f; color: #fde68a; }
    .status.CRITICAL { background: #7f1d1d; color: #fecaca; }
    .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
    .metric { background: #0f172a; padding: 12px; border-radius: 8px; }
    .label { font-size: 0.85rem; color: #94a3b8; }
    .val { font-size: 1.5rem; font-weight: 700; margin-top: 4px; }
    .btns { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 10px; }
    button { cursor: pointer; border: none; border-radius: 8px; padding: 10px 14px; font-weight: 600; background: #334155; color: #fff; }
    button.on { background: #16a34a; }
    small { color: #94a3b8; }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="card">
      <h1>Smart Mini Greenhouse (ESP32 V4)</h1>
      <small id="meta">Memuat status perangkat...</small>
      <div id="sysStatus" class="status">Menunggu data...</div>
      <div class="grid">
        <div class="metric"><div class="label">Suhu Udara (DHT11)</div><div class="val" id="t">-- &deg;C</div></div>
        <div class="metric"><div class="label">Kelembapan Udara (DHT11)</div><div class="val" id="h">-- % RH</div></div>
        <div class="metric"><div class="label">Cahaya (LDR)</div><div class="val" id="l">-- %</div></div>
        <div class="metric"><div class="label">Kelembapan Tanah (Pot)</div><div class="val" id="s">-- %</div></div>
        <div class="metric"><div class="label">Tekanan Udara (BME280)</div><div class="val" id="p">-- hPa</div></div>
        <div class="metric"><div class="label">Level Tandon Air (HC-SR04)</div><div class="val" id="tk">-- %</div></div>
        <div class="metric"><div class="label">Gas &amp; Asap (MQ-2)</div><div class="val" id="sm">-- %</div></div>
        <div class="metric"><div class="label">Gerakan PIR &amp; Servo</div><div class="val" id="pr">--</div></div>
      </div>
    </div>
    <div class="card">
      <div><strong>Kontrol Aktuator</strong> &mdash; Mode: <span id="mode">AUTO</span></div>
      <div class="btns">
        <button onclick="toggleMode()">Ganti Mode (AUTO/MANUAL)</button>
        <button id="bPump" onclick="toggleAct('pump')">Pompa (Relay 19 + LED3)</button>
        <button id="bFan" onclick="toggleAct('fan')">Ventilasi (Servo 23 + LED4)</button>
        <button id="bGrow" onclick="toggleAct('growLight')">Grow Light (LED2)</button>
        <button id="bBuzz" onclick="toggleAct('buzzer')">Buzzer (13 + LED1)</button>
      </div>
      <form onsubmit="saveThresh(event)" style="display:flex;flex-wrap:wrap;gap:8px;margin-top:12px;align-items:center;">
        <small>Threshold:</small>
        <input id="thT" type="number" step="0.5" min="15" max="50" style="width:68px;padding:6px;border-radius:6px;border:1px solid #475569;background:#0f172a;color:#fff;" title="Suhu Maks (°C)">
        <input id="thS" type="number" min="5" max="95" style="width:60px;padding:6px;border-radius:6px;border:1px solid #475569;background:#0f172a;color:#fff;" title="Tanah Min (%)">
        <input id="thL" type="number" min="5" max="95" style="width:60px;padding:6px;border-radius:6px;border:1px solid #475569;background:#0f172a;color:#fff;" title="Cahaya Min (%)">
        <button type="submit">Simpan Threshold</button>
      </form>
      <p><small>Tip: Buka <code>web-dashboard/index.html</code> di laptop Anda dan masukkan IP ESP32 ini untuk tampilan grafik lengkap.</small></p>
    </div>
  </div>
  <script>
    let state = null;
    async function load() {
      const r = await fetch('/api/status');
      state = await r.json();
      document.getElementById('t').innerHTML = state.sensors.temperature + ' &deg;C';
      document.getElementById('h').textContent = state.sensors.humidity + ' % RH';
      document.getElementById('l').textContent = state.sensors.light + ' %';
      document.getElementById('s').textContent = state.sensors.soil + ' %';
      document.getElementById('p').textContent = state.sensors.pressure + ' hPa';
      document.getElementById('tk').textContent = state.sensors.tankLevel + ' %';
      document.getElementById('sm').textContent = state.sensors.smoke + ' %';
      document.getElementById('pr').textContent = (state.sensors.pirMotion ? 'GERAK' : 'AMAN') + ' | ' + state.servoAngle + '°';
      const st = document.getElementById('sysStatus');
      st.textContent = state.systemStatus;
      st.className = 'status ' + state.alertLevel;
      document.getElementById('mode').textContent = state.mode;
      document.getElementById('meta').textContent = 'Terhubung (' + state.ip + ') | AP: ' + state.apIp + ' | Pembaruan: ' + new Date().toLocaleTimeString();
      document.getElementById('bPump').className = state.actuators.pump ? 'on' : '';
      document.getElementById('bFan').className = state.actuators.fan ? 'on' : '';
      document.getElementById('bGrow').className = state.actuators.growLight ? 'on' : '';
      document.getElementById('bBuzz').className = state.actuators.buzzer ? 'on' : '';
      const ae = document.activeElement ? document.activeElement.id : '';
      if (ae !== 'thT' && ae !== 'thS' && ae !== 'thL') {
        document.getElementById('thT').value = state.thresholds.maxTemp;
        document.getElementById('thS').value = state.thresholds.minSoil;
        document.getElementById('thL').value = state.thresholds.minLight;
      }
    }
    async function toggleMode() {
      if (!state) return;
      const next = state.mode === 'AUTO' ? 'MANUAL' : 'AUTO';
      await fetch('/api/control?mode=' + next, { method: 'POST' });
      load();
    }
    async function toggleAct(key) {
      if (!state) return;
      const val = !state.actuators[key];
      await fetch('/api/control?mode=MANUAL&' + key + '=' + val, { method: 'POST' });
      load();
    }
    async function saveThresh(e) {
      e.preventDefault();
      const t = document.getElementById('thT').value;
      const s = document.getElementById('thS').value;
      const l = document.getElementById('thL').value;
      await fetch('/api/threshold?maxTemp=' + t + '&minSoil=' + s + '&minLight=' + l, { method: 'POST' });
      load();
    }
    load();
    setInterval(load, 2000);
  </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleApiStatus() {
  sendCorsHeaders();
  server.send(200, "application/json", buildStatusJson());
}

void handleApiControl() {
  sendCorsHeaders();
  String val;

  if (extractParamValue("mode", val)) {
    val.toUpperCase();
    isAutoMode = (val == "AUTO");
  }

  if (extractParamValue("pump", val)) {
    isAutoMode = false;
    pumpState = parseBoolStr(val);
  }
  if (extractParamValue("fan", val)) {
    isAutoMode = false;
    fanState = parseBoolStr(val);
  }
  if (extractParamValue("growLight", val)) {
    isAutoMode = false;
    growLightState = parseBoolStr(val);
  }
  if (extractParamValue("buzzer", val)) {
    isAutoMode = false;
    buzzerState = parseBoolStr(val);
  }

  evaluateSystemLogic();
  server.send(200, "application/json", buildStatusJson());
}

void handleApiThreshold() {
  sendCorsHeaders();
  String val;

  if (extractParamValue("maxTemp", val)) {
    float parsed = val.toFloat();
    if (parsed >= 15.0 && parsed <= 50.0) threshMaxTemp = parsed;
  }
  if (extractParamValue("minSoil", val)) {
    int parsed = val.toInt();
    if (parsed >= 5 && parsed <= 95) threshMinSoil = parsed;
  }
  if (extractParamValue("minLight", val)) {
    int parsed = val.toInt();
    if (parsed >= 5 && parsed <= 95) threshMinLight = parsed;
  }

  saveThresholdsToNvs();
  evaluateSystemLogic();
  server.send(200, "application/json", buildStatusJson());
}

// ============================================================================
// 10. SETUP & LOOP UTAMA
// ============================================================================
bool isPlaceholderWifiConfig() {
  return (strlen(WIFI_SSID) == 0 || strcmp(WIFI_SSID, "NAMA_HOTSPOT_ANDA") == 0);
}

void connectToWiFi() {
  Serial.println();
  WiFi.mode(WIFI_AP_STA);

  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.print("[OK] Access Point Fallback Aktif: ");
    Serial.print(AP_SSID);
    Serial.print(" | IP AP: ");
    Serial.println(WiFi.softAPIP());
  }

  if (isPlaceholderWifiConfig()) {
    Serial.println("[INFO] WIFI_SSID masih placeholder. Sistem siap diakses via Wi-Fi AP 'SmartGreenhouse-ESP32' (http://192.168.4.1).");
    return;
  }

  Serial.print("Menghubungkan ke Wi-Fi Lokal: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  bool blinkPhase = false;
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 12000) {
    blinkPhase = !blinkPhase;
    writeLed(PIN_LED4_BLUE, blinkPhase); // LED4 biru berkedip saat mencari Wi-Fi
    delay(300);
    Serial.print(".");
  }

  writeLed(PIN_LED4_BLUE, false);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[OK] Wi-Fi Lokal Terhubung!");
    Serial.print("[OK] IP Address STA ESP32 : ");
    Serial.println(WiFi.localIP());
    // Kedip cepat 2x pada LED3 Hijau tanda Wi-Fi siap
    for (int i = 0; i < 2; i++) {
      writeLed(PIN_LED3_GREEN, true); delay(120);
      writeLed(PIN_LED3_GREEN, false); delay(120);
    }
  } else {
    Serial.println("\n[INFO] Hotspot belum terhubung. Tetap dapat diakses lewat AP Fallback: http://192.168.4.1");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== SMART MINI GREENHOUSE ESP32 V4 STARTING ===");

  // Konfigurasi pin output aktuator
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_SERVO, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED1_RED, OUTPUT);
  pinMode(PIN_LED2_YELLOW, OUTPUT);
  pinMode(PIN_LED3_GREEN, OUTPUT);
  pinMode(PIN_LED4_BLUE, OUTPUT);

  // Pastikan seluruh aktuator mati & servo tertutup saat startup awal
  writeRelay(false);
  writeLed(PIN_LED1_RED, false);
  writeLed(PIN_LED2_YELLOW, false);
  writeLed(PIN_LED3_GREEN, false);
  writeLed(PIN_LED4_BLUE, false);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_SERVO, LOW);

  // Konfigurasi 4 tombol fisik onboard
  uint8_t btnModeType = BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT;
  int idleState = BUTTON_ACTIVE_LOW ? HIGH : LOW;

  pinMode(PIN_BTN1_MODE, btnModeType);
  pinMode(PIN_BTN2_GROW, btnModeType);
  pinMode(PIN_BTN3_PUMP, btnModeType);
  pinMode(PIN_BTN4_FAN,  btnModeType);

  btnMode.lastReading = idleState; btnMode.stableState = idleState;
  btnGrow.lastReading = idleState; btnGrow.stableState = idleState;
  btnPump.lastReading = idleState; btnPump.stableState = idleState;
  btnFan.lastReading  = idleState; btnFan.stableState  = idleState;

  // Muat nilai threshold tersimpan dari Flash NVS
  loadThresholdsFromNvs();

  // Konfigurasi sensor ekspansi onboard (PIR & HC-SR04)
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  // Resolusi ADC ESP32 (0 - 4095)
  analogReadResolution(12);

  // Inisialisasi sensor DHT11
  dht.begin();

  // Posisi awal servo tertutup (0 derajat)
  moveServoAngle(SERVO_ANGLE_CLOSED);

  // Inisialisasi layar OLED 0.96" & sensor BME/BMP280 pada bus I2C (SDA 21, SCL 22)
  initOledDisplay();
  initBmp280();

  // Koneksi ke Wi-Fi lokal + aktifkan Access Point fallback
  connectToWiFi();

  // Daftarkan routing Web Server & API
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/status", HTTP_OPTIONS, handleOptions);
  server.on("/api/control", HTTP_POST, handleApiControl);
  server.on("/api/control", HTTP_GET, handleApiControl);
  server.on("/api/control", HTTP_OPTIONS, handleOptions);
  server.on("/api/threshold", HTTP_POST, handleApiThreshold);
  server.on("/api/threshold", HTTP_GET, handleApiThreshold);
  server.on("/api/threshold", HTTP_OPTIONS, handleOptions);
  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) {
      handleOptions();
    } else {
      sendCorsHeaders();
      server.send(404, "application/json", "{\"error\":\"Endpoint tidak ditemukan\"}");
    }
  });

  server.begin();
  Serial.println("[OK] HTTP Web Server berjalan di Port 80.");

  // Pembacaan sensor awal
  readSensors();
  evaluateSystemLogic();
}

void loop() {
  server.handleClient();
  handlePhysicalButtons();
  updateBuzzerPattern();

  unsigned long now = millis();

  // Pantau koneksi Wi-Fi STA tanpa memblokir Access Point fallback
  if (!isPlaceholderWifiConfig() && WiFi.status() != WL_CONNECTED) {
    static unsigned long lastReconnectMs = 0;
    if (now - lastReconnectMs > 30000) {
      lastReconnectMs = now;
      Serial.println("[WIFI] Mencoba menyambung ulang ke Wi-Fi lokal...");
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }

  // Baca sensor & perbarui logika tiap 2 detik (2000 ms)
  if (now - lastSensorReadMs >= 2000) {
    lastSensorReadMs = now;
    readSensors();
    evaluateSystemLogic();

    Serial.printf(
      "[SENSOR] Suhu: %.1f C | RH: %.1f%% | Cahaya(LDR39): %d%% | Tanah(Pot35): %d%% | Tekanan: %.1f hPa | Tandon: %d%% | PIR: %s | Servo: %d deg | Mode: %s | Status: %s\n",
      temperatureC, humidityAir, lightPercent, soilMoisture, pressureHpa, tankLevel,
      pirMotion ? "GERAK" : "AMAN", currentServoAngle, isAutoMode ? "AUTO" : "MANUAL", systemStatus.c_str()
    );
  }
}
