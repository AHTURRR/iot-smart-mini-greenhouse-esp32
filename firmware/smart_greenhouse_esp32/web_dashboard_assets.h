#ifndef WEB_DASHBOARD_ASSETS_H
#define WEB_DASHBOARD_ASSETS_H

#include <Arduino.h>

// Auto-synced 100% identical from web-dashboard/{index.html, style.css, app.js}
// Disimpan di Flash PROGMEM ESP32 (0 byte heap RAM).

static const char DASHBOARD_HTML[] PROGMEM = R"GH_ASSET(<!DOCTYPE html>
<html lang="id" data-theme="light">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>Penyiraman Otomatis &amp; Mini Greenhouse - ESP32 Console</title>
  <script>
    (function () {
      try {
        var qs = new URLSearchParams(window.location.search).get("theme");
        var saved = localStorage.getItem("gh_theme");
        var theme = (qs === "dark" || qs === "light") ? qs : (saved || (window.matchMedia && window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light"));
        document.documentElement.setAttribute("data-theme", theme);
      } catch (_e) {}
    })();
  </script>
  <link rel="stylesheet" href="style.css" />
</head>
<body>
  <div class="app-shell">
    <!-- TOP INSTRUMENT BAR -->
    <header class="topbar">
      <div class="brand">
        <div class="brand-mark" aria-hidden="true">GH</div>
        <div class="brand-copy">
          <h1>Sistem Penyiraman Otomatis &amp; Mini Greenhouse</h1>
          <p class="subtitle">Monitoring 5 Parameter Inti &amp; Kendali Aktuator ESP32 DevKitC V4 (Wi-Fi Lokal)</p>
        </div>
      </div>

      <div class="topbar-right">
        <div class="meta-readouts">
          <div id="connectionBadge" class="conn-badge offline" role="status">
            <span class="dot" aria-hidden="true"></span>
            <span id="connectionText">TERPUTUS</span>
          </div>
          <div class="meta-cell">
            <span class="meta-k">SYNC</span>
            <strong id="lastUpdateText" class="mono">--:--:--</strong>
          </div>
          <div class="meta-cell meta-device">
            <span class="meta-k">LINK</span>
            <span id="deviceInfoText" class="mono">Menunggu ESP32...</span>
          </div>
        </div>
        <button id="btnThemeToggle" class="btn-theme" type="button" aria-label="Ganti tema terang atau gelap">
          <span id="themeToggleLabel">Dark</span>
        </button>
      </div>
    </header>

    <!-- CONNECTION BAR (LIVE ESP32 ONLY - NO SIMULATION) -->
    <section class="conn-bar" aria-label="Koneksi ESP32 Wi-Fi Lokal">
      <div class="conn-meta-left">
        <span class="conn-channel-label mono">LIVE ESP32 HTTP API</span>
        <span id="connHelperText" class="conn-helper">Masukkan IP ESP32 di jaringan lokal atau hubungkan ke Wi-Fi SmartGreenhouse-ESP32.</span>
      </div>

      <form id="espConnectForm" class="esp-form">
        <div class="inline-field">
          <label for="espIpInput">IP ESP32</label>
          <input
            id="espIpInput"
            type="text"
            placeholder="192.168.4.1"
            value="192.168.4.1"
            autocomplete="off"
            spellcheck="false"
          />
        </div>
        <button id="btnConnectEsp" class="btn primary" type="submit">Hubungkan</button>
        <button id="btnUseApIp" class="btn ghost" type="button" title="Gunakan IP Access Point Fallback ESP32 (SSID: SmartGreenhouse-ESP32)">AP 192.168.4.1</button>
      </form>
    </section>

    <!-- SYSTEM STATUS ANNUNCIATOR -->
    <section id="statusBanner" class="status-banner OFFLINE" role="status" aria-live="polite">
      <div class="status-left">
        <span id="statusIcon" class="status-code">OFFLINE</span>
        <div class="status-copy">
          <div class="status-label">Status Kondisi Sistem</div>
          <div id="systemStatusText" class="status-main">TIDAK ADA DATA - Menunggu data masuk dari ESP32</div>
        </div>
      </div>
      <div class="status-right">
        <span class="mode-readout">Mode Kontrol: <strong id="currentModeBadge" class="mono">--</strong></span>
      </div>
    </section>

    <!-- 5 CORE SENSORS MATRIX (PRD v2.0: SOIL & WATER HIGHLIGHTED) -->
    <section id="telemetryFrame" class="telemetry-frame is-offline" aria-label="Pembacaan 5 Sensor Inti">
      <!-- BARIS UTAMA: KELEMBAPAN TANAH & LEVEL AIR WADAH -->
      <div class="sensor-grid-primary">
        <article class="sensor-cell featured">
          <div class="sensor-head">
            <span class="sensor-title">Kelembapan Tanah</span>
            <span class="pin-code" id="soilSourceTag">GPIO 34 / 35</span>
          </div>
          <div class="sensor-value-row">
            <span id="valSoil" class="sensor-value featured-val mono">--</span>
            <span class="sensor-unit mono">%</span>
          </div>
          <div class="meter-track" aria-hidden="true">
            <div id="barSoil" class="meter-fill soil" style="width: 0%"></div>
            <div id="markSoil" class="meter-threshold" style="left: 40%"></div>
          </div>
          <div id="noteSoil" class="sensor-note mono">Batas penyiraman: &lt; 40%</div>
        </article>

        <article class="sensor-cell featured">
          <div class="sensor-head">
            <span class="sensor-title">Level Air Wadah</span>
            <span class="pin-code">HC-SR04 / GPIO 5, 18</span>
          </div>
          <div class="sensor-value-row">
            <span id="valTank" class="sensor-value featured-val mono">--</span>
            <span class="sensor-unit mono">%</span>
            <span id="tankStateBadge" class="inline-state mono">TIDAK ADA DATA</span>
          </div>
          <div class="meter-track" aria-hidden="true">
            <div id="barTank" class="meter-fill tank" style="width: 0%"></div>
            <div id="markTank" class="meter-threshold" style="left: 15%"></div>
          </div>
          <div id="noteTank" class="sensor-note mono">Proteksi pompa kering: &lt; 15% (pompa dipaksa OFF)</div>
        </article>
      </div>

      <!-- BARIS KEDUA: SUHU UDARA, KELEMBAPAN UDARA, INTENSITAS CAHAYA -->
      <div class="sensor-grid-secondary">
        <article class="sensor-cell">
          <div class="sensor-head">
            <span class="sensor-title">Suhu Udara</span>
            <span class="pin-code">DHT11 / GPIO 32</span>
          </div>
          <div class="sensor-value-row">
            <span id="valTemp" class="sensor-value mono">--</span>
            <span class="sensor-unit mono">&deg;C</span>
          </div>
          <div class="meter-track" aria-hidden="true">
            <div id="barTemp" class="meter-fill temp" style="width: 0%"></div>
            <div id="markTemp" class="meter-threshold" style="left: 62%"></div>
          </div>
          <div id="noteTemp" class="sensor-note mono">Batas suhu tinggi: &gt; 31.0 &deg;C</div>
        </article>

        <article class="sensor-cell">
          <div class="sensor-head">
            <span class="sensor-title">Kelembapan Udara</span>
            <span class="pin-code">DHT11 / GPIO 32</span>
          </div>
          <div class="sensor-value-row">
            <span id="valHum" class="sensor-value mono">--</span>
            <span class="sensor-unit mono">% RH</span>
          </div>
          <div class="meter-track" aria-hidden="true">
            <div id="barHum" class="meter-fill hum" style="width: 0%"></div>
          </div>
          <div class="sensor-note mono">Rentang ideal: 50% - 80% RH</div>
        </article>

        <article class="sensor-cell">
          <div class="sensor-head">
            <span class="sensor-title">Intensitas Cahaya</span>
            <span class="pin-code">LDR / GPIO 39</span>
          </div>
          <div class="sensor-value-row">
            <span id="valLight" class="sensor-value mono">--</span>
            <span class="sensor-unit mono">%</span>
          </div>
          <div class="meter-track" aria-hidden="true">
            <div id="barLight" class="meter-fill light" style="width: 0%"></div>
            <div id="markLight" class="meter-threshold" style="left: 35%"></div>
          </div>
          <div id="noteLight" class="sensor-note mono">Batas grow light: &lt; 35%</div>
        </article>
      </div>
    </section>

    <!-- MAIN OPERATIONAL WORKSPACE -->
    <main class="main-grid">
      <!-- LEFT: REAL-TIME TELEMETRY CHART + OLED MIRROR + EVENT LOG -->
      <section class="panel chart-panel">
        <div class="panel-header">
          <div>
            <h2>Grafik Pemantauan Real-Time</h2>
            <p class="panel-sub">Riwayat 25 sampel terakhir dari ESP32 (interval pembaruan 2 detik)</p>
          </div>
          <button id="btnExportCsv" class="btn ghost btn-sm" type="button" disabled>Unduh CSV</button>
        </div>

        <div class="chart-legend" aria-label="Legenda grafik">
          <span class="leg-item"><i class="swatch soil"></i>Tanah (%)</span>
          <span class="leg-item"><i class="swatch tank"></i>Air (%)</span>
          <span class="leg-item"><i class="swatch temp"></i>Suhu (&deg;C)</span>
          <span class="leg-item"><i class="swatch hum"></i>Udara (%RH)</span>
          <span class="leg-item"><i class="swatch light"></i>Cahaya (%)</span>
        </div>

        <div class="canvas-wrap" id="chartWrap">
          <canvas id="sensorChart" aria-label="Grafik riwayat 5 sensor inti dari ESP32"></canvas>
          <div id="chartEmptyState" class="chart-empty">
            <div class="chart-empty-title">Belum ada data sensor masuk</div>
            <div class="chart-empty-sub">Grafik dan seluruh kontrol akan aktif otomatis setelah ESP32 merespons endpoint <span class="mono">/api/status</span>.</div>
          </div>
          <div id="chartTooltip" class="chart-tooltip" hidden></div>
        </div>

        <div class="diagnostic-grid">
          <div class="oled-preview-box">
            <div class="diag-head">
              <span class="diag-title">OLED 0.96&quot; Mirror</span>
              <span id="oledStatusTag" class="pin-code">OFFLINE</span>
            </div>
            <pre id="oledScreenPreview" class="oled-screen">ESP32 TIDAK TERHUBUNG
Menunggu respons
GET /api/status ...</pre>
          </div>
          <div class="event-log-box">
            <div class="diag-head">
              <span class="diag-title">Log Aktivitas &amp; Transisi</span>
              <span class="pin-code">LIVE</span>
            </div>
            <ul id="eventLogList" class="event-log-list">
              <li class="log-empty">Belum ada aktivitas. Menunggu koneksi ESP32.</li>
            </ul>
          </div>
        </div>
      </section>

      <!-- RIGHT: HARDWARE ACTUATOR RACK & THRESHOLD CALIBRATION (PRD v2.0) -->
      <section id="actuatorPanel" class="panel actuator-panel is-locked">
        <div class="panel-header">
          <div>
            <h2>Kendali Aktuator Board</h2>
            <p class="panel-sub">Relay Pompa, LED2 Grow Light, LED4 Suhu Tinggi, Buzzer, &amp; Button1-4</p>
          </div>
          <div class="mode-toggle-group" role="group" aria-label="Pilih Mode Operasi">
            <button id="btnModeAuto" class="mode-btn" type="button" disabled>AUTO</button>
            <button id="btnModeManual" class="mode-btn" type="button" disabled>MANUAL</button>
          </div>
        </div>

        <p id="modeHint" class="mode-hint">
          Kontrol dinonaktifkan karena tidak ada data yang masuk dari ESP32. Hubungkan perangkat terlebih dahulu.
        </p>

        <div class="actuator-list">
          <div class="actuator-row">
            <div class="act-info">
              <div class="act-top">
                <span class="act-name">Pompa Air Irigasi</span>
                <span class="pin-code">Relay 19 / LED3 / Btn3</span>
              </div>
              <div id="pumpDescText" class="act-desc">Aktif otomatis saat tanah kering dan air wadah &gt;= 15%.</div>
            </div>
            <button id="btnActPump" class="act-toggle" type="button" data-actuator="pump" aria-pressed="false" disabled>
              <span class="act-led" aria-hidden="true"></span>
              <span class="act-state mono">--</span>
            </button>
          </div>

          <div class="actuator-row">
            <div class="act-info">
              <div class="act-top">
                <span class="act-name">Lampu Grow Light</span>
                <span class="pin-code">LED2 / GPIO 2 / Btn2</span>
              </div>
              <div class="act-desc">Aktif otomatis saat intensitas cahaya LDR di bawah batas minimum.</div>
            </div>
            <button id="btnActGrow" class="act-toggle" type="button" data-actuator="growLight" aria-pressed="false" disabled>
              <span class="act-led" aria-hidden="true"></span>
              <span class="act-state mono">--</span>
            </button>
          </div>

          <div class="actuator-row">
            <div class="act-info">
              <div class="act-top">
                <span class="act-name">Indikator Suhu Tinggi</span>
                <span class="pin-code">LED4 Biru 27 / Btn4</span>
              </div>
              <div class="act-desc">Menyala otomatis saat suhu DHT11 melebihi ambang maksimum (pengganti servo).</div>
            </div>
            <button id="btnActFan" class="act-toggle" type="button" data-actuator="fan" aria-pressed="false" disabled>
              <span class="act-led" aria-hidden="true"></span>
              <span class="act-state mono">--</span>
            </button>
          </div>

          <div class="actuator-row">
            <div class="act-info">
              <div class="act-top">
                <span class="act-name">Alarm Kondisi Kritis</span>
                <span class="pin-code">Buzzer 13 / LED1 4</span>
              </div>
              <div class="act-desc">Bunyi putus-putus saat tanah kering &amp; air habis, atau suhu ekstrem.</div>
            </div>
            <button id="btnActBuzzer" class="act-toggle" type="button" data-actuator="buzzer" aria-pressed="false" disabled>
              <span class="act-led" aria-hidden="true"></span>
              <span class="act-state mono">--</span>
            </button>
          </div>

          <div class="actuator-row readonly">
            <div class="act-info">
              <div class="act-top">
                <span class="act-name">OLED &amp; Tombol Mode Fisik</span>
                <span class="pin-code">I2C 21/22 / Btn1 33</span>
              </div>
              <div class="act-desc">Status koneksi API ESP32 dan penyimpanan threshold NVS.</div>
            </div>
            <div id="led4Indicator" class="act-badge mono off">OFFLINE</div>
          </div>
        </div>

        <!-- THRESHOLD CALIBRATION (NVS FLASH ESP32) -->
        <div class="threshold-box">
          <h3>Ambang Batas Otomatis (Tersimpan di NVS ESP32)</h3>
          <form id="thresholdForm" class="threshold-grid">
            <div class="field-block">
              <label for="inpMinSoil">Tanah Min (%)</label>
              <input id="inpMinSoil" type="number" step="1" min="5" max="95" value="" placeholder="--" disabled />
            </div>
            <div class="field-block">
              <label for="inpMaxTemp">Suhu Maks (&deg;C)</label>
              <input id="inpMaxTemp" type="number" step="0.5" min="15" max="50" value="" placeholder="--" disabled />
            </div>
            <div class="field-block">
              <label for="inpMinLight">Cahaya Min (%)</label>
              <input id="inpMinLight" type="number" step="1" min="5" max="95" value="" placeholder="--" disabled />
            </div>
            <button id="btnSaveThreshold" class="btn primary" type="submit" disabled>Simpan</button>
          </form>
        </div>
      </section>
    </main>

    <footer class="footer-note">
      <span>Sistem Penyiraman Tanaman Otomatis &amp; Mini Greenhouse</span>
      <span class="footer-sep" aria-hidden="true">/</span>
      <span>Project Akhir UAS Internet of Things (ESP32 Wi-Fi Lokal)</span>
    </footer>
  </div>

  <script src="app.js"></script>
</body>
</html>
)GH_ASSET";

static const char DASHBOARD_CSS[] PROGMEM = R"GH_ASSET(/* ============================================================================
 * SISTEM PENYIRAMAN OTOMATIS & MINI GREENHOUSE - INSTRUMENTATION UI (PRD v2.0)
 * Aesthetic: Precision Botanical Hardware Console (Swiss / Braun / Carbon-inspired)
 * Offline-first native CSS, dual-mode Light & Dark, 4px locked geometry, live-only.
 * ============================================================================ */

:root {
  --bg-page: #f2f4f0;
  --bg-surface: #fafbf9;
  --bg-recess: #e9ede7;
  --bg-hover: #e2e7df;

  --border: #d3dad2;
  --border-strong: #b6c1b5;

  --text-main: #141916;
  --text-secondary: #414c45;
  --text-muted: #5d6a62;

  /* Single Locked Brand Accent: Deep Botanical Pine */
  --accent: #15613e;
  --accent-hover: #104d31;
  --accent-contrast: #f6faf7;

  /* Semantic Telemetry Signals */
  --sig-normal: #15613e;
  --sig-normal-bg: #e8f2ec;
  --sig-normal-border: #9bc4ae;

  --sig-active: #9a5b08;
  --sig-active-bg: #f8f1e4;
  --sig-active-border: #d9b478;

  --sig-critical: #b52b27;
  --sig-critical-bg: #faeaea;
  --sig-critical-border: #df9b98;

  --sig-offline: #525d56;
  --sig-offline-bg: #ebeee9;
  --sig-offline-border: #c5cec6;

  /* Chart Series Ink (5 Core Parameters) */
  --series-soil: #15613e;
  --series-tank: #0e7490;
  --series-temp: #c84b31;
  --series-hum: #26659e;
  --series-light: #b07414;

  /* OLED Hardware Screen */
  --oled-bg: #0c1012;
  --oled-border: #2c353a;
  --oled-fg: #bce7f5;

  --radius-sm: 2px;
  --radius-md: 4px;

  --font-sans: "Segoe UI Variable", "SF Pro Text", "Helvetica Neue", system-ui, -apple-system, sans-serif;
  --font-mono: "JetBrains Mono", "Cascadia Mono", "SFMono-Regular", Consolas, "Liberation Mono", monospace;
  --ease-out: cubic-bezier(0.16, 1, 0.3, 1);
}

[data-theme="dark"] {
  --bg-page: #0e1210;
  --bg-surface: #141916;
  --bg-recess: #1a211d;
  --bg-hover: #212a25;

  --border: #26302a;
  --border-strong: #3a483f;

  --text-main: #edf1ec;
  --text-secondary: #b4bfb7;
  --text-muted: #849288;

  --accent: #34a86c;
  --accent-hover: #42bc7d;
  --accent-contrast: #081a10;

  --sig-normal: #4cc284;
  --sig-normal-bg: #11241a;
  --sig-normal-border: #255a3d;

  --sig-active: #e09c38;
  --sig-active-bg: #261e11;
  --sig-active-border: #6b4e1e;

  --sig-critical: #e6605b;
  --sig-critical-bg: #291414;
  --sig-critical-border: #732c2a;

  --sig-offline: #8c9990;
  --sig-offline-bg: #19201c;
  --sig-offline-border: #303b34;

  --series-soil: #42b879;
  --series-tank: #38bdf8;
  --series-temp: #e37259;
  --series-hum: #6d9ee0;
  --series-light: #d9a03b;

  --oled-bg: #070a0c;
  --oled-border: #253036;
  --oled-fg: #a4e0f5;
}

* {
  box-sizing: border-box;
}

html,
body {
  margin: 0;
  padding: 0;
}

body {
  font-family: var(--font-sans);
  background-color: var(--bg-page);
  color: var(--text-main);
  line-height: 1.45;
  min-height: 100dvh;
  -webkit-font-smoothing: antialiased;
  transition: background-color 0.2s var(--ease-out), color 0.2s var(--ease-out);
}

.mono {
  font-family: var(--font-mono);
  font-variant-numeric: tabular-nums;
}

:focus-visible {
  outline: 2px solid var(--accent);
  outline-offset: 2px;
}

.app-shell {
  max-width: 1320px;
  margin: 0 auto;
  padding: 16px 20px 32px;
  display: flex;
  flex-direction: column;
  gap: 12px;
}

/* ============================================================================
 * 1. TOP INSTRUMENT BAR
 * ============================================================================ */
.topbar {
  background: var(--bg-surface);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  padding: 12px 16px;
  min-height: 64px;
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 16px;
}

.brand {
  display: flex;
  align-items: center;
  gap: 12px;
  min-width: 0;
}

.brand-mark {
  width: 34px;
  height: 34px;
  border-radius: var(--radius-md);
  background: var(--accent);
  color: var(--accent-contrast);
  font-family: var(--font-mono);
  font-size: 0.82rem;
  font-weight: 700;
  letter-spacing: 0.04em;
  display: grid;
  place-items: center;
  flex-shrink: 0;
}

.brand-copy {
  min-width: 0;
}

.topbar h1 {
  margin: 0;
  font-size: 1.02rem;
  font-weight: 700;
  letter-spacing: -0.015em;
  line-height: 1.2;
}

.subtitle {
  margin: 2px 0 0;
  font-size: 0.77rem;
  color: var(--text-muted);
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

.topbar-right {
  display: flex;
  align-items: center;
  gap: 12px;
  flex-shrink: 0;
}

.meta-readouts {
  display: flex;
  align-items: center;
  gap: 12px;
}

.meta-cell {
  display: flex;
  align-items: baseline;
  gap: 6px;
  padding-left: 12px;
  border-left: 1px solid var(--border);
  font-size: 0.78rem;
  color: var(--text-secondary);
}

.meta-k {
  font-family: var(--font-mono);
  font-size: 0.68rem;
  font-weight: 600;
  color: var(--text-muted);
  letter-spacing: 0.04em;
}

.conn-badge {
  display: inline-flex;
  align-items: center;
  gap: 7px;
  padding: 5px 10px;
  border-radius: var(--radius-md);
  border: 1px solid var(--border);
  font-family: var(--font-mono);
  font-size: 0.72rem;
  font-weight: 700;
  letter-spacing: 0.03em;
  white-space: nowrap;
}

.conn-badge .dot {
  width: 7px;
  height: 7px;
  border-radius: 50%;
  flex-shrink: 0;
}

.conn-badge.online {
  background: var(--sig-normal-bg);
  color: var(--sig-normal);
  border-color: var(--sig-normal-border);
}

.conn-badge.online .dot {
  background: var(--sig-normal);
  animation: livePulse 2.4s ease-in-out infinite;
}

.conn-badge.connecting {
  background: var(--sig-active-bg);
  color: var(--sig-active);
  border-color: var(--sig-active-border);
}

.conn-badge.connecting .dot {
  background: var(--sig-active);
}

.conn-badge.offline {
  background: var(--sig-critical-bg);
  color: var(--sig-critical);
  border-color: var(--sig-critical-border);
}

.conn-badge.offline .dot {
  background: var(--sig-critical);
}

@keyframes livePulse {
  0%, 100% { opacity: 1; }
  50% { opacity: 0.35; }
}

.btn-theme {
  border: 1px solid var(--border-strong);
  background: var(--bg-recess);
  color: var(--text-main);
  border-radius: var(--radius-md);
  padding: 6px 11px;
  font-family: var(--font-mono);
  font-size: 0.74rem;
  font-weight: 600;
  cursor: pointer;
  white-space: nowrap;
  transition: background-color 0.15s var(--ease-out), border-color 0.15s var(--ease-out), transform 0.1s var(--ease-out);
}

.btn-theme:hover {
  background: var(--bg-hover);
  border-color: var(--accent);
}

.btn-theme:active {
  transform: scale(0.97);
}

/* ============================================================================
 * 2. CONNECTION BAR (LIVE ESP32 ONLY)
 * ============================================================================ */
.conn-bar {
  background: var(--bg-surface);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  padding: 10px 16px;
  display: flex;
  flex-wrap: wrap;
  justify-content: space-between;
  align-items: center;
  gap: 12px;
}

.conn-meta-left {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 10px;
  min-width: 0;
}

.conn-channel-label {
  font-size: 0.7rem;
  font-weight: 700;
  color: var(--text-main);
  background: var(--bg-recess);
  border: 1px solid var(--border-strong);
  padding: 3px 8px;
  border-radius: var(--radius-sm);
  white-space: nowrap;
}

.conn-helper {
  font-size: 0.78rem;
  color: var(--text-muted);
}

.esp-form {
  display: flex;
  align-items: center;
  gap: 8px;
  flex-wrap: wrap;
}

.inline-field {
  display: flex;
  align-items: center;
  gap: 8px;
}

.inline-field label {
  font-family: var(--font-mono);
  font-size: 0.74rem;
  font-weight: 600;
  color: var(--text-muted);
  white-space: nowrap;
}

.esp-form input,
.threshold-grid input {
  background: var(--bg-page);
  border: 1px solid var(--border-strong);
  color: var(--text-main);
  padding: 7px 10px;
  border-radius: var(--radius-md);
  font-family: var(--font-mono);
  font-size: 0.82rem;
  font-variant-numeric: tabular-nums;
  transition: border-color 0.15s var(--ease-out);
}

.esp-form input {
  width: 162px;
}

.esp-form input:focus,
.threshold-grid input:focus {
  border-color: var(--accent);
  outline: none;
}

.btn {
  border: 1px solid transparent;
  border-radius: var(--radius-md);
  padding: 7px 14px;
  font-family: var(--font-sans);
  font-size: 0.8rem;
  font-weight: 600;
  cursor: pointer;
  white-space: nowrap;
  transition: background-color 0.15s var(--ease-out), border-color 0.15s var(--ease-out), transform 0.1s var(--ease-out);
}

.btn:active:not(:disabled) {
  transform: scale(0.98);
}

.btn.primary {
  background: var(--accent);
  color: var(--accent-contrast);
  border-color: var(--accent);
}

.btn.primary:hover:not(:disabled) {
  background: var(--accent-hover);
  border-color: var(--accent-hover);
}

.btn.ghost {
  background: var(--bg-recess);
  color: var(--text-main);
  border-color: var(--border-strong);
}

.btn.ghost:hover:not(:disabled) {
  background: var(--bg-hover);
  border-color: var(--accent);
}

.btn-sm {
  padding: 5px 10px;
  font-size: 0.76rem;
}

button:disabled,
input:disabled {
  opacity: 0.45;
  cursor: not-allowed;
}

/* ============================================================================
 * 3. SYSTEM STATUS ANNUNCIATOR BAR
 * ============================================================================ */
.status-banner {
  background: var(--bg-surface);
  border: 1px solid var(--border);
  border-left: 4px solid var(--sig-offline);
  border-radius: var(--radius-md);
  padding: 12px 16px;
  display: flex;
  flex-wrap: wrap;
  justify-content: space-between;
  align-items: center;
  gap: 12px;
  transition: background-color 0.2s var(--ease-out), border-color 0.2s var(--ease-out);
}

.status-banner.OFFLINE {
  background: var(--sig-offline-bg);
  border-color: var(--sig-offline-border);
  border-left-color: var(--sig-offline);
}

.status-banner.NORMAL {
  background: var(--sig-normal-bg);
  border-color: var(--sig-normal-border);
  border-left-color: var(--sig-normal);
}

.status-banner.ACTIVE {
  background: var(--sig-active-bg);
  border-color: var(--sig-active-border);
  border-left-color: var(--sig-active);
}

.status-banner.CRITICAL {
  background: var(--sig-critical-bg);
  border-color: var(--sig-critical-border);
  border-left-color: var(--sig-critical);
}

.status-left {
  display: flex;
  align-items: center;
  gap: 12px;
}

.status-code {
  font-family: var(--font-mono);
  font-size: 0.72rem;
  font-weight: 700;
  letter-spacing: 0.05em;
  padding: 4px 8px;
  border-radius: var(--radius-sm);
  border: 1px solid currentColor;
  flex-shrink: 0;
}

.status-banner.OFFLINE .status-code { color: var(--sig-offline); }
.status-banner.NORMAL .status-code { color: var(--sig-normal); }
.status-banner.ACTIVE .status-code { color: var(--sig-active); }
.status-banner.CRITICAL .status-code { color: var(--sig-critical); }

.status-label {
  font-size: 0.72rem;
  font-weight: 600;
  color: var(--text-muted);
}

.status-main {
  font-size: 0.98rem;
  font-weight: 700;
  color: var(--text-main);
  letter-spacing: -0.01em;
}

.mode-readout {
  font-size: 0.78rem;
  color: var(--text-secondary);
  background: var(--bg-surface);
  border: 1px solid var(--border);
  padding: 5px 10px;
  border-radius: var(--radius-md);
}

.mode-readout strong {
  color: var(--text-main);
  margin-left: 4px;
}

/* ============================================================================
 * 4. 5 CORE SENSORS MATRIX (SOIL & WATER HIGHLIGHTED PER PRD v2.0)
 * ============================================================================ */
.telemetry-frame {
  background: var(--bg-surface);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  overflow: hidden;
  transition: opacity 0.2s var(--ease-out);
}

.telemetry-frame.is-offline .sensor-value {
  color: var(--text-muted);
}

.sensor-grid-primary {
  display: grid;
  grid-template-columns: repeat(2, 1fr);
  border-bottom: 1px solid var(--border);
}

.sensor-grid-secondary {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  background: var(--bg-recess);
}

.sensor-cell {
  padding: 15px 18px;
  display: flex;
  flex-direction: column;
  gap: 10px;
  border-right: 1px solid var(--border);
  min-width: 0;
}

.sensor-cell.featured {
  padding: 18px 20px;
  background: var(--bg-surface);
}

.sensor-cell:last-child {
  border-right: none;
}

.sensor-head {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 8px;
}

.sensor-title {
  font-size: 0.84rem;
  font-weight: 600;
  color: var(--text-secondary);
}

.sensor-cell.featured .sensor-title {
  font-size: 0.88rem;
  color: var(--text-main);
}

.pin-code {
  font-family: var(--font-mono);
  font-size: 0.68rem;
  font-weight: 600;
  color: var(--text-muted);
  background: var(--bg-recess);
  border: 1px solid var(--border);
  padding: 2px 6px;
  border-radius: var(--radius-sm);
  white-space: nowrap;
  flex-shrink: 0;
}

.sensor-grid-secondary .pin-code {
  background: var(--bg-surface);
}

.sensor-value-row {
  display: flex;
  align-items: baseline;
  gap: 7px;
  flex-wrap: wrap;
}

.sensor-value {
  font-size: 1.9rem;
  font-weight: 700;
  line-height: 1.05;
  letter-spacing: -0.03em;
  color: var(--text-main);
}

.sensor-value.featured-val {
  font-size: 2.55rem;
}

.sensor-unit {
  font-size: 0.88rem;
  font-weight: 600;
  color: var(--text-muted);
}

.inline-state {
  margin-left: auto;
  font-size: 0.7rem;
  font-weight: 700;
  padding: 3px 7px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--border-strong);
  background: var(--bg-recess);
  color: var(--text-muted);
}

.inline-state.ok {
  background: var(--sig-normal-bg);
  color: var(--sig-normal);
  border-color: var(--sig-normal-border);
}

.inline-state.warn {
  background: var(--sig-critical-bg);
  color: var(--sig-critical);
  border-color: var(--sig-critical-border);
}

.meter-track {
  position: relative;
  height: 4px;
  background: var(--bg-recess);
  border-radius: var(--radius-sm);
}

.sensor-grid-secondary .meter-track {
  background: var(--border);
}

.meter-fill {
  height: 100%;
  border-radius: var(--radius-sm);
  transition: width 0.3s var(--ease-out);
}

.meter-fill.soil  { background: var(--series-soil); }
.meter-fill.tank  { background: var(--series-tank); }
.meter-fill.temp  { background: var(--series-temp); }
.meter-fill.hum   { background: var(--series-hum); }
.meter-fill.light { background: var(--series-light); }

.meter-threshold {
  position: absolute;
  top: -3px;
  width: 2px;
  height: 10px;
  background: var(--text-main);
  opacity: 0.55;
  transform: translateX(-50%);
}

.sensor-note {
  font-size: 0.72rem;
  color: var(--text-muted);
}

/* ============================================================================
 * 5. MAIN OPERATIONAL GRID
 * ============================================================================ */
.main-grid {
  display: grid;
  grid-template-columns: 1.42fr 1fr;
  gap: 12px;
  align-items: stretch;
}

.main-grid > * {
  min-width: 0;
}

.panel {
  background: var(--bg-surface);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  padding: 16px 18px;
  min-width: 0;
}

.chart-panel,
.actuator-panel {
  display: flex;
  flex-direction: column;
}

.panel-header {
  display: flex;
  flex-wrap: wrap;
  justify-content: space-between;
  align-items: flex-start;
  gap: 10px;
  margin-bottom: 12px;
}

.panel-header h2 {
  margin: 0;
  font-size: 0.96rem;
  font-weight: 700;
  letter-spacing: -0.01em;
}

.panel-sub {
  margin: 2px 0 0;
  font-size: 0.76rem;
  color: var(--text-muted);
}

.chart-legend {
  display: flex;
  flex-wrap: wrap;
  gap: 12px;
  font-size: 0.74rem;
  color: var(--text-secondary);
  margin-bottom: 10px;
}

.leg-item {
  display: inline-flex;
  align-items: center;
  gap: 5px;
}

.swatch {
  width: 9px;
  height: 3px;
  border-radius: 1px;
  display: inline-block;
}

.swatch.soil  { background: var(--series-soil); }
.swatch.tank  { background: var(--series-tank); }
.swatch.temp  { background: var(--series-temp); }
.swatch.hum   { background: var(--series-hum); }
.swatch.light { background: var(--series-light); }

.canvas-wrap {
  position: relative;
  height: 300px;
  background: var(--bg-page);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  padding: 8px;
}

.canvas-wrap canvas {
  width: 100%;
  height: 100%;
  display: block;
  cursor: crosshair;
}

.chart-empty {
  position: absolute;
  inset: 0;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  text-align: center;
  padding: 20px;
  gap: 6px;
  background: var(--bg-page);
  border-radius: var(--radius-md);
}

.chart-empty[hidden] {
  display: none;
}

.chart-empty-title {
  font-size: 0.88rem;
  font-weight: 700;
  color: var(--text-main);
}

.chart-empty-sub {
  font-size: 0.76rem;
  color: var(--text-muted);
  max-width: 44ch;
}

.chart-tooltip {
  position: absolute;
  top: 12px;
  left: 12px;
  pointer-events: none;
  background: var(--bg-surface);
  border: 1px solid var(--border-strong);
  border-radius: var(--radius-md);
  padding: 6px 9px;
  font-family: var(--font-mono);
  font-size: 0.7rem;
  line-height: 1.45;
  color: var(--text-main);
  z-index: 2;
}

/* Diagnostics: OLED Mirror + Event Log */
.diagnostic-grid {
  margin-top: 14px;
  padding-top: 14px;
  border-top: 1px solid var(--border);
  display: grid;
  grid-template-columns: 0.92fr 1.08fr;
  gap: 14px;
}

.oled-preview-box,
.event-log-box {
  display: flex;
  flex-direction: column;
  gap: 8px;
  min-width: 0;
}

.diag-head {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 8px;
}

.diag-title {
  font-size: 0.76rem;
  font-weight: 700;
  color: var(--text-secondary);
}

.oled-screen {
  margin: 0;
  background: var(--oled-bg);
  border: 2px solid var(--oled-border);
  border-radius: var(--radius-md);
  padding: 10px 12px;
  font-family: var(--font-mono);
  font-size: 0.72rem;
  line-height: 1.38;
  color: var(--oled-fg);
  white-space: pre;
  overflow-x: auto;
  min-height: 138px;
}

.event-log-list {
  margin: 0;
  padding: 0;
  list-style: none;
  max-height: 144px;
  min-height: 138px;
  overflow-y: auto;
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  background: var(--bg-page);
}

.event-log-list li {
  font-size: 0.72rem;
  line-height: 1.35;
  padding: 6px 9px;
  border-bottom: 1px solid var(--border);
  border-left: 3px solid var(--border-strong);
  color: var(--text-secondary);
}

.event-log-list li.log-empty {
  border-left-color: transparent;
  color: var(--text-muted);
  padding: 12px 10px;
}

.event-log-list li:last-child {
  border-bottom: none;
}

.event-log-list li.CRITICAL {
  border-left-color: var(--sig-critical);
  color: var(--sig-critical);
}

.event-log-list li.ACTIVE {
  border-left-color: var(--sig-active);
  color: var(--text-main);
}

.event-log-list li.NORMAL {
  border-left-color: var(--sig-normal);
  color: var(--text-main);
}

.event-log-time {
  color: var(--text-muted);
  font-family: var(--font-mono);
  margin-right: 6px;
}

/* ============================================================================
 * 6. ACTUATOR RACK & THRESHOLD FORM
 * ============================================================================ */
.actuator-panel.is-locked .actuator-list,
.actuator-panel.is-locked .threshold-box {
  opacity: 0.65;
}

.mode-toggle-group {
  display: inline-flex;
  background: var(--bg-recess);
  border: 1px solid var(--border);
  border-radius: var(--radius-md);
  padding: 2px;
  gap: 2px;
}

.mode-btn {
  border: 1px solid transparent;
  background: transparent;
  color: var(--text-secondary);
  padding: 5px 11px;
  border-radius: var(--radius-sm);
  font-family: var(--font-mono);
  font-size: 0.74rem;
  font-weight: 700;
  cursor: pointer;
  transition: background-color 0.15s var(--ease-out), color 0.15s var(--ease-out);
}

.mode-btn.active {
  background: var(--accent);
  color: var(--accent-contrast);
}

.mode-hint {
  margin: 0 0 12px;
  padding: 8px 10px;
  border-radius: var(--radius-md);
  background: var(--bg-recess);
  border: 1px solid var(--border);
  font-size: 0.76rem;
  color: var(--text-secondary);
}

.actuator-list {
  border-top: 1px solid var(--border);
  border-bottom: 1px solid var(--border);
}

.actuator-row {
  padding: 11px 0;
  border-bottom: 1px solid var(--border);
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 12px;
}

.actuator-row:last-child {
  border-bottom: none;
}

.act-info {
  min-width: 0;
  display: flex;
  flex-direction: column;
  gap: 3px;
}

.act-top {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 7px;
}

.act-name {
  font-size: 0.85rem;
  font-weight: 600;
  color: var(--text-main);
}

.act-desc {
  font-size: 0.74rem;
  color: var(--text-muted);
}

.act-toggle {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  gap: 7px;
  min-width: 74px;
  padding: 7px 11px;
  border-radius: var(--radius-md);
  border: 1px solid var(--border-strong);
  background: var(--bg-recess);
  color: var(--text-secondary);
  font-size: 0.76rem;
  font-weight: 700;
  cursor: pointer;
  flex-shrink: 0;
  transition: background-color 0.15s var(--ease-out), border-color 0.15s var(--ease-out), transform 0.1s var(--ease-out);
}

.act-toggle:hover:not(:disabled) {
  border-color: var(--accent);
}

.act-toggle:active:not(:disabled) {
  transform: scale(0.97);
}

.act-led {
  width: 8px;
  height: 8px;
  border-radius: 50%;
  background: var(--border-strong);
  flex-shrink: 0;
}

.act-toggle.on {
  background: var(--accent);
  border-color: var(--accent);
  color: var(--accent-contrast);
}

.act-toggle.on .act-led {
  background: var(--accent-contrast);
}

.act-toggle.alert.on {
  background: var(--sig-critical);
  border-color: var(--sig-critical);
  color: #ffffff;
}

.act-toggle.alert.on .act-led {
  background: #ffffff;
}

.act-badge {
  padding: 5px 9px;
  border-radius: var(--radius-md);
  font-size: 0.72rem;
  font-weight: 700;
  flex-shrink: 0;
  border: 1px solid transparent;
}

.act-badge.on {
  background: var(--sig-normal-bg);
  color: var(--sig-normal);
  border-color: var(--sig-normal-border);
}

.act-badge.off {
  background: var(--sig-critical-bg);
  color: var(--sig-critical);
  border-color: var(--sig-critical-border);
}

.threshold-box {
  margin-top: auto;
  padding-top: 14px;
}

.threshold-box h3 {
  margin: 0 0 10px;
  font-size: 0.8rem;
  font-weight: 700;
  color: var(--text-secondary);
}

.threshold-grid {
  display: grid;
  grid-template-columns: repeat(3, 1fr) auto;
  gap: 8px;
  align-items: end;
}

.field-block {
  display: flex;
  flex-direction: column;
  gap: 5px;
}

.field-block label {
  font-size: 0.73rem;
  font-weight: 600;
  color: var(--text-muted);
}

.threshold-grid input {
  width: 100%;
}

/* ============================================================================
 * 7. FOOTER
 * ============================================================================ */
.footer-note {
  display: flex;
  flex-wrap: wrap;
  justify-content: center;
  align-items: center;
  gap: 8px;
  font-size: 0.75rem;
  color: var(--text-muted);
  padding: 6px 0 4px;
}

.footer-sep {
  color: var(--border-strong);
}

/* ============================================================================
 * 8. REDUCED MOTION & RESPONSIVE COLLAPSE
 * ============================================================================ */
@media (prefers-reduced-motion: reduce) {
  *,
  *::before,
  *::after {
    animation-duration: 0.01ms !important;
    animation-iteration-count: 1 !important;
    transition-duration: 0.01ms !important;
  }
}

@media (max-width: 1100px) {
  .meta-device {
    display: none;
  }
  .main-grid {
    grid-template-columns: 1fr;
  }
}

@media (max-width: 720px) {
  .app-shell {
    padding: 12px 12px 24px;
    width: 100%;
    overflow-x: clip;
  }
  .topbar {
    flex-direction: column;
    align-items: flex-start;
  }
  .brand {
    width: 100%;
  }
  .topbar-right {
    width: 100%;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 8px;
  }
  .meta-readouts {
    flex-wrap: wrap;
    gap: 8px;
  }
  .meta-cell {
    padding-left: 0;
    border-left: none;
  }
  .subtitle {
    white-space: normal;
  }
  .esp-form,
  .inline-field {
    width: 100%;
  }
  .esp-form input {
    flex: 1;
    min-width: 0;
    width: auto;
  }
  .sensor-grid-primary,
  .sensor-grid-secondary,
  .diagnostic-grid,
  .threshold-grid {
    grid-template-columns: 1fr;
  }
  .sensor-cell {
    border-right: none !important;
    border-bottom: 1px solid var(--border) !important;
  }
  .sensor-grid-secondary .sensor-cell:last-child {
    border-bottom: none !important;
  }
}
)GH_ASSET";

