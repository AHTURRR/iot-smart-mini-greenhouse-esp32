/**
 * ============================================================================
 * SISTEM PENYIRAMAN TANAMAN OTOMATIS & PEMANTAUAN MINI GREENHOUSE (PRD v2.0)
 * ============================================================================
 * Target Hardware : All-in-One Trainer Kit ESP32 DevKitC V4 (38-Pin)
 * Tujuan          : Project Akhir / UAS Internet of Things (IoT)
 *
 * 5 Parameter Inti (PRD v2.0):
 * - Kelembapan Tanah (%)         -> GPIO 34 (Probe Kapasitif di soket bekas PIR)
 * - Level Air Wadah (%)          -> HC-SR04 (Trig GPIO 5, Echo GPIO 18)
 * - Suhu & Kelembapan Udara      -> DHT11 (GPIO 32)
 * - Intensitas Cahaya (%)        -> LDR (GPIO 39 / ADC1)
 *
 * Optimasi Respons Cepat & Efisiensi Hardware:
 * - Dual-Rate Scheduler          : Sensor cepat (Tanah, LDR, HC-SR04) + aktuator tiap 250 ms;
 *                                  DHT11 terpisah tiap 2000 ms (tidak menghambat respons!)
 * - Rolling Median HC-SR04       : 1 ping/siklus ke buffer median 3-slot (max block <= 2.5 ms)
 * - Fast Trimmed-Mean ADC1       : 5 sampel (30 us) buang min/max -> ~0.18 ms/pin
 * - Respond-First HTTP API       : GPIO aktif & JSON terkirim duluan (<5 ms), OLED update menyusul
 * - GZIP PROGMEM Web Dashboard   : ~11 KB (6.8x lebih kecil), 0 byte heap RAM, Cache-Control 1 jam
 * - Fast I2C OLED (400 kHz)      : Dirty-line cache (0 us bila baris sama) + timeout 50 ms
 * - Snappy Physical Buttons      : Debounce 25 ms (2x lebih responsif)
 * - Hysteresis & Fault Tolerance : Anti-chattering relay + toleransi 3x gagal baca DHT11/HC-SR04
 * - Low-Latency Wi-Fi            : WiFi.setSleep(false), cached IP/RSSI, AP-safe reconnect
 *
 * Library Wajib (Install lewat Arduino Library Manager):
 * - "DHT sensor library" by Adafruit
 * - "Adafruit Unified Sensor" by Adafruit
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <Preferences.h>
#include <DHT.h>
#include <math.h>
#include "web_dashboard_assets.h"

// ============================================================================
// 1. KONFIGURASI WI-FI STABIL (STA-FIRST -> PURE AP FALLBACK + CLOUD HYBRID)
// ============================================================================
// Set ke true jika ingin LANGSUNG pakai Wi-Fi ESP32 sendiri (SmartGreenhouse-ESP32)
// tanpa mencari hotspot HP (PALING STABIL & INSTAN saat presentasi/demo!)
#define WIFI_AP_ONLY_MODE   false

// Hotspot 2.4 GHz (WPA2). Catatan iPhone: wajib aktifkan "Maximize Compatibility"!
const char* WIFI_SSID     = "ESP32";
const char* WIFI_PASSWORD = "88888888";

// Access Point mandiri ESP32 (IP tetap: 192.168.4.1, Channel 6 bersih)
const char* AP_SSID       = "SmartGreenhouse-ESP32";
const char* AP_PASSWORD   = "12345678"; // Minimal 8 karakter
#define AP_CHANNEL          6
#define AP_MAX_CLIENTS      4

// ============================================================================
// 1B. KONFIGURASI CLOUD DEPLOY (VERCEL HTTPS - PANTAU JARAK JAUH)
// ============================================================================
// Isi CLOUD_BASE_URL dengan alamat Vercel Anda setelah deploy, contoh:
//   "https://iot-smart-mini-greenhouse-esp32.vercel.app"
// Biarkan kosong "" jika hanya ingin memakai mode lokal (192.168.4.1).
const char* CLOUD_BASE_URL = "https://iot-smart-mini-greenhouse-esp32.vercel.app";
const char* CLOUD_API_KEY  = ""; // Opsional, samakan dengan env DEVICE_API_KEY di Vercel
#define CLOUD_SYNC_INTERVAL_MS 4000UL // Sinkronisasi cloud tiap 4 detik (tidak tabrakan dengan pulse siram)

// ============================================================================
// 2. KONFIGURASI PIN GPIO SESUAI PRD v2.0 & TRAINER KIT ESP32 V4
// ============================================================================
#define PIN_OLED_SDA      21   // I2C SDA -> Layar OLED 0.96" SSD1306
#define PIN_OLED_SCL      22   // I2C SCL -> Layar OLED 0.96" SSD1306
#define OLED_I2C_ADDR     0x3C

#define PIN_DHT           32   // Sensor DHT11 (Suhu & Kelembapan Udara)
#define DHT_TYPE          DHT11

#define PIN_LDR           39   // Sensor Cahaya LDR (ADC1)

// Mode A (AKTIF - 3 Kabel Moisture Sensor di Soket Bekas PIR: 5V | 34 | GND):
//   - Kabel VCC  -> pin 5V (atau 3V3 jika modul resistif LM393 tanpa regulator 3.3V)
//   - Kabel AOUT -> pin 34 (GPIO 34 / ADC1_CH6 - aman dipakai saat Wi-Fi aktif)
//   - Kabel GND  -> pin GND
//   - Kabel Servo SG90 terpisah di soket Servo (GPIO 23), ENABLE_SERVO = true (kalibrasi NVS 0-180 deg)
// Mode B (Darurat - Potensiometer Onboard): ubah PIN_POT_SOIL ke 35, POT_INVERTED false,
//   SOIL_ADC_DRY = 0, SOIL_ADC_WET = 4095
#define PIN_POT_SOIL      34
#define POT_INVERTED      true

// Kalibrasi ADC 12-bit (0-4095) untuk Probe Soil Moisture di GPIO 34:
// Disesuaikan agar pembacaan 16-20% pada skala lama (ADC 2628-2560, titik tanah sudah lembap)
// langsung terbaca 80-100% di seluruh output (OLED, Web Dashboard, Cloud, & logika pompa).
#define SOIL_ADC_DRY      2900 // Nilai ADC saat tanah/udara kering (0%)
#define SOIL_ADC_WET      2560 // Nilai ADC saat tanah lembap jenuh (100%)
#define SOIL_CAL_VERSION  2    // Bump versi agar NVS lama (1200) otomatis ter-update saat boot

#define PIN_TRIG          5    // Trigger Ultrasonik HC-SR04 (Level Air Wadah)
#define PIN_ECHO          18   // Echo Ultrasonik HC-SR04 (Level Air Wadah)
#define THRESH_MIN_TANK   15   // Batas minimum air wadah (%) untuk proteksi pompa kering
#define TANK_DIST_FULL_MM  0   // Default bibir wadah ke permukaan saat penuh (0 cm)
#define TANK_DIST_EMPTY_MM 160 // Tinggi wadah 16 cm: jarak saat kosong (16 cm)

#define PIN_RELAY         19   // Relay 5V -> Saklar Pompa Air Irigasi (COM/NO)
#define PIN_BUZZER        13   // Buzzer -> Alarm Kondisi Kritis

#define PIN_LED1_RED      4    // LED1 (Merah)  -> Indikator Alarm Kritis (bersama Buzzer)
#define PIN_LED2_YELLOW   2    // LED2 (Kuning) -> Lampu Grow Light (cahaya kurang)
#define PIN_LED3_GREEN    26   // LED3 (Hijau)  -> Indikator Pompa Air Aktif (mengikuti Relay)
#define PIN_LED4_BLUE     27   // LED4 (Biru)   -> Indikator Suhu Tinggi (pengganti servo)
#define PIN_ROOF_SERVO    23   // Servo atap mini greenhouse

#define PIN_BTN1_MODE     33   // Button1 (Merah)  -> Ganti Mode AUTO / MANUAL
#define PIN_BTN2_GROW     25   // Button2 (Kuning) -> Toggle Grow Light (LED2) di Mode MANUAL
#define PIN_BTN3_PUMP     14   // Button3 (Hijau)  -> Toggle Pompa Air (Relay + LED3) di Mode MANUAL
#define PIN_BTN4_TEMP     12   // Button4 (Biru)   -> Toggle Indikator Suhu (LED4) di Mode MANUAL

// ============================================================================
// 3. OPSI POLARITAS, HYSTERESIS & PENJADWALAN RESPONS CEPAT
// ============================================================================
#define RELAY_ACTIVE_LOW        false // Ubah ke true jika modul relay aktif pada logika LOW
#define LED_ACTIVE_LOW          false // Ubah ke true jika LED onboard menyala pada logika LOW
#define BUTTON_ACTIVE_LOW       true  // Ubah ke false jika tombol aktif ke 3.3V (bukan GND)
#define LDR_INVERTED            false // Ubah ke true jika nilai LDR terbalik saat ditutup tangan
#define ENABLE_SERVO            true  // Servo SG90 (GPIO 23) penggerak atap mini greenhouse (0-180 deg)
#define ROOF_CLOSED_DEG         60    // Default awal sudut tutup sebelum dikalibrasi di NVS
#define ROOF_OPEN_DEG           0     // Default awal sudut buka sebelum dikalibrasi di NVS
#define ROOF_STEP_DEG           1     // Gerak perlahan default 1 derajat per langkah (AUTO & tombol)
#define ROOF_STEP_INTERVAL_MS   20UL  // Jeda 20 ms per 1 deg (~1.2-1.8 detik)
#define ROOF_HOLD_MS            450UL // Tahan sinyal LEDC 50 Hz 450 ms setelah sampai target, lalu detach

// Deadband (Hysteresis) & Closed-Loop Pulse-Soak Irrigation (Anti-Chattering)
#define HYST_SOIL_PCT           3      // Minimum deadband tanah (%)
#define HYST_TANK_PCT           3      // Cut-off < 15%, pulih >= 18%
#define HYST_LIGHT_PCT          3      // Grow light ON < minLight, OFF >= minLight + 3%
#define HYST_TEMP_C             0.5f   // LED4 ON > maxTemp, OFF <= maxTemp - 0.5 C
#define PULSE_ON_MS             1000UL // Siram singkat 1 detik agar media kecil tidak kebanjiran
#define PULSE_SOAK_MS           5000UL // Fase jeda resap per siklus (5 detik)
#define PUMP_ADC_BLANK_MS       900UL  // Abaikan bacaan ADC sesaat setelah relay berubah (anti-EMI sag)
#define SOIL_CONFIRM_STREAK     3      // Wajib 3x baca stabil (750 ms) sebelum ubah status kering/lembap
#define MAX_NO_GAIN_PULSES      3      // Maks 3 siklus tanpa kenaikan tanah -> kunci pompa (FAULT)
#define MIN_SOIL_GAIN_PCT       3      // Kenaikan tanah minimal (%) agar dianggap air meresap

// Toleransi kegagalan baca sesaat (interferensi Wi-Fi / riak air)
#define MAX_DHT_FAIL_STREAK     3
#define MAX_TANK_FAIL_STREAK    6     // 6 x 250 ms = 1.5 detik sebelum ditandai N/A

// Timeout HC-SR04 15000 us (~2.5 meter) agar echo tidak terpotong & tetap non-blocking
#define SONAR_TIMEOUT_US        15000UL

// Jadwal Dual-Rate Non-Blocking (ms)
#define FAST_SENSOR_INTERVAL_MS 250UL   // Tanah, LDR, HC-SR04 & aktuator -> respons < 0.25 detik!
#define DHT_INTERVAL_MS         2000UL  // Batas fisik minimum sensor DHT11 (0.5 Hz)
#define ML_SAMPLE_INTERVAL_MS   3000UL  // Sampel Edge ML (Regresi Linear & Z-Score) tiap 3 detik
#define OLED_MIN_INTERVAL_MS    250UL   // Batas refresh I2C OLED agar CPU tetap longgar
#define WIFI_META_INTERVAL_MS   1000UL  // Cache status STA/IP/RSSI tiap 1 detik
#define SERIAL_LOG_INTERVAL_MS  2000UL  // Cetak diagnostik Serial tiap 2 detik
#define BUZZER_INTERVAL_MS      450UL
#define WIFI_BOOT_WAIT_MS       5000UL  // Timeout awal boot; AP langsung aktif < 0.5 detik
#define WIFI_STA_RETRY_MS       15000UL // Retry background STA terkontrol (tanpa badai scan driver)

// ============================================================================
// 4. OBJEK & VARIABEL GLOBAL SISTEM (ZERO-HEAP STATUS STRINGS)
// ============================================================================
DHT dht(PIN_DHT, DHT_TYPE);
WebServer server(80);
DNSServer dnsServer;
Preferences prefs;
bool apCaptivePortalActive = false;

// Data pembacaan 5 sensor inti terkini
float   temperatureC  = 0.0f;
float   humidityAir   = 0.0f;
int     lightPercent  = 0;
int     soilMoisture  = 0;
int     tankLevel     = 0;
bool    lowTankAlert  = false;
int     rawLdrAdc     = 0;
int     rawSoilAdc    = 0;
int     rawTankMm     = 0;
bool    dhtValid      = false;
bool    tankValid     = false;
uint8_t dhtFailCount  = 0;
uint8_t tankFailCount = 0;

// Ring buffer median 3-slot untuk HC-SR04 (1 ping per 250 ms -> non-blocking)
int     sonarRing[3]  = {0, 0, 0};
uint8_t sonarCount    = 0;
uint8_t sonarWriteIdx = 0;

// Ring buffer median 3-slot + EMA untuk Soil ADC (redam EMI noise motor pompa 5V)
int     soilRing[3]       = {0, 0, 0};
uint8_t soilCount         = 0;
uint8_t soilWriteIdx      = 0;
int     soilAdcEma        = -1;
uint8_t soilDryStreak     = 0;
uint8_t soilWetStreak     = 0;
unsigned long pumpBlankUntilMs = 0;

// State internal hysteresis untuk mode AUTO
bool drySoilLatched  = false;
bool lowLightLatched = false;
bool highTempLatched = false;

// Opsi 2: Closed-Loop Irrigation (Pulse & Soak) + Self-Diagnostic Fault Detection
enum IrrigationPhase : uint8_t {
  IRR_IDLE = 0,
  IRR_PULSING = 1,
  IRR_SOAKING = 2,
  IRR_FAULT = 3
};
IrrigationPhase irrPhase           = IRR_IDLE;
unsigned long   irrPhaseStartMs    = 0;
uint8_t         irrPulseCount      = 0;
int             irrSessionStartSoil = 0;
int             irrSoilGain        = 0;
bool            irrFaultLatched    = false;
const char*     irrFaultReason     = "NORMAL";

// Alasan status pompa terkini (untuk debugging langsung di Serial & /api/debug)
const char* pumpReason = "OFF: inisialisasi";

// Ambang batas otomatis (Threshold) & Opsi 1 (Profil Tanaman + VPD + Fase Cahaya) - tersimpan di NVS
char  plantProfile[12]   = "CABAI"; // "SELADA" | "CABAI" | "SUKULEN" | "CUSTOM"
float threshMaxTemp      = 31.0f;   // C
int   threshMinSoil      = 30;      // % (mulai siram)
int   threshStopSoil     = 45;      // % (berhenti siram - histeresis agronomi)
int   threshMinLight     = 35;      // %
float threshMaxLightHrs  = 12.0f;   // jam terang maks / 24 jam sebelum fase gelap istirahat

// Opsi 3: Kalibrasi Zero-Code Probe Tanah & HC-SR04 (tersimpan di NVS) + Analitik
int           soilAdcDry         = SOIL_ADC_DRY;
int           soilAdcWet         = SOIL_ADC_WET;
int           tankFullMm         = TANK_DIST_FULL_MM;
int           tankEmptyMm        = TANK_DIST_EMPTY_MM;
int           plantHealthScore   = 100;
const char*   plantHealthGrade   = "A";
const char*   plantHealthAdvice  = "Kondisi tanaman & iklim mikro optimal";
uint16_t      wateringCount      = 0;
unsigned long pumpOnMsTotal      = 0;
unsigned long lastPumpTrackMs    = 0;
bool          prevPumpForCount   = false;

// Hasil kalkulasi Multi-Sensor Decision Engine (Opsi 1)
float       vpdKpa            = 0.0f;
const char* vpdZone           = "N/A"; // "LOW_HUMID" | "IDEAL" | "HIGH_STRESS" | "N/A"
int         vpdOffsetPct      = 0;     // -3%, 0%, atau +5%
int         effectiveMinSoil  = 30;
int         effectiveStopSoil = 45;
unsigned long lightDayStartMs = 0;
unsigned long lightExposureMs = 0;
unsigned long lastLightTrackMs = 0;
bool        lightRestActive   = false;

// Opsi 2 Edge ML: Online Linear Regression (Time-to-Dry) & Z-Score Anomaly Detection
#define ML_RING_SIZE 20
float         mlTimeSecRing[ML_RING_SIZE];
float         mlSoilRing[ML_RING_SIZE];
uint8_t       mlSampleCount      = 0;
uint8_t       mlWriteIdx         = 0;
unsigned long lastMlSampleMs     = 0;
float         mlSoilSlopePerMin  = 0.0f;
float         mlTimeToDryMin     = -1.0f; // < 0 berarti tidak sedang mengering / stabil
const char*   mlTrendLabel       = "KALIBRASI"; // "KALIBRASI"|"SUDAH_KERING"|"MENGERING"|"MEMBASAH"|"STABIL"
float         mlSoilZScore       = 0.0f;
bool          mlAnomalyActive    = false;
unsigned long mlAnomalyHoldUntil = 0;
const char*   mlAnomalyReason    = "NORMAL";

// Mode Operasi & Status Aktuator
bool isAutoMode     = true;
bool pumpState      = false; // Relay (19) + LED3 Hijau (26)
bool fanState       = false; // Key kompatibilitas JSON -> Indikator Suhu Tinggi (LED4 Biru 27)
bool growLightState = false; // LED2 Kuning (2)
bool buzzerState    = false; // Buzzer (13) + LED1 Merah (4)
bool roofAutoMode   = true;
bool roofOpen       = false;
int roofClosedDeg   = ROOF_CLOSED_DEG;
int roofOpenDeg     = ROOF_OPEN_DEG;
int roofCurrentDeg  = ROOF_CLOSED_DEG;
int roofTargetDeg   = ROOF_CLOSED_DEG;
bool roofSmoothMove = true;
int lastServicedRoofDeg = -1;
unsigned long roofLastMoveMs = 0;

// Cache output fisik agar tidak menulis ulang GPIO yang tidak berubah
int8_t lastHwPump  = -1;
int8_t lastHwGrow  = -1;
int8_t lastHwTemp  = -1;
int8_t lastHwAlarm = -1;

// Cache metadata Wi-Fi agar tidak memanggil LwIP/RSSI berulang kali tiap request
bool    cachedStaConnected = false;
int     cachedRssi         = 0;
uint8_t cachedApClients    = 0;
char    cachedActiveIp[16] = "192.168.4.1";
char    cachedApIp[16]     = "192.168.4.1";
int     currentApChannel   = AP_CHANNEL;
volatile uint8_t lastWifiDisconnectReason = 0;
volatile bool    wifiDisconnectPending    = false;

// Opsi 4: Edge-Resilient IoT (mDNS + Cloud Failure Backoff agar lokal selalu 100% responsif)
const char*   MDNS_HOSTNAME      = "greenhouse";
bool          mdnsActive         = false;
uint8_t       cloudFailStreak    = 0;
unsigned long cloudBackoffUntilMs = 0;
#define CLOUD_FAIL_MAX_STREAK    3
#define CLOUD_BACKOFF_MS         30000UL

// Status layar OLED & dirty-line cache (8 baris x 21 karakter + null)
bool oledConnected = false;
bool oledDirty     = false;
char oledLineCache[8][22];

// Status Kondisi Sistem (const char* literal -> 0 byte heap allocation)
const char* systemStatus = "NORMAL - Tanaman Terpantau Baik";
const char* alertLevel   = "NORMAL"; // "NORMAL", "ACTIVE", "CRITICAL"

// Pewaktu non-blocking (millis)
unsigned long lastFastSensorMs   = 0;
unsigned long lastDhtReadMs      = 0;
unsigned long lastOledUpdateMs   = 0;
unsigned long lastWifiMetaMs     = 0;
unsigned long lastSerialLogMs    = 0;
unsigned long lastBuzzerToggleMs = 0;
unsigned long lastCloudSyncMs    = 0;
unsigned long lastAckControlSeq  = 0;
unsigned long lastAckThreshSeq   = 0;
bool buzzerTonePhase = false;

// Struktur debounce cepat untuk 4 tombol fisik (Button1 - Button4)
struct DebouncedButton {
  uint8_t pin;
  int lastReading;
  int stableState;
  unsigned long lastChangeMs;
};

const unsigned long DEBOUNCE_DELAY_MS = 25; // 2x lebih responsif dari sebelumnya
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

  if (!forceRedraw && memcmp(oledLineCache[page], lineBuf, 22) == 0) {
    return;
  }
  memcpy(oledLineCache[page], lineBuf, 22);

  Wire.beginTransmission(OLED_I2C_ADDR);
  Wire.write(0x00);
  Wire.write(0xB0 | (page & 0x07));
  Wire.write(0x00);
  Wire.write(0x10);
  if (Wire.endTransmission() != 0) return;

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
  Wire.setClock(400000);
  Wire.setTimeOut(50);

  Wire.beginTransmission(OLED_I2C_ADDR);
  if (Wire.endTransmission() != 0) {
    oledConnected = false;
    Serial.println(F("[INFO] OLED 0.96\" (0x3C) tidak terdeteksi di I2C (SDA 21 / SCL 22)."));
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

  Serial.println(F("[OK] OLED 0.96\" SSD1306 aktif (I2C 400 kHz, 0x3C)."));
  oledDrawTextLine(0, "GREENHOUSE ESP32 V4", true);
  oledDrawTextLine(1, "Memulai Jaringan...", true);
  for (uint8_t p = 2; p < 8; p++) {
    oledDrawTextLine(p, "", true);
  }
}

void formatIpToBuf(const IPAddress& ip, char* buf, size_t len) {
  snprintf(buf, len, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

void refreshWifiMetaCache() {
  cachedStaConnected = (WiFi.status() == WL_CONNECTED);
  cachedRssi = cachedStaConnected ? WiFi.RSSI() : 0;
  cachedApClients = (uint8_t)WiFi.softAPgetStationNum();
  formatIpToBuf(cachedStaConnected ? WiFi.localIP() : WiFi.softAPIP(), cachedActiveIp, sizeof(cachedActiveIp));
  formatIpToBuf(WiFi.softAPIP(), cachedApIp, sizeof(cachedApIp));
}

void updateOledDisplay() {
  if (!oledConnected) return;

  char line[22];

  snprintf(line, sizeof(line), "GH V2 [%.7s]", plantProfile);
  oledDrawTextLine(0, line);

  snprintf(line, sizeof(line), "IP:%s", cachedActiveIp);
  oledDrawTextLine(1, line);

  if (mdnsActive) {
    snprintf(line, sizeof(line), "greenhouse.local");
  } else if (cachedStaConnected) {
    snprintf(line, sizeof(line), "AP:192.168.4.1 %ddBm", cachedRssi);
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
    snprintf(line, sizeof(line), "%4.1fC %2.0f%% VPD:%.2f", temperatureC, humidityAir, vpdKpa);
  } else {
    snprintf(line, sizeof(line), "Suhu:-- RH:-- VPD:--");
  }
  oledDrawTextLine(4, line);

  snprintf(line, sizeof(line), "C:%3d%% Skor:%3d(%s)", lightPercent, plantHealthScore, plantHealthGrade);
  oledDrawTextLine(5, line);

  const char* pmpTag = irrFaultLatched ? "FLT"
                       : (irrPhase == IRR_PULSING) ? "PLS"
                       : (irrPhase == IRR_SOAKING) ? "RSP"
                       : (pumpState ? "ON" : "OFF");
  snprintf(line, sizeof(line), "P:%-3s G:%-3s R:%3d",
           pmpTag,
           growLightState ? "ON" : "OFF",
           roofTargetDeg);
  oledDrawTextLine(6, line);

  snprintf(line, sizeof(line), "%-6s|%-4.4s|AP:%u",
           isAutoMode ? "AUTO" : "MANUAL",
           alertLevel,
           (unsigned int)cachedApClients);
  oledDrawTextLine(7, line);

  oledDirty = false;
  lastOledUpdateMs = millis();
}

// ============================================================================
// 6. HELPER OUTPUT PERANGKAT KERAS (ANTI-GLITCH & STATE CACHING)
// ============================================================================
inline void writeRelay(bool on) {
  digitalWrite(PIN_RELAY, RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
}

inline void writeLed(uint8_t pin, bool on) {
  digitalWrite(pin, LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
}

void writeRoofServoAngle(int deg) {
  int pulseUs = 500 + (constrain(deg, 0, 180) * 1900L) / 180;
  uint32_t duty = (uint32_t)((pulseUs * 16384L) / 20000L);
  ledcWrite(PIN_ROOF_SERVO, duty);
}

// Opsi 1 Hybrid: mode AUTO & tombol BUKA/TUTUP gerak perlahan (1 deg/20ms ~1.8d),
// sedangkan slider Sudut Atap (roofDeg) langsung menuju sudut pilihan secara instan.
void serviceRoofServo() {
  static bool pwmAttached = false;
  static unsigned long lastStepMs = 0;
  static unsigned long holdStartMs = 0;
  static bool waitingDetach = false;
  unsigned long now = millis();
  if (!ENABLE_SERVO) return;

  bool needInitialAlign = (lastServicedRoofDeg < 0);
  if (needInitialAlign || roofCurrentDeg != roofTargetDeg) {
    if (needInitialAlign || !roofSmoothMove) {
      roofCurrentDeg = roofTargetDeg;
    } else {
      if (now - lastStepMs < ROOF_STEP_INTERVAL_MS) return;
      if (roofCurrentDeg < roofTargetDeg) {
        roofCurrentDeg = min(roofTargetDeg, roofCurrentDeg + ROOF_STEP_DEG);
      } else {
        roofCurrentDeg = max(roofTargetDeg, roofCurrentDeg - ROOF_STEP_DEG);
      }
    }

    if (!pwmAttached) {
      pwmAttached = ledcAttach(PIN_ROOF_SERVO, 50, 14);
    }
    if (pwmAttached) {
      writeRoofServoAngle(roofCurrentDeg);
    }
    lastServicedRoofDeg = roofCurrentDeg;
    lastStepMs = now;
    holdStartMs = now;
    waitingDetach = (roofCurrentDeg == roofTargetDeg);
    return;
  }

  if (pwmAttached && waitingDetach && (now - holdStartMs >= ROOF_HOLD_MS)) {
    ledcDetach(PIN_ROOF_SERVO);
    pinMode(PIN_ROOF_SERVO, OUTPUT);
    digitalWrite(PIN_ROOF_SERVO, LOW);
    pwmAttached = false;
    waitingDetach = false;
    roofLastMoveMs = now;
  }
}

void moveRoofServo(int targetDeg, bool smooth = true) {
  if (!ENABLE_SERVO) return;
  targetDeg = constrain(targetDeg, 0, 180); // Bebas 0-180 deg agar mudah kalibrasi sudut Tutup & Buka
  if (targetDeg != roofTargetDeg) {
    roofSmoothMove = smooth;
    roofTargetDeg = targetDeg;
  }
  roofOpen = (roofTargetDeg != roofClosedDeg);
  if (!smooth || lastServicedRoofDeg < 0) {
    serviceRoofServo(); // Slider manual / boot awal langsung eksekusi detik itu juga
  }
}

void applyHardwareOutputs() {
  if (lastHwPump != (int8_t)pumpState) {
    lastHwPump = (int8_t)pumpState;
    writeRelay(pumpState);
    writeLed(PIN_LED3_GREEN, pumpState);       // LED3 Hijau  -> Pompa Air Aktif
    pumpBlankUntilMs = millis() + PUMP_ADC_BLANK_MS; // Jeda baca ADC saat relay baru beralih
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

void updateBuzzerPattern(unsigned long now) {
  if (!buzzerState) return;
  if (now - lastBuzzerToggleMs >= BUZZER_INTERVAL_MS) {
    lastBuzzerToggleMs = now;
    buzzerTonePhase = !buzzerTonePhase;
    digitalWrite(PIN_BUZZER, buzzerTonePhase ? HIGH : LOW);
  }
}

// ============================================================================
// 7. PEMBACAAN SENSOR DUAL-RATE (FAST 250ms & SLOW DHT11 2000ms)
// ============================================================================
// 5 sampel ADC1 (jeda 30 us), buang min & max, rata-rata 3 sampel tengah (~0.18 ms/pin)
int readAdcFastTrimmed(uint8_t pin) {
  int minVal = 4096;
  int maxVal = -1;
  long sum = 0;

  for (int i = 0; i < 5; i++) {
    int v = analogRead(pin);
    if (v < minVal) minVal = v;
    if (v > maxVal) maxVal = v;
    sum += v;
    delayMicroseconds(30);
  }
  return (int)((sum - minVal - maxVal) / 3);
}

// 1 ping HC-SR04 per siklus 250 ms masuk ke ring buffer median 3-slot (non-blocking)
void sampleSonarNonBlocking() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long durationUs = pulseIn(PIN_ECHO, HIGH, SONAR_TIMEOUT_US);
  if (durationUs >= 120 && durationUs < SONAR_TIMEOUT_US) {
    int distMm = (int)((durationUs * 1715UL) / 10000UL);
    sonarRing[sonarWriteIdx] = distMm;
    sonarWriteIdx = (sonarWriteIdx + 1) % 3;
    if (sonarCount < 3) sonarCount++;

    int medianMm = distMm;
    if (sonarCount == 2) {
      medianMm = (sonarRing[0] + sonarRing[1]) / 2;
    } else if (sonarCount == 3) {
      int a = sonarRing[0], b = sonarRing[1], c = sonarRing[2];
      if ((a <= b && b <= c) || (c <= b && b <= a)) medianMm = b;
      else if ((b <= a && a <= c) || (c <= a && a <= b)) medianMm = a;
      else medianMm = c;
    }

    rawTankMm = medianMm;
    int fullMm  = min(tankFullMm, tankEmptyMm - 20);
    int emptyMm = max(tankEmptyMm, fullMm + 20);
    int clampedMm = constrain(medianMm, fullMm, emptyMm);
    tankLevel     = constrain(map(clampedMm, emptyMm, fullMm, 0, 100), 0, 100);
    tankValid     = true;
    tankFailCount = 0;
  } else {
    if (tankFailCount < MAX_TANK_FAIL_STREAK) tankFailCount++;
    if (tankFailCount >= MAX_TANK_FAIL_STREAK) {
      tankValid  = false;
      tankLevel  = 0;
      rawTankMm  = 0;
      sonarCount = 0;
    }
  }
}

// Sensor cepat: LDR (39), Soil Moisture (34 + median 3-slot + EMA anti-EMI pompa), dan 1 sampel HC-SR04
void readFastSensors() {
  rawLdrAdc = readAdcFastTrimmed(PIN_LDR);
  int mappedLight = LDR_INVERTED
                      ? map(rawLdrAdc, 4095, 0, 0, 100)
                      : map(rawLdrAdc, 0, 4095, 0, 100);
  lightPercent = constrain(mappedLight, 0, 100);

  // Bekukan sampling ADC tanah selama pompa menyala (1d) atau selama blanking pasca-relay (900ms)
  // agar lonjakan drop tegangan 5V motor tidak memicu osilasi ON-OFF pada pompa!
  unsigned long now = millis();
  if (!pumpState && (long)(now - pumpBlankUntilMs) >= 0) {
    int adcSoilNow = readAdcFastTrimmed(PIN_POT_SOIL);
    soilRing[soilWriteIdx] = adcSoilNow;
    soilWriteIdx = (soilWriteIdx + 1) % 3;
    if (soilCount < 3) soilCount++;

    int medianSoilAdc = adcSoilNow;
    if (soilCount == 2) {
      medianSoilAdc = (soilRing[0] + soilRing[1]) / 2;
    } else if (soilCount == 3) {
      int a = soilRing[0], b = soilRing[1], c = soilRing[2];
      if ((a <= b && b <= c) || (c <= b && b <= a)) medianSoilAdc = b;
      else if ((b <= a && a <= c) || (c <= a && a <= b)) medianSoilAdc = a;
      else medianSoilAdc = c;
    }

    // Low-pass EMA filter (alpha = 0.25) agar lonjakan sesaat tidak mengacaukan persentase
    if (soilAdcEma < 0) soilAdcEma = medianSoilAdc;
    else soilAdcEma = (soilAdcEma * 3 + medianSoilAdc) / 4;
    rawSoilAdc = soilAdcEma;

    // Pemetaan otomatis berbasis kalibrasi Zero-Code NVS (mendukung dry>wet maupun dry<wet)
    int mappedSoil = 0;
    if (abs(soilAdcDry - soilAdcWet) >= 50) {
      mappedSoil = map(rawSoilAdc, soilAdcDry, soilAdcWet, 0, 100);
    } else {
      mappedSoil = POT_INVERTED
                     ? map(rawSoilAdc, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100)
                     : map(rawSoilAdc, SOIL_ADC_WET, SOIL_ADC_DRY, 0, 100);
    }
    soilMoisture = constrain(mappedSoil, 0, 100);
  }

  sampleSonarNonBlocking();
}

// Sensor lambat: DHT11 (GPIO 32) dibaca tiap 2000 ms sesuai spesifikasi fisik sensor
void readDhtSensor() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h) && t > -10.0f && t < 80.0f && h >= 0.0f && h <= 100.0f) {
    temperatureC = t;
    humidityAir  = h;
    dhtValid     = true;
    dhtFailCount = 0;
  } else {
    if (dhtFailCount < MAX_DHT_FAIL_STREAK) dhtFailCount++;
    if (dhtFailCount >= MAX_DHT_FAIL_STREAK) {
      dhtValid = false;
    }
  }
}

void applyPlantProfilePreset(const char* name) {
  if (strcasecmp(name, "SELADA") == 0) {
    strcpy(plantProfile, "SELADA");
    threshMinSoil     = 55;
    threshStopSoil    = 72;
    threshMaxTemp     = 29.0f;
    threshMinLight    = 45;
    threshMaxLightHrs = 14.0f;
  } else if (strcasecmp(name, "CABAI") == 0) {
    strcpy(plantProfile, "CABAI");
    threshMinSoil     = 30;
    threshStopSoil    = 45;
    threshMaxTemp     = 31.0f;
    threshMinLight    = 35;
    threshMaxLightHrs = 12.0f;
  } else if (strcasecmp(name, "SUKULEN") == 0) {
    strcpy(plantProfile, "SUKULEN");
    threshMinSoil     = 20;
    threshStopSoil    = 35;
    threshMaxTemp     = 34.0f;
    threshMinLight    = 30;
    threshMaxLightHrs = 10.0f;
  } else {
    strcpy(plantProfile, "CUSTOM");
  }
}

void loadThresholdsFromNvs() {
  prefs.begin("greenhouse", true);
  String savedProf = prefs.getString("profile", "CABAI");
  savedProf.toUpperCase();
  if (savedProf == "SELADA" || savedProf == "CABAI" || savedProf == "SUKULEN" || savedProf == "CUSTOM") {
    strncpy(plantProfile, savedProf.c_str(), sizeof(plantProfile) - 1);
    plantProfile[sizeof(plantProfile) - 1] = '\0';
  } else {
    strcpy(plantProfile, "CABAI");
  }
  threshMaxTemp     = prefs.getFloat("maxTemp", 31.0f);
  threshMinSoil     = prefs.getInt("minSoil", 30);
  threshStopSoil    = prefs.getInt("stopSoil", 45);
  threshMinLight    = prefs.getInt("minLight", 35);
  threshMaxLightHrs = prefs.getFloat("maxLightH", 12.0f);
  soilAdcDry        = prefs.getInt("adcDry", SOIL_ADC_DRY);
  soilAdcWet        = prefs.getInt("adcWet", SOIL_ADC_WET);
  int calVer        = prefs.getInt("soilCalVer", 1);
  tankFullMm        = prefs.getInt("tankFull", TANK_DIST_FULL_MM);
  tankEmptyMm       = prefs.getInt("tankEmpty", TANK_DIST_EMPTY_MM);
  roofClosedDeg     = constrain(prefs.getInt("roofClose", ROOF_CLOSED_DEG), 0, 180);
  roofOpenDeg       = constrain(prefs.getInt("roofOpen", ROOF_OPEN_DEG), 0, 180);
  roofCurrentDeg    = roofClosedDeg;
  roofTargetDeg     = roofClosedDeg;
  if (calVer < SOIL_CAL_VERSION || abs(soilAdcDry - soilAdcWet) < 50) {
    soilAdcDry = SOIL_ADC_DRY;
    soilAdcWet = SOIL_ADC_WET;
    prefs.end();
    prefs.begin("greenhouse", false);
    prefs.putInt("adcDry", soilAdcDry);
    prefs.putInt("adcWet", soilAdcWet);
    prefs.putInt("soilCalVer", SOIL_CAL_VERSION);
  }
  if (tankEmptyMm - tankFullMm < 20) {
    tankFullMm  = TANK_DIST_FULL_MM;
    tankEmptyMm = TANK_DIST_EMPTY_MM;
  }
  if (threshStopSoil < threshMinSoil + HYST_SOIL_PCT) {
    threshStopSoil = constrain(threshMinSoil + 15, threshMinSoil + HYST_SOIL_PCT, 98);
  }
  prefs.end();
}

void saveThresholdsToNvs() {
  // Flash Wear Protection: hanya tulis ke NVS jika nilai benar-benar berubah
  prefs.begin("greenhouse", false);
  if (prefs.getString("profile", "") != String(plantProfile)) {
    prefs.putString("profile", plantProfile);
  }
  if (fabsf(prefs.getFloat("maxTemp", -99.0f) - threshMaxTemp) > 0.05f) {
    prefs.putFloat("maxTemp", threshMaxTemp);
  }
  if (prefs.getInt("minSoil", -1) != threshMinSoil) {
    prefs.putInt("minSoil", threshMinSoil);
  }
  if (prefs.getInt("stopSoil", -1) != threshStopSoil) {
    prefs.putInt("stopSoil", threshStopSoil);
  }
  if (prefs.getInt("minLight", -1) != threshMinLight) {
    prefs.putInt("minLight", threshMinLight);
  }
  if (fabsf(prefs.getFloat("maxLightH", -1.0f) - threshMaxLightHrs) > 0.05f) {
    prefs.putFloat("maxLightH", threshMaxLightHrs);
  }
  if (prefs.getInt("adcDry", -1) != soilAdcDry) {
    prefs.putInt("adcDry", soilAdcDry);
  }
  if (prefs.getInt("adcWet", -1) != soilAdcWet) {
    prefs.putInt("adcWet", soilAdcWet);
  }
  if (prefs.getInt("tankFull", -1) != tankFullMm) {
    prefs.putInt("tankFull", tankFullMm);
  }
  if (prefs.getInt("tankEmpty", -1) != tankEmptyMm) {
    prefs.putInt("tankEmpty", tankEmptyMm);
  }
  if (prefs.getInt("roofClose", -1) != roofClosedDeg) {
    prefs.putInt("roofClose", roofClosedDeg);
  }
  if (prefs.getInt("roofOpen", -1) != roofOpenDeg) {
    prefs.putInt("roofOpen", roofOpenDeg);
  }
  prefs.end();
}

void applyTankCalibrationAction(const char* action) {
  if (strcasecmp(action, "full") == 0) {
    if (tankValid && rawTankMm >= 15 && (tankEmptyMm - rawTankMm) >= 20) {
      tankFullMm = rawTankMm;
    }
  } else if (strcasecmp(action, "empty") == 0) {
    if (tankValid && rawTankMm <= 2500 && (rawTankMm - tankFullMm) >= 20) {
      tankEmptyMm = rawTankMm;
    }
  } else if (strcasecmp(action, "reset") == 0) {
    tankFullMm  = TANK_DIST_FULL_MM;
    tankEmptyMm = TANK_DIST_EMPTY_MM;
  }
}

void applySoilCalibrationAction(const char* action) {
  if (strcasecmp(action, "dry") == 0) {
    if (rawSoilAdc >= 0 && rawSoilAdc <= 4095 && abs(rawSoilAdc - soilAdcWet) >= 50) {
      soilAdcDry = rawSoilAdc;
    }
  } else if (strcasecmp(action, "wet") == 0) {
    if (rawSoilAdc >= 0 && rawSoilAdc <= 4095 && abs(soilAdcDry - rawSoilAdc) >= 50) {
      soilAdcWet = rawSoilAdc;
    }
  } else if (strcasecmp(action, "reset") == 0) {
    soilAdcDry = SOIL_ADC_DRY;
    soilAdcWet = SOIL_ADC_WET;
  }
}

void applyRoofCalibrationAction(const char* action) {
  if (strcasecmp(action, "closed") == 0) {
    roofClosedDeg = constrain(roofTargetDeg, 0, 180);
    roofOpen = (roofTargetDeg != roofClosedDeg);
    fanState = roofOpen;
  } else if (strcasecmp(action, "open") == 0) {
    roofOpenDeg = constrain(roofTargetDeg, 0, 180);
    roofOpen = (roofTargetDeg != roofClosedDeg);
    fanState = roofOpen;
  } else if (strcasecmp(action, "reset") == 0) {
    roofClosedDeg = ROOF_CLOSED_DEG;
    roofOpenDeg   = ROOF_OPEN_DEG;
    roofOpen = (roofTargetDeg != roofClosedDeg);
    fanState = roofOpen;
  }
}

void updatePlantHealthAnalytics(unsigned long now) {
  // Akumulasi durasi pompa & jumlah penyiraman
  if (lastPumpTrackMs == 0) lastPumpTrackMs = now;
  unsigned long dt = now - lastPumpTrackMs;
  lastPumpTrackMs = now;
  if (pumpState && dt <= 10000UL) {
    pumpOnMsTotal += dt;
  }
  if (pumpState && !prevPumpForCount) {
    wateringCount++;
  }
  prevPumpForCount = pumpState;

  // Hitung Plant Health Score (0 - 100) berdasarkan 5 sensor + kondisi anomali
  int score = 100;
  if (soilMoisture < effectiveMinSoil) {
    int diff = effectiveMinSoil - soilMoisture;
    score -= min(40, diff * 2);
  } else if (soilMoisture > 90) {
    score -= 10;
  }

  if (dhtValid) {
    if (temperatureC >= threshMaxTemp + 2.0f) score -= 25;
    else if (temperatureC > threshMaxTemp) score -= 15;
    if (vpdKpa > 1.5f) score -= 10;
  }

  if (lightPercent < threshMinLight && !lightRestActive) {
    score -= 15;
  }

  if (tankValid) {
    if (tankLevel < THRESH_MIN_TANK) score -= 20;
    else if (tankLevel < 30) score -= 10;
  }

  if (irrFaultLatched || mlAnomalyActive) {
    score -= 20;
  }

  plantHealthScore = constrain(score, 0, 100);
  if (plantHealthScore >= 85) plantHealthGrade = "A";
  else if (plantHealthScore >= 70) plantHealthGrade = "B";
  else if (plantHealthScore >= 50) plantHealthGrade = "C";
  else plantHealthGrade = "D";

  if (irrFaultLatched) {
    plantHealthAdvice = "Cek selang air / probe tanah, lalu klik Reset Anomali";
  } else if (lowTankAlert) {
    plantHealthAdvice = "Segera isi ulang wadah air (<15%), pompa terkunci";
  } else if (mlAnomalyActive) {
    plantHealthAdvice = "Periksa kabel probe (terdeteksi lonjakan/drop mendadak)";
  } else if (drySoilLatched) {
    plantHealthAdvice = "Media tanam kering, penyiraman Pulse & Soak sedang aktif";
  } else if (dhtValid && vpdKpa > 1.5f) {
    plantHealthAdvice = "Penguapan tinggi (VPD), jaga kecukupan air & teduhkan pot";
  } else if (highTempLatched) {
    plantHealthAdvice = "Suhu udara tinggi, pindahkan pot ke area lebih sejuk";
  } else if (lowLightLatched) {
    plantHealthAdvice = "Cahaya kurang, Grow Light membantu fotosintesis";
  } else {
    plantHealthAdvice = "Kondisi tanaman & iklim mikro optimal";
  }
}

// Hitung VPD (Vapor Pressure Deficit, kPa) dari DHT11 menggunakan rumus Tetens
void updateAgronomyMetrics(unsigned long now) {
  if (dhtValid) {
    float svp = 0.6108f * expf((17.27f * temperatureC) / (temperatureC + 237.3f));
    float avp = svp * (humidityAir / 100.0f);
    vpdKpa = svp - avp;
    if (vpdKpa < 0.0f) vpdKpa = 0.0f;

    if (vpdKpa > 1.5f) {
      vpdZone = "HIGH_STRESS";
      vpdOffsetPct = 5;   // Penguapan tinggi -> naikkan ambang siram +5%
    } else if (vpdKpa < 0.4f) {
      vpdZone = "LOW_HUMID";
      vpdOffsetPct = -3;  // Udara sangat lembap -> tunda siram -3%
    } else {
      vpdZone = "IDEAL";
      vpdOffsetPct = 0;
    }
  } else {
    vpdKpa = 0.0f;
    vpdZone = "N/A";
    vpdOffsetPct = 0;
  }

  effectiveMinSoil  = constrain(threshMinSoil + vpdOffsetPct, 5, 95);
  effectiveStopSoil = constrain(threshStopSoil + vpdOffsetPct, effectiveMinSoil + HYST_SOIL_PCT, 98);

  // Pelacakan akumulasi jam terang harian (reset otomatis setiap 24 jam)
  if (lightDayStartMs == 0) {
    lightDayStartMs  = now;
    lastLightTrackMs = now;
  }
  if (now - lightDayStartMs >= 86400000UL) {
    lightDayStartMs = now;
    lightExposureMs = 0;
  }
  unsigned long dtMs = now - lastLightTrackMs;
  lastLightTrackMs = now;
  if (dtMs <= 10000UL && (lightPercent >= threshMinLight || growLightState)) {
    lightExposureMs += dtMs;
  }
  float lightHrs = lightExposureMs / 3600000.0f;
  lightRestActive = (lightHrs >= threshMaxLightHrs);
}

// Opsi 2 Edge ML: Online Linear Regression (Prediksi Waktu Kering) + Z-Score Deteksi Anomali
void updateEdgeMlModel(unsigned long now) {
  float currentSoil = (float)soilMoisture;
  float currentSec  = now / 1000.0f;

  // 1) Z-Score Anomaly Detection terhadap jendela sampel sebelumnya (sebelum memasukkan sampel baru)
  if (mlSampleCount >= 5) {
    float sum = 0.0f;
    for (uint8_t i = 0; i < mlSampleCount; i++) {
      sum += mlSoilRing[i];
    }
    float mean = sum / (float)mlSampleCount;
    float varSum = 0.0f;
    for (uint8_t i = 0; i < mlSampleCount; i++) {
      float d = mlSoilRing[i] - mean;
      varSum += d * d;
    }
    float stdDev = sqrtf(varSum / (float)mlSampleCount);
    float stdSafe = (stdDev < 2.0f) ? 2.0f : stdDev; // Floor 2% agar noise ADC kecil tidak memicu false alarm
    float delta = currentSoil - mean;
    mlSoilZScore = delta / stdSafe;

    if (fabsf(mlSoilZScore) >= 3.0f && fabsf(delta) >= 15.0f) {
      mlAnomalyActive = true;
      mlAnomalyHoldUntil = now + 15000UL;
      mlAnomalyReason = (delta < 0.0f)
                          ? "DROP MENDADAK (Cek probe tercabut/longgar)"
                          : "LONJAKAN MENDADAK (Cek kabel/korsleting probe)";
    } else if (mlAnomalyActive && now >= mlAnomalyHoldUntil) {
      mlAnomalyActive = false;
      mlAnomalyReason = "NORMAL";
    }
  } else {
    mlSoilZScore = 0.0f;
    mlAnomalyActive = false;
    mlAnomalyReason = "NORMAL";
  }

  // 2) Simpan ke sliding window ring buffer (20 sampel x 3 detik = jendela 60 detik)
  mlTimeSecRing[mlWriteIdx] = currentSec;
  mlSoilRing[mlWriteIdx]    = currentSoil;
  mlWriteIdx = (mlWriteIdx + 1) % ML_RING_SIZE;
  if (mlSampleCount < ML_RING_SIZE) mlSampleCount++;

  // 3) Online Linear Regression (Ordinary Least Squares) untuk laju pengeringan & prediksi waktu kering
  if (mlSampleCount < 5) {
    mlSoilSlopePerMin = 0.0f;
    mlTimeToDryMin    = -1.0f;
    mlTrendLabel      = "KALIBRASI";
    return;
  }

  float meanX = 0.0f, meanY = 0.0f;
  for (uint8_t i = 0; i < mlSampleCount; i++) {
    meanX += mlTimeSecRing[i];
    meanY += mlSoilRing[i];
  }
  meanX /= (float)mlSampleCount;
  meanY /= (float)mlSampleCount;

  float num = 0.0f, den = 0.0f;
  for (uint8_t i = 0; i < mlSampleCount; i++) {
    float dx = mlTimeSecRing[i] - meanX;
    float dy = mlSoilRing[i] - meanY;
    num += dx * dy;
    den += dx * dx;
  }

  float slopePerSec = (den > 0.0001f) ? (num / den) : 0.0f;
  mlSoilSlopePerMin = slopePerSec * 60.0f;

  if (soilMoisture <= effectiveMinSoil) {
    mlTimeToDryMin = 0.0f;
    mlTrendLabel   = "SUDAH_KERING";
  } else if (mlSoilSlopePerMin < -0.05f) {
    float etaMin = (currentSoil - (float)effectiveMinSoil) / (-mlSoilSlopePerMin);
    mlTimeToDryMin = constrain(etaMin, 0.1f, 999.0f);
    mlTrendLabel   = "MENGERING";
  } else if (mlSoilSlopePerMin > 0.15f) {
    mlTimeToDryMin = -1.0f;
    mlTrendLabel   = "MEMBASAH";
  } else {
    mlTimeToDryMin = -1.0f;
    mlTrendLabel   = "STABIL";
  }
}

void resetIrrigationFault() {
  irrFaultLatched = false;
  irrFaultReason  = "NORMAL";
  irrPhase        = IRR_IDLE;
  irrPulseCount   = 0;
  irrSoilGain     = 0;
}

const char* irrPhaseToStr() {
  switch (irrPhase) {
    case IRR_PULSING: return "PULSING";
    case IRR_SOAKING: return "SOAKING";
    case IRR_FAULT:   return "FAULT";
    default:          return "IDLE";
  }
}

int irrPhaseRemainSec(unsigned long now) {
  if (irrPhase == IRR_PULSING) {
    unsigned long el = now - irrPhaseStartMs;
    return (el >= PULSE_ON_MS) ? 0 : (int)((PULSE_ON_MS - el + 999UL) / 1000UL);
  }
  if (irrPhase == IRR_SOAKING) {
    unsigned long el = now - irrPhaseStartMs;
    return (el >= PULSE_SOAK_MS) ? 0 : (int)((PULSE_SOAK_MS - el + 999UL) / 1000UL);
  }
  return 0;
}

// Evaluasi logika + eksekusi GPIO instan; OLED ditandai dirty untuk update non-blocking
void evaluateSystemLogic() {
  unsigned long now = millis();
  updateAgronomyMetrics(now);

  // Jangan ubah status drySoilLatched selama sedang menyiram (1d) atau blanking pasca-relay
  bool allowSoilDecision = (irrPhase != IRR_PULSING) && ((long)(now - pumpBlankUntilMs) >= 0);
  if (allowSoilDecision) {
    if (soilMoisture < effectiveMinSoil) {
      soilWetStreak = 0;
      if (soilDryStreak < SOIL_CONFIRM_STREAK) soilDryStreak++;
      if (soilDryStreak >= SOIL_CONFIRM_STREAK) {
        drySoilLatched = true;
      }
    } else if (soilMoisture >= effectiveStopSoil) {
      soilDryStreak = 0;
      if (soilWetStreak < SOIL_CONFIRM_STREAK) soilWetStreak++;
      if (soilWetStreak >= SOIL_CONFIRM_STREAK) {
        drySoilLatched = false;
        if (irrFaultLatched) {
          resetIrrigationFault();
        }
      }
    } else {
      soilDryStreak = 0;
      soilWetStreak = 0;
    }
  }

  if (lightRestActive) {
    lowLightLatched = false;
  } else if (lightPercent < threshMinLight) {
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

  // Atap Servo SG90 (GPIO 23) buka sesuai sudut kalibrasi NVS saat suhu > maxTemp (selaras LED4 Biru)
  if (isAutoMode && roofAutoMode) {
    moveRoofServo(highTempLatched ? roofOpenDeg : roofClosedDeg);
  }

  if (!tankValid) {
    lowTankAlert = false;
  } else if (tankLevel < THRESH_MIN_TANK) {
    lowTankAlert = true;
  } else if (tankLevel >= THRESH_MIN_TANK + HYST_TANK_PCT) {
    lowTankAlert = false;
  }

  bool severeTemp = dhtValid && (temperatureC >= (threshMaxTemp + 2.0f));
  bool highVpdStress = dhtValid && (vpdKpa > 1.5f);

  // FR-02: Kendali Otomatis (AUTO) dengan Closed-Loop Pulse & Soak + Self-Diagnostic
  if (isAutoMode) {
    growLightState = lowLightLatched && !lightRestActive;
    fanState       = highTempLatched; // Indikator Suhu Tinggi (LED4 Biru)

    if (lowTankAlert) {
      pumpState = false;
      if (irrPhase == IRR_PULSING || irrPhase == IRR_SOAKING) {
        irrPhase = IRR_IDLE;
      }
    } else if (irrFaultLatched) {
      irrPhase  = IRR_FAULT;
      pumpState = false;
    } else if (drySoilLatched) {
      if (irrPhase == IRR_IDLE) {
        irrPhase            = IRR_PULSING;
        irrPhaseStartMs     = now;
        irrPulseCount       = 1;
        irrSessionStartSoil = soilMoisture;
        irrSoilGain         = 0;
      } else if (irrPhase == IRR_PULSING) {
        irrSoilGain = soilMoisture - irrSessionStartSoil;
        if (now - irrPhaseStartMs >= PULSE_ON_MS) {
          irrPhase        = IRR_SOAKING;
          irrPhaseStartMs = now;
        }
      } else if (irrPhase == IRR_SOAKING) {
        irrSoilGain = soilMoisture - irrSessionStartSoil;
        if (now - irrPhaseStartMs >= PULSE_SOAK_MS) {
          // Closed-Loop Verification: cek apakah tanah benar-benar naik setelah beberapa siklus
          if (irrPulseCount >= MAX_NO_GAIN_PULSES && irrSoilGain < MIN_SOIL_GAIN_PCT) {
            irrFaultLatched = true;
            irrFaultReason  = "Selang lepas / pompa buntu / probe tidak meresap";
            irrPhase        = IRR_FAULT;
          } else {
            // Jika air meresap baik, reset jendela acuan kenaikan untuk siklus berikutnya
            if (irrSoilGain >= MIN_SOIL_GAIN_PCT) {
              irrSessionStartSoil = soilMoisture;
              irrPulseCount       = 1;
            } else {
              irrPulseCount++;
            }
            irrPhase        = IRR_PULSING;
            irrPhaseStartMs = now;
          }
        }
      }
      pumpState = (irrPhase == IRR_PULSING);
    } else {
      irrPhase      = IRR_IDLE;
      irrPulseCount = 0;
      irrSoilGain   = 0;
      pumpState     = false;
    }

    buzzerState = irrFaultLatched || (drySoilLatched && lowTankAlert) || lowTankAlert || severeTemp || (highTempLatched && drySoilLatched);
  } else {
    // Mode MANUAL: hentikan state machine pulse otomatis
    if (irrPhase == IRR_PULSING || irrPhase == IRR_SOAKING) {
      irrPhase = IRR_IDLE;
    }
  }

  // FR-02 & FR-03: Proteksi pompa kering & fault lock WAJIB berlaku
  if (lowTankAlert || (isAutoMode && irrFaultLatched)) {
    pumpState = false;
  }

  // Rekam alasan pasti status pompa untuk debugging cepat
  if (lowTankAlert) {
    pumpReason = "OFF: proteksi air wadah < 15%";
  } else if (irrFaultLatched && isAutoMode) {
    pumpReason = "OFF: FAULT-LOCK (tanah tidak naik setelah 3 siklus siram)";
  } else if (!isAutoMode) {
    pumpReason = pumpState ? "ON: MODE MANUAL (tidak stop otomatis!)" : "OFF: MODE MANUAL";
  } else if (irrPhase == IRR_PULSING) {
    pumpReason = highVpdStress
                   ? "ON: PULSE SIRAM adaptif VPD tinggi (+5%)"
                   : "ON: PULSE SIRAM aktif (1 detik)";
  } else if (irrPhase == IRR_SOAKING) {
    pumpReason = "OFF: JEDA RESAP 5 detik (verifikasi closed-loop)";
  } else {
    pumpReason = "OFF: AUTO tanah sudah cukup lembap (>= stopSoil)";
  }

  // FR-04: Penentuan Status Kondisi Sistem (PRD v2.0 + Opsi 1 VPD + Opsi 2 Closed-Loop)
  if (irrFaultLatched) {
    alertLevel   = "CRITICAL";
    systemStatus = "ANOMALI IRIGASI - Cek Selang / Pompa / Probe";
  } else if (drySoilLatched && lowTankAlert) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Tanah Kering & Air Habis";
  } else if (lowTankAlert) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Air Wadah Habis (<15%)";
  } else if (severeTemp || (highTempLatched && drySoilLatched)) {
    alertLevel   = "CRITICAL";
    systemStatus = "KRITIS - Suhu Panas & Tanah Kering";
  } else if (irrPhase == IRR_SOAKING) {
    alertLevel   = "ACTIVE";
    systemStatus = "JEDA RESAP (PULSE & SOAK) - Verifikasi Tanah";
  } else if (drySoilLatched && highVpdStress) {
    alertLevel   = "ACTIVE";
    systemStatus = "MENYIRAM (ADAPTIF VPD) - Stres Transpirasi";
  } else if (drySoilLatched && lowLightLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "MENYIRAM & GROW LIGHT AKTIF";
  } else if (drySoilLatched) {
    alertLevel   = "ACTIVE";
    systemStatus = "MENYIRAM (PULSE) - Tanah Kering";
  } else if (highVpdStress) {
    alertLevel   = "ACTIVE";
    systemStatus = "STRES TRANSPIRASI - Ambang Siram +5%";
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
  updatePlantHealthAnalytics(now);
  oledDirty = true;
}

// ============================================================================
// 8. PENANGANAN 4 TOMBOL FISIK ONBOARD (DEBOUNCE CEPAT 25 ms)
// ============================================================================
bool isButtonPressedEdge(DebouncedButton& btn, unsigned long now) {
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

void handlePhysicalButtons(unsigned long now) {
  bool changed = false;

  if (isButtonPressedEdge(btnMode, now)) {
    isAutoMode = !isAutoMode;
    if (isAutoMode) roofAutoMode = true;
    if (irrFaultLatched) resetIrrigationFault();
    Serial.printf("[BTN1-33] Mode -> %s\n", isAutoMode ? "AUTO" : "MANUAL");
    changed = true;
  }

  if (isButtonPressedEdge(btnGrow, now)) {
    isAutoMode = false;
    growLightState = !growLightState;
    Serial.printf("[BTN2-25] Grow Light manual -> %s\n", growLightState ? "ON" : "OFF");
    changed = true;
  }

  if (isButtonPressedEdge(btnPump, now)) {
    isAutoMode = false;
    pumpState = !pumpState;
    Serial.printf("[BTN3-14] Pompa Relay manual -> %s\n", pumpState ? "ON" : "OFF");
    changed = true;
  }

  if (isButtonPressedEdge(btnTemp, now)) {
    isAutoMode = false;
    roofAutoMode = false;
    fanState = !fanState;
    moveRoofServo(fanState ? roofOpenDeg : roofClosedDeg);
    Serial.printf("[BTN4-12] Servo Atap & LED4 manual -> %s (%d deg)\n",
                  fanState ? "BUKA" : "TUTUP", roofTargetDeg);
    changed = true;
  }

  if (changed) {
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

// Kirim JSON langsung dari stack buffer statis (0 alokasi heap, < 5 ms)
void sendStatusJson() {
  char tempStr[12];
  char humStr[12];
  char tankStr[8];
  char vpdStr[12];

  if (dhtValid) {
    snprintf(tempStr, sizeof(tempStr), "%.1f", temperatureC);
    snprintf(humStr, sizeof(humStr), "%.1f", humidityAir);
    snprintf(vpdStr, sizeof(vpdStr), "%.2f", vpdKpa);
  } else {
    strcpy(tempStr, "null");
    strcpy(humStr, "null");
    strcpy(vpdStr, "null");
  }

  if (tankValid) {
    snprintf(tankStr, sizeof(tankStr), "%d", tankLevel);
  } else {
    strcpy(tankStr, "null");
  }

  float lightHours = lightExposureMs / 3600000.0f;
  char ttdStr[12];
  if (mlTimeToDryMin >= 0.0f) snprintf(ttdStr, sizeof(ttdStr), "%.1f", mlTimeToDryMin);
  else strcpy(ttdStr, "null");

  unsigned long pumpSecTotal = pumpOnMsTotal / 1000UL;
  int waterEstMl = (int)(pumpSecTotal * 18UL); // Estimasi debit pompa celup mini 5V (~18 mL/detik)
  int estCyclesLeft = tankValid ? max(0, (tankLevel - THRESH_MIN_TANK) / 5) : -1;

  bool inCloudBackoff = (cloudBackoffUntilMs > millis());

  char jsonBuf[2304];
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
      "\"rawSoil\":%d,"
      "\"rawTankMm\":%d"
    "},"
    "\"actuators\":{"
      "\"pump\":%s,"
      "\"fan\":%s,"
      "\"growLight\":%s,"
      "\"buzzer\":%s,\"roofOpen\":%s,\"roofAuto\":%s,\"roofDeg\":%d,\"roofClosedDeg\":%d,\"roofOpenDeg\":%d"
    "},"
    "\"thresholds\":{"
      "\"maxTemp\":%.1f,"
      "\"minSoil\":%d,"
      "\"stopSoil\":%d,"
      "\"minLight\":%d,"
      "\"maxLightHours\":%.1f"
    "},"
    "\"agronomy\":{"
      "\"profile\":\"%s\","
      "\"vpd\":%s,"
      "\"vpdZone\":\"%s\","
      "\"vpdOffset\":%d,"
      "\"effectiveMinSoil\":%d,"
      "\"effectiveStopSoil\":%d,"
      "\"lightHours\":%.2f,"
      "\"maxLightHours\":%.1f,"
      "\"lightRestActive\":%s"
    "},"
    "\"ml\":{"
      "\"samples\":%u,"
      "\"slopePerMin\":%.2f,"
      "\"timeToDryMin\":%s,"
      "\"trend\":\"%s\","
      "\"zScore\":%.2f,"
      "\"anomaly\":%s,"
      "\"anomalyReason\":\"%s\""
    "},"
    "\"irrigation\":{"
      "\"phase\":\"%s\","
      "\"pulseCount\":%u,"
      "\"maxPulses\":%d,"
      "\"phaseRemainSec\":%d,"
      "\"soilGain\":%d,"
      "\"fault\":%s,"
      "\"faultReason\":\"%s\""
    "},"
    "\"analytics\":{"
      "\"healthScore\":%d,"
      "\"healthGrade\":\"%s\","
      "\"advice\":\"%s\","
      "\"wateringCount\":%u,"
      "\"pumpSecTotal\":%lu,"
      "\"waterEstMl\":%d,"
      "\"estCyclesLeft\":%d,"
      "\"soilAdcDry\":%d,"
      "\"soilAdcWet\":%d,"
      "\"tankFullMm\":%d,"
      "\"tankEmptyMm\":%d"
    "},"
    "\"edge\":{"
      "\"mdns\":\"greenhouse.local\","
      "\"mdnsActive\":%s,"
      "\"apClients\":%u,"
      "\"cloudBackoff\":%s,"
      "\"offlineReady\":true"
    "}}",
    cachedActiveIp,
    cachedApIp,
    AP_SSID,
    oledConnected ? "true" : "false",
    cachedRssi,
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
    rawTankMm,
    pumpState ? "true" : "false",
    fanState ? "true" : "false",
    growLightState ? "true" : "false",
    buzzerState ? "true" : "false",
    roofOpen ? "true" : "false",
    roofAutoMode ? "true" : "false",
    roofTargetDeg,
    roofClosedDeg,
    roofOpenDeg,
    threshMaxTemp,
    threshMinSoil,
    threshStopSoil,
    threshMinLight,
    threshMaxLightHrs,
    plantProfile,
    vpdStr,
    vpdZone,
    vpdOffsetPct,
    effectiveMinSoil,
    effectiveStopSoil,
    lightHours,
    threshMaxLightHrs,
    lightRestActive ? "true" : "false",
    (unsigned int)mlSampleCount,
    mlSoilSlopePerMin,
    ttdStr,
    mlTrendLabel,
    mlSoilZScore,
    mlAnomalyActive ? "true" : "false",
    mlAnomalyReason,
    irrPhaseToStr(),
    (unsigned int)irrPulseCount,
    MAX_NO_GAIN_PULSES,
    irrPhaseRemainSec(millis()),
    irrSoilGain,
    irrFaultLatched ? "true" : "false",
    irrFaultReason,
    plantHealthScore,
    plantHealthGrade,
    plantHealthAdvice,
    (unsigned int)wateringCount,
    pumpSecTotal,
    waterEstMl,
    estCyclesLeft,
    soilAdcDry,
    soilAdcWet,
    tankFullMm,
    tankEmptyMm,
    mdnsActive ? "true" : "false",
    (unsigned int)cachedApClients,
    inCloudBackoff ? "true" : "false"
  );

  sendCorsHeaders();
  server.send(200, "application/json", jsonBuf);
}

// ============================================================================
// 9B. CLOUD SYNC HYBRID (POST KE VERCEL /api/ingest & TERIMA KONTROL JARAK JAUH)
// ============================================================================
bool extractJsonObjectField(const String& obj, const char* key, String& outVal) {
  String searchKey = String("\"") + key + "\"";
  int idx = obj.indexOf(searchKey);
  if (idx < 0) return false;
  int colonIdx = obj.indexOf(':', idx + searchKey.length());
  if (colonIdx < 0) return false;
  int start = colonIdx + 1;
  while (start < (int)obj.length() && (obj[start] == ' ' || obj[start] == '\t')) start++;
  if (start >= (int)obj.length()) return false;
  if (obj[start] == '"') {
    int endQ = obj.indexOf('"', start + 1);
    if (endQ > start) {
      outVal = obj.substring(start + 1, endQ);
      return true;
    }
  } else {
    int endIdx = start;
    while (endIdx < (int)obj.length() && obj[endIdx] != ',' && obj[endIdx] != '}' && obj[endIdx] != ' ') endIdx++;
    outVal = obj.substring(start, endIdx);
    outVal.trim();
    return true;
  }
  return false;
}

bool extractSubObject(const String& body, const char* key, String& outSub) {
  String searchKey = String("\"") + key + "\"";
  int idx = body.indexOf(searchKey);
  if (idx < 0) return false;
  int colonIdx = body.indexOf(':', idx + searchKey.length());
  if (colonIdx < 0) return false;
  int braceStart = body.indexOf('{', colonIdx);
  int nullCheck = body.indexOf("null", colonIdx);
  if (braceStart < 0 || (nullCheck >= 0 && nullCheck < braceStart)) return false;
  int braceEnd = body.indexOf('}', braceStart);
  if (braceEnd <= braceStart) return false;
  outSub = body.substring(braceStart, braceEnd + 1);
  return true;
}

void syncToCloudIfEnabled() {
  unsigned long now = millis();
  if (!cachedStaConnected || strlen(CLOUD_BASE_URL) == 0) return;
  if (cloudBackoffUntilMs > now) return; // Edge-Resilient backoff: jangan blokir lokal bila internet putus

  char tempStr[12], humStr[12], tankStr[8], vpdStr[12];
  if (dhtValid) {
    snprintf(tempStr, sizeof(tempStr), "%.1f", temperatureC);
    snprintf(humStr, sizeof(humStr), "%.1f", humidityAir);
    snprintf(vpdStr, sizeof(vpdStr), "%.2f", vpdKpa);
  } else {
    strcpy(tempStr, "null");
    strcpy(humStr, "null");
    strcpy(vpdStr, "null");
  }
  if (tankValid) snprintf(tankStr, sizeof(tankStr), "%d", tankLevel);
  else strcpy(tankStr, "null");

  float lightHours = lightExposureMs / 3600000.0f;
  char ttdStr[12];
  if (mlTimeToDryMin >= 0.0f) snprintf(ttdStr, sizeof(ttdStr), "%.1f", mlTimeToDryMin);
  else strcpy(ttdStr, "null");

  unsigned long pumpSecTotal = pumpOnMsTotal / 1000UL;
  int waterEstMl = (int)(pumpSecTotal * 18UL);
  int estCyclesLeft = tankValid ? max(0, (tankLevel - THRESH_MIN_TANK) / 5) : -1;

  char payload[2304];
  snprintf(
    payload, sizeof(payload),
    "{\"ip\":\"%s\",\"apIp\":\"%s\",\"apSsid\":\"%s\",\"oledActive\":%s,"
    "\"rssi\":%d,\"uptimeSeconds\":%lu,\"freeHeap\":%u,"
    "\"mode\":\"%s\",\"alertLevel\":\"%s\",\"systemStatus\":\"%s\","
    "\"dhtValid\":%s,\"tankValid\":%s,\"soilPin\":%d,"
    "\"ackControlSeq\":%lu,\"ackThresholdSeq\":%lu,"
    "\"sensors\":{\"temperature\":%s,\"humidity\":%s,\"light\":%d,\"soil\":%d,"
      "\"tankLevel\":%s,\"lowTankAlert\":%s,\"rawLdr\":%d,\"rawSoil\":%d,\"rawTankMm\":%d},"
    "\"actuators\":{\"pump\":%s,\"fan\":%s,\"growLight\":%s,\"buzzer\":%s,\"roofOpen\":%s,\"roofAuto\":%s,\"roofDeg\":%d,\"roofClosedDeg\":%d,\"roofOpenDeg\":%d},"
    "\"thresholds\":{\"maxTemp\":%.1f,\"minSoil\":%d,\"stopSoil\":%d,\"minLight\":%d,\"maxLightHours\":%.1f},"
    "\"agronomy\":{\"profile\":\"%s\",\"vpd\":%s,\"vpdZone\":\"%s\",\"vpdOffset\":%d,"
      "\"effectiveMinSoil\":%d,\"effectiveStopSoil\":%d,\"lightHours\":%.2f,\"maxLightHours\":%.1f,\"lightRestActive\":%s},"
    "\"ml\":{\"samples\":%u,\"slopePerMin\":%.2f,\"timeToDryMin\":%s,\"trend\":\"%s\","
      "\"zScore\":%.2f,\"anomaly\":%s,\"anomalyReason\":\"%s\"},"
    "\"irrigation\":{\"phase\":\"%s\",\"pulseCount\":%u,\"maxPulses\":%d,\"phaseRemainSec\":%d,"
      "\"soilGain\":%d,\"fault\":%s,\"faultReason\":\"%s\"},"
    "\"analytics\":{\"healthScore\":%d,\"healthGrade\":\"%s\",\"advice\":\"%s\","
      "\"wateringCount\":%u,\"pumpSecTotal\":%lu,\"waterEstMl\":%d,\"estCyclesLeft\":%d,"
      "\"soilAdcDry\":%d,\"soilAdcWet\":%d,\"tankFullMm\":%d,\"tankEmptyMm\":%d},"
    "\"edge\":{\"mdns\":\"greenhouse.local\",\"mdnsActive\":%s,\"apClients\":%u,\"cloudBackoff\":false,\"offlineReady\":true}}",
    cachedActiveIp, cachedApIp, AP_SSID, oledConnected ? "true" : "false",
    cachedRssi, millis() / 1000UL, (unsigned int)ESP.getFreeHeap(),
    isAutoMode ? "AUTO" : "MANUAL", alertLevel, systemStatus,
    dhtValid ? "true" : "false", tankValid ? "true" : "false", PIN_POT_SOIL,
    lastAckControlSeq, lastAckThreshSeq,
    tempStr, humStr, lightPercent, soilMoisture, tankStr,
    lowTankAlert ? "true" : "false", rawLdrAdc, rawSoilAdc, rawTankMm,
    pumpState ? "true" : "false", fanState ? "true" : "false",
    growLightState ? "true" : "false", buzzerState ? "true" : "false",
    roofOpen ? "true" : "false", roofAutoMode ? "true" : "false", roofTargetDeg,
    roofClosedDeg, roofOpenDeg,
    threshMaxTemp, threshMinSoil, threshStopSoil, threshMinLight, threshMaxLightHrs,
    plantProfile, vpdStr, vpdZone, vpdOffsetPct,
    effectiveMinSoil, effectiveStopSoil, lightHours, threshMaxLightHrs,
    lightRestActive ? "true" : "false",
    (unsigned int)mlSampleCount, mlSoilSlopePerMin, ttdStr, mlTrendLabel,
    mlSoilZScore, mlAnomalyActive ? "true" : "false", mlAnomalyReason,
    irrPhaseToStr(), (unsigned int)irrPulseCount, MAX_NO_GAIN_PULSES,
    irrPhaseRemainSec(millis()), irrSoilGain,
    irrFaultLatched ? "true" : "false", irrFaultReason,
    plantHealthScore, plantHealthGrade, plantHealthAdvice,
    (unsigned int)wateringCount, pumpSecTotal, waterEstMl, estCyclesLeft,
    soilAdcDry, soilAdcWet, tankFullMm, tankEmptyMm,
    mdnsActive ? "true" : "false", (unsigned int)cachedApClients
  );

  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(2);

  HTTPClient http;
  String url = String(CLOUD_BASE_URL) + "/api/ingest";
  if (!http.begin(client, url)) return;
  http.setConnectTimeout(1500);
  http.setTimeout(1500);
  http.addHeader("Content-Type", "application/json");
  if (strlen(CLOUD_API_KEY) > 0) {
    http.addHeader("X-Device-Key", CLOUD_API_KEY);
  }

  int code = http.POST((uint8_t*)payload, strlen(payload));
  if (code == 200) {
    cloudFailStreak = 0;
    cloudBackoffUntilMs = 0;
    String resp = http.getString();
    String sub, val;
    bool needEval = false;

    if (extractSubObject(resp, "pendingControl", sub)) {
      unsigned long seq = 0;
      if (extractJsonObjectField(sub, "seq", val)) seq = strtoul(val.c_str(), nullptr, 10);
      if (seq > lastAckControlSeq) {
        lastAckControlSeq = seq;
        if (extractJsonObjectField(sub, "mode", val)) {
          isAutoMode = val.equalsIgnoreCase("AUTO");
          if (isAutoMode) roofAutoMode = true;
          if (irrFaultLatched) resetIrrigationFault();
        }
        if (extractJsonObjectField(sub, "resetFault", val) && parseBoolStr(val)) {
          resetIrrigationFault();
        }
        if (extractJsonObjectField(sub, "pump", val)) { isAutoMode = false; pumpState = parseBoolStr(val); }
        if (extractJsonObjectField(sub, "fan", val)) {
          isAutoMode = false;
          roofAutoMode = false;
          fanState = parseBoolStr(val);
          moveRoofServo(fanState ? roofOpenDeg : roofClosedDeg);
        }
        if (extractJsonObjectField(sub, "growLight", val)) { isAutoMode = false; growLightState = parseBoolStr(val); }
        if (extractJsonObjectField(sub, "buzzer", val)) { isAutoMode = false; buzzerState = parseBoolStr(val); }
        if (extractJsonObjectField(sub, "roofMode", val)) roofAutoMode = val.equalsIgnoreCase("AUTO");
        if (extractJsonObjectField(sub, "roofOpen", val)) {
          isAutoMode = false;
          roofAutoMode = false;
          bool openRoof = parseBoolStr(val);
          fanState = openRoof;
          moveRoofServo(openRoof ? roofOpenDeg : roofClosedDeg);
        }
        if (extractJsonObjectField(sub, "roofDeg", val)) {
          isAutoMode = false;
          roofAutoMode = false;
          moveRoofServo(val.toInt(), false);
          fanState = roofOpen;
        }
        needEval = true;
      }
    }

    if (extractSubObject(resp, "pendingThreshold", sub)) {
      unsigned long seq = 0;
      if (extractJsonObjectField(sub, "seq", val)) seq = strtoul(val.c_str(), nullptr, 10);
      if (seq > lastAckThreshSeq) {
        lastAckThreshSeq = seq;
        if (extractJsonObjectField(sub, "calibSoil", val)) {
          applySoilCalibrationAction(val.c_str());
        }
        if (extractJsonObjectField(sub, "calibTank", val)) {
          applyTankCalibrationAction(val.c_str());
        }
        if (extractJsonObjectField(sub, "calibRoof", val)) {
          applyRoofCalibrationAction(val.c_str());
        }
        bool hasPreset = false;
        if (extractJsonObjectField(sub, "profile", val)) {
          val.toUpperCase();
          if (val == "SELADA" || val == "CABAI" || val == "SUKULEN") {
            applyPlantProfilePreset(val.c_str());
            hasPreset = true;
          } else if (val == "CUSTOM") {
            strcpy(plantProfile, "CUSTOM");
          }
        }
        if (!hasPreset) {
          if (extractJsonObjectField(sub, "maxTemp", val)) {
            float p = val.toFloat();
            if (p >= 15.0f && p <= 50.0f) threshMaxTemp = p;
          }
          if (extractJsonObjectField(sub, "minSoil", val)) {
            int p = val.toInt();
            if (p >= 5 && p <= 95) threshMinSoil = p;
          }
          if (extractJsonObjectField(sub, "stopSoil", val)) {
            int p = val.toInt();
            if (p >= 10 && p <= 98) threshStopSoil = p;
          } else {
            threshStopSoil = constrain(threshMinSoil + 15, threshMinSoil + HYST_SOIL_PCT, 98);
          }
          if (extractJsonObjectField(sub, "minLight", val)) {
            int p = val.toInt();
            if (p >= 5 && p <= 95) threshMinLight = p;
          }
          if (extractJsonObjectField(sub, "maxLightHours", val)) {
            float p = val.toFloat();
            if (p >= 4.0f && p <= 20.0f) threshMaxLightHrs = p;
          }
        }
        if (threshStopSoil < threshMinSoil + HYST_SOIL_PCT) {
          threshStopSoil = constrain(threshMinSoil + HYST_SOIL_PCT, 10, 98);
        }
        saveThresholdsToNvs();
        needEval = true;
      }
    }

    if (needEval) evaluateSystemLogic();
  } else {
    if (cloudFailStreak < CLOUD_FAIL_MAX_STREAK) cloudFailStreak++;
    if (cloudFailStreak >= CLOUD_FAIL_MAX_STREAK) {
      cloudBackoffUntilMs = millis() + CLOUD_BACKOFF_MS;
      Serial.println(F("[EDGE] Cloud tidak terjangkau 3x -> backoff 30d (mode lokal tetap 100% aktif)."));
    }
  }
  http.end();
}

// ============================================================================
// 10. HANDLER WEB DASHBOARD GZIP PROGMEM (LOAD ~6.8x LEBIH CEPAT)
// ============================================================================
void handleOptions() {
  sendCorsHeaders();
  server.send(204);
}

void handleRoot() {
  sendCorsHeaders();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", (const char*)DASHBOARD_HTML_GZ, DASHBOARD_HTML_GZ_LEN);
}

void handleStyleCss() {
  sendCorsHeaders();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/css; charset=utf-8", (const char*)DASHBOARD_CSS_GZ, DASHBOARD_CSS_GZ_LEN);
}

void handleAppJs() {
  sendCorsHeaders();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/javascript; charset=utf-8", (const char*)DASHBOARD_JS_GZ, DASHBOARD_JS_GZ_LEN);
}

void handleApiStatus() {
  sendStatusJson();
}

// Endpoint diagnostik langsung: buka http://<IP_ESP32>/api/debug di browser
void handleApiDebug() {
  char tankBuf[8];
  if (tankValid) snprintf(tankBuf, sizeof(tankBuf), "%d%%", tankLevel);
  else strcpy(tankBuf, "N/A");

  char dbg[768];
  snprintf(
    dbg, sizeof(dbg),
    "=== LIVE DEBUG POMPA, VPD & SENSOR ESP32 ===\n"
    "Mode            : %s | Profil: %s\n"
    "Soil Moisture   : %d%% (Raw ADC GPIO %d = %d)\n"
    "VPD (Tetens)    : %.2f kPa (%s | Offset %+d%%)\n"
    "Threshold NVS   : minSoil=%d%% stop=%d%% | Efektif: <%d%% -> >=%d%%\n"
    "Fase Cahaya     : %.2f / %.1f jam (Rest=%s)\n"
    "drySoilLatched  : %s\n"
    "Tank Level      : %s (%d mm | Full=%d mm Empty=%d mm | lowTankAlert=%s)\n"
    "pumpState       : %s | Reason: %s\n"
    "Pin Fisik       : RELAY(G%d)=%d (ACTIVE_LOW=%d) | LED3(G%d)=%d\n"
    "Tombol Fisik    : BTN1(33)=%d BTN2(25)=%d BTN3(14)=%d BTN4(12)=%d (ACTIVE_LOW=%d)\n"
    "Kalibrasi Probe : DRY=%d WET=%d INVERTED=%d\n"
    "Free Heap       : %u B | Uptime: %lu s\n",
    isAutoMode ? "AUTO" : "MANUAL", plantProfile,
    soilMoisture, PIN_POT_SOIL, rawSoilAdc,
    vpdKpa, vpdZone, vpdOffsetPct,
    threshMinSoil, threshStopSoil, effectiveMinSoil, effectiveStopSoil,
    lightExposureMs / 3600000.0f, threshMaxLightHrs, lightRestActive ? "YA" : "TIDAK",
    drySoilLatched ? "TRUE (KERING)" : "FALSE (LEMBAP)",
    tankBuf,
    rawTankMm, tankFullMm, tankEmptyMm,
    lowTankAlert ? "TRUE" : "FALSE",
    pumpState ? "ON" : "OFF",
    pumpReason,
    PIN_RELAY, digitalRead(PIN_RELAY), RELAY_ACTIVE_LOW ? 1 : 0,
    PIN_LED3_GREEN, digitalRead(PIN_LED3_GREEN),
    digitalRead(PIN_BTN1_MODE), digitalRead(PIN_BTN2_GROW),
    digitalRead(PIN_BTN3_PUMP), digitalRead(PIN_BTN4_TEMP),
    BUTTON_ACTIVE_LOW ? 1 : 0,
    SOIL_ADC_DRY, SOIL_ADC_WET, POT_INVERTED ? 1 : 0,
    (unsigned int)ESP.getFreeHeap(),
    millis() / 1000UL
  );
  sendCorsHeaders();
  server.send(200, "text/plain; charset=utf-8", dbg);
}

void handleApiControl() {
  String val;

  if (extractParamValue("mode", val)) {
    isAutoMode = val.equalsIgnoreCase("AUTO");
    if (isAutoMode) roofAutoMode = true;
    if (irrFaultLatched) resetIrrigationFault();
  }
  if (extractParamValue("resetFault", val) && parseBoolStr(val)) {
    resetIrrigationFault();
  }
  if (extractParamValue("pump", val)) {
    isAutoMode = false;
    pumpState = parseBoolStr(val);
  }
  if (extractParamValue("fan", val)) {
    isAutoMode = false;
    roofAutoMode = false;
    fanState = parseBoolStr(val);
    moveRoofServo(fanState ? roofOpenDeg : roofClosedDeg);
  }
  if (extractParamValue("growLight", val)) {
    isAutoMode = false;
    growLightState = parseBoolStr(val);
  }
  if (extractParamValue("buzzer", val)) {
    isAutoMode = false;
    buzzerState = parseBoolStr(val);
  }
  if (extractParamValue("roofMode", val)) roofAutoMode = val.equalsIgnoreCase("AUTO");
  if (extractParamValue("roofOpen", val)) {
    isAutoMode = false;
    roofAutoMode = false;
    bool openRoof = parseBoolStr(val);
    fanState = openRoof;
    moveRoofServo(openRoof ? roofOpenDeg : roofClosedDeg);
  }
  if (extractParamValue("roofDeg", val)) {
    isAutoMode = false;
    roofAutoMode = false;
    moveRoofServo(val.toInt(), false);
    fanState = roofOpen;
  }

  // Respond-First: aktifkan GPIO & kirim JSON instan (<5 ms), OLED menyusul di loop()
  evaluateSystemLogic();
  sendStatusJson();
}

void handleApiThreshold() {
  String val;
  bool appliedPreset = false;
  bool didCalib = false;

  if (extractParamValue("calibSoil", val)) {
    applySoilCalibrationAction(val.c_str());
    didCalib = true;
  }
  if (extractParamValue("calibTank", val)) {
    applyTankCalibrationAction(val.c_str());
    didCalib = true;
  }
  if (extractParamValue("calibRoof", val)) {
    applyRoofCalibrationAction(val.c_str());
    didCalib = true;
  }

  if (extractParamValue("profile", val)) {
    val.toUpperCase();
    if (val == "SELADA" || val == "CABAI" || val == "SUKULEN") {
      applyPlantProfilePreset(val.c_str());
      appliedPreset = true;
    } else if (val == "CUSTOM") {
      strcpy(plantProfile, "CUSTOM");
    }
  }

  if (!appliedPreset && !didCalib) {
    bool manualEdit = false;
    if (extractParamValue("maxTemp", val)) {
      float parsed = val.toFloat();
      if (parsed >= 15.0f && parsed <= 50.0f) { threshMaxTemp = parsed; manualEdit = true; }
    }
    if (extractParamValue("minSoil", val)) {
      int parsed = val.toInt();
      if (parsed >= 5 && parsed <= 95) { threshMinSoil = parsed; manualEdit = true; }
    }
    if (extractParamValue("stopSoil", val)) {
      int parsed = val.toInt();
      if (parsed >= 10 && parsed <= 98) { threshStopSoil = parsed; manualEdit = true; }
    } else if (manualEdit) {
      threshStopSoil = constrain(threshMinSoil + 15, threshMinSoil + HYST_SOIL_PCT, 98);
    }
    if (extractParamValue("minLight", val)) {
      int parsed = val.toInt();
      if (parsed >= 5 && parsed <= 95) { threshMinLight = parsed; manualEdit = true; }
    }
    if (extractParamValue("maxLightHours", val)) {
      float parsed = val.toFloat();
      if (parsed >= 4.0f && parsed <= 20.0f) { threshMaxLightHrs = parsed; manualEdit = true; }
    }
    if (manualEdit) {
      strcpy(plantProfile, "CUSTOM");
    }
  }

  if (threshStopSoil < threshMinSoil + HYST_SOIL_PCT) {
    threshStopSoil = constrain(threshMinSoil + HYST_SOIL_PCT, 10, 98);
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

void onWiFiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    lastWifiDisconnectReason = info.wifi_sta_disconnected.reason;
    wifiDisconnectPending = true;
  }
}

void startCleanAccessPoint(int channel) {
  IPAddress apIp(192, 168, 4, 1);
  IPAddress apMask(255, 255, 255, 0);
  WiFi.softAPConfig(apIp, apIp, apMask);

  if (WiFi.softAP(AP_SSID, AP_PASSWORD, channel, 0, AP_MAX_CLIENTS)) {
    currentApChannel = channel;
    // Captive portal DNS: bantu HP/Laptop langsung membuka 192.168.4.1 tanpa error "No Internet"
    if (apCaptivePortalActive) dnsServer.stop();
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(53, "*", apIp);
    apCaptivePortalActive = true;
    Serial.printf("[OK] Access Point Aktif: %s | Pass: %s | IP: 192.168.4.1 | Ch: %d\n",
                  AP_SSID, AP_PASSWORD, channel);
  } else {
    Serial.println(F("[ERR] Gagal mengaktifkan Access Point ESP32!"));
  }
}

void connectToWiFi() {
  static bool wifiEventsRegistered = false;
  Serial.println();
  if (!wifiEventsRegistered) {
    WiFi.onEvent(onWiFiEventHandler);
    wifiEventsRegistered = true;
  }

  // Jangan hapus kalibrasi RF di flash; matikan persist tulis SSID berulang
  WiFi.persistent(false);

  if (WIFI_AP_ONLY_MODE || isPlaceholderWifiConfig()) {
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_17dBm);
    startCleanAccessPoint(AP_CHANNEL);
    refreshWifiMetaCache();
    Serial.println(F("[OK] Mode AP Murni aktif (instan < 1d). Buka http://192.168.4.1/"));
    return;
  }

  // Nyalakan AP + STA langsung sejak detik ke-0 agar AP langsung bisa diakses tanpa nunggu scan STA
  // Matikan autoReconnect driver agar tidak melakukan scan 13-channel terus-menerus yang memutus AP
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_17dBm);
  WiFi.setAutoReconnect(false);
  startCleanAccessPoint(AP_CHANNEL);

  Serial.print(F("Menghubungkan ke Hotspot 2.4GHz: "));
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  bool blinkPhase = false;
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt) < WIFI_BOOT_WAIT_MS) {
    if (apCaptivePortalActive) dnsServer.processNextRequest();
    server.handleClient();
    blinkPhase = !blinkPhase;
    writeLed(PIN_LED4_BLUE, blinkPhase);
    delay(150);
    Serial.print('.');
  }

  writeLed(PIN_LED4_BLUE, false);
  lastHwTemp = -1;
  refreshWifiMetaCache();

  if (cachedStaConnected) {
    int staCh = WiFi.channel();
    if (staCh >= 1 && staCh <= 13 && staCh != currentApChannel) {
      // Samakan channel AP dengan Hotspot agar 0 bentrok radio
      startCleanAccessPoint(staCh);
    }
    Serial.println(F("\n[OK] Hotspot Terhubung!"));
    Serial.printf("[OK] IP Hotspot : http://%s/ (Ch %d | RSSI %d dBm)\n",
                  cachedActiveIp, WiFi.channel(), cachedRssi);
    Serial.println(F("[OK] IP AP      : http://192.168.4.1/"));
    for (int i = 0; i < 2; i++) {
      writeLed(PIN_LED3_GREEN, true);  delay(80);
      writeLed(PIN_LED3_GREEN, false); delay(80);
    }
    lastHwPump = -1;
  } else {
    // Tetap biarkan STA mencoba di background secara berkala bila tidak ada klien AP,
    // sehingga jika Hotspot HP baru dinyalakan belakangan ESP32 tetap otomatis terhubung!
    Serial.println(F("\n[INFO] Hotspot belum terhubung saat boot (cek 2.4GHz). AP 192.168.4.1 siap & STA retry background aktif."));
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.printf("\n=== SMART GREENHOUSE ESP32 V4 | Reset Reason: %d ===\n", (int)esp_reset_reason());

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
  pinMode(PIN_ROOF_SERVO, OUTPUT);
  digitalWrite(PIN_ROOF_SERVO, LOW);

  uint8_t btnModeType = BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT;

  pinMode(PIN_BTN1_MODE, btnModeType);
  pinMode(PIN_BTN2_GROW, btnModeType);
  pinMode(PIN_BTN3_PUMP, btnModeType);
  pinMode(PIN_BTN4_TEMP, btnModeType);
  delay(5);

  // Anti-Ghost Button Press saat boot: baca kondisi pin aktual agar tidak memicu MANUAL otomatis
  btnMode.lastReading = digitalRead(PIN_BTN1_MODE); btnMode.stableState = btnMode.lastReading;
  btnGrow.lastReading = digitalRead(PIN_BTN2_GROW); btnGrow.stableState = btnGrow.lastReading;
  btnPump.lastReading = digitalRead(PIN_BTN3_PUMP); btnPump.stableState = btnPump.lastReading;
  btnTemp.lastReading = digitalRead(PIN_BTN4_TEMP); btnTemp.stableState = btnTemp.lastReading;

  loadThresholdsFromNvs();

  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_POT_SOIL, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LDR, ADC_11db);
  analogSetPinAttenuation(PIN_POT_SOIL, ADC_11db);

  dht.begin();
  initOledDisplay();
  connectToWiFi();

  // Opsi 4: Aktifkan mDNS lokal -> http://greenhouse.local/ tanpa hafal IP
  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    mdnsActive = true;
    Serial.println(F("[OK] mDNS aktif: http://greenhouse.local/"));
  } else {
    mdnsActive = false;
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/index.html", HTTP_GET, handleRoot);
  server.on("/style.css", HTTP_GET, handleStyleCss);
  server.on("/app.js", HTTP_GET, handleAppJs);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/status", HTTP_OPTIONS, handleOptions);
  server.on("/api/debug", HTTP_GET, handleApiDebug);
  server.on("/api/control", HTTP_POST, handleApiControl);
  server.on("/api/control", HTTP_GET, handleApiControl);
  server.on("/api/control", HTTP_OPTIONS, handleOptions);
  server.on("/api/threshold", HTTP_POST, handleApiThreshold);
  server.on("/api/threshold", HTTP_GET, handleApiThreshold);
  server.on("/api/threshold", HTTP_OPTIONS, handleOptions);
  // Endpoint Captive Portal (Android / iOS / Windows) agar langsung buka Dashboard saat konek AP
  server.on("/generate_204", HTTP_GET, []() {
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
  server.on("/fwlink", HTTP_GET, handleRoot);
  server.on("/connecttest.txt", HTTP_GET, handleRoot);

  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) {
      handleOptions();
    } else if (server.uri().startsWith("/api/")) {
      sendCorsHeaders();
      server.send(404, "application/json", "{\"error\":\"Endpoint tidak ditemukan\"}");
    } else {
      // Redirect captive portal / URL nyasar ke halaman Dashboard utama
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
    }
  });

  server.begin();
  Serial.println(F("[OK] HTTP Web Server aktif di Port 80 (GZIP + Zero-Heap)."));

  readFastSensors();
  readDhtSensor();
  evaluateSystemLogic();
  updateEdgeMlModel(millis());
  updateOledDisplay();
}

void loop() {
  // Prioritas #1: Layani DNS Captive Portal, HTTP & tombol fisik sesering mungkin
  if (apCaptivePortalActive) {
    dnsServer.processNextRequest();
  }
  server.handleClient();
  serviceRoofServo();
  unsigned long now = millis();
  handlePhysicalButtons(now);
  updateBuzzerPattern(now);

  // Tugas 1 (Tiap 250 ms): Sensor cepat (Tanah, LDR, HC-SR04) + logika aktuator instan
  if (now - lastFastSensorMs >= FAST_SENSOR_INTERVAL_MS) {
    lastFastSensorMs = now;
    readFastSensors();
    evaluateSystemLogic();
    server.handleClient();
  }

  // Tugas 2 (Tiap 2000 ms): Sensor lambat DHT11 (terpisah agar tidak menahan sensor cepat)
  if (now - lastDhtReadMs >= DHT_INTERVAL_MS) {
    lastDhtReadMs = now;
    readDhtSensor();
    evaluateSystemLogic();
    server.handleClient();
  }

  // Tugas 2B (Tiap 3000 ms): Edge ML (Online Linear Regression + Z-Score Deteksi Anomali)
  if (now - lastMlSampleMs >= ML_SAMPLE_INTERVAL_MS) {
    lastMlSampleMs = now;
    updateEdgeMlModel(now);
  }

  if (wifiDisconnectPending) {
    wifiDisconnectPending = false;
    Serial.printf("[WIFI-EVT] Hotspot terputus! Reason=%u (201=SSID tdk ketemu, 15/202=Sandi salah, 8/200=Sinyal/AP HP mati)\n",
                  (unsigned int)lastWifiDisconnectReason);
  }

  // Tugas 3 (Tiap 1000 ms): Refresh cache IP/RSSI & retry background STA jika belum konek + AP kosong
  static unsigned long lastStaRetryMs = 0;
  if (now - lastWifiMetaMs >= WIFI_META_INTERVAL_MS) {
    lastWifiMetaMs = now;
    bool prevSta = cachedStaConnected;
    refreshWifiMetaCache();
    oledDirty = true;

    if (!prevSta && cachedStaConnected) {
      int staCh = WiFi.channel();
      if (staCh >= 1 && staCh <= 13 && staCh != currentApChannel) {
        startCleanAccessPoint(staCh);
      }
      Serial.printf("[WIFI] Hotspot terhubung! IP: http://%s/ (Ch %d | RSSI %d dBm)\n",
                    cachedActiveIp, staCh, cachedRssi);
    }

    if (!WIFI_AP_ONLY_MODE && !isPlaceholderWifiConfig() && !cachedStaConnected &&
        cachedApClients == 0 && irrPhase != IRR_PULSING && (now - lastStaRetryMs >= WIFI_STA_RETRY_MS)) {
      lastStaRetryMs = now;
      Serial.println(F("[WIFI] Mencoba hubung ulang ke Hotspot 2.4GHz..."));
      WiFi.disconnect(false);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }

  // Tugas 4 (Deferred OLED): Perbarui hanya baris berubah setelah respons HTTP selesai
  if (oledDirty && (now - lastOledUpdateMs >= OLED_MIN_INTERVAL_MS)) {
    updateOledDisplay();
  }

  // Tugas 5 (Tiap 4000 ms): Sinkronisasi Cloud Vercel (lewati saat pompa aktif atau servo sedang menyapu perlahan)
  if (strlen(CLOUD_BASE_URL) > 0 && cachedStaConnected &&
      irrPhase != IRR_PULSING && (roofCurrentDeg == roofTargetDeg) &&
      (long)(now - pumpBlankUntilMs) >= 0 &&
      (now - lastCloudSyncMs >= CLOUD_SYNC_INTERVAL_MS)) {
    lastCloudSyncMs = now;
    syncToCloudIfEnabled();
    server.handleClient();
  }

  // Tugas 6 (Tiap 2000 ms): Cetak ringkasan diagnostik ke Serial Monitor (0 heap)
  if (now - lastSerialLogMs >= SERIAL_LOG_INTERVAL_MS) {
    lastSerialLogMs = now;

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
      "[SENSOR] Prof:%s | Tanah(G%d):%d%% (Eff:%d-%d%%) | Air:%s | Suhu:%s | RH:%s | VPD:%.2fkPa(%s) | Cahaya:%d%% (%.2fh) | Pump:%s | Mode:%s\n",
      plantProfile,
      PIN_POT_SOIL,
      soilMoisture,
      effectiveMinSoil,
      effectiveStopSoil,
      tankBuf,
      tempBuf,
      humBuf,
      vpdKpa,
      vpdZone,
      lightPercent,
      lightExposureMs / 3600000.0f,
      pumpState ? "ON" : "OFF",
      isAutoMode ? "AUTO" : "MANUAL"
    );
  }
}
