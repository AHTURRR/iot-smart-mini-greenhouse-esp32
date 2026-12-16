const {
  loadState,
  saveState,
  setCorsHeaders,
  buildPublicStatus,
  readParam,
} = require("./_store");

module.exports = async function handler(req, res) {
  setCorsHeaders(res);
  if (req.method === "OPTIONS") return res.status(204).end();
  if (req.method !== "POST" && req.method !== "GET") {
    return res.status(405).json({ error: "Method not allowed" });
  }

  const PRESETS = {
    SELADA: { minSoil: 55, stopSoil: 72, maxTemp: 29.0, minLight: 45, maxLightHours: 14.0 },
    CABAI: { minSoil: 30, stopSoil: 45, maxTemp: 31.0, minLight: 35, maxLightHours: 12.0 },
    SUKULEN: { minSoil: 20, stopSoil: 35, maxTemp: 34.0, minLight: 30, maxLightHours: 10.0 },
  };

  const state = await loadState();
  let changed = false;

  const calibSoilRaw = readParam(req, "calibSoil");
  const calibAction = calibSoilRaw ? calibSoilRaw.trim().toLowerCase() : null;
  if (calibAction === "dry" || calibAction === "wet" || calibAction === "reset") {
    changed = true;
  }

  const calibTankRaw = readParam(req, "calibTank");
  const calibTankAction = calibTankRaw ? calibTankRaw.trim().toLowerCase() : null;
  if (calibTankAction === "full" || calibTankAction === "empty" || calibTankAction === "reset") {
    changed = true;
  }

  const calibRoofRaw = readParam(req, "calibRoof");
  const calibRoofAction = calibRoofRaw ? calibRoofRaw.trim().toLowerCase() : null;
  if (calibRoofAction === "closed" || calibRoofAction === "open" || calibRoofAction === "reset") {
    if (calibRoofAction === "closed") {
      state.actuators.roofClosedDeg = state.actuators.roofDeg ?? 60;
    } else if (calibRoofAction === "open") {
      state.actuators.roofOpenDeg = state.actuators.roofDeg ?? 0;
    } else {
      state.actuators.roofClosedDeg = 60;
      state.actuators.roofOpenDeg = 0;
    }
    const isRoofOpen = (state.actuators.roofDeg ?? state.actuators.roofClosedDeg) !== state.actuators.roofClosedDeg;
    state.actuators.roofOpen = isRoofOpen;
    state.actuators.fan = isRoofOpen;
    changed = true;
  }

  const profileRaw = readParam(req, "profile");
  const profileKey = profileRaw ? profileRaw.trim().toUpperCase() : null;
  if (profileKey && PRESETS[profileKey]) {
    const p = PRESETS[profileKey];
    state.thresholds = { ...state.thresholds, ...p };
    state.agronomy = {
      ...state.agronomy,
      profile: profileKey,
      effectiveMinSoil: Math.max(5, Math.min(95, p.minSoil + (state.agronomy?.vpdOffset || 0))),
      effectiveStopSoil: Math.max(10, Math.min(98, p.stopSoil + (state.agronomy?.vpdOffset || 0))),
      maxLightHours: p.maxLightHours,
    };
    changed = true;
  } else {
    const maxTempRaw = readParam(req, "maxTemp");
    if (maxTempRaw !== null) {
      const parsed = parseFloat(maxTempRaw);
      if (!Number.isNaN(parsed) && parsed >= 15 && parsed <= 50) {
        state.thresholds.maxTemp = parsed;
        changed = true;
      }
    }

    const minSoilRaw = readParam(req, "minSoil");
    if (minSoilRaw !== null) {
      const parsed = parseInt(minSoilRaw, 10);
      if (!Number.isNaN(parsed) && parsed >= 5 && parsed <= 95) {
        state.thresholds.minSoil = parsed;
        changed = true;
      }
    }

    const stopSoilRaw = readParam(req, "stopSoil");
    if (stopSoilRaw !== null) {
      const parsed = parseInt(stopSoilRaw, 10);
      if (!Number.isNaN(parsed) && parsed >= 10 && parsed <= 98) {
        state.thresholds.stopSoil = parsed;
        changed = true;
      }
    } else if (changed && minSoilRaw !== null) {
      state.thresholds.stopSoil = Math.min(98, Math.max(state.thresholds.minSoil + 3, state.thresholds.minSoil + 15));
    }

    const minLightRaw = readParam(req, "minLight");
    if (minLightRaw !== null) {
      const parsed = parseInt(minLightRaw, 10);
      if (!Number.isNaN(parsed) && parsed >= 5 && parsed <= 95) {
        state.thresholds.minLight = parsed;
        changed = true;
      }
    }

    const maxLightRaw = readParam(req, "maxLightHours");
    if (maxLightRaw !== null) {
      const parsed = parseFloat(maxLightRaw);
      if (!Number.isNaN(parsed) && parsed >= 4 && parsed <= 20) {
        state.thresholds.maxLightHours = parsed;
        changed = true;
      }
    }

    if (changed) {
      state.agronomy = {
        ...state.agronomy,
        profile: "CUSTOM",
        effectiveMinSoil: Math.max(5, Math.min(95, state.thresholds.minSoil + (state.agronomy?.vpdOffset || 0))),
        effectiveStopSoil: Math.max(
          state.thresholds.minSoil + 3,
          Math.min(98, (state.thresholds.stopSoil || state.thresholds.minSoil + 15) + (state.agronomy?.vpdOffset || 0))
        ),
        maxLightHours: state.thresholds.maxLightHours || 12.0,
      };
    }
  }

  if (changed) {
    state.thresholdSeq = (state.thresholdSeq || 0) + 1;
    state.pendingThreshold = {
      seq: state.thresholdSeq,
      profile: state.agronomy?.profile || "CUSTOM",
      maxTemp: state.thresholds.maxTemp,
      minSoil: state.thresholds.minSoil,
      stopSoil: state.thresholds.stopSoil,
      minLight: state.thresholds.minLight,
      maxLightHours: state.thresholds.maxLightHours,
      ...(calibAction ? { calibSoil: calibAction } : {}),
      ...(calibTankAction ? { calibTank: calibTankAction } : {}),
      ...(calibRoofAction ? { calibRoof: calibRoofAction } : {}),
    };
    await saveState(state);
  }

  return res.status(200).json(buildPublicStatus(state));
};
