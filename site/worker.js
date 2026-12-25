import { DurableObject } from "cloudflare:workers";
import { moved } from "./redirect.js";
import { licenceApi, licenceBox } from "./licence-server.js";
export class LicenceBox extends licenceBox(DurableObject) {}

// /api/licence/* is the licence server. The rest answers byte ranges for the sound files: Cloudflare's static files ignore them, and Safari needs them to play and to jump in the sound.
export default {
  async fetch(request, env) {
    const elsewhere = moved(request);
    if (elsewhere) return elsewhere;
    if (new URL(request.url).pathname.startsWith("/api/")) return licenceApi(request, env);
    if (!new URL(request.url).pathname.startsWith("/audio/")) return env.ASSETS.fetch(request);
    const range = request.headers.get("range");
    const clean = new Request(request.url, { method: "GET" });
    const res = await env.ASSETS.fetch(clean);
    if (!res.ok || (request.method !== "GET" && request.method !== "HEAD")) return res;
    const data = await res.arrayBuffer(), size = data.byteLength;
    const headers = new Headers(res.headers);
    headers.set("accept-ranges", "bytes");
    headers.delete("content-encoding");
    const send = (body, status) => { headers.set("content-length", String(body.byteLength)); return new Response(request.method === "HEAD" ? null : body, { status, headers }); };
    const m = range && /^bytes=(\d*)-(\d*)$/.exec(range.trim());
    if (!m || (!m[1] && !m[2])) return send(data, 200);
    let from = m[1] ? Number(m[1]) : Math.max(0, size - Number(m[2]));
    let to = m[1] && m[2] ? Math.min(Number(m[2]), size - 1) : size - 1;
    if (from >= size || from > to) { headers.set("content-range", `bytes */${size}`); return send(new ArrayBuffer(0), 416); }
    headers.set("content-range", `bytes ${from}-${to}/${size}`);
    return send(data.slice(from, to + 1), 206);
  },
};
