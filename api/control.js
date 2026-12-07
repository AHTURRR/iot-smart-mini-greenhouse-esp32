const {
  loadState,
  saveState,
  setCorsHeaders,
  buildPublicStatus,
  readParam,
  parseBool,
} = require("./_store");

module.exports = async function handler(req, res) {
  setCorsHeaders(res);
  if (req.method === "OPTIONS") return res.status(204).end();
  if (req.method !== "POST" && req.method !== "GET") {
    return res.status(405).json({ error: "Method not allowed" });
  }

  const state = await loadState();
  const cmd = {};

  const modeVal = readParam(req, "mode");
  if (modeVal !== null) {
    const nextMode = modeVal.toUpperCase() === "AUTO" ? "AUTO" : "MANUAL";
    state.mode = nextMode;
    cmd.mode = nextMode;
  }

  const resetFaultRaw = readParam(req, "resetFault");
  if (resetFaultRaw !== null && parseBool(resetFaultRaw)) {
    cmd.resetFault = true;
    if (state.irrigation) {
      state.irrigation.fault = false;
      state.irrigation.phase = "IDLE";
      state.irrigation.faultReason = "NORMAL";
    }
  }

  for (const key of ["pump", "fan", "growLight", "buzzer"]) {
    const raw = readParam(req, key);
    if (raw !== null) {
      const val = parseBool(raw);
      state.mode = "MANUAL";
      cmd.mode = "MANUAL";
      state.actuators[key] = val;
      cmd[key] = val;
    }
  }

  if (Object.keys(cmd).length > 0) {
    state.controlSeq = (state.controlSeq || 0) + 1;
    state.pendingControl = {
      ...(state.pendingControl || {}),
      ...cmd,
      seq: state.controlSeq,
    };
    await saveState(state);
  }

  return res.status(200).json(buildPublicStatus(state));
};
