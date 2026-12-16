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
    if (nextMode === "AUTO") {
      state.actuators.roofAuto = true;
    }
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

  for (const key of ["pump", "fan", "growLight", "buzzer", "roofOpen"]) {
    const raw = readParam(req, key);
    if (raw !== null) {
      const val = parseBool(raw);
      state.mode = "MANUAL";
      cmd.mode = "MANUAL";
      state.actuators[key] = val;
      cmd[key] = val;
      if (key === "fan" || key === "roofOpen") {
        const closedDeg = state.actuators.roofClosedDeg ?? 60;
        const openDeg = state.actuators.roofOpenDeg ?? 0;
        state.actuators.roofAuto = false;
        state.actuators.fan = val;
        state.actuators.roofOpen = val;
        state.actuators.roofDeg = val ? openDeg : closedDeg;
      }
    }
  }

  const roofDegRaw = readParam(req, "roofDeg");
  if (roofDegRaw !== null) {
    const parsedDeg = Number.parseInt(roofDegRaw, 10);
    if (Number.isFinite(parsedDeg)) {
      const deg = Math.max(0, Math.min(180, parsedDeg));
      const closedDeg = state.actuators.roofClosedDeg ?? 60;
      state.mode = "MANUAL";
      cmd.mode = "MANUAL";
      state.actuators.roofAuto = false;
      state.actuators.roofDeg = deg;
      state.actuators.roofOpen = deg !== closedDeg;
      state.actuators.fan = deg !== closedDeg;
      cmd.roofDeg = deg;
    }
  }

  const roofMode = readParam(req, "roofMode");
  if (roofMode !== null) {
    const auto = roofMode.toUpperCase() === "AUTO";
    state.actuators.roofAuto = auto;
    cmd.roofMode = auto ? "AUTO" : "MANUAL";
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
