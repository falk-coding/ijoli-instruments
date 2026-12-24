// The licence server: counts computers. Three per licence, activated once per computer, then the machines work offline.
// About once a month a machine with internet asks if the licence still applies (check). Only a blocked licence or a computer the buyer
// has removed gets a no. Anything unknown gets a yes, so a fault or lost data here can never lock out someone who has paid.
//
// Texts are base64url (text + Ed25519 signature), all signed with the same secret key (env.LICENCE_KEY, the PEM file only Hans has):
//   FALK-   2|products|name|email|id     the licence the buyer gets (tools/licence.py)
//   FALKA-  A|id|code                    the answer: this licence is activated on the computer with this code
//   FALKX-  X|command|id|unix time       a command from tools/licence.py (show, block, unblock, clear), valid for five minutes
// The code is a hash of the licence id and the computer's id, so it says nothing about the computer or the person.
// Stored per licence id: codes, Mac/Windows, date, codes of removed computers, blocked or not. Name and email are never stored here.
export const MAX = 3;        // computers per licence
export const REMOVALS = 3;   // computers the buyer can remove per year, otherwise three would mean any number
const YEAR = 365 * 864e5;

const fromB64 = s => Uint8Array.from(atob(s.replace(/-/g, "+").replace(/_/g, "/")), c => c.charCodeAt(0));
const toB64 = b => btoa(String.fromCharCode(...b)).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");

