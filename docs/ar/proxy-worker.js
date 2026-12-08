// Skydom flight relay - a Cloudflare Worker (free plan is plenty).
// Lets the AR page read live flight feeds that block direct browser requests.
// Only relays the flight-data hosts below, so it can't be used as an open proxy.
const ALLOWED = ["api.adsb.lol", "api.airplanes.live", "opendata.adsb.fi", "opensky-network.org"];

export default {
  async fetch(request) {
    const cors = { "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Methods": "GET, OPTIONS" };
    if (request.method === "OPTIONS") return new Response(null, { headers: cors });
    const target = new URL(request.url).searchParams.get("url");
    let host;
    try { host = new URL(target).hostname; } catch { return new Response("missing ?url=", { status: 400, headers: cors }); }
    if (!ALLOWED.includes(host)) return new Response("host not allowed", { status: 403, headers: cors });
    const r = await fetch(target, { headers: { "User-Agent": "skydom-ar (UCL CASA student project)" }, cf: { cacheTtl: 3 } });
    return new Response(r.body, { status: r.status, headers: { ...cors, "Content-Type": "application/json", "Cache-Control": "max-age=3" } });
  }
};
