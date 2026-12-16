(() => {
  "use strict";

  const POLL_INTERVAL_MS = 1000;
  const FETCH_TIMEOUT_MS = 3000;
  const MAX_FAIL_BEFORE_OFFLINE = 2;
  const MAX_HISTORY = 25;

  // Deteksi otomatis mode: Cloud Deploy (HTTPS / Vercel) vs Lokal ESP32 (HTTP / file://)
  const urlIpParam = new URLSearchParams(window.location.search).get("ip");
  const isCloudHosted = window.location.protocol === "https:";
  const isServedByEsp =
    !isCloudHosted &&
    window.location.protocol === "http:" &&
    Boolean(window.location.host) &&
    window.location.hostname !== "localhost" &&
    window.location.hostname !== "127.0.0.1";

  function resolveInitialIp() {
    if (isCloudHosted) return window.location.host;
    if (urlIpParam && urlIpParam.trim()) return urlIpParam.trim();
    if (isServedByEsp) return window.location.host;
    try {
      return localStorage.getItem("gh_esp_ip") || "192.168.4.1";
    } catch (_e) {
      return "192.168.4.1";
    }
  }

  // State murni Live (Cloud Vercel atau Lokal ESP32, tanpa data palsu)
  const state = {
    isCloud: isCloudHosted,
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
      rawSoil: null,
      rawTankMm: null,
    },
    actuators: {
      pump: false,
      growLight: false,
      fan: false, // Key JSON kompatibilitas PRD v2.0 -> Indikator Suhu Tinggi (LED4) & Servo Atap
      buzzer: false,
      roofOpen: false,
      roofAuto: true,
      roofDeg: 60,
      roofClosedDeg: 60,
      roofOpenDeg: 0,
    },
    thresholds: {
      minSoil: 30,
      stopSoil: 45,
      maxTemp: 31.0,
      minLight: 35,
      maxLightHours: 12.0,
    },
    agronomy: {
      profile: "CABAI",
      vpd: null,
      vpdZone: "N/A",
      vpdOffset: 0,
      effectiveMinSoil: 30,
      effectiveStopSoil: 45,
      lightHours: 0,
      maxLightHours: 12.0,
      lightRestActive: false,
    },
    ml: {
      samples: 0,
      slopePerMin: 0,
      timeToDryMin: null,
      trend: "KALIBRASI",
      zScore: 0,
      anomaly: false,
      anomalyReason: "NORMAL",
    },
    irrigation: {
      phase: "IDLE",
      pulseCount: 0,
      maxPulses: 3,
      phaseRemainSec: 0,
      soilGain: 0,
      fault: false,
      faultReason: "NORMAL",
    },
    analytics: {
      healthScore: 0,
      healthGrade: "--",
      advice: "Menunggu data ESP32...",
      wateringCount: 0,
      pumpSecTotal: 0,
      waterEstMl: 0,
      estCyclesLeft: -1,
      soilAdcDry: 2900,
      soilAdcWet: 1200,
      tankFullMm: 0,
      tankEmptyMm: 160,
    },
    edge: {
      mdns: "greenhouse.local",
      mdnsActive: false,
      apClients: 0,
      cloudBackoff: false,
      offlineReady: true,
    },
    lastMlAnomalyLogged: false,
    lastIrrFaultLogged: false,
    history: [],
    csvLogs: [],
    eventLogs: [],
    lastLoggedSignature: "",
  };

  let pollTimer = null;
  let isEditingThreshold = false;
  let isEditingRoofDeg = false;
  let hoveredChartIndex = -1;
  let isFetching = false;
  let consecutiveFailures = 0;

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
    btnUseMdns: document.getElementById("btnUseMdns"),
    btnUseApIp: document.getElementById("btnUseApIp"),
    btnExportCsv: document.getElementById("btnExportCsv"),
    connChannelLabel: document.getElementById("connChannelLabel"),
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

    valProfileBadge: document.getElementById("valProfileBadge"),
    noteProfile: document.getElementById("noteProfile"),
    valVpd: document.getElementById("valVpd"),
    vpdZoneBadge: document.getElementById("vpdZoneBadge"),
    noteVpd: document.getElementById("noteVpd"),
    valLightPhase: document.getElementById("valLightPhase"),
    lightPhaseBadge: document.getElementById("lightPhaseBadge"),
    noteLightPhase: document.getElementById("noteLightPhase"),
    profileButtons: Array.from(document.querySelectorAll(".profile-btn")),

    valMlTtd: document.getElementById("valMlTtd"),
    mlTrendBadge: document.getElementById("mlTrendBadge"),
    noteMlSlope: document.getElementById("noteMlSlope"),
    valMlZscore: document.getElementById("valMlZscore"),
    mlAnomalyBadge: document.getElementById("mlAnomalyBadge"),
    noteMlAnomaly: document.getElementById("noteMlAnomaly"),

    valHealthScore: document.getElementById("valHealthScore"),
    healthGradeBadge: document.getElementById("healthGradeBadge"),
    noteHealthAdvice: document.getElementById("noteHealthAdvice"),
    valWaterStats: document.getElementById("valWaterStats"),
    estCyclesBadge: document.getElementById("estCyclesBadge"),
    noteWaterMl: document.getElementById("noteWaterMl"),

    calibRawReadout: document.getElementById("calibRawReadout"),
    btnCalibDry: document.getElementById("btnCalibDry"),
    btnCalibWet: document.getElementById("btnCalibWet"),
    btnCalibReset: document.getElementById("btnCalibReset"),

    calibTankReadout: document.getElementById("calibTankReadout"),
    btnCalibTankFull: document.getElementById("btnCalibTankFull"),
    btnCalibTankEmpty: document.getElementById("btnCalibTankEmpty"),
    btnCalibTankReset: document.getElementById("btnCalibTankReset"),

    calibRoofReadout: document.getElementById("calibRoofReadout"),
    btnCalibRoofClosed: document.getElementById("btnCalibRoofClosed"),
    btnCalibRoofOpen: document.getElementById("btnCalibRoofOpen"),
    btnCalibRoofReset: document.getElementById("btnCalibRoofReset"),

    oledStatusTag: document.getElementById("oledStatusTag"),
    oledScreenPreview: document.getElementById("oledScreenPreview"),
    eventLogList: document.getElementById("eventLogList"),

    actuatorPanel: document.getElementById("actuatorPanel"),
    btnModeAuto: document.getElementById("btnModeAuto"),
    btnModeManual: document.getElementById("btnModeManual"),
    modeHint: document.getElementById("modeHint"),

    btnActPump: document.getElementById("btnActPump"),
    btnResetIrrFault: document.getElementById("btnResetIrrFault"),
    irrStatusRow: document.getElementById("irrStatusRow"),
    btnActGrow: document.getElementById("btnActGrow"),
    btnActFan: document.getElementById("btnActFan"),
    inpRoofDeg: document.getElementById("inpRoofDeg"),
    roofDegVal: document.getElementById("roofDegVal"),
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
    if (state.isCloud) {
      return ""; // Relative path ke Vercel Serverless API (/api/status, /api/control, /api/threshold)
    }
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

  function applyStatusPayload(data) {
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
    state.sensors.rawSoil = parseOptionalNumber(data.sensors.rawSoil);
    state.sensors.rawTankMm = parseOptionalNumber(data.sensors.rawTankMm);

    if (data.actuators) {
      state.actuators.pump = Boolean(data.actuators.pump);
      state.actuators.growLight = Boolean(data.actuators.growLight);
      state.actuators.fan = Boolean(data.actuators.fan);
      state.actuators.buzzer = Boolean(data.actuators.buzzer);
      state.actuators.roofOpen = Boolean(
        data.actuators.roofOpen !== undefined ? data.actuators.roofOpen : data.actuators.fan
      );
      state.actuators.roofAuto =
        data.actuators.roofAuto !== undefined ? Boolean(data.actuators.roofAuto) : state.mode === "AUTO";
      state.actuators.roofClosedDeg = parseOptionalNumber(data.actuators.roofClosedDeg) ?? 60;
      state.actuators.roofOpenDeg = parseOptionalNumber(data.actuators.roofOpenDeg) ?? 0;
      state.actuators.roofDeg =
        parseOptionalNumber(data.actuators.roofDeg) ??
        (state.actuators.roofOpen ? state.actuators.roofOpenDeg : state.actuators.roofClosedDeg);
    }

    if (data.thresholds && !isEditingThreshold) {
      state.thresholds.maxTemp = parseOptionalNumber(data.thresholds.maxTemp) ?? 31.0;
      state.thresholds.minSoil = parseOptionalNumber(data.thresholds.minSoil) ?? 30;
      state.thresholds.stopSoil =
        parseOptionalNumber(data.thresholds.stopSoil) ?? Math.min(98, state.thresholds.minSoil + 15);
      state.thresholds.minLight = parseOptionalNumber(data.thresholds.minLight) ?? 35;
      state.thresholds.maxLightHours = parseOptionalNumber(data.thresholds.maxLightHours) ?? 12.0;
    }

    if (data.agronomy && typeof data.agronomy === "object") {
      state.agronomy.profile = String(data.agronomy.profile || "CABAI").toUpperCase();
      state.agronomy.vpd = parseOptionalNumber(data.agronomy.vpd);
      state.agronomy.vpdZone = data.agronomy.vpdZone || "N/A";
      state.agronomy.vpdOffset = parseOptionalNumber(data.agronomy.vpdOffset) ?? 0;
      state.agronomy.effectiveMinSoil =
        parseOptionalNumber(data.agronomy.effectiveMinSoil) ?? state.thresholds.minSoil;
      state.agronomy.effectiveStopSoil =
        parseOptionalNumber(data.agronomy.effectiveStopSoil) ?? state.thresholds.stopSoil;
      state.agronomy.lightHours = parseOptionalNumber(data.agronomy.lightHours) ?? 0;
      state.agronomy.maxLightHours =
        parseOptionalNumber(data.agronomy.maxLightHours) ?? state.thresholds.maxLightHours;
      state.agronomy.lightRestActive = Boolean(data.agronomy.lightRestActive);
    } else if (state.sensors.temperature !== null && state.sensors.humidity !== null) {
      // Fallback kalkulasi Tetens di browser jika ESP32 belum di-flash ulang
      const t = state.sensors.temperature;
      const rh = state.sensors.humidity;
      const svp = 0.6108 * Math.exp((17.27 * t) / (t + 237.3));
      const vpd = Math.max(0, svp * (1 - rh / 100));
      const offset = vpd > 1.5 ? 5 : vpd < 0.4 ? -3 : 0;
      state.agronomy.vpd = Number(vpd.toFixed(2));
      state.agronomy.vpdZone = vpd > 1.5 ? "HIGH_STRESS" : vpd < 0.4 ? "LOW_HUMID" : "IDEAL";
      state.agronomy.vpdOffset = offset;
      state.agronomy.effectiveMinSoil = Math.max(5, Math.min(95, state.thresholds.minSoil + offset));
      state.agronomy.effectiveStopSoil = Math.max(
        state.agronomy.effectiveMinSoil + 3,
        Math.min(98, state.thresholds.stopSoil + offset)
      );
    } else {
      state.agronomy.vpd = null;
      state.agronomy.vpdZone = "N/A";
      state.agronomy.vpdOffset = 0;
    }

    if (data.ml && typeof data.ml === "object") {
      state.ml.samples = parseOptionalNumber(data.ml.samples) ?? 0;
      state.ml.slopePerMin = parseOptionalNumber(data.ml.slopePerMin) ?? 0;
      state.ml.timeToDryMin = parseOptionalNumber(data.ml.timeToDryMin);
      state.ml.trend = data.ml.trend || "KALIBRASI";
      state.ml.zScore = parseOptionalNumber(data.ml.zScore) ?? 0;
      state.ml.anomaly = Boolean(data.ml.anomaly);
      state.ml.anomalyReason = data.ml.anomalyReason || "NORMAL";
    } else {
      // Fallback Online Linear Regression + Z-Score di browser bila ESP32 belum di-flash ulang
      const validPts = state.history.filter((p) => p.soil !== null);
      state.ml.samples = validPts.length;
      if (validPts.length >= 5 && state.sensors.soil !== null) {
        const vals = validPts.map((p) => p.soil);
        const prev = vals.slice(0, -1);
        const mean = prev.reduce((a, b) => a + b, 0) / prev.length;
        const sd = Math.sqrt(prev.reduce((a, b) => a + (b - mean) ** 2, 0) / prev.length);
        const delta = state.sensors.soil - mean;
        const z = delta / Math.max(2, sd);
        state.ml.zScore = Number(z.toFixed(2));
        state.ml.anomaly = Math.abs(z) >= 3 && Math.abs(delta) >= 15;
        state.ml.anomalyReason = state.ml.anomaly
          ? delta < 0
            ? "DROP MENDADAK (Cek probe tercabut/longgar)"
            : "LONJAKAN MENDADAK (Cek kabel/korsleting probe)"
          : "NORMAL";
        const n = vals.length;
        const mx = (n - 1) / 2;
        const my = vals.reduce((a, b) => a + b, 0) / n;
        let num = 0;
        let den = 0;
        for (let i = 0; i < n; i++) {
          num += (i - mx) * (vals[i] - my);
          den += (i - mx) ** 2;
        }
        const slopePerMin = (den > 0 ? num / den : 0) * (60000 / POLL_INTERVAL_MS);
        state.ml.slopePerMin = Number(slopePerMin.toFixed(2));
        const effMin = state.agronomy.effectiveMinSoil ?? state.thresholds.minSoil;
        if (state.sensors.soil <= effMin) {
          state.ml.trend = "SUDAH_KERING";
          state.ml.timeToDryMin = 0;
        } else if (slopePerMin < -0.05) {
          state.ml.trend = "MENGERING";
          state.ml.timeToDryMin = Math.min(999, Math.max(0.1, (state.sensors.soil - effMin) / -slopePerMin));
        } else if (slopePerMin > 0.15) {
          state.ml.trend = "MEMBASAH";
          state.ml.timeToDryMin = null;
        } else {
          state.ml.trend = "STABIL";
          state.ml.timeToDryMin = null;
        }
      }
    }

    if (state.ml.anomaly && !state.lastMlAnomalyLogged) {
      pushEventLog(`ANOMALI ML (Z=${state.ml.zScore.toFixed(2)}): ${state.ml.anomalyReason}`, "CRITICAL");
      state.lastMlAnomalyLogged = true;
    } else if (!state.ml.anomaly) {
      state.lastMlAnomalyLogged = false;
    }

    if (data.irrigation && typeof data.irrigation === "object") {
      state.irrigation.phase = data.irrigation.phase || "IDLE";
      state.irrigation.pulseCount = parseOptionalNumber(data.irrigation.pulseCount) ?? 0;
      state.irrigation.maxPulses = parseOptionalNumber(data.irrigation.maxPulses) ?? 3;
      state.irrigation.phaseRemainSec = parseOptionalNumber(data.irrigation.phaseRemainSec) ?? 0;
      state.irrigation.soilGain = parseOptionalNumber(data.irrigation.soilGain) ?? 0;
      state.irrigation.fault = Boolean(data.irrigation.fault);
      state.irrigation.faultReason = data.irrigation.faultReason || "NORMAL";
    }

    if (state.irrigation.fault && !state.lastIrrFaultLogged) {
      pushEventLog(`FAULT-LOCK IRIGASI: ${state.irrigation.faultReason}`, "CRITICAL");
      state.lastIrrFaultLogged = true;
    } else if (!state.irrigation.fault) {
      state.lastIrrFaultLogged = false;
    }

    if (data.analytics && typeof data.analytics === "object") {
      state.analytics.healthScore = parseOptionalNumber(data.analytics.healthScore) ?? 0;
      state.analytics.healthGrade = data.analytics.healthGrade || "--";
      state.analytics.advice = data.analytics.advice || "Kondisi terpantau";
      state.analytics.wateringCount = parseOptionalNumber(data.analytics.wateringCount) ?? 0;
      state.analytics.pumpSecTotal = parseOptionalNumber(data.analytics.pumpSecTotal) ?? 0;
      state.analytics.waterEstMl = parseOptionalNumber(data.analytics.waterEstMl) ?? 0;
      state.analytics.estCyclesLeft = parseOptionalNumber(data.analytics.estCyclesLeft) ?? -1;
      state.analytics.soilAdcDry = parseOptionalNumber(data.analytics.soilAdcDry) ?? 2900;
      state.analytics.soilAdcWet = parseOptionalNumber(data.analytics.soilAdcWet) ?? 1200;
      state.analytics.tankFullMm = parseOptionalNumber(data.analytics.tankFullMm) ?? 0;
      state.analytics.tankEmptyMm = parseOptionalNumber(data.analytics.tankEmptyMm) ?? 160;
    }

    if (data.edge && typeof data.edge === "object") {
      state.edge.mdns = data.edge.mdns || "greenhouse.local";
      state.edge.mdnsActive = Boolean(data.edge.mdnsActive);
      state.edge.apClients = parseOptionalNumber(data.edge.apClients) ?? 0;
      state.edge.cloudBackoff = Boolean(data.edge.cloudBackoff);
      state.edge.offlineReady = data.edge.offlineReady !== false;
    }

    if (wasDisconnected) {
      pushEventLog(`Terhubung ke ESP32 (${data.ip || state.espIp}). Menerima data sensor.`, "NORMAL");
    }

    recordHistoryPoint(state.lastSyncTime);
    trackStateTransitions();
    render();
  }

  async function fetchEspStatus() {
    if (isFetching) return;
    isFetching = true;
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
      consecutiveFailures = 0;
      applyStatusPayload(data);
    } catch (_err) {
      clearTimeout(timeoutId);
      consecutiveFailures++;
      if (!state.hasData || consecutiveFailures >= MAX_FAIL_BEFORE_OFFLINE) {
        setOfflineState(
          state.hasData
            ? `KONEKSI TERPUTUS - Tidak ada data baru dari ${state.espIp}`
            : `TIDAK ADA DATA - Gagal menjangkau ESP32 di ${state.espIp}`
        );
      }
    } finally {
      isFetching = false;
    }
  }

  async function sendEspControl(params) {
    if (!state.connected || !state.hasData) return;
    const query = new URLSearchParams(params).toString();
    try {
      const response = await fetch(`${getEspBaseUrl()}/api/control?${query}`, {
        method: "POST",
        cache: "no-store",
      });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      // 1 round-trip langsung pakai JSON respons dari ESP32 (2x lebih cepat)
      const data = await response.json();
      applyStatusPayload(data);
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
        cache: "no-store",
      });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      if (params.calibSoil) {
        pushEventLog(`Kalibrasi probe tanah (${params.calibSoil.toUpperCase()}) tersimpan permanen ke NVS.`, "NORMAL");
      } else if (params.calibTank) {
        pushEventLog(`Kalibrasi level air HC-SR04 (${params.calibTank.toUpperCase()}) tersimpan permanen ke NVS.`, "NORMAL");
      } else if (params.profile) {
        pushEventLog(`Profil tanaman diubah ke ${params.profile} (tersimpan di NVS).`, "NORMAL");
      } else {
        pushEventLog(
          `Threshold NVS diperbarui: Tanah < ${params.minSoil}%, Suhu > ${params.maxTemp} C, Cahaya < ${params.minLight}%`,
          "NORMAL"
        );
      }
      const data = await response.json();
      applyStatusPayload(data);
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
      profile: state.agronomy.profile,
      soil: state.sensors.soil,
      effMinSoil: state.agronomy.effectiveMinSoil,
      tankLevel: state.sensors.tankLevel,
      temperature: state.sensors.temperature,
      humidity: state.sensors.humidity,
      vpd: state.agronomy.vpd,
      light: state.sensors.light,
      lightHours: state.agronomy.lightHours,
      mlSlope: state.ml.slopePerMin,
      mlTtd: state.ml.timeToDryMin,
      mlZScore: state.ml.zScore,
      mlAnomaly: state.ml.anomaly ? state.ml.anomalyReason : "NORMAL",
      healthScore: state.analytics.healthScore,
      healthGrade: state.analytics.healthGrade,
      wateringCount: state.analytics.wateringCount,
      waterEstMl: state.analytics.waterEstMl,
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
      "Profil Tanaman",
      "Kelembapan Tanah (%)",
      "Ambang Efektif VPD (%)",
      "Level Air Wadah (%)",
      "Suhu Udara (C)",
      "Kelembapan Udara (%RH)",
      "VPD (kPa)",
      "Intensitas Cahaya (%)",
      "Jam Terang Harian",
      "ML Laju Tanah (%/mnt)",
      "ML Prediksi Kering (mnt)",
      "ML Z-Score",
      "ML Deteksi Anomali",
      "Plant Health Score",
      "Grade",
      "Total Siram",
      "Estimasi Air (mL)",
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
        r.profile || "CABAI",
        fmt(r.soil, 0),
        fmt(r.effMinSoil, 0),
        fmt(r.tankLevel, 0),
        fmt(r.temperature, 1),
        fmt(r.humidity, 1),
        fmt(r.vpd, 2),
        fmt(r.light, 0),
        fmt(r.lightHours, 2),
        fmt(r.mlSlope, 2),
        fmt(r.mlTtd, 1),
        fmt(r.mlZScore, 2),
        escapeCsv(r.mlAnomaly || "NORMAL"),
        fmt(r.healthScore, 0),
        r.healthGrade || "--",
        fmt(r.wateringCount, 0),
        fmt(r.waterEstMl, 0),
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
      state.actuators.roofDeg,
      state.actuators.buzzer,
      state.sensors.lowTankAlert,
    ].join("|");

    if (sig === state.lastLoggedSignature) return;
    state.lastLoggedSignature = sig;

    const activeList = [];
    if (state.actuators.pump) activeList.push("Pompa ON");
    if (state.actuators.growLight) activeList.push("GrowLight ON");
    if (state.actuators.fan || state.actuators.roofDeg !== state.actuators.roofClosedDeg) {
      activeList.push(`Atap ${state.actuators.roofDeg}°`);
    }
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
    const vpdTxt = state.agronomy.vpd !== null ? state.agronomy.vpd.toFixed(2) : "--";
    const irr = state.irrigation;
    const pmp = irr.fault ? "FLT" : irr.phase === "PULSING" ? "PLS" : irr.phase === "SOAKING" ? "RSP" : state.actuators.pump ? "ON " : "OFF";
    const grw = state.actuators.growLight ? "ON " : "OFF";
    const roofDeg = Math.round(
      state.actuators.roofDeg ?? (state.actuators.fan ? state.actuators.roofOpenDeg : state.actuators.roofClosedDeg)
    );

    el.oledScreenPreview.textContent = [
      `GH V2 [${(state.agronomy.profile || "CABAI").slice(0, 7)}]`,
      `IP:${state.espIp}`,
      state.edge.mdnsActive ? state.edge.mdns : `AP:${state.apIp} ${rssiText}`.trim(),
      `Tnh:${tnh} Air:${air}`,
      `${suhu} ${rh} VPD:${vpdTxt}`,
      `C:${chya} Skor:${String(Math.round(state.analytics.healthScore || 0)).padStart(3, " ")}(${state.analytics.healthGrade})`,
      `P:${pmp} G:${grw} R:${String(roofDeg).padStart(3, " ")}`,
      `${(state.mode || "AUTO").padEnd(6, " ")}|${(state.alertLevel || "NORM").slice(0, 4).padEnd(4, " ")}|AP:${state.edge.apClients}`,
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

    if (el.connChannelLabel) {
      el.connChannelLabel.textContent = state.isCloud ? "CLOUD VERCEL API" : "LIVE ESP32 HTTP API";
    }
    if (el.espConnectForm) {
      el.espConnectForm.hidden = state.isCloud;
    }

    // 1) Topbar Connection Badge & Meta
    el.connectionBadge.className = "conn-badge";
    if (isLive) {
      el.connectionBadge.classList.add("online");
      el.connectionText.textContent = state.isCloud ? "TERHUBUNG (CLOUD)" : "TERHUBUNG KE ESP32";
      el.deviceInfoText.textContent = state.isCloud
        ? `Cloud: ${window.location.host}`
        : state.rssi !== null && state.rssi !== 0
        ? `${state.espIp} | ${state.rssi} dBm`
        : `${state.espIp} (AP)`;
      el.connHelperText.textContent = state.isCloud
        ? `Pantauan jarak jauh aktif melalui ${window.location.origin}/api/status (pembaruan tiap 1 detik).`
        : `Tersambung ke http://${state.espIp}/api/status (pembaruan otomatis tiap 1 detik).`;
    } else if (state.connecting) {
      el.connectionBadge.classList.add("connecting");
      el.connectionText.textContent = "MENGHUBUNGKAN";
      el.deviceInfoText.textContent = state.isCloud ? "Cloud Relay..." : `Memanggil ${state.espIp}...`;
      el.connHelperText.textContent = state.isCloud
        ? "Memeriksa data terbaru ESP32 dari Cloud..."
        : `Mencoba membaca data dari http://${state.espIp}/api/status...`;
    } else {
      el.connectionBadge.classList.add("offline");
      el.connectionText.textContent = "TERPUTUS";
      el.deviceInfoText.textContent = state.isCloud ? "ESP32 Offline di Cloud" : `Tidak terjangkau (${state.espIp})`;
      el.connHelperText.textContent = state.isCloud
        ? "ESP32 belum mengirim data ke Cloud. Pastikan ESP32 terhubung ke Wi-Fi yang memiliki akses internet."
        : "Pastikan laptop/HP terhubung ke Wi-Fi yang sama dengan ESP32 atau ke AP SmartGreenhouse-ESP32 (192.168.4.1).";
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

    const ag = state.agronomy;
    const effMin = ag.effectiveMinSoil ?? state.thresholds.minSoil;
    const effStop = ag.effectiveStopSoil ?? state.thresholds.stopSoil;

    el.markSoil.style.left = `${Math.max(0, Math.min(100, effMin))}%`;
    el.markTank.style.left = "15%";
    el.markTemp.style.left = `${Math.max(0, Math.min(100, (state.thresholds.maxTemp / 50) * 100))}%`;
    el.markLight.style.left = `${Math.max(0, Math.min(100, state.thresholds.minLight))}%`;

    el.noteSoil.textContent =
      ag.vpdOffset !== 0
        ? `Ambang adaptif VPD: < ${effMin}% (${ag.vpdOffset > 0 ? "+" : ""}${ag.vpdOffset}%) -> stop >= ${effStop}%`
        : `Batas siram: < ${effMin}% -> stop >= ${effStop}%`;
    el.noteTank.textContent =
      isLive && showTank && s.rawTankMm
        ? `Proteksi pompa kering: < 15% • Jarak HC-SR04: ${(s.rawTankMm / 10).toFixed(1)} cm`
        : "Proteksi pompa kering: < 15% (pompa dipaksa OFF) • Jarak: -- cm";
    el.noteTemp.innerHTML = `Batas suhu tinggi: &gt; ${state.thresholds.maxTemp.toFixed(1)} &deg;C`;
    el.noteLight.textContent = ag.lightRestActive
      ? "Fase gelap istirahat aktif (kuota terang terpenuhi)"
      : `Batas grow light: < ${state.thresholds.minLight}%`;

    // 3B) Agronomy Decision Engine Strip (Opsi 1)
    if (el.valProfileBadge) {
      el.valProfileBadge.textContent = isLive ? ag.profile : "--";
      el.valProfileBadge.className = `inline-state mono ${isLive ? "ok" : ""}`;
    }
    if (el.noteProfile) {
      el.noteProfile.textContent = isLive
        ? `Target tanah: mulai < ${effMin}% -> stop >= ${effStop}%`
        : "Menunggu profil tanaman dari NVS ESP32...";
    }
    if (el.valVpd && el.vpdZoneBadge && el.noteVpd) {
      const showVpd = isLive && ag.vpd !== null;
      el.valVpd.textContent = showVpd ? ag.vpd.toFixed(2) : "--";
      if (!showVpd) {
        el.vpdZoneBadge.textContent = isLive ? "DHT N/A" : "TIDAK ADA DATA";
        el.vpdZoneBadge.className = "inline-state mono";
        el.noteVpd.textContent = "Ambang adaptif: 0%";
      } else if (ag.vpdZone === "HIGH_STRESS") {
        el.vpdZoneBadge.textContent = "STRES TRANSPIRASI";
        el.vpdZoneBadge.className = "inline-state mono warn";
        el.noteVpd.textContent = "Penguapan tinggi -> ambang siram +5%";
      } else if (ag.vpdZone === "LOW_HUMID") {
        el.vpdZoneBadge.textContent = "UDARA LEMBAP";
        el.vpdZoneBadge.className = "inline-state mono";
        el.noteVpd.textContent = "Penguapan lambat -> tunda siram -3%";
      } else {
        el.vpdZoneBadge.textContent = "ZONA IDEAL";
        el.vpdZoneBadge.className = "inline-state mono ok";
        el.noteVpd.textContent = "Rentang ideal 0.4 - 1.5 kPa (0%)";
      }
    }
    if (el.valLightPhase && el.lightPhaseBadge && el.noteLightPhase) {
      el.valLightPhase.textContent = isLive
        ? `${ag.lightHours.toFixed(2)} / ${ag.maxLightHours.toFixed(1)} jam`
        : "--";
      el.lightPhaseBadge.textContent = !isLive
        ? "OFFLINE"
        : ag.lightRestActive
        ? "FASE ISTIRAHAT"
        : "FASE TERANG";
      el.lightPhaseBadge.className = `inline-state mono ${!isLive ? "" : ag.lightRestActive ? "warn" : "ok"}`;
      el.noteLightPhase.textContent = ag.lightRestActive
        ? "Grow Light dimatikan otomatis agar tanaman istirahat"
        : "Akumulasi cahaya alami + Grow Light (reset 24j)";
    }
    if (el.profileButtons && el.profileButtons.length) {
      el.profileButtons.forEach((btn) => {
        btn.disabled = !isLive;
        btn.classList.toggle("active", isLive && btn.dataset.profile === ag.profile);
      });
    }

    // 3C) Edge ML Analytics Strip (Opsi 2: Online Linear Regression + Z-Score)
    const ml = state.ml;
    if (el.valMlTtd && el.mlTrendBadge && el.noteMlSlope) {
      if (!isLive) {
        el.valMlTtd.textContent = "--";
        el.mlTrendBadge.textContent = "OFFLINE";
        el.mlTrendBadge.className = "inline-state mono";
        el.noteMlSlope.textContent = "Menunggu data sensor ESP32...";
      } else if (ml.trend === "KALIBRASI") {
        el.valMlTtd.textContent = `${ml.samples}/5 sampel`;
        el.mlTrendBadge.textContent = "KALIBRASI";
        el.mlTrendBadge.className = "inline-state mono";
        el.noteMlSlope.textContent = "Mengumpulkan jendela awal (~12 detik)...";
      } else if (ml.trend === "SUDAH_KERING") {
        el.valMlTtd.textContent = "0 mnt (Siram)";
        el.mlTrendBadge.textContent = "SUDAH KERING";
        el.mlTrendBadge.className = "inline-state mono warn";
        el.noteMlSlope.textContent = `Laju: ${ml.slopePerMin >= 0 ? "+" : ""}${ml.slopePerMin.toFixed(2)}%/mnt`;
      } else if (ml.trend === "MENGERING" && ml.timeToDryMin !== null) {
        el.valMlTtd.textContent = `~${ml.timeToDryMin.toFixed(1)} menit`;
        el.mlTrendBadge.textContent = "MENGERING";
        el.mlTrendBadge.className = "inline-state mono warn";
        el.noteMlSlope.textContent = `Laju: ${ml.slopePerMin.toFixed(2)}%/mnt menuju < ${effMin}%`;
      } else if (ml.trend === "MEMBASAH") {
        el.valMlTtd.textContent = "Naik (Basah)";
        el.mlTrendBadge.textContent = "MEMBASAH";
        el.mlTrendBadge.className = "inline-state mono ok";
        el.noteMlSlope.textContent = `Laju: +${ml.slopePerMin.toFixed(2)}%/mnt (air meresap)`;
      } else {
        el.valMlTtd.textContent = "Stabil";
        el.mlTrendBadge.textContent = "STABIL";
        el.mlTrendBadge.className = "inline-state mono ok";
        el.noteMlSlope.textContent = `Laju: ${ml.slopePerMin >= 0 ? "+" : ""}${ml.slopePerMin.toFixed(2)}%/mnt (tidak mengering)`;
      }
    }

    if (el.valMlZscore && el.mlAnomalyBadge && el.noteMlAnomaly) {
      if (!isLive) {
        el.valMlZscore.textContent = "--";
        el.mlAnomalyBadge.textContent = "OFFLINE";
        el.mlAnomalyBadge.className = "inline-state mono";
        el.noteMlAnomaly.textContent = "Memantau lonjakan/drop mendadak (>= 3 sigma)";
      } else {
        el.valMlZscore.textContent = `${ml.zScore >= 0 ? "+" : ""}${ml.zScore.toFixed(2)}`;
        el.mlAnomalyBadge.textContent = ml.anomaly ? "ANOMALI PROBE!" : "SENSOR NORMAL";
        el.mlAnomalyBadge.className = `inline-state mono ${ml.anomaly ? "warn" : "ok"}`;
        el.noteMlAnomaly.textContent = ml.anomaly
          ? ml.anomalyReason
          : "Pembacaan stabil dalam batas < 3 sigma";
      }
    }

    // 3D) Plant Health Score, Watering Stats & Zero-Code Calibration (Opsi 3)
    const an = state.analytics;
    if (el.valHealthScore && el.healthGradeBadge && el.noteHealthAdvice) {
      if (!isLive) {
        el.valHealthScore.textContent = "--";
        el.healthGradeBadge.textContent = "GRADE --";
        el.healthGradeBadge.className = "inline-state mono";
        el.noteHealthAdvice.textContent = "Menunggu evaluasi 5 sensor...";
      } else {
        el.valHealthScore.textContent = String(Math.round(an.healthScore));
        el.healthGradeBadge.textContent = `GRADE ${an.healthGrade}`;
        el.healthGradeBadge.className = `inline-state mono ${
          an.healthScore >= 75 ? "ok" : an.healthScore < 50 ? "warn" : ""
        }`;
        el.noteHealthAdvice.textContent = an.advice;
      }
    }
    if (el.valWaterStats && el.estCyclesBadge && el.noteWaterMl) {
      el.valWaterStats.textContent = isLive ? `${an.wateringCount}x • ${an.pumpSecTotal} dtk` : "--";
      el.noteWaterMl.textContent = isLive ? `Estimasi terpakai: ~${an.waterEstMl} mL` : "Estimasi terpakai: -- mL";
      if (!isLive || an.estCyclesLeft < 0) {
        el.estCyclesBadge.textContent = "SISA --x SIRAM";
        el.estCyclesBadge.className = "inline-state mono";
      } else {
        el.estCyclesBadge.textContent = `SISA ~${an.estCyclesLeft}x SIRAM`;
        el.estCyclesBadge.className = `inline-state mono ${an.estCyclesLeft <= 2 ? "warn" : "ok"}`;
      }
    }
    if (el.calibRawReadout) {
      const rawTxt = isLive && state.sensors.rawSoil !== null ? state.sensors.rawSoil : "--";
      el.calibRawReadout.textContent = isLive
        ? `Raw: ${rawTxt} | Dry: ${an.soilAdcDry} | Wet: ${an.soilAdcWet}`
        : "Raw: -- | Dry: -- | Wet: --";
    }
    if (el.btnCalibDry) el.btnCalibDry.disabled = !isLive;
    if (el.btnCalibWet) el.btnCalibWet.disabled = !isLive;
    if (el.btnCalibReset) el.btnCalibReset.disabled = !isLive;

    if (el.calibTankReadout) {
      const distTxt = isLive && showTank && state.sensors.rawTankMm ? `${(state.sensors.rawTankMm / 10).toFixed(1)} cm` : "-- cm";
      el.calibTankReadout.textContent = isLive
        ? `Jarak: ${distTxt} | Penuh: ${(an.tankFullMm / 10).toFixed(1)} | Kosong: ${(an.tankEmptyMm / 10).toFixed(1)}`
        : "Jarak: -- cm | Penuh: -- | Kosong: --";
    }
    if (el.btnCalibTankFull) el.btnCalibTankFull.disabled = !isLive || !showTank;
    if (el.btnCalibTankEmpty) el.btnCalibTankEmpty.disabled = !isLive || !showTank;
    if (el.btnCalibTankReset) el.btnCalibTankReset.disabled = !isLive;

    if (el.calibRoofReadout) {
      const rCur = Math.round(state.actuators.roofDeg ?? state.actuators.roofClosedDeg);
      const rCls = Math.round(state.actuators.roofClosedDeg ?? 60);
      const rOpn = Math.round(state.actuators.roofOpenDeg ?? 0);
      el.calibRoofReadout.textContent = isLive
        ? `Sudut: ${rCur}° | Tutup: ${rCls}° | Buka: ${rOpn}°`
        : "Sudut: -- | Tutup: -- | Buka: --";
    }
    if (el.btnCalibRoofClosed) el.btnCalibRoofClosed.disabled = !isLive;
    if (el.btnCalibRoofOpen) el.btnCalibRoofOpen.disabled = !isLive;
    if (el.btnCalibRoofReset) el.btnCalibRoofReset.disabled = !isLive;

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

    const irr = state.irrigation;
    const pumpBlockedByEmptyTank = isLive && state.sensors.lowTankAlert;
    const pumpBlockedByFault = isLive && state.mode === "AUTO" && irr.fault;
    el.pumpDescText.textContent = pumpBlockedByEmptyTank
      ? "Proteksi aktif: air wadah < 15%, pompa dipaksa OFF untuk mencegah kerusakan."
      : irr.fault
      ? `ANOMALI CLOSED-LOOP: ${irr.faultReason}. Cek selang/probe lalu klik Reset Anomali.`
      : "Aktif bertahap (5d siram / 5d jeda resap) + verifikasi kenaikan tanah otomatis.";

    if (el.irrStatusRow) {
      el.irrStatusRow.classList.toggle("fault", isLive && irr.fault);
      if (!isLive) {
        el.irrStatusRow.textContent = "Closed-Loop: OFFLINE";
      } else if (irr.fault) {
        el.irrStatusRow.textContent = `FAULT-LOCK (${irr.pulseCount}/${irr.maxPulses} siklus, kenaikan ${irr.soilGain >= 0 ? "+" : ""}${irr.soilGain}%)`;
      } else if (irr.phase === "PULSING") {
        el.irrStatusRow.textContent = `PULSE SIRAM (${irr.phaseRemainSec}d) • Siklus ${irr.pulseCount}/${irr.maxPulses} • Gain ${irr.soilGain >= 0 ? "+" : ""}${irr.soilGain}%`;
      } else if (irr.phase === "SOAKING") {
        el.irrStatusRow.textContent = `JEDA RESAP (${irr.phaseRemainSec}d) • Siklus ${irr.pulseCount}/${irr.maxPulses} • Gain ${irr.soilGain >= 0 ? "+" : ""}${irr.soilGain}%`;
      } else {
        el.irrStatusRow.textContent = "Closed-Loop: IDLE • Siaga verifikasi otomatis";
      }
    }
    if (el.btnResetIrrFault) {
      el.btnResetIrrFault.hidden = !(isLive && irr.fault);
    }

    updateActuatorButton(el.btnActPump, state.actuators.pump, isLive && !pumpBlockedByEmptyTank && !pumpBlockedByFault);
    if (pumpBlockedByEmptyTank) {
      el.btnActPump.querySelector(".act-state").textContent = "CUT-OFF";
    } else if (pumpBlockedByFault) {
      el.btnActPump.querySelector(".act-state").textContent = "FAULT";
    } else if (isLive && irr.phase === "SOAKING" && state.mode === "AUTO") {
      el.btnActPump.querySelector(".act-state").textContent = "RESAP";
    }
    updateActuatorButton(el.btnActGrow, state.actuators.growLight, isLive);
    const roofOpenNow = Boolean(
      state.actuators.fan ||
        state.actuators.roofOpen ||
        state.actuators.roofDeg !== state.actuators.roofClosedDeg
    );
    updateActuatorButton(el.btnActFan, roofOpenNow, isLive);
    if (isLive) {
      el.btnActFan.querySelector(".act-state").textContent = roofOpenNow ? "BUKA" : "TUTUP";
    }
    if (el.inpRoofDeg && el.roofDegVal) {
      el.inpRoofDeg.disabled = !isLive;
      const fallbackDeg = roofOpenNow ? state.actuators.roofOpenDeg : state.actuators.roofClosedDeg;
      const deg = isLive
        ? Math.max(0, Math.min(180, Math.round(state.actuators.roofDeg ?? fallbackDeg)))
        : Math.round(state.actuators.roofClosedDeg ?? 60);
      if (!isEditingRoofDeg) {
        el.inpRoofDeg.value = String(deg);
        el.roofDegVal.textContent = isLive ? `${deg}°` : "--";
      }
    }
    updateActuatorButton(el.btnActBuzzer, state.actuators.buzzer, isLive, true);

    el.led4Indicator.className = `act-badge mono ${isLive ? "on" : "off"}`;
    el.led4Indicator.textContent = !isLive
      ? "OFFLINE"
      : state.edge.cloudBackoff
      ? "EDGE LOKAL"
      : state.edge.mdnsActive
      ? "EDGE + mDNS"
      : "ONLINE";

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

  if (el.btnUseMdns) {
    el.btnUseMdns.addEventListener("click", () => connectToIp("greenhouse.local"));
  }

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

  if (el.btnResetIrrFault) {
    el.btnResetIrrFault.addEventListener("click", () => {
      if (!state.connected) return;
      pushEventLog("Reset anomali irigasi dikirim ke ESP32.", "NORMAL");
      sendEspControl({ resetFault: "true", mode: "AUTO" });
    });
  }

  document.querySelectorAll(".act-toggle").forEach((btn) => {
    btn.addEventListener("click", () => {
      if (!state.connected || btn.disabled) return;
      const key = btn.dataset.actuator;
      if (!key) return;
      const nextVal = !state.actuators[key];
      sendEspControl({ mode: "MANUAL", [key]: String(nextVal) });
    });
  });

  if (el.inpRoofDeg) {
    let roofSendTimer = null;
    let lastRoofSentAt = 0;
    let lastRoofSentDeg = -1;

    const sliderToServoDeg = () => {
      const raw = parseInt(el.inpRoofDeg.value, 10);
      return Math.max(0, Math.min(180, Number.isNaN(raw) ? 60 : raw));
    };

    const sendRoofDegNow = (force = false) => {
      if (!state.connected || el.inpRoofDeg.disabled) return;
      const deg = sliderToServoDeg();
      if (!force && deg === lastRoofSentDeg) return;
      lastRoofSentDeg = deg;
      lastRoofSentAt = Date.now();
      state.actuators.roofDeg = deg;
      state.actuators.roofOpen = deg !== state.actuators.roofClosedDeg;
      state.actuators.fan = deg !== state.actuators.roofClosedDeg;
      sendEspControl({ mode: "MANUAL", roofDeg: String(deg) });
    };

    const startRoofEdit = () => {
      isEditingRoofDeg = true;
    };
    const endRoofEdit = () => {
      if (roofSendTimer) {
        clearTimeout(roofSendTimer);
        roofSendTimer = null;
      }
      sendRoofDegNow(false);
      isEditingRoofDeg = false;
    };

    el.inpRoofDeg.addEventListener("pointerdown", startRoofEdit);
    el.inpRoofDeg.addEventListener("touchstart", startRoofEdit, { passive: true });
    el.inpRoofDeg.addEventListener("pointerup", endRoofEdit);
    el.inpRoofDeg.addEventListener("pointercancel", endRoofEdit);
    el.inpRoofDeg.addEventListener("touchend", endRoofEdit);
    el.inpRoofDeg.addEventListener("blur", endRoofEdit);

    el.inpRoofDeg.addEventListener("input", () => {
      isEditingRoofDeg = true;
      if (el.roofDegVal) el.roofDegVal.textContent = `${sliderToServoDeg()}°`;
      const elapsed = Date.now() - lastRoofSentAt;
      if (elapsed >= 60) {
        if (roofSendTimer) {
          clearTimeout(roofSendTimer);
          roofSendTimer = null;
        }
        sendRoofDegNow(false);
      } else if (!roofSendTimer) {
        roofSendTimer = setTimeout(() => {
          roofSendTimer = null;
          sendRoofDegNow(false);
        }, 60 - elapsed);
      }
    });
    el.inpRoofDeg.addEventListener("change", () => {
      if (roofSendTimer) {
        clearTimeout(roofSendTimer);
        roofSendTimer = null;
      }
      sendRoofDegNow(true);
      isEditingRoofDeg = false;
    });
  }

  [el.inpMinSoil, el.inpMaxTemp, el.inpMinLight].forEach((input) => {
    input.addEventListener("focus", () => {
      isEditingThreshold = true;
    });
    input.addEventListener("blur", () => {
      isEditingThreshold = false;
    });
  });

  if (el.profileButtons && el.profileButtons.length) {
    el.profileButtons.forEach((btn) => {
      btn.addEventListener("click", () => {
        if (!state.connected || btn.disabled) return;
        const prof = btn.dataset.profile;
        if (prof) {
          sendEspThresholds({ profile: prof });
        }
      });
    });
  }

  if (el.btnCalibDry) {
    el.btnCalibDry.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibSoil: "dry" });
    });
  }
  if (el.btnCalibWet) {
    el.btnCalibWet.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibSoil: "wet" });
    });
  }
  if (el.btnCalibReset) {
    el.btnCalibReset.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibSoil: "reset" });
    });
  }

  if (el.btnCalibTankFull) {
    el.btnCalibTankFull.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibTank: "full" });
    });
  }
  if (el.btnCalibTankEmpty) {
    el.btnCalibTankEmpty.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibTank: "empty" });
    });
  }
  if (el.btnCalibTankReset) {
    el.btnCalibTankReset.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibTank: "reset" });
    });
  }

  if (el.btnCalibRoofClosed) {
    el.btnCalibRoofClosed.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibRoof: "closed" });
    });
  }
  if (el.btnCalibRoofOpen) {
    el.btnCalibRoofOpen.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibRoof: "open" });
    });
  }
  if (el.btnCalibRoofReset) {
    el.btnCalibRoofReset.addEventListener("click", () => {
      if (!state.connected) return;
      sendEspThresholds({ calibRoof: "reset" });
    });
  }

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
