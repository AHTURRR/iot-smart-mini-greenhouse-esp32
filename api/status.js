const { loadState, setCorsHeaders, buildPublicStatus } = require("./_store");

module.exports = async function handler(req, res) {
  setCorsHeaders(res);
  if (req.method === "OPTIONS") return res.status(204).end();
  if (req.method !== "GET") return res.status(405).json({ error: "Method not allowed" });

  const state = await loadState();
  return res.status(200).json(buildPublicStatus(state));
};
