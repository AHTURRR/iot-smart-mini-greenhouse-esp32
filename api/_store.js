const fs = require("fs");
const path = require("path");

const STATE_KEY = "smart_greenhouse_state_v2";
const TMP_FILE = path.join("/tmp", `${STATE_KEY}.json`);
const STALE_TIMEOUT_MS = 12000;

function defaultState() {
  return {
    project: "Sistem Penyiraman Tanaman Otomatis & Mini Greenhouse",
    device: "Trainer Kit ESP32 DevKitC V4",
    ip: null,
    apIp: "192.168.4.1",
    apSsid: "SmartGreenhouse-ESP32",
    oledActive: false,
    rssi: null,
    uptimeSeconds: 0,
    freeHeap: null,
    mode: "AUTO",
    alertLevel: "OFFLINE",
    systemStatus: "TIDAK ADA DATA - Menunggu ESP32 mengirim data ke Cloud",
    dhtValid: false,
    tankValid: false,
    soilPin: 34,
    sensors: {
      temperature: null,
      humidity: null,
      light: null,
      soil: null,
      tankLevel: null,
      lowTankAlert: false,
      rawLdr: 0,
      rawSoil: 0,
      rawTankMm: 0,
    },
    actuators: {
      pump: false,
      fan: false,
      growLight: false,
      buzzer: false,
      roofOpen: false,
      roofAuto: true,
      roofDeg: 165,
      roofClosedDeg: 165,
      roofOpenDeg: 45,
    },
    thresholds: {
      maxTemp: 31.0,
      minSoil: 30,
      stopSoil: 45,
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
    pendingControl: null,
    pendingThreshold: null,
    controlSeq: 0,
    thresholdSeq: 0,
    lastIngestAt: 0,
  };
}

function getRedisConfig() {
  const url = process.env.KV_REST_API_URL || process.env.UPSTASH_REDIS_REST_URL;
  const token = process.env.KV_REST_API_TOKEN || process.env.UPSTASH_REDIS_REST_TOKEN;
  if (url && token) {
    return { url: url.replace(/\/+$/, ""), token };
  }
  return null;
}

async function redisCommand(cmdArray) {
  const cfg = getRedisConfig();
  if (!cfg) return null;
  const res = await fetch(cfg.url, {
    method: "POST",
    headers: {
      Authorization: `Bearer ${cfg.token}`,
      "Content-Type": "application/json",
    },
    body: JSON.stringify(cmdArray),
  });
  if (!res.ok) {
    throw new Error(`Redis REST HTTP ${res.status}`);
  }
  const data = await res.json();
  return data.result;
}

async function loadState() {
  const cfg = getRedisConfig();
  if (cfg) {
    try {
      const raw = await redisCommand(["GET", STATE_KEY]);
      if (raw) return { ...defaultState(), ...JSON.parse(raw), _storage: "redis" };
      return { ...defaultState(), _storage: "redis" };
    } catch (_err) {
      // Fallback to /tmp if Redis transiently fails
    }
  }

  if (globalThis.__ghState) {
    return { ...defaultState(), ...globalThis.__ghState, _storage: "memory" };
  }

  try {
    if (fs.existsSync(TMP_FILE)) {
      const parsed = JSON.parse(fs.readFileSync(TMP_FILE, "utf8"));
      globalThis.__ghState = parsed;
      return { ...defaultState(), ...parsed, _storage: "tmp" };
    }
  } catch (_err) {}

  return { ...defaultState(), _storage: "memory" };
}

async function saveState(nextState) {
  const clean = { ...nextState };
  delete clean._storage;
  globalThis.__ghState = clean;

  try {
    fs.writeFileSync(TMP_FILE, JSON.stringify(clean), "utf8");
  } catch (_err) {}

  const cfg = getRedisConfig();
  if (cfg) {
    try {
      await redisCommand(["SET", STATE_KEY, JSON.stringify(clean)]);
    } catch (_err) {}
  }
}

function setCorsHeaders(res) {
  res.setHeader("Access-Control-Allow-Origin", "*");
  res.setHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  res.setHeader("Access-Control-Allow-Headers", "Content-Type, X-Device-Key");
  res.setHeader("Cache-Control", "no-store");
}

function buildPublicStatus(state) {
  const now = Date.now();
  const hasData = state.lastIngestAt > 0;
  const ageMs = hasData ? Math.max(0, now - state.lastIngestAt) : null;
  const isFresh = hasData && ageMs <= STALE_TIMEOUT_MS;

  return {
    project: state.project,
    device: state.device,
    connected: isFresh,
    cloudMode: true,
    cloudOnline: isFresh,
    hasData,
    storageMode: state._storage || "memory",
    lastIngestAgoSec: ageMs !== null ? Math.round(ageMs / 1000) : null,
    ip: state.ip,
    apIp: state.apIp,
    apSsid: state.apSsid,
    oledActive: isFresh ? state.oledActive : false,
    rssi: state.rssi,
    uptimeSeconds: state.uptimeSeconds,
    freeHeap: state.freeHeap,
    mode: state.mode,
    alertLevel: isFresh ? state.alertLevel : "OFFLINE",
    systemStatus: isFresh
      ? state.systemStatus
      : hasData
      ? `TERPUTUS - Tidak ada data masuk ke Cloud (${Math.round(ageMs / 1000)} dtk lalu)`
      : "TIDAK ADA DATA - Menunggu ESP32 mengirim data ke Cloud",
    dhtValid: isFresh ? state.dhtValid : false,
    tankValid: isFresh ? state.tankValid : false,
    soilPin: state.soilPin,
    sensors: isFresh
      ? state.sensors
      : {
          temperature: null,
          humidity: null,
          light: null,
          soil: null,
          tankLevel: null,
          lowTankAlert: false,
          rawLdr: 0,
          rawSoil: 0,
          rawTankMm: 0,
        },
    actuators: state.actuators,
    thresholds: state.thresholds,
    agronomy: isFresh
      ? state.agronomy
      : {
          ...state.agronomy,
          vpd: null,
          vpdZone: "N/A",
          vpdOffset: 0,
        },
    ml: isFresh
      ? state.ml
      : {
          samples: 0,
          slopePerMin: 0,
          timeToDryMin: null,
          trend: "KALIBRASI",
          zScore: 0,
          anomaly: false,
          anomalyReason: "NORMAL",
        },
    irrigation: isFresh
      ? state.irrigation
      : {
          phase: "IDLE",
          pulseCount: 0,
          maxPulses: 3,
          phaseRemainSec: 0,
          soilGain: 0,
          fault: false,
          faultReason: "NORMAL",
        },
    analytics: isFresh
      ? state.analytics
      : {
          ...state.analytics,
          healthScore: 0,
          healthGrade: "--",
          advice: "Menunggu data ESP32...",
        },
    edge: isFresh
      ? state.edge
      : {
          mdns: "greenhouse.local",
          mdnsActive: false,
          apClients: 0,
          cloudBackoff: false,
          offlineReady: true,
        },
  };
}

function readParam(req, key) {
  if (req.query && req.query[key] !== undefined) return String(req.query[key]);
  if (req.body && typeof req.body === "object" && req.body[key] !== undefined) {
    return String(req.body[key]);
  }
  return null;
}

function parseBool(val) {
  const v = String(val).toLowerCase();
  return v === "true" || v === "1" || v === "on";
}

module.exports = {
  loadState,
  saveState,
  setCorsHeaders,
  buildPublicStatus,
  readParam,
  parseBool,
};