let keys, keysFor;
async function getKeys(pem) {
  if (keys && keysFor === pem) return keys;
  const der = fromB64(pem.replace(/-----[^-]+-----/g, "").replace(/\s/g, ""));
  const sign = await crypto.subtle.importKey("pkcs8", der, { name: "Ed25519" }, true, ["sign"]);
  const { x } = await crypto.subtle.exportKey("jwk", sign);
  const verify = await crypto.subtle.importKey("jwk", { kty: "OKP", crv: "Ed25519", x }, { name: "Ed25519" }, false, ["verify"]);
  keysFor = pem;
  return (keys = { sign, verify });
}
async function open(env, prefix, text) {
  const s = String(text ?? "").replace(/[\s"']/g, "");
  if (s.length > 2000 || !s.toUpperCase().startsWith(prefix)) return null;
  try {
    const b = fromB64(s.slice(prefix.length)), body = b.slice(0, -64);
    const ok = b.length > 64 && await crypto.subtle.verify("Ed25519", (await getKeys(env.LICENCE_KEY)).verify, b.slice(-64), body);
    return ok ? new TextDecoder().decode(body).split("|") : null;
  } catch { return null; }
}
export async function seal(env, prefix, text) {
  const body = new TextEncoder().encode(text);
  const sig = new Uint8Array(await crypto.subtle.sign("Ed25519", (await getKeys(env.LICENCE_KEY)).sign, body));
  return prefix + toB64(new Uint8Array([...body, ...sig]));
}

const no = message => ({ ok: false, message });
const NOT_A_LICENCE = "This is not a complete license. Copy all of it, from FALK- to the last character.";
const BLOCKED = "This license has been blocked. Reply to the email it came in if you think that is wrong.";

async function answer(path, q, env) {
  if (path === "/api/licence/admin") {
    const c = await open(env, "FALKX-", q.command);
    if (!c || c.length !== 4 || c[0] !== "X" || !(Math.abs(Date.now() / 1000 - Number(c[3])) < 300)) return no("Not allowed.");
    return env.LICENCES.get(env.LICENCES.idFromName(c[2])).admin(c[1]);
  }
  const l = await open(env, "FALK-", q.licence);
  if (!l || l.length !== 5 || l[0] !== "2" || !l[4]) return no(NOT_A_LICENCE);
  const id = l[4], box = env.LICENCES.get(env.LICENCES.idFromName(id));
  if (path === "/api/licence/computers") return box.list();
  const code = String(q.code ?? "");
  if (!/^[0-9a-f]{32}$/.test(code)) return no("The computer code is missing. Copy the whole request.");
  if (path === "/api/licence/remove") return box.remove(code);
  const system = ["Mac", "Windows"].includes(q.system) ? q.system : "Computer";
  if (path === "/api/licence/check") return box.check(code, system);
  if (path === "/api/licence/activate") {
    const r = await box.activate(code, system);
    return r.ok ? { ...r, activation: await seal(env, "FALKA-", `A|${id}|${code}`) } : r;
  }
  return no("Unknown address.");
}

export async function licenceApi(request, env) {
  const send = (o, status = 200) => Response.json(o, { status, headers: { "cache-control": "no-store" } });
  if (request.method !== "POST") return send(no("Use POST."), 405);
  if (!env.LICENCE_KEY || !env.LICENCES) return send(no("Licenses are not open yet."), 503);
  let q;
  try {
    const text = await request.text();
    if (text.length > 4000) throw 0;
    q = JSON.parse(text);
    if (!q || typeof q !== "object") throw 0;
  } catch { return send(no("The request could not be read."), 400); }
  return send(await answer(new URL(request.url).pathname, q, env));
}

// One object per licence. Cloudflare runs its calls in turn, so two computers can never take the same last place.
export const licenceBox = Base => class LicenceBox extends Base {
  async read() { return (await this.ctx.storage.get("licence")) ?? { computers: [], removed: [], gone: [], blocked: false }; }
  write(s) { return this.ctx.storage.put("licence", s); }
  recent(s) { return s.removed.filter(t => Date.now() - t < YEAR); }
  view(s) { return { ok: true, computers: s.computers, max: MAX, removals: Math.max(0, REMOVALS - this.recent(s).length) }; }

  async activate(code, system) {
    const s = await this.read();
    if (s.blocked) return no(BLOCKED);
    if (!s.computers.some(c => c.code === code)) {
      if (s.computers.length >= MAX) return no(`This license is already used on ${MAX} computers. Remove one at falkinstruments.com/license, then press ACTIVATE.`);
      s.computers.push({ code, system, since: Date.now() });
      s.gone = s.gone.filter(c => c !== code);
      await this.write(s);
    }
    return this.view(s);
  }
  async check(code, system) {
    const s = await this.read();
    if (s.blocked || s.gone.includes(code)) return { ok: true, active: false };
    if (!s.computers.some(c => c.code === code) && s.computers.length < MAX) await this.activate(code, system);   // after "clear": back in the list
    return { ok: true, active: true };
  }
  async list() { const s = await this.read(); return s.blocked ? no(BLOCKED) : this.view(s); }
  async remove(code) {
    const s = await this.read();
    if (s.blocked) return no(BLOCKED);
    if (!s.computers.some(c => c.code === code)) return this.view(s);
    s.removed = this.recent(s);
    if (s.removed.length >= REMOVALS) return no(`You can remove ${REMOVALS} computers per year, and they are used up. Reply to the email your license came in and we will sort it out.`);
    s.computers = s.computers.filter(c => c.code !== code);
    s.removed.push(Date.now());
    s.gone = [...s.gone.filter(c => c !== code), code].slice(-100);
    await this.write(s);
    return this.view(s);
  }
  // For the shop (shop.js): has the licence been mailed, is it blocked? And how many times today has somebody asked for a lost licence?
  async order(mailed) {
    if (mailed) await this.ctx.storage.put("mailed", true);
    return { mailed: !!(await this.ctx.storage.get("mailed")), blocked: (await this.read()).blocked };
  }
  async allow(times) {
    const day = Math.floor(Date.now() / 864e5), d = await this.ctx.storage.get("asked"), n = d?.day === day ? d.n : 0;
    if (n >= times) return false;
    await this.ctx.storage.put("asked", { day, n: n + 1 });
    await this.ctx.storage.setAlarm((day + 1) * 864e5);
    return true;
  }
  async alarm() { await this.ctx.storage.delete("asked"); }
  async admin(command) {
    let s = await this.read();
    if (command === "block" || command === "unblock") s.blocked = command === "block";
    else if (command === "clear") s = { ...s, computers: [], removed: [], gone: [] };
    else if (command !== "show") return no("Unknown command.");
    if (command !== "show") await this.write(s);
    return { ...this.view(s), blocked: s.blocked };
  }
};
