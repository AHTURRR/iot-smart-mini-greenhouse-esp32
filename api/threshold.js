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

  const state = await loadState();
  let changed = false;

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

  const minLightRaw = readParam(req, "minLight");
  if (minLightRaw !== null) {
    const parsed = parseInt(minLightRaw, 10);
    if (!Number.isNaN(parsed) && parsed >= 5 && parsed <= 95) {
      state.thresholds.minLight = parsed;
      changed = true;
    }
  }

  if (changed) {
    state.thresholdSeq = (state.thresholdSeq || 0) + 1;
    state.pendingThreshold = {
      seq: state.thresholdSeq,
      maxTemp: state.thresholds.maxTemp,
      minSoil: state.thresholds.minSoil,
      minLight: state.thresholds.minLight,
    };
    await saveState(state);
  }

  return res.status(200).json(buildPublicStatus(state));
};
