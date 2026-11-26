/**
 * ============================================================================
 * SISTEM PENYIRAMAN TANAMAN OTOMATIS & PEMANTAUAN MINI GREENHOUSE (PRD v2.0)
 * ============================================================================
 * Target Hardware : All-in-One Trainer Kit ESP32 DevKitC V4 (38-Pin)
 * Tujuan          : Project Akhir / UAS Internet of Things (IoT)
 *
 * 5 Parameter Inti (PRD v2.0):
 * - Kelembapan Tanah (%)         -> GPIO 34 (Probe Kapasitif) atau GPIO 35 (Potensiometer Darurat)
 * - Level Air Wadah (%)          -> HC-SR04 (Trig GPIO 5, Echo GPIO 18)
 * - Suhu & Kelembapan Udara      -> DHT11 (GPIO 32)
 * - Intensitas Cahaya (%)        -> LDR (GPIO 39 / ADC1)
 *
 * Optimasi Performa & Keandalan Hardware:
 * - Zero-Heap Runtime Loop       : JSON API (snprintf stack buffer) & HTML di Flash PROGMEM
 * - Fast I2C OLED (400 kHz)      : Dirty-line cache (hanya redraw baris yang berubah) + I2C timeout 50 ms
 * - Filtered ADC1 (11dB)         : Trimmed-mean 7 sampel (buang min/max) tanpa blocking delay(2)
 * - Median Filter HC-SR04        : 3 sampel median + timeout 4 ms (tahan riak air & tidak memblokir web)
 * - Hysteresis (Deadband)        : Mencegah relay pompa chattering di sekitar threshold
 * - Fault Tolerance Sensor       : Toleransi 3x gagal berturut-turut untuk DHT11 & HC-SR04
 * - Low-Latency Wi-Fi            : WiFi.setSleep(false) + AP-safe reconnect (tidak memutus klien AP)
 * - NVS Flash Wear Protection    : Hanya menulis ke Flash jika nilai threshold benar-benar berubah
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
const char* WIFI_SSID     = "ESP32";
const char* WIFI_PASSWORD = "88888888";

// Access Point cadangan otomatis aktif (IP tetap: 192.168.4.1)
const char* AP_SSID       = "SmartGreenhouse-ESP32";
const char* AP_PASSWORD   = "12345678"; // Minimal 8 karakter

// ============================================================================
// 2. KONFIGURASI PIN GPIO SESUAI PRD v2.0 & TRAINER KIT ESP32 V4
// ============================================================================
#define PIN_OLED_SDA      21   // I2C SDA -> Layar OLED 0.96" SSD1306
#define PIN_OLED_SCL      22   // I2C SCL -> Layar OLED 0.96" SSD1306
#define OLED_I2C_ADDR     0x3C

#define PIN_DHT           32   // Sensor DHT11 (Suhu & Kelembapan Udara)
#define DHT_TYPE          DHT11

#define PIN_LDR           39   // Sensor Cahaya LDR (ADC1)

// Mode A (Lengkap - Probe Tanah Kapasitif): PIN_POT_SOIL = 34, POT_INVERTED = true
// Mode B (Darurat - Potensiometer Onboard): PIN_POT_SOIL = 35, POT_INVERTED = false
#define PIN_POT_SOIL      35
#define POT_INVERTED      false

#define PIN_TRIG          5    // Trigger Ultrasonik HC-SR04 (Level Air Wadah)
#define PIN_ECHO          18   // Echo Ultrasonik HC-SR04 (Level Air Wadah)
#define THRESH_MIN_TANK   15   // Batas minimum air wadah (%) untuk proteksi pompa kering

#define PIN_RELAY         19   // Relay 5V -> Saklar Pompa Air Irigasi (COM/NO)
#define PIN_BUZZER        13   // Buzzer -> Alarm Kondisi Kritis

#define PIN_LED1_RED      4    // LED1 (Merah)  -> Indikator Alarm Kritis (bersama Buzzer)
#define PIN_LED2_YELLOW   2    // LED2 (Kuning) -> Lampu Grow Light (cahaya kurang)
#define PIN_LED3_GREEN    26   // LED3 (Hijau)  -> Indikator Pompa Air Aktif (mengikuti Relay)
#define PIN_LED4_BLUE     27   // LED4 (Biru)   -> Indikator Suhu Tinggi (pengganti servo)

#define PIN_BTN1_MODE     33   // Button1 (Merah)  -> Ganti Mode AUTO / MANUAL
#define PIN_BTN2_GROW     25   // Button2 (Kuning) -> Toggle Grow Light (LED2) di Mode MANUAL
#define PIN_BTN3_PUMP     14   // Button3 (Hijau)  -> Toggle Pompa Air (Relay + LED3) di Mode MANUAL
#define PIN_BTN4_TEMP     12   // Button4 (Biru)   -> Toggle Indikator Suhu (LED4) di Mode MANUAL

// ============================================================================
// 3. OPSI POLARITAS, HYSTERESIS & PARAMETER HARDWARE
// ============================================================================
#define RELAY_ACTIVE_LOW        false // Ubah ke true jika modul relay aktif pada logika LOW
#define LED_ACTIVE_LOW          false // Ubah ke true jika LED onboard menyala pada logika LOW
#define BUTTON_ACTIVE_LOW       true  // Ubah ke false jika tombol aktif ke 3.3V (bukan GND)
#define LDR_INVERTED            false // Ubah ke true jika nilai LDR terbalik saat ditutup tangan
#define ENABLE_SERVO            false // PRD v2.0: Servo dinonaktifkan

// Deadband (Hysteresis) mencegah relay/LED berkedip cepat di ambang threshold
#define HYST_SOIL_PCT           3     // Pompa ON < minSoil, OFF >= minSoil + 3%
#define HYST_TANK_PCT           3     // Cut-off < 15%, pulih >= 18%
#define HYST_LIGHT_PCT          3     // Grow light ON < minLight, OFF >= minLight + 3%
#define HYST_TEMP_C             0.5f  // LED4 ON > maxTemp, OFF <= maxTemp - 0.5 C

// Toleransi kegagalan baca sesaat (interferensi Wi-Fi / riak air) sebelum ditandai invalid
#define MAX_SENSOR_FAIL_STREAK  3

// Timeout ultrasonik HC-SR04 (4000 us ~= 68 cm; wadah hanya 15-20 cm -> hemat CPU & anti-block)
#define SONAR_TIMEOUT_US        4000UL

// Interval operasi (ms)
#define SENSOR_INTERVAL_MS      2000UL
#define BUZZER_INTERVAL_MS      450UL
#define WIFI_RECONNECT_MS       30000UL
#define WIFI_BOOT_WAIT_MS       6000UL

// ============================================================================
// 4. OBJEK & VARIABEL GLOBAL SISTEM (ZERO-HEAP STATUS STRINGS)
// ============================================================================
DHT dht(PIN_DHT, DHT_TYPE);
WebServer server(80);
Preferences prefs;

// Data pembacaan 5 sensor inti terkini
float   temperatureC  = 0.0f;
float   humidityAir   = 0.0f;
int     lightPercent  = 0;
int     soilMoisture  = 0;
int     tankLevel     = 0;
bool    lowTankAlert  = false;
int     rawLdrAdc     = 0;
int     rawSoilAdc    = 0;
bool    dhtValid      = false;
bool    tankValid     = false;
uint8_t dhtFailCount  = 0;
uint8_t tankFailCount = 0;

// State internal hysteresis untuk mode AUTO
bool drySoilLatched  = false;
bool lowLightLatched = false;
bool highTempLatched = false;

// Ambang batas otomatis (Threshold) - tersimpan permanen di Flash NVS
float threshMaxTemp  = 31.0f; // C
int   threshMinSoil  = 40;    // %
int   threshMinLight = 35;    // %

// Mode Operasi & Status Aktuator
bool isAutoMode     = true;
bool pumpState      = false; // Relay (19) + LED3 Hijau (26)
bool fanState       = false; // Key kompatibilitas JSON -> Indikator Suhu Tinggi (LED4 Biru 27)
bool growLightState = false; // LED2 Kuning (2)
bool buzzerState    = false; // Buzzer (13) + LED1 Merah (4)

// Cache output fisik agar tidak menulis ulang GPIO yang tidak berubah
int8_t lastHwPump   = -1;
int8_t lastHwGrow   = -1;
int8_t lastHwTemp   = -1;
int8_t lastHwAlarm  = -1;

// Status layar OLED & dirty-line cache (8 baris x 21 karakter + null)
bool oledConnected = false;
char oledLineCache[8][22];

// Status Kondisi Sistem (const char* literal -> 0 byte heap allocation)
const char* systemStatus = "NORMAL - Tanaman Terpantau Baik";
const char* alertLevel   = "NORMAL"; // "NORMAL", "ACTIVE", "CRITICAL"

// Pewaktu non-blocking (millis)
unsigned long lastSensorReadMs   = 0;
unsigned long lastBuzzerToggleMs = 0;
unsigned long lastReconnectMs    = 0;
bool buzzerTonePhase = false;

// Struktur debounce untuk 4 tombol fisik (Button1 - Button4)
struct DebouncedButton {
  uint8_t pin;
  int lastReading;
  int stableState;
  unsigned long lastChangeMs;
};

const unsigned long DEBOUNCE_DELAY_MS = 55;
DebouncedButton btnMode = { PIN_BTN1_MODE, HIGH, HIGH, 0 };
DebouncedButton btnGrow = { PIN_BTN2_GROW, HIGH, HIGH, 0 };
DebouncedButton btnPump = { PIN_BTN3_PUMP, HIGH, HIGH, 0 };
DebouncedButton btnTemp = { PIN_BTN4_TEMP, HIGH, HIGH, 0 };

// ============================================================================
// 5. DRIVER LAYAR OLED 0.96" SSD1306 (FAST I2C 400kHz + DIRTY-LINE CACHE)
// ============================================================================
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

void oledDrawTextLine(uint8_t page, const char* text, bool forceRedraw = false) {
  if (!oledConnected || page > 7) return;

  char lineBuf[22];
  size_t len = strlen(text);
  for (int i = 0; i < 21; i++) {
    char ch = (i < (int)len) ? text[i] : ' ';
    if (ch < 0x20 || ch > 0x7E) ch = ' ';
    lineBuf[i] = ch;
  }
  lineBuf[21] = '\0';

  // Dirty-line cache: lewati transfer I2C jika isi baris tidak berubah (0 us!)
  if (!forceRedraw && memcmp(oledLineCache[page], lineBuf, 22) == 0) {
    return;
  }
  memcpy(oledLineCache[page], lineBuf, 22);

  // Set page & column address dalam 1 transaksi I2C tunggal
  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x00);
  Wire.write(0xB0 | (page & 0x07));
  Wire.write(0x00);
  Wire.write(0x10);
  if (Wire.endTransmission() != 0) {
    return;
  }

  // Kirim 128 kolom piksel dalam 2 batch I2C (66 byte + 62 byte <= 128-byte Wire buffer)
  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x40);
  for (int k = 0; k < 11; k++) {
    uint8_t idx = (uint8_t)(lineBuf[k] - 0x20);
    for (int col = 0; col < 5; col++) {
      Wire.write(pgm_read_byte(&FONT_5X7[idx][col]));
    }
    Wire.write(0x00);
  }
  Wire.endTransmission();

  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x40);
  for (int k = 11; k < 21; k++) {
    uint8_t idx = (uint8_t)(lineBuf[k] - 0x20);
    for (int col = 0; col < 5; col++) {
      Wire.write(pgm_read_byte(&FONT_5X7[idx][col]));
    }
    Wire.write(0x00);
  }
  Wire.write(0x00);
  Wire.write(0x00);
  Wire.endTransmission();
}

void initOledDisplay() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);  // Fast Mode I2C 400 kHz (4x lebih cepat dari default 100 kHz)
  Wire.setTimeOut(50);    // Timeout 50 ms agar bus I2C tidak hang jika kabel longgar

  Wire.beginTransmission(OLED_I2C_ADDR);
  if (Wire.endTransmission() != 0) {
    oledConnected = false;
    Serial.println(F("[INFO] Layar OLED 0.96\" (0x3C) tidak terdeteksi di I2C (SDA 21 / SCL 22)."));
    return;
  }

  oledConnected = true;
  memset(oledLineCache, 0, sizeof(oledLineCache));

  static const uint8_t initCmds[] PROGMEM = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
    0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
    0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
  };
  for (size_t i = 0; i < sizeof(initCmds); i++) {
    oledSendCommand(pgm_read_byte(&initCmds[i]));
  }

  Serial.println(F("[OK] Layar OLED 0.96\" SSD1306 aktif (I2C 400 kHz, 0x3C)."));
  oledDrawTextLine(0, "GREENHOUSE ESP32 V4", true);
  oledDrawTextLine(1, "Memulai Jaringan...", true);
  for (uint8_t p = 2; p < 8; p++) {
    oledDrawTextLine(p, "", true);
  }
}

void formatIpToBuf(const IPAddress& ip, char* buf, size_t len) {
  snprintf(buf, len, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

void updateOledDisplay() {
  if (!oledConnected) return;

  char line[22];
  char ipBuf[16];
  bool staOk = (WiFi.status() == WL_CONNECTED);
  formatIpToBuf(staOk ? WiFi.localIP() : WiFi.softAPIP(), ipBuf, sizeof(ipBuf));

  oledDrawTextLine(0, "GREENHOUSE ESP32 V4");

  snprintf(line, sizeof(line), "IP: %s", ipBuf);
  oledDrawTextLine(1, line);

  if (staOk) {
    snprintf(line, sizeof(line), "AP:192.168.4.1 %ddBm", WiFi.RSSI());
  } else {
    snprintf(line, sizeof(line), "AP: 192.168.4.1");
  }
  oledDrawTextLine(2, line);

  if (tankValid) {
    snprintf(line, sizeof(line), "Tnh:%3d%% Air:%3d%%", soilMoisture, tankLevel);
  } else {
    snprintf(line, sizeof(line), "Tnh:%3d%% Air: --", soilMoisture);
  }
  oledDrawTextLine(3, line);

  if (dhtValid) {
    snprintf(line, sizeof(line), "Suhu:%4.1fC RH:%2.0f%%", temperatureC, humidityAir);
  } else {
    snprintf(line, sizeof(line), "Suhu: --   RH: --");
  }
  oledDrawTextLine(4, line);

  snprintf(line, sizeof(line), "Cahaya:%3d%%", lightPercent);
  oledDrawTextLine(5, line);

  snprintf(line, sizeof(line), "Pmp:%-3s Grw:%-3s",
           pumpState ? "ON" : "OFF",
           growLightState ? "ON" : "OFF");
  oledDrawTextLine(6, line);

  snprintf(line, sizeof(line), "%-6s | %s",
           isAutoMode ? "AUTO" : "MANUAL",
           alertLevel);
  oledDrawTextLine(7, line);
}

// ============================================================================
// 6. HELPER OUTPUT PERANGKAT KERAS (ANTI-GLITCH & STATE CACHING)
// ============================================================================
void writeRelay(bool on) {
  int level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(PIN_RELAY, level);
}

void writeLed(uint8_t pin, bool on) {
  int level = LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(pin, level);
}

void applyHardwareOutputs() {
  if (lastHwPump != (int8_t)pumpState) {
    lastHwPump = (int8_t)pumpState;
    writeRelay(pumpState);
    writeLed(PIN_LED3_GREEN, pumpState);       // LED3 Hijau  -> Pompa Air Aktif
  }
  if (lastHwGrow != (int8_t)growLightState) {
    lastHwGrow = (int8_t)growLightState;
    writeLed(PIN_LED2_YELLOW, growLightState); // LED2 Kuning -> Lampu Grow Light
  }
  if (lastHwTemp != (int8_t)fanState) {
    lastHwTemp = (int8_t)fanState;
    writeLed(PIN_LED4_BLUE, fanState);         // LED4 Biru   -> Indikator Suhu Tinggi
  }
  if (lastHwAlarm != (int8_t)buzzerState) {
    lastHwAlarm = (int8_t)buzzerState;
    writeLed(PIN_LED1_RED, buzzerState);       // LED1 Merah  -> Alarm Kondisi Kritis
    if (!buzzerState) {
      buzzerTonePhase = false;
      digitalWrite(PIN_BUZZER, LOW);
    }
  }
}

void updateBuzzerPattern() {
  if (!buzzerState) return;
  unsigned long now = millis();
  if (now - lastBuzzerToggleMs >= BUZZER_INTERVAL_MS) {
    lastBuzzerToggleMs = now;
    buzzerTonePhase = !buzzerTonePhase;
    digitalWrite(PIN_BUZZER, buzzerTonePhase ? HIGH : LOW);
  }
}

// ============================================================================
// 7. FILTER SENSOR PRESISI (TRIMMED-MEAN ADC & MEDIAN SONAR) + LOGIKA PRD v2.0
// ============================================================================
// Ambil 7 sampel ADC1, buang nilai tertinggi & terendah (spike Wi-Fi), rata-ratakan 5 sampel tengah
int readAdcTrimmedMean(uint8_t pin) {
  int minVal = 4096;
  int maxVal = -1;
  long sum = 0;

  for (int i = 0; i < 7; i++) {
    int v = analogRead(pin);
    if (v < minVal) minVal = v;
    if (v > maxVal) maxVal = v;
    sum += v;
    delayMicroseconds(120);
  }
  return (int)((sum - minVal - maxVal) / 5);
}

// Ambil 3 pulsa HC-SR04 dan hitung median untuk membuang pantulan liar dinding gelas
bool readSonarDistanceMm(int& outDistMm) {
  int samples[3];
  int validCount = 0;

  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    unsigned long durationUs = pulseIn(PIN_ECHO, HIGH, SONAR_TIMEOUT_US);
    if (durationUs > 100 && durationUs < SONAR_TIMEOUT_US) {
      // distMm = durationUs * 0.343 / 2 ~= (durationUs * 1715) / 10000
      samples[validCount++] = (int)((durationUs * 1715UL) / 10000UL);
    }
    if (i < 2) {
      delayMicroseconds(600);
    }
  }

  if (validCount == 0) return false;
  if (validCount == 1) {
    outDistMm = samples[0];
    return true;
  }
  if (validCount == 2) {
    outDistMm = (samples[0] + samples[1]) / 2;
    return true;
  }

  // Median 3 nilai tanpa alokasi/sorting berat
  int a = samples[0], b = samples[1], c = samples[2];
  if ((a <= b && b <= c) || (c <= b && b <= a)) outDistMm = b;
  else if ((b <= a && a <= c) || (c <= a && a <= b)) outDistMm = a;
  else outDistMm = c;
  return true;
}

void readSensors() {
  // 1) Baca DHT11 (GPIO 32) dengan toleransi 3x gagal checksum akibat Wi-Fi TX
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h) && t > -10.0f && t < 80.0f && h >= 0.0f && h <= 100.0f) {
    temperatureC = t;
    humidityAir  = h;
    dhtValid     = true;
    dhtFailCount = 0;
  } else {
    if (dhtFailCount < MAX_SENSOR_FAIL_STREAK) dhtFailCount++;
    if (dhtFailCount >= MAX_SENSOR_FAIL_STREAK) {
      dhtValid = false;
    }
  }

  // Layani klien HTTP di sela pembacaan sensor agar respons API tetap instan
  server.handleClient();

  // 2) Baca LDR (GPIO 39 - ADC1, trimmed-mean 7 sampel)
  rawLdrAdc = readAdcTrimmedMean(PIN_LDR);
  int mappedLight = LDR_INVERTED
                      ? map(rawLdrAdc, 4095, 0, 0, 100)
                      : map(rawLdrAdc, 0, 4095, 0, 100);
  lightPercent = constrain(mappedLight, 0, 100);

  // 3) Baca Kelembapan Tanah (Probe GPIO 34 atau Potensiometer GPIO 35)
  rawSoilAdc = readAdcTrimmedMean(PIN_POT_SOIL);
  int mappedSoil = POT_INVERTED
                      ? map(rawSoilAdc, 4095, 0, 0, 100)
                      : map(rawSoilAdc, 0, 4095, 0, 100);
  soilMoisture = constrain(mappedSoil, 0, 100);

  // 4) Baca Level Air Wadah via HC-SR04 (median 3 sampel, 30..180 mm -> 100..0%)
  int distMm = 0;
  if (readSonarDistanceMm(distMm)) {
    int clampedMm = constrain(distMm, 30, 180);
    tankLevel     = constrain(map(clampedMm, 180, 30, 0, 100), 0, 100);
    tankValid     = true;
    tankFailCount = 0;
  } else {
    if (tankFailCount < MAX_SENSOR_FAIL_STREAK) tankFailCount++;
    if (tankFailCount >= MAX_SENSOR_FAIL_STREAK) {
      tankValid = false;
      tankLevel = 0;
    }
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
  // Flash Wear Protection: hanya tulis ke NVS jika ada nilai yang benar-benar berubah
  prefs.begin("greenhouse", false);
  if (fabsf(prefs.getFloat("maxTemp", -99.0f) - threshMaxTemp) > 0.05f) {
    prefs.putFloat("maxTemp", threshMaxTemp);
  }
  if (prefs.getInt("minSoil", -1) != threshMinSoil) {
    prefs.putInt("minSoil", threshMinSoil);
  }
  if (prefs.getInt("minLight", -1) != threshMinLight) {
    prefs.putInt("minLight", threshMinLight);
  }
  prefs.end();
}

void evaluateSystemLogic() {
  // Evaluasi hysteresis (anti-chattering relay & anti-flicker LED)
  if (soilMoisture < threshMinSoil) {
    drySoilLatched = true;
  } else if (soilMoisture >= threshMinSoil + HYST_SOIL_PCT) {
    drySoilLatched = false;
  }

  if (lightPercent < threshMinLight) {
    lowLightLatched = true;
  } else if (lightPercent >= threshMinLight + HYST_LIGHT_PCT) {
    lowLightLatched = false;
  }

  if (!dhtValid) {
    highTempLatched = false;
  } else if (temperatureC > threshMaxTemp) {
    highTempLatched = true;
  } else if (temperatureC <= (threshMaxTemp - HYST_TEMP_C)) {
    highTempLatched = false;
  }

  if (!tankValid) {
    lowTankAlert = false;
  } else if (tankLevel < THRESH_MIN_TANK) {
    lowTankAlert = true;
  } else if (tankLevel >= THRESH_MIN_TANK + HYST_TANK_PCT) {
    lowTankAlert = false;
  }

  bool severeTemp = dhtValid && (temperatureC >= (threshMaxTemp + 2.0f));

  // FR-02: Kendali Otomatis (AUTO)
  if (isAutoMode) {
    growLightState = lowLightLatched;
    fanState       = highTempLatched; // Indikator Suhu Tinggi (LED4 Biru)
    pumpState      = (drySoilLatched && !lowTankAlert);
    buzzerState    = (drySoilLatched && lowTankAlert) || lowTankAlert || severeTemp || (highTempLatched && drySoilLatched);
  }

  // FR-02 & FR-03: Proteksi pompa kering WAJIB berlaku di mode AUTO maupun MANUAL
  if (lowTankAlert) {
    pumpState = false;
  }

  // FR-04: Penentuan Status Kondisi Sistem (PRD v2.0)
  if (drySoilLatched && lowTankAlert) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Tanah Kering & Air Habis";
  } else if (lowTankAlert) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Air Wadah Habis (<15%)";
  } else if (severeTemp || (highTempLatched && drySoilLatched)) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Suhu Panas & Tanah Kering";
  } else if (drySoilLatched && lowLightLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "MENYIRAM & GROW LIGHT AKTIF";
  } else if (drySoilLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "MENYIRAM - Tanah Kering";
  } else if (highTempLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "SUHU TINGGI - Peringatan Aktif";
  } else if (lowLightLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "GROW LIGHT AKTIF - Cahaya Kurang";
  } else if (!isAutoMode && (pumpState || fanState || growLightState || buzzerState)) {
    alertLevel   = "ACTIVE";
    systemStatus = "KONTROL MANUAL AKTIF";
  } else {
    alertLevel   = "NORMAL";
    systemStatus = "NORMAL - Tanaman Terpantau Baik";
  }

  applyHardwareOutputs();
  updateOledDisplay();
}

// ============================================================================
// 8. PENANGANAN 4 TOMBOL FISIK ONBOARD (BUTTON 1 - BUTTON 4)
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
  if (isButtonPressedEdge(btnMode)) {
    isAutoMode = !isAutoMode;
    Serial.printf("[BTN1-33] Mode -> %s\n", isAutoMode ? "AUTO" : "MANUAL");
    evaluateSystemLogic();
  }

  if (isButtonPressedEdge(btnGrow)) {
    isAutoMode = false;
    growLightState = !growLightState;
    Serial.printf("[BTN2-25] Grow Light manual -> %s\n", growLightState ? "ON" : "OFF");
    evaluateSystemLogic();
  }

  if (isButtonPressedEdge(btnPump)) {
    isAutoMode = false;
    pumpState = !pumpState;
    Serial.printf("[BTN3-14] Pompa Relay manual -> %s\n", pumpState ? "ON" : "OFF");
    evaluateSystemLogic();
  }

  if (isButtonPressedEdge(btnTemp)) {
    isAutoMode = false;
    fanState = !fanState;
    Serial.printf("[BTN4-12] Indikator Suhu LED4 manual -> %s\n", fanState ? "ON" : "OFF");
    evaluateSystemLogic();
  }
}

// ============================================================================
// 9. HELPER REST API & ZERO-HEAP JSON RESPONSE (PRD v2.0 BAGIAN 7)
// ============================================================================
void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

bool extractParamValue(const char* key, String& outValue) {
  if (server.hasArg(key)) {
    outValue = server.arg(key);
    return true;
  }
  if (server.hasArg("plain")) {
    const String& body = server.arg("plain");
    String searchKey = String("\"") + key + "\"";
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
  return (val.equalsIgnoreCase("true") || val == "1" || val.equalsIgnoreCase("on"));
}

// Kirim JSON langsung dari stack buffer statis (0 alokasi heap, anti-fragmentasi)
void sendStatusJson() {
  bool staConnected = (WiFi.status() == WL_CONNECTED);
  char activeIp[16];
  char apIpBuf[16];
  formatIpToBuf(staConnected ? WiFi.localIP() : WiFi.softAPIP(), activeIp, sizeof(activeIp));
  formatIpToBuf(WiFi.softAPIP(), apIpBuf, sizeof(apIpBuf));

  char tempStr[12];
  char humStr[12];
  char tankStr[8];

  if (dhtValid) {
    snprintf(tempStr, sizeof(tempStr), "%.1f", temperatureC);
    snprintf(humStr, sizeof(humStr), "%.1f", humidityAir);
  } else {
    strcpy(tempStr, "null");
    strcpy(humStr, "null");
  }

  if (tankValid) {
    snprintf(tankStr, sizeof(tankStr), "%d", tankLevel);
  } else {
    strcpy(tankStr, "null");
  }

  char jsonBuf[896];
  snprintf(
    jsonBuf, sizeof(jsonBuf),
    "{\"project\":\"Sistem Penyiraman Tanaman Otomatis & Mini Greenhouse\","
    "\"device\":\"Trainer Kit ESP32 DevKitC V4\","
    "\"connected\":true,"
    "\"ip\":\"%s\","
    "\"apIp\":\"%s\","
    "\"apSsid\":\"%s\","
    "\"oledActive\":%s,"
    "\"rssi\":%d,"
    "\"uptimeSeconds\":%lu,"
    "\"freeHeap\":%u,"
    "\"mode\":\"%s\","
    "\"alertLevel\":\"%s\","
    "\"systemStatus\":\"%s\","
    "\"dhtValid\":%s,"
    "\"tankValid\":%s,"
    "\"soilPin\":%d,"
    "\"sensors\":{"
      "\"temperature\":%s,"
      "\"humidity\":%s,"
      "\"light\":%d,"
      "\"soil\":%d,"
      "\"tankLevel\":%s,"
      "\"lowTankAlert\":%s,"
      "\"rawLdr\":%d,"
      "\"rawSoil\":%d"
    "},"
    "\"actuators\":{"
      "\"pump\":%s,"
      "\"fan\":%s,"
      "\"growLight\":%s,"
      "\"buzzer\":%s"
    "},"
    "\"thresholds\":{"
      "\"maxTemp\":%.1f,"
      "\"minSoil\":%d,"
      "\"minLight\":%d"
    "}}",
    activeIp,
    apIpBuf,
    AP_SSID,
    oledConnected ? "true" : "false",
    staConnected ? WiFi.RSSI() : 0,
    millis() / 1000UL,
    (unsigned int)ESP.getFreeHeap(),
    isAutoMode ? "AUTO" : "MANUAL",
    alertLevel,
    systemStatus,
    dhtValid ? "true" : "false",
    tankValid ? "true" : "false",
    PIN_POT_SOIL,
    tempStr,
    humStr,
    lightPercent,
    soilMoisture,
    tankStr,
    lowTankAlert ? "true" : "false",
    rawLdrAdc,
    rawSoilAdc,
    pumpState ? "true" : "false",
    fanState ? "true" : "false",
    growLightState ? "true" : "false",
    buzzerState ? "true" : "false",
    threshMaxTemp,
    threshMinSoil,
    threshMinLight
  );

  sendCorsHeaders();
  server.send(200, "application/json", jsonBuf);
}

// ============================================================================
// 10. HALAMAN WEB RINGKAS TERTANAM DI FLASH PROGMEM (0 BYTE HEAP RAM)
// ============================================================================
static const char ROOT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Penyiraman Otomatis &amp; Mini Greenhouse - ESP32</title>
  <style>
    :root {
      --bg:#f2f4f0; --surf:#fafbf9; --rec:#e9ede7; --bd:#d3dad2;
      --tx:#141916; --mut:#5d6a62; --acc:#15613e; --acctx:#f6faf7;
      --okbg:#e8f2ec; --oktx:#15613e; --okbd:#9bc4ae;
      --acbg:#f8f1e4; --actx:#9a5b08; --acbd:#d9b478;
      --crbg:#faeaea; --crtx:#b52b27; --crbd:#df9b98;
    }
    @media (prefers-color-scheme: dark) {
      :root {
        --bg:#0e1210; --surf:#141916; --rec:#1a211d; --bd:#26302a;
        --tx:#edf1ec; --mut:#849288; --acc:#34a86c; --acctx:#081a10;
        --okbg:#11241a; --oktx:#4cc284; --okbd:#255a3d;
        --acbg:#261e11; --actx:#e09c38; --acbd:#6b4e1e;
        --crbg:#291414; --crtx:#e6605b; --crbd:#732c2a;
      }
    }
    * { box-sizing:border-box; }
    body { font-family: system-ui, -apple-system, sans-serif; background: var(--bg); color: var(--tx); margin: 0; padding: 14px; line-height: 1.45; }
    .wrap { max-width: 720px; margin: 0 auto; display: flex; flex-direction: column; gap: 10px; }
    .panel { background: var(--surf); border: 1px solid var(--bd); border-radius: 4px; padding: 14px; }
    .head { display: flex; justify-content: space-between; align-items: baseline; gap: 8px; flex-wrap: wrap; }
    h1 { margin: 0; font-size: 1.02rem; font-weight: 700; letter-spacing: -0.01em; }
    .mono { font-family: ui-monospace, Consolas, monospace; font-variant-numeric: tabular-nums; }
    small { color: var(--mut); font-size: 0.74rem; }
    .status { padding: 9px 12px; border-radius: 4px; font-weight: 600; font-size: 0.86rem; margin: 10px 0 12px; border: 1px solid var(--bd); border-left: 4px solid var(--mut); background: var(--rec); color: var(--tx); }
    .status.NORMAL { background: var(--okbg); color: var(--oktx); border-color: var(--okbd); border-left-color: var(--oktx); }
    .status.ACTIVE { background: var(--acbg); color: var(--actx); border-color: var(--acbd); border-left-color: var(--actx); }
    .status.CRITICAL { background: var(--crbg); color: var(--crtx); border-color: var(--crbd); border-left-color: var(--crtx); }
    .grid-top { display: grid; grid-template-columns: repeat(2, 1fr); border: 1px solid var(--bd); border-bottom: none; border-radius: 4px 4px 0 0; overflow: hidden; }
    .grid-sub { display: grid; grid-template-columns: repeat(3, 1fr); border: 1px solid var(--bd); border-radius: 0 0 4px 4px; overflow: hidden; }
    .metric { background: var(--surf); padding: 10px 12px; border-right: 1px solid var(--bd); }
    .metric:last-child { border-right: none; }
    .label { font-size: 0.7rem; color: var(--mut); }
    .val { font-size: 1.45rem; font-weight: 700; margin-top: 3px; }
    .grid-sub .val { font-size: 1.15rem; }
    .btns { display: flex; flex-wrap: wrap; gap: 6px; margin-top: 10px; }
    button { cursor: pointer; border: 1px solid var(--bd); border-radius: 4px; padding: 8px 11px; font-size: 0.78rem; font-weight: 600; background: var(--rec); color: var(--tx); }
    button.on { background: var(--acc); border-color: var(--acc); color: var(--acctx); }
    button:disabled, input:disabled { opacity: 0.45; cursor: not-allowed; }
    input { padding: 6px 8px; border-radius: 4px; border: 1px solid var(--bd); background: var(--bg); color: var(--tx); font-family: ui-monospace, Consolas, monospace; font-size: 0.8rem; }
    .th-form { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 12px; padding-top: 12px; border-top: 1px solid var(--bd); align-items: flex-end; }
    .fld { display: flex; flex-direction: column; gap: 3px; }
    .fld label { font-size: 0.7rem; color: var(--mut); }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="panel">
      <div class="head">
        <h1>Penyiraman Otomatis &amp; Mini Greenhouse</h1>
        <small id="meta" class="mono">Menunggu data ESP32...</small>
      </div>
      <div id="sysStatus" class="status">TIDAK ADA DATA - Menghubungkan ke ESP32...</div>
      <div class="grid-top">
        <div class="metric"><div class="label">Kelembapan Tanah</div><div class="val mono" id="s">-- %</div></div>
        <div class="metric"><div class="label">Level Air Wadah (HC-SR04)</div><div class="val mono" id="tk">-- %</div></div>
      </div>
      <div class="grid-sub">
        <div class="metric"><div class="label">Suhu (DHT11)</div><div class="val mono" id="t">-- &deg;C</div></div>
        <div class="metric"><div class="label">Udara (DHT11)</div><div class="val mono" id="h">-- % RH</div></div>
        <div class="metric"><div class="label">Cahaya (LDR)</div><div class="val mono" id="l">-- %</div></div>
      </div>
    </div>
    <div class="panel">
      <div class="head">
        <strong>Kendali Aktuator</strong>
        <small class="mono">Mode: <span id="mode">--</span></small>
      </div>
      <div class="btns">
        <button id="bMode" onclick="toggleMode()" disabled>Ganti Mode (AUTO/MANUAL)</button>
        <button id="bPump" onclick="toggleAct('pump')" disabled>Pompa (Relay 19)</button>
        <button id="bGrow" onclick="toggleAct('growLight')" disabled>Grow Light (LED2)</button>
        <button id="bFan" onclick="toggleAct('fan')" disabled>Indikator Suhu (LED4)</button>
        <button id="bBuzz" onclick="toggleAct('buzzer')" disabled>Alarm (Buzzer 13)</button>
      </div>
      <form onsubmit="saveThresh(event)" class="th-form">
        <div class="fld"><label for="thS">Tanah Min (%)</label><input id="thS" type="number" min="5" max="95" style="width:74px;" disabled></div>
        <div class="fld"><label for="thT">Suhu Maks (&deg;C)</label><input id="thT" type="number" step="0.5" min="15" max="50" style="width:76px;" disabled></div>
        <div class="fld"><label for="thL">Cahaya Min (%)</label><input id="thL" type="number" min="5" max="95" style="width:74px;" disabled></div>
        <button id="bSave" type="submit" class="on" disabled>Simpan Batas</button>
      </form>
      <p style="margin:10px 0 0;"><small>Buka <code>web-dashboard/index.html</code> untuk grafik real-time, mirror OLED, event log, dan ekspor CSV.</small></p>
    </div>
  </div>
  <script>
    let state = null;
    function setControlsEnabled(enabled) {
      ['bMode','bPump','bGrow','bFan','bBuzz','thS','thT','thL','bSave'].forEach(function(id){
        document.getElementById(id).disabled = !enabled;
      });
    }
    async function load() {
      try {
        const r = await fetch('/api/status', { cache: 'no-store' });
        if (!r.ok) throw new Error('HTTP ' + r.status);
        state = await r.json();
        setControlsEnabled(true);
        document.getElementById('s').textContent = state.sensors.soil + ' %';
        document.getElementById('tk').textContent = (state.sensors.tankLevel === null ? '--' : state.sensors.tankLevel) + ' %';
        document.getElementById('t').innerHTML = (state.sensors.temperature === null ? '--' : state.sensors.temperature) + ' &deg;C';
        document.getElementById('h').textContent = (state.sensors.humidity === null ? '--' : state.sensors.humidity) + ' % RH';
        document.getElementById('l').textContent = state.sensors.light + ' %';
        const st = document.getElementById('sysStatus');
        st.textContent = state.systemStatus;
        st.className = 'status ' + state.alertLevel;
        document.getElementById('mode').textContent = state.mode;
        document.getElementById('meta').textContent = state.ip + ' | AP ' + state.apIp + ' | ' + new Date().toLocaleTimeString();
        document.getElementById('bPump').className = state.actuators.pump ? 'on' : '';
        document.getElementById('bPump').disabled = Boolean(state.sensors.lowTankAlert);
        document.getElementById('bGrow').className = state.actuators.growLight ? 'on' : '';
        document.getElementById('bFan').className = state.actuators.fan ? 'on' : '';
        document.getElementById('bBuzz').className = state.actuators.buzzer ? 'on' : '';
        const ae = document.activeElement ? document.activeElement.id : '';
        if (ae !== 'thT' && ae !== 'thS' && ae !== 'thL') {
          document.getElementById('thT').value = state.thresholds.maxTemp;
          document.getElementById('thS').value = state.thresholds.minSoil;
          document.getElementById('thL').value = state.thresholds.minLight;
        }
      } catch (_e) {
        state = null;
        setControlsEnabled(false);
        const st = document.getElementById('sysStatus');
        st.textContent = 'TERPUTUS - Tidak ada data masuk dari ESP32';
        st.className = 'status';
        document.getElementById('meta').textContent = 'Terputus';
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
      if (!state) return;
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

void handleOptions() {
  sendCorsHeaders();
  server.send(204);
}

void handleRoot() {
  sendCorsHeaders();
  server.send_P(200, "text/html", ROOT_HTML);
}

void handleApiStatus() {
  sendStatusJson();
}

void handleApiControl() {
  String val;

  if (extractParamValue("mode", val)) {
    isAutoMode = val.equalsIgnoreCase("AUTO");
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
  sendStatusJson();
}

void handleApiThreshold() {
  String val;

  if (extractParamValue("maxTemp", val)) {
    float parsed = val.toFloat();
    if (parsed >= 15.0f && parsed <= 50.0f) threshMaxTemp = parsed;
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
  sendStatusJson();
}

// ============================================================================
// 11. KONEKSI WI-FI LOW-LATENCY & SETUP / LOOP UTAMA
// ============================================================================
bool isPlaceholderWifiConfig() {
  return (strlen(WIFI_SSID) == 0 || strcmp(WIFI_SSID, "NAMA_HOTSPOT_ANDA") == 0);
}

void connectToWiFi() {
  Serial.println();
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);         // Matikan modem sleep -> latensi HTTP turun drastis (<10 ms)
  WiFi.setAutoReconnect(true);

  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.print(F("[OK] Access Point Fallback Aktif: "));
    Serial.print(AP_SSID);
    Serial.print(F(" | IP AP: "));
    Serial.println(WiFi.softAPIP());
  }

  if (isPlaceholderWifiConfig()) {
    Serial.println(F("[INFO] WIFI_SSID placeholder. Akses via AP 'SmartGreenhouse-ESP32' (192.168.4.1)."));
    return;
  }

  Serial.print(F("Menghubungkan ke Wi-Fi Lokal: "));
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  bool blinkPhase = false;
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt) < WIFI_BOOT_WAIT_MS) {
    blinkPhase = !blinkPhase;
    writeLed(PIN_LED4_BLUE, blinkPhase);
    delay(250);
    Serial.print('.');
  }

  writeLed(PIN_LED4_BLUE, false);
  lastHwTemp = -1; // Sinkron ulang cache LED4

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(F("\n[OK] Wi-Fi Lokal Terhubung!"));
    Serial.print(F("[OK] IP Address STA ESP32 : "));
    Serial.println(WiFi.localIP());
    for (int i = 0; i < 2; i++) {
      writeLed(PIN_LED3_GREEN, true);  delay(100);
      writeLed(PIN_LED3_GREEN, false); delay(100);
    }
    lastHwPump = -1; // Sinkron ulang cache LED3
  } else {
    Serial.println(F("\n[INFO] Hotspot belum terhubung. AP Fallback 192.168.4.1 langsung aktif."));
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== PENYIRAMAN OTOMATIS & MINI GREENHOUSE ESP32 V4 (PRD v2.0 - OPTIMIZED) ==="));

  // Anti-Glitch Boot: tulis level idle SEBELUM mengatur pin sebagai OUTPUT
  writeRelay(false);
  writeLed(PIN_LED1_RED, false);
  writeLed(PIN_LED2_YELLOW, false);
  writeLed(PIN_LED3_GREEN, false);
  writeLed(PIN_LED4_BLUE, false);
  digitalWrite(PIN_BUZZER, LOW);

  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED1_RED, OUTPUT);
  pinMode(PIN_LED2_YELLOW, OUTPUT);
  pinMode(PIN_LED3_GREEN, OUTPUT);
  pinMode(PIN_LED4_BLUE, OUTPUT);

  uint8_t btnModeType = BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT;
  int idleState = BUTTON_ACTIVE_LOW ? HIGH : LOW;

  pinMode(PIN_BTN1_MODE, btnModeType);
  pinMode(PIN_BTN2_GROW, btnModeType);
  pinMode(PIN_BTN3_PUMP, btnModeType);
  pinMode(PIN_BTN4_TEMP, btnModeType);

  btnMode.lastReading = idleState; btnMode.stableState = idleState;
  btnGrow.lastReading = idleState; btnGrow.stableState = idleState;
  btnPump.lastReading = idleState; btnPump.stableState = idleState;
  btnTemp.lastReading = idleState; btnTemp.stableState = idleState;

  // Muat nilai threshold tersimpan dari Flash NVS
  loadThresholdsFromNvs();

  // Konfigurasi sensor ultrasonik HC-SR04 (Level Air Wadah)
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  // Resolusi & atenuasi ADC1 penuh (0 - 3.3V) untuk akurasi LDR & Soil/Potensiometer
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LDR, ADC_11db);
  analogSetPinAttenuation(PIN_POT_SOIL, ADC_11db);

  // Inisialisasi sensor DHT11 & layar OLED 0.96" I2C (400 kHz)
  dht.begin();
  initOledDisplay();

  // Koneksi ke Wi-Fi lokal + aktifkan Access Point fallback
  connectToWiFi();

  // Daftarkan routing Web Server & REST API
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
  Serial.println(F("[OK] HTTP Web Server berjalan di Port 80."));

  readSensors();
  evaluateSystemLogic();
}

void loop() {
  server.handleClient();
  handlePhysicalButtons();
  updateBuzzerPattern();

  unsigned long now = millis();

  // AP-Safe Reconnect: jangan scan ulang STA jika sedang ada klien terhubung ke AP Fallback!
  if (!isPlaceholderWifiConfig() && WiFi.status() != WL_CONNECTED && WiFi.softAPgetStationNum() == 0) {
    if (now - lastReconnectMs > WIFI_RECONNECT_MS) {
      lastReconnectMs = now;
      Serial.println(F("[WIFI] Mencoba menyambung ulang ke Wi-Fi lokal..."));
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }

  // Baca 5 sensor inti & perbarui logika tiap 2 detik (2000 ms)
  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    lastSensorReadMs = now;
    readSensors();
    evaluateSystemLogic();

    char tankBuf[8], tempBuf[10], humBuf[10];
    if (tankValid) snprintf(tankBuf, sizeof(tankBuf), "%d%%", tankLevel);
    else strcpy(tankBuf, "N/A");

    if (dhtValid) {
      snprintf(tempBuf, sizeof(tempBuf), "%.1fC", temperatureC);
      snprintf(humBuf, sizeof(humBuf), "%.1f%%", humidityAir);
    } else {
      strcpy(tempBuf, "N/A");
      strcpy(humBuf, "N/A");
    }

    Serial.printf(
      "[SENSOR] Tanah(G%d):%d%% | Air:%s | Suhu:%s | RH:%s | Cahaya:%d%% | Heap:%uB | Mode:%s | %s\n",
      PIN_POT_SOIL,
      soilMoisture,
      tankBuf,
      tempBuf,
      humBuf,
      lightPercent,
      (unsigned int)ESP.getFreeHeap(),
      isAutoMode ? "AUTO" : "MANUAL",
      systemStatus
    );
  }

  yield();
}
