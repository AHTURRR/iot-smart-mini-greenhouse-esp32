const { loadState, saveState, setCorsHeaders } = require("./_store");

module.exports = async function handler(req, res) {
  setCorsHeaders(res);
  if (req.method === "OPTIONS") return res.status(204).end();
  if (req.method !== "POST") return res.status(405).json({ error: "Method not allowed" });

  const expectedKey = process.env.DEVICE_API_KEY;
  if (expectedKey) {
    const provided = req.headers["x-device-key"] || (req.query && req.query.key) || "";
    if (provided !== expectedKey) {
      return res.status(401).json({ error: "Unauthorized device key" });
    }
  }

  let body = req.body;
  if (typeof body === "string") {
    try {
      body = JSON.parse(body);
    } catch (_e) {
      return res.status(400).json({ error: "Invalid JSON" });
    }
  }
  if (!body || typeof body !== "object" || !body.sensors) {
    return res.status(400).json({ error: "Missing sensors payload" });
  }

  const state = await loadState();
  state.lastIngestAt = Date.now();
  state.ip = body.ip || state.ip;
  state.apIp = body.apIp || state.apIp;
  state.apSsid = body.apSsid || state.apSsid;
  state.oledActive = Boolean(body.oledActive);
  state.rssi = body.rssi ?? state.rssi;
  state.uptimeSeconds = body.uptimeSeconds ?? state.uptimeSeconds;
  state.freeHeap = body.freeHeap ?? state.freeHeap;
  state.mode = body.mode || state.mode;
  state.alertLevel = body.alertLevel || state.alertLevel;
  state.systemStatus = body.systemStatus || state.systemStatus;
  state.dhtValid = Boolean(body.dhtValid);
  state.tankValid = Boolean(body.tankValid);
  state.soilPin = body.soilPin ?? state.soilPin;
  state.sensors = { ...state.sensors, ...body.sensors };
  if (body.actuators) state.actuators = { ...state.actuators, ...body.actuators };
  if (body.thresholds) state.thresholds = { ...state.thresholds, ...body.thresholds };
  if (body.agronomy) state.agronomy = { ...state.agronomy, ...body.agronomy };
  if (body.ml) state.ml = { ...state.ml, ...body.ml };
  if (body.irrigation) state.irrigation = { ...state.irrigation, ...body.irrigation };
  if (body.analytics) state.analytics = { ...state.analytics, ...body.analytics };
  if (body.edge) state.edge = { ...state.edge, ...body.edge };

  // Acknowledge command if ESP32 reports applied seq
  const ackControlSeq = Number(body.ackControlSeq || 0);
  if (state.pendingControl && ackControlSeq >= state.pendingControl.seq) {
    state.pendingControl = null;
  }
  const ackThresholdSeq = Number(body.ackThresholdSeq || 0);
  if (state.pendingThreshold && ackThresholdSeq >= state.pendingThreshold.seq) {
    state.pendingThreshold = null;
  }

  await saveState(state);

  return res.status(200).json({
    ok: true,
    pendingControl: state.pendingControl,
    pendingThreshold: state.pendingThreshold,
  });
};