static const char DASHBOARD_JS[] PROGMEM = R"GH_ASSET((() => {
  "use strict";

  const POLL_INTERVAL_MS = 2000;
  const FETCH_TIMEOUT_MS = 1700;
  const MAX_HISTORY = 25;

  // Deteksi otomatis saat dashboard dibuka langsung dari link IP ESP32 (http://<IP_ESP32>/)
  const urlIpParam = new URLSearchParams(window.location.search).get("ip");
  const isServedByEsp =
    window.location.protocol === "http:" &&
    Boolean(window.location.host) &&
    window.location.hostname !== "localhost";

  function resolveInitialIp() {
    if (urlIpParam && urlIpParam.trim()) return urlIpParam.trim();
    if (isServedByEsp) return window.location.host;
    try {
      return localStorage.getItem("gh_esp_ip") || "192.168.4.1";
    } catch (_e) {
      return "192.168.4.1";
    }
  }

  // State murni Live ESP32 (TIDAK ADA mode simulasi / data palsu)
  const state = {
    espIp: resolveInitialIp(),
    apIp: "192.168.4.1",
    rssi: null,
    oledActive: false,
    connected: false,
    connecting: true,
    hasData: false,
    lastSyncTime: "--:--:--",
    mode: null,
    alertLevel: "OFFLINE",
    systemStatus: "TIDAK ADA DATA - Menunggu data masuk dari ESP32",
    soilPin: null,
    dhtValid: false,
    tankValid: false,
    sensors: {
      soil: null,
      tankLevel: null,
      lowTankAlert: false,
      temperature: null,
      humidity: null,
      light: null,
    },
    actuators: {
      pump: false,
      growLight: false,
      fan: false, // Key JSON kompatibilitas PRD v2.0 -> Indikator Suhu Tinggi (LED4)
      buzzer: false,
    },
    thresholds: {
      minSoil: 40,
      maxTemp: 31.0,
      minLight: 35,
    },
    history: [],
    csvLogs: [],
    eventLogs: [],
    lastLoggedSignature: "",
  };

  let pollTimer = null;
  let isEditingThreshold = false;
  let hoveredChartIndex = -1;

  // Referensi DOM
  const el = {
    connectionBadge: document.getElementById("connectionBadge"),
    connectionText: document.getElementById("connectionText"),
    lastUpdateText: document.getElementById("lastUpdateText"),
    deviceInfoText: document.getElementById("deviceInfoText"),
    btnThemeToggle: document.getElementById("btnThemeToggle"),
    themeToggleLabel: document.getElementById("themeToggleLabel"),

    espConnectForm: document.getElementById("espConnectForm"),
    espIpInput: document.getElementById("espIpInput"),
    btnUseApIp: document.getElementById("btnUseApIp"),
    btnExportCsv: document.getElementById("btnExportCsv"),
    connHelperText: document.getElementById("connHelperText"),

    statusBanner: document.getElementById("statusBanner"),
    statusIcon: document.getElementById("statusIcon"),
    systemStatusText: document.getElementById("systemStatusText"),
    currentModeBadge: document.getElementById("currentModeBadge"),

    telemetryFrame: document.getElementById("telemetryFrame"),
    valSoil: document.getElementById("valSoil"),
    valTank: document.getElementById("valTank"),
    valTemp: document.getElementById("valTemp"),
    valHum: document.getElementById("valHum"),
    valLight: document.getElementById("valLight"),
    tankStateBadge: document.getElementById("tankStateBadge"),

    barSoil: document.getElementById("barSoil"),
    barTank: document.getElementById("barTank"),
    barTemp: document.getElementById("barTemp"),
    barHum: document.getElementById("barHum"),
    barLight: document.getElementById("barLight"),

    markSoil: document.getElementById("markSoil"),
    markTank: document.getElementById("markTank"),
    markTemp: document.getElementById("markTemp"),
    markLight: document.getElementById("markLight"),

    noteSoil: document.getElementById("noteSoil"),
    noteTank: document.getElementById("noteTank"),
    noteTemp: document.getElementById("noteTemp"),
    noteLight: document.getElementById("noteLight"),
    soilSourceTag: document.getElementById("soilSourceTag"),

    oledStatusTag: document.getElementById("oledStatusTag"),
    oledScreenPreview: document.getElementById("oledScreenPreview"),
    eventLogList: document.getElementById("eventLogList"),

    actuatorPanel: document.getElementById("actuatorPanel"),
    btnModeAuto: document.getElementById("btnModeAuto"),
    btnModeManual: document.getElementById("btnModeManual"),
    modeHint: document.getElementById("modeHint"),

    btnActPump: document.getElementById("btnActPump"),
    btnActGrow: document.getElementById("btnActGrow"),
    btnActFan: document.getElementById("btnActFan"),
    btnActBuzzer: document.getElementById("btnActBuzzer"),
    pumpDescText: document.getElementById("pumpDescText"),
    led4Indicator: document.getElementById("led4Indicator"),

    thresholdForm: document.getElementById("thresholdForm"),
    inpMinSoil: document.getElementById("inpMinSoil"),
    inpMaxTemp: document.getElementById("inpMaxTemp"),
    inpMinLight: document.getElementById("inpMinLight"),
    btnSaveThreshold: document.getElementById("btnSaveThreshold"),

    sensorChart: document.getElementById("sensorChart"),
    chartEmptyState: document.getElementById("chartEmptyState"),
    chartTooltip: document.getElementById("chartTooltip"),
  };

  // =========================================================================
  // TEMA LIGHT / DARK
  // =========================================================================
  function getCssToken(name, fallback) {
    const val = getComputedStyle(document.documentElement).getPropertyValue(name).trim();
    return val || fallback;
  }

  function applyTheme(theme) {
    document.documentElement.setAttribute("data-theme", theme);
    try {
      localStorage.setItem("gh_theme", theme);
    } catch (_e) {}
    if (el.themeToggleLabel) {
      el.themeToggleLabel.textContent = theme === "dark" ? "Light" : "Dark";
    }
    drawChart();
  }

  function initTheme() {
    const current = document.documentElement.getAttribute("data-theme") || "light";
    if (el.themeToggleLabel) {
      el.themeToggleLabel.textContent = current === "dark" ? "Light" : "Dark";
    }
  }

  // =========================================================================
  // KOMUNIKASI LIVE HTTP REST API ESP32
  // =========================================================================
  function getEspBaseUrl() {
    const cleanIp = state.espIp.trim().replace(/^https?:\/\//i, "").replace(/\/+$/, "");
    if (isServedByEsp && cleanIp === window.location.host) {
      return ""; // Relative path langsung ke ESP32 (/api/status) tanpa CORS overhead
    }
    return `http://${cleanIp}`;
  }

  function formatTimeNow() {
    return new Date().toLocaleTimeString("id-ID", { hour12: false });
  }

  function parseOptionalNumber(val) {
    if (val === null || val === undefined || val === "") return null;
    const n = Number(val);
    return Number.isFinite(n) ? n : null;
  }

  function setOfflineState(reasonText) {
    const wasConnected = state.connected;
    state.connected = false;
    state.connecting = false;
    state.oledActive = false;
    state.alertLevel = "OFFLINE";
    state.systemStatus = reasonText;

    if (!state.hasData) {
      state.mode = null;
      state.sensors = {
        soil: null,
        tankLevel: null,
        lowTankAlert: false,
        temperature: null,
        humidity: null,
        light: null,
      };
    }

    if (wasConnected) {
      pushEventLog(`Koneksi ke ESP32 (${state.espIp}) terputus. Kontrol dikunci.`, "CRITICAL");
    }
    render();
  }

  async function fetchEspStatus() {
    const controller = new AbortController();
    const timeoutId = setTimeout(() => controller.abort(), FETCH_TIMEOUT_MS);

    try {
      const response = await fetch(`${getEspBaseUrl()}/api/status`, {
        signal: controller.signal,
        cache: "no-store",
      });
      clearTimeout(timeoutId);

      if (!response.ok) {
        throw new Error(`HTTP ${response.status}`);
      }

      const data = await response.json();
      if (!data || typeof data !== "object" || !data.sensors) {
        throw new Error("Payload JSON tidak valid");
      }

      const wasDisconnected = !state.connected;
      state.connected = true;
      state.connecting = false;
      state.hasData = true;
      state.lastSyncTime = formatTimeNow();

      state.mode = data.mode || "AUTO";
      state.alertLevel = data.alertLevel || "NORMAL";
      state.systemStatus = data.systemStatus || "NORMAL - Tanaman Terpantau Baik";
      state.apIp = data.apIp || "192.168.4.1";
      state.rssi = parseOptionalNumber(data.rssi);
      state.oledActive = Boolean(data.oledActive);
      state.dhtValid = data.dhtValid !== false && parseOptionalNumber(data.sensors.temperature) !== null;
      state.tankValid = data.tankValid !== false && parseOptionalNumber(data.sensors.tankLevel) !== null;
      state.soilPin = parseOptionalNumber(data.soilPin);

      state.sensors.soil = parseOptionalNumber(data.sensors.soil);
      state.sensors.tankLevel = parseOptionalNumber(data.sensors.tankLevel);
      state.sensors.lowTankAlert = Boolean(data.sensors.lowTankAlert);
      state.sensors.temperature = parseOptionalNumber(data.sensors.temperature);
      state.sensors.humidity = parseOptionalNumber(data.sensors.humidity);
      state.sensors.light = parseOptionalNumber(data.sensors.light);

      if (data.actuators) {
        state.actuators.pump = Boolean(data.actuators.pump);
        state.actuators.growLight = Boolean(data.actuators.growLight);
        state.actuators.fan = Boolean(data.actuators.fan);
        state.actuators.buzzer = Boolean(data.actuators.buzzer);
      }

      if (data.thresholds && !isEditingThreshold) {
        state.thresholds.maxTemp = parseOptionalNumber(data.thresholds.maxTemp) ?? 31.0;
        state.thresholds.minSoil = parseOptionalNumber(data.thresholds.minSoil) ?? 40;
        state.thresholds.minLight = parseOptionalNumber(data.thresholds.minLight) ?? 35;
      }

      if (wasDisconnected) {
        pushEventLog(`Terhubung ke ESP32 (${data.ip || state.espIp}). Menerima data sensor.`, "NORMAL");
      }

      recordHistoryPoint(state.lastSyncTime);
      trackStateTransitions();
      render();
    } catch (_err) {
      clearTimeout(timeoutId);
      setOfflineState(
        state.hasData
          ? `KONEKSI TERPUTUS - Tidak ada data baru dari ${state.espIp}`
          : `TIDAK ADA DATA - Gagal menjangkau ESP32 di ${state.espIp}`
      );
    }
  }

  async function sendEspControl(params) {
    if (!state.connected || !state.hasData) return;
    const query = new URLSearchParams(params).toString();
    try {
      const response = await fetch(`${getEspBaseUrl()}/api/control?${query}`, {
        method: "POST",
      });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      await fetchEspStatus();
    } catch (_err) {
      setOfflineState(`KONEKSI TERPUTUS - Perintah gagal dikirim ke ${state.espIp}`);
    }
  }

  async function sendEspThresholds(params) {
    if (!state.connected || !state.hasData) return;
    const query = new URLSearchParams(params).toString();
    try {
      const response = await fetch(`${getEspBaseUrl()}/api/threshold?${query}`, {
        method: "POST",
      });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      pushEventLog(
        `Threshold NVS diperbarui: Tanah < ${params.minSoil}%, Suhu > ${params.maxTemp} C, Cahaya < ${params.minLight}%`,
        "NORMAL"
      );
      await fetchEspStatus();
    } catch (_err) {
      setOfflineState(`KONEKSI TERPUTUS - Threshold gagal disimpan ke ${state.espIp}`);
    }
  }

  // =========================================================================
  // RIWAYAT, LOG & EKSPOR CSV (HANYA DATA ASLI ESP32)
  // =========================================================================
  function recordHistoryPoint(timeStr) {
    const point = {
      time: timeStr,
      soil: state.sensors.soil,
      tankLevel: state.sensors.tankLevel,
      temperature: state.sensors.temperature,
      humidity: state.sensors.humidity,
      light: state.sensors.light,
    };
    state.history.push(point);
    if (state.history.length > MAX_HISTORY) {
      state.history.shift();
    }

    state.csvLogs.push({
      time: timeStr,
      mode: state.mode,
      soil: state.sensors.soil,
      tankLevel: state.sensors.tankLevel,
      temperature: state.sensors.temperature,
      humidity: state.sensors.humidity,
      light: state.sensors.light,
      pump: state.actuators.pump ? "ON" : "OFF",
      growLight: state.actuators.growLight ? "ON" : "OFF",
      tempIndicator: state.actuators.fan ? "ON" : "OFF",
      buzzer: state.actuators.buzzer ? "ON" : "OFF",
      systemStatus: state.systemStatus,
    });
    if (state.csvLogs.length > 1000) {
      state.csvLogs.shift();
    }
  }

  function exportCsvLogs() {
    if (state.csvLogs.length === 0) return;

    const header = [
      "Waktu",
      "Mode",
      "Kelembapan Tanah (%)",
      "Level Air Wadah (%)",
      "Suhu Udara (C)",
      "Kelembapan Udara (%RH)",
      "Intensitas Cahaya (%)",
      "Pompa (Relay 19)",
      "Grow Light (LED2)",
      "Indikator Suhu (LED4)",
      "Alarm Buzzer (13)",
      "Status Sistem",
    ].join(",");

    const escapeCsv = (val) => `"${String(val).replace(/"/g, '""')}"`;
    const fmt = (v, dec = 0) => (v === null || v === undefined ? "" : Number(v).toFixed(dec));

    const rows = state.csvLogs.map((r) =>
      [
        r.time,
        r.mode,
        fmt(r.soil, 0),
        fmt(r.tankLevel, 0),
        fmt(r.temperature, 1),
        fmt(r.humidity, 1),
        fmt(r.light, 0),
        r.pump,
        r.growLight,
        r.tempIndicator,
        r.buzzer,
        escapeCsv(r.systemStatus),
      ].join(",")
    );

    const csvContent = "\uFEFF" + [header, ...rows].join("\n");
    const blob = new Blob([csvContent], { type: "text/csv;charset=utf-8;" });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = "log_penyiraman_greenhouse.csv";
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    URL.revokeObjectURL(url);
  }

  function pushEventLog(message, level = "INFO") {
    state.eventLogs.unshift({
      time: formatTimeNow(),
      message,
      level,
    });
    if (state.eventLogs.length > 20) {
      state.eventLogs.pop();
    }
    renderEventLogs();
  }

  function renderEventLogs() {
    if (!el.eventLogList) return;
    el.eventLogList.innerHTML = "";

    if (state.eventLogs.length === 0) {
      const li = document.createElement("li");
      li.className = "log-empty";
      li.textContent = "Belum ada aktivitas. Menunggu koneksi ESP32.";
      el.eventLogList.appendChild(li);
      return;
    }

    state.eventLogs.forEach((entry) => {
      const li = document.createElement("li");
      li.className = entry.level;
      const ts = document.createElement("span");
      ts.className = "event-log-time";
      ts.textContent = `[${entry.time}]`;
      li.appendChild(ts);
      li.appendChild(document.createTextNode(entry.message));
      el.eventLogList.appendChild(li);
    });
  }

  function trackStateTransitions() {
    const sig = [
      state.mode,
      state.alertLevel,
      state.systemStatus,
      state.actuators.pump,
      state.actuators.growLight,
      state.actuators.fan,
      state.actuators.buzzer,
      state.sensors.lowTankAlert,
    ].join("|");

    if (sig === state.lastLoggedSignature) return;
    state.lastLoggedSignature = sig;

    const activeList = [];
    if (state.actuators.pump) activeList.push("Pompa ON");
    if (state.actuators.growLight) activeList.push("GrowLight ON");
    if (state.actuators.fan) activeList.push("LED4 Suhu ON");
    if (state.actuators.buzzer) activeList.push("Alarm ON");
    const actText = activeList.length ? ` | ${activeList.join(", ")}` : "";

    pushEventLog(`[${state.mode}] ${state.systemStatus}${actText}`, state.alertLevel);
  }

  // =========================================================================
  // GRAFIK KANVAS OFFLINE (HANYA MENGGAMBAR JIKA ADA DATA MASUK)
  // =========================================================================
  function drawChart() {
    const canvas = el.sensorChart;
    if (!canvas) return;

    const pts = state.history;
    if (el.chartEmptyState) {
      el.chartEmptyState.hidden = pts.length > 0;
    }

    const dpr = window.devicePixelRatio || 1;
    const rect = canvas.getBoundingClientRect();
    if (rect.width === 0 || rect.height === 0) return;

    canvas.width = Math.floor(rect.width * dpr);
    canvas.height = Math.floor(rect.height * dpr);
    const ctx = canvas.getContext("2d");
    ctx.scale(dpr, dpr);

    const width = rect.width;
    const height = rect.height;
    ctx.clearRect(0, 0, width, height);

    if (pts.length === 0) {
      if (el.chartTooltip) el.chartTooltip.hidden = true;
      return;
    }

    const pad = { top: 18, right: 34, bottom: 26, left: 36 };
    const plotW = width - pad.left - pad.right;
    const plotH = height - pad.top - pad.bottom;

    const colBorder = getCssToken("--border", "#d3dad2");
    const colMuted = getCssToken("--text-muted", "#5d6a62");
    const colText = getCssToken("--text-main", "#141916");

    const seriesList = [
      { key: "soil", color: getCssToken("--series-soil", "#15613e") },
      { key: "tankLevel", color: getCssToken("--series-tank", "#0e7490") },
      { key: "temperature", color: getCssToken("--series-temp", "#c84b31") },
      { key: "humidity", color: getCssToken("--series-hum", "#26659e") },
      { key: "light", color: getCssToken("--series-light", "#b07414") },
    ];

    // Grid horizontal 0 - 100
    ctx.strokeStyle = colBorder;
    ctx.lineWidth = 1;
    ctx.fillStyle = colMuted;
    ctx.font = "10.5px Consolas, ui-monospace, monospace";
    ctx.textAlign = "right";
    ctx.textBaseline = "middle";

    for (let v = 0; v <= 100; v += 20) {
      const y = Math.round(pad.top + plotH - (v / 100) * plotH) + 0.5;
      ctx.beginPath();
      ctx.moveTo(pad.left, y);
      ctx.lineTo(width - pad.right, y);
      ctx.stroke();
      ctx.fillText(String(v), pad.left - 8, y);
    }

    // Garis referensi threshold tanah min
    const minSoilY = Math.round(pad.top + plotH - (state.thresholds.minSoil / 100) * plotH) + 0.5;
    ctx.save();
    ctx.setLineDash([4, 4]);
    ctx.strokeStyle = seriesList[0].color;
    ctx.globalAlpha = 0.55;
    ctx.beginPath();
    ctx.moveTo(pad.left, minSoilY);
    ctx.lineTo(width - pad.right, minSoilY);
    ctx.stroke();
    ctx.restore();

    ctx.fillStyle = seriesList[0].color;
    ctx.textAlign = "left";
    ctx.textBaseline = "middle";
    ctx.fillText(`${state.thresholds.minSoil}%`, width - pad.right + 4, minSoilY);

    // Label waktu sumbu X
    ctx.fillStyle = colMuted;
    ctx.textAlign = "center";
    ctx.textBaseline = "top";
    const stepX = pts.length > 1 ? plotW / (pts.length - 1) : plotW;
    const labelEvery = Math.max(1, Math.ceil(pts.length / 5));

    pts.forEach((p, i) => {
      if (i % labelEvery === 0 || i === pts.length - 1) {
        const x = pts.length === 1 ? pad.left + plotW / 2 : pad.left + i * stepX;
        ctx.fillText(p.time, x, pad.top + plotH + 8);
      }
    });

    // Gambar 5 garis seri sensor
    seriesList.forEach(({ key, color }) => {
      ctx.strokeStyle = color;
      ctx.lineWidth = 2;
      ctx.lineJoin = "round";
      ctx.lineCap = "round";
      ctx.beginPath();

      let started = false;
      let lastX = null;
      let lastY = null;

      pts.forEach((p, i) => {
        if (p[key] === null || p[key] === undefined) {
          started = false;
          return;
        }
        const val = Math.max(0, Math.min(100, Number(p[key])));
        const x = pts.length === 1 ? pad.left + plotW / 2 : pad.left + i * stepX;
        const y = pad.top + plotH - (val / 100) * plotH;
        if (!started) {
          ctx.moveTo(x, y);
          started = true;
        } else {
          ctx.lineTo(x, y);
        }
        lastX = x;
        lastY = y;
      });
      ctx.stroke();

      if (lastX !== null && lastY !== null) {
        ctx.fillStyle = color;
        ctx.beginPath();
        ctx.arc(lastX, lastY, 3.2, 0, Math.PI * 2);
        ctx.fill();
      }
    });

    // Crosshair hover
    if (hoveredChartIndex >= 0 && hoveredChartIndex < pts.length) {
      const hx =
        pts.length === 1
          ? pad.left + plotW / 2
          : pad.left + hoveredChartIndex * stepX;
      const pt = pts[hoveredChartIndex];

      ctx.save();
      ctx.strokeStyle = colText;
      ctx.globalAlpha = 0.3;
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(hx, pad.top);
      ctx.lineTo(hx, pad.top + plotH);
      ctx.stroke();
      ctx.restore();

      seriesList.forEach(({ key, color }) => {
        if (pt[key] === null || pt[key] === undefined) return;
        const hy = pad.top + plotH - (Math.max(0, Math.min(100, Number(pt[key]))) / 100) * plotH;
        ctx.fillStyle = color;
        ctx.beginPath();
        ctx.arc(hx, hy, 4, 0, Math.PI * 2);
        ctx.fill();
      });

      if (el.chartTooltip) {
        const fmt = (v, unit, dec = 0) => (v === null || v === undefined ? "--" : `${Number(v).toFixed(dec)} ${unit}`);
        el.chartTooltip.hidden = false;
        el.chartTooltip.innerHTML =
          `<div><strong>${pt.time}</strong></div>` +
          `<div>Tanah: ${fmt(pt.soil, "%")}</div>` +
          `<div>Air: ${fmt(pt.tankLevel, "%")}</div>` +
          `<div>Suhu: ${fmt(pt.temperature, "&deg;C", 1)}</div>` +
          `<div>Udara: ${fmt(pt.humidity, "%RH", 1)}</div>` +
          `<div>Cahaya: ${fmt(pt.light, "%")}</div>`;
      }
    } else if (el.chartTooltip) {
      el.chartTooltip.hidden = true;
    }
  }

  // =========================================================================
  // RENDER ANTARMUKA PENGGUNA
  // =========================================================================
  function renderOledPreview() {
    if (!el.oledScreenPreview) return;

    if (!state.connected || !state.hasData) {
      el.oledStatusTag.textContent = "OFFLINE";
      el.oledScreenPreview.textContent = [
        "ESP32 TIDAK TERHUBUNG",
        `Target: ${state.espIp}`,
        "Menunggu respons",
        "GET /api/status ...",
      ].join("\n");
      return;
    }

    el.oledStatusTag.textContent = state.oledActive ? "I2C AKTIF" : "I2C OFF";
    const rssiText = state.rssi !== null && state.rssi !== 0 ? `${state.rssi}dBm` : "";
    const tnh = state.sensors.soil !== null ? String(Math.round(state.sensors.soil)).padStart(3, " ") + "%" : " --";
    const air = state.sensors.tankLevel !== null ? String(Math.round(state.sensors.tankLevel)).padStart(3, " ") + "%" : " --";
    const suhu = state.sensors.temperature !== null ? state.sensors.temperature.toFixed(1) + "C" : " -- ";
    const rh = state.sensors.humidity !== null ? Math.round(state.sensors.humidity) + "%" : "--";
    const chya = state.sensors.light !== null ? String(Math.round(state.sensors.light)).padStart(3, " ") + "%" : " --";
    const pmp = state.actuators.pump ? "ON " : "OFF";
    const grw = state.actuators.growLight ? "ON " : "OFF";

    el.oledScreenPreview.textContent = [
      "GREENHOUSE ESP32 V4",
      `IP: ${state.espIp}`,
      `AP:${state.apIp} ${rssiText}`.trim(),
      `Tnh:${tnh} Air:${air}`,
      `Suhu:${suhu} RH:${rh}`,
      `Cahaya:${chya}`,
      `Pmp:${pmp} Grw:${grw}`,
      `${(state.mode || "AUTO").padEnd(6, " ")} | ${state.alertLevel}`,
    ].join("\n");
  }

  function updateActuatorButton(button, isOn, enabled, isAlert = false) {
    button.disabled = !enabled;
    button.classList.toggle("on", enabled && isOn);
    button.classList.toggle("alert", isAlert);
    button.setAttribute("aria-pressed", String(enabled && isOn));
    const label = button.querySelector(".act-state");
    if (label) label.textContent = enabled ? (isOn ? "ON" : "OFF") : "--";
  }

  function render() {
    const isLive = state.connected && state.hasData;

    // 1) Topbar Connection Badge & Meta
    el.connectionBadge.className = "conn-badge";
    if (isLive) {
      el.connectionBadge.classList.add("online");
      el.connectionText.textContent = "TERHUBUNG KE ESP32";
      el.deviceInfoText.textContent =
        state.rssi !== null && state.rssi !== 0
          ? `${state.espIp} | ${state.rssi} dBm`
          : `${state.espIp} (AP)`;
      el.connHelperText.textContent = `Tersambung ke http://${state.espIp}/api/status (pembaruan otomatis tiap 2 detik).`;
    } else if (state.connecting) {
      el.connectionBadge.classList.add("connecting");
      el.connectionText.textContent = "MENGHUBUNGKAN";
      el.deviceInfoText.textContent = `Memanggil ${state.espIp}...`;
      el.connHelperText.textContent = `Mencoba membaca data dari http://${state.espIp}/api/status...`;
    } else {
      el.connectionBadge.classList.add("offline");
      el.connectionText.textContent = "TERPUTUS";
      el.deviceInfoText.textContent = `Tidak terjangkau (${state.espIp})`;
      el.connHelperText.textContent = `Pastikan laptop/HP terhubung ke Wi-Fi yang sama dengan ESP32 atau ke AP SmartGreenhouse-ESP32 (192.168.4.1).`;
    }
    el.lastUpdateText.textContent = state.lastSyncTime;

    // 2) Status Banner
    el.statusBanner.className = `status-banner ${isLive ? state.alertLevel : "OFFLINE"}`;
    el.statusIcon.textContent = !isLive
      ? "OFFLINE"
      : state.alertLevel === "CRITICAL"
      ? "KRITIS"
      : state.alertLevel === "ACTIVE"
      ? "AKTIF"
      : "NORMAL";
    el.systemStatusText.textContent = state.systemStatus;
    el.currentModeBadge.textContent = isLive && state.mode ? state.mode : "--";

    // 3) 5 Sensor Inti (tampilkan "--" jika tidak ada data masuk)
    el.telemetryFrame.classList.toggle("is-offline", !isLive);

    const s = state.sensors;
    const showSoil = isLive && s.soil !== null;
    const showTank = isLive && s.tankLevel !== null;
    const showTemp = isLive && s.temperature !== null;
    const showHum = isLive && s.humidity !== null;
    const showLight = isLive && s.light !== null;

    el.valSoil.textContent = showSoil ? Math.round(s.soil) : "--";
    el.valTank.textContent = showTank ? Math.round(s.tankLevel) : "--";
    el.valTemp.textContent = showTemp ? s.temperature.toFixed(1) : "--";
    el.valHum.textContent = showHum ? s.humidity.toFixed(1) : "--";
    el.valLight.textContent = showLight ? Math.round(s.light) : "--";

    el.barSoil.style.width = showSoil ? `${Math.max(0, Math.min(100, s.soil))}%` : "0%";
    el.barTank.style.width = showTank ? `${Math.max(0, Math.min(100, s.tankLevel))}%` : "0%";
    el.barTemp.style.width = showTemp ? `${Math.max(0, Math.min(100, (s.temperature / 50) * 100))}%` : "0%";
    el.barHum.style.width = showHum ? `${Math.max(0, Math.min(100, s.humidity))}%` : "0%";
    el.barLight.style.width = showLight ? `${Math.max(0, Math.min(100, s.light))}%` : "0%";

    el.markSoil.style.left = `${Math.max(0, Math.min(100, state.thresholds.minSoil))}%`;
    el.markTank.style.left = "15%";
    el.markTemp.style.left = `${Math.max(0, Math.min(100, (state.thresholds.maxTemp / 50) * 100))}%`;
    el.markLight.style.left = `${Math.max(0, Math.min(100, state.thresholds.minLight))}%`;

    el.noteSoil.textContent = `Batas penyiraman: < ${state.thresholds.minSoil}%`;
    el.noteTemp.innerHTML = `Batas suhu tinggi: &gt; ${state.thresholds.maxTemp.toFixed(1)} &deg;C`;
    el.noteLight.textContent = `Batas grow light: < ${state.thresholds.minLight}%`;

    if (state.soilPin === 34) {
      el.soilSourceTag.textContent = "PROBE / GPIO 34";
    } else if (state.soilPin === 35) {
      el.soilSourceTag.textContent = "POT / GPIO 35";
    } else {
      el.soilSourceTag.textContent = "GPIO 34 / 35";
    }

    if (!isLive) {
      el.tankStateBadge.textContent = "TIDAK ADA DATA";
      el.tankStateBadge.className = "inline-state mono";
    } else if (!showTank) {
      el.tankStateBadge.textContent = "SENSOR N/A";
      el.tankStateBadge.className = "inline-state mono warn";
    } else if (s.tankLevel < 15) {
      el.tankStateBadge.textContent = "AIR HABIS (CUT-OFF)";
      el.tankStateBadge.className = "inline-state mono warn";
    } else if (s.tankLevel < 30) {
      el.tankStateBadge.textContent = "SEGERA ISI";
      el.tankStateBadge.className = "inline-state mono warn";
    } else {
      el.tankStateBadge.textContent = "AIR AMAN";
      el.tankStateBadge.className = "inline-state mono ok";
    }

    // 4) Kunci seluruh kontrol saat tidak ada data / ESP32 terputus
    el.actuatorPanel.classList.toggle("is-locked", !isLive);
    el.btnModeAuto.disabled = !isLive;
    el.btnModeManual.disabled = !isLive;
    el.btnModeAuto.classList.toggle("active", isLive && state.mode === "AUTO");
    el.btnModeManual.classList.toggle("active", isLive && state.mode === "MANUAL");

    if (!isLive) {
      el.modeHint.textContent =
        "Kontrol dinonaktifkan karena tidak ada data yang masuk dari ESP32. Hubungkan perangkat terlebih dahulu.";
    } else if (state.mode === "AUTO") {
      el.modeHint.innerHTML =
        "Mode <strong>AUTO</strong> aktif: pompa, grow light, indikator suhu, dan alarm bekerja otomatis berdasarkan 5 sensor inti.";
    } else {
      el.modeHint.innerHTML =
        "Mode <strong>MANUAL</strong> aktif: kendali langsung dari Web atau Button1-4. Proteksi pompa kering (&lt; 15%) tetap berlaku.";
    }

    const pumpBlockedByEmptyTank = isLive && state.sensors.lowTankAlert;
    el.pumpDescText.textContent = pumpBlockedByEmptyTank
      ? "Proteksi aktif: air wadah < 15%, pompa dipaksa OFF untuk mencegah kerusakan."
      : "Aktif otomatis saat tanah kering dan air wadah >= 15%.";

    updateActuatorButton(el.btnActPump, state.actuators.pump, isLive && !pumpBlockedByEmptyTank);
    if (pumpBlockedByEmptyTank) {
      el.btnActPump.querySelector(".act-state").textContent = "CUT-OFF";
    }
    updateActuatorButton(el.btnActGrow, state.actuators.growLight, isLive);
    updateActuatorButton(el.btnActFan, state.actuators.fan, isLive);
    updateActuatorButton(el.btnActBuzzer, state.actuators.buzzer, isLive, true);

    el.led4Indicator.className = `act-badge mono ${isLive ? "on" : "off"}`;
    el.led4Indicator.textContent = isLive ? "ONLINE" : "OFFLINE";

    // Threshold form
    el.inpMinSoil.disabled = !isLive;
    el.inpMaxTemp.disabled = !isLive;
    el.inpMinLight.disabled = !isLive;
    el.btnSaveThreshold.disabled = !isLive;

    if (isLive && !isEditingThreshold) {
      el.inpMinSoil.value = state.thresholds.minSoil;
      el.inpMaxTemp.value = state.thresholds.maxTemp.toFixed(1);
      el.inpMinLight.value = state.thresholds.minLight;
    } else if (!isLive && !state.hasData) {
      el.inpMinSoil.value = "";
      el.inpMaxTemp.value = "";
      el.inpMinLight.value = "";
    }

    // Export CSV aktif hanya bila sudah ada data rekaman asli dari ESP32
    el.btnExportCsv.disabled = state.csvLogs.length === 0;

    renderOledPreview();
    drawChart();
  }

  // =========================================================================
  // LOOP POLLING LIVE ESP32
  // =========================================================================
  function startPolling() {
    if (pollTimer) clearInterval(pollTimer);
    state.connecting = true;
    render();
    fetchEspStatus();
    pollTimer = setInterval(fetchEspStatus, POLL_INTERVAL_MS);
  }

  function connectToIp(ip) {
    const clean = ip.trim();
    if (!clean) return;
    state.espIp = clean;
    try {
      localStorage.setItem("gh_esp_ip", clean);
    } catch (_e) {}
    state.hasData = false;
    state.connected = false;
    state.history = [];
    state.csvLogs = [];
    state.lastLoggedSignature = "";
    el.espIpInput.value = clean;
    startPolling();
  }

  // =========================================================================
  // EVENT LISTENERS
  // =========================================================================
  el.espConnectForm.addEventListener("submit", (e) => {
    e.preventDefault();
    connectToIp(el.espIpInput.value);
  });

  if (el.btnUseApIp) {
    el.btnUseApIp.addEventListener("click", () => connectToIp("192.168.4.1"));
  }

  if (el.btnExportCsv) {
    el.btnExportCsv.addEventListener("click", exportCsvLogs);
  }

  el.btnModeAuto.addEventListener("click", () => {
    if (!state.connected) return;
    sendEspControl({ mode: "AUTO" });
  });

  el.btnModeManual.addEventListener("click", () => {
    if (!state.connected) return;
    sendEspControl({ mode: "MANUAL" });
  });

  document.querySelectorAll(".act-toggle").forEach((btn) => {
    btn.addEventListener("click", () => {
      if (!state.connected || btn.disabled) return;
      const key = btn.dataset.actuator;
      if (!key) return;
      const nextVal = !state.actuators[key];
      sendEspControl({ mode: "MANUAL", [key]: String(nextVal) });
    });
  });

  [el.inpMinSoil, el.inpMaxTemp, el.inpMinLight].forEach((input) => {
    input.addEventListener("focus", () => {
      isEditingThreshold = true;
    });
    input.addEventListener("blur", () => {
      isEditingThreshold = false;
    });
  });

  el.thresholdForm.addEventListener("submit", (e) => {
    e.preventDefault();
    if (!state.connected) return;
    const minSoil = parseInt(el.inpMinSoil.value, 10);
    const maxTemp = parseFloat(el.inpMaxTemp.value);
    const minLight = parseInt(el.inpMinLight.value, 10);
    if (Number.isNaN(minSoil) || Number.isNaN(maxTemp) || Number.isNaN(minLight)) return;

    isEditingThreshold = false;
    sendEspThresholds({ minSoil, maxTemp, minLight });
  });

  if (el.btnThemeToggle) {
    el.btnThemeToggle.addEventListener("click", () => {
      const current = document.documentElement.getAttribute("data-theme") || "light";
      applyTheme(current === "dark" ? "light" : "dark");
    });
  }

  if (el.sensorChart) {
    el.sensorChart.addEventListener("mousemove", (e) => {
      const pts = state.history;
      if (!pts.length) return;
      const rect = el.sensorChart.getBoundingClientRect();
      const padLeft = 36;
      const padRight = 34;
      const plotW = rect.width - padLeft - padRight;
      const relX = e.clientX - rect.left - padLeft;
      if (relX < -8 || relX > plotW + 8) {
        hoveredChartIndex = -1;
      } else {
        const ratio = Math.max(0, Math.min(1, relX / Math.max(1, plotW)));
        hoveredChartIndex = Math.round(ratio * (pts.length - 1));
      }
      drawChart();
    });

    el.sensorChart.addEventListener("mouseleave", () => {
      hoveredChartIndex = -1;
      drawChart();
    });
  }

  window.addEventListener("resize", drawChart);

  // Inisialisasi awal: langsung mencoba baca live ESP32 tanpa data simulasi
  initTheme();
  el.espIpInput.value = state.espIp;
  startPolling();
})();
)GH_ASSET";

#endif // WEB_DASHBOARD_ASSETS_H
