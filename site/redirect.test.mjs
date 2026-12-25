// The old address sends people on to the new one, but the licence server there keeps answering. Run: node redirect.test.mjs
import { moved } from "./redirect.js";
let bad = 0; const check = (ok, what) => { if (!ok) bad++; console.log(ok ? "ok  " : "FAIL", what); };
const N = "https://instruments.ijoli.se";
for (const [from, to] of [["https://falkinstruments.com/manuals/ad-6/?a=1", N + "/manuals/ad-6/?a=1"], ["https://www.falkinstruments.com/", N + "/"], ["https://falkinstruments.com/licence", N + "/licence"], ["http://falkinstruments.com/license/", N + "/license/"]]) {
  const r = moved(new Request(from)); check(r?.status === 301 && r.headers.get("location") === to, `${from} goes to ${to}`);
}
for (const h of ["falkinstruments.com", "www.falkinstruments.com"]) for (const p of ["activate", "check", "remove", "computers", "admin"])
  check(moved(new Request(`https://${h}/api/licence/${p}`, { method: "POST", body: "{}" })) === null, `${h}: ${p} is answered in place`);
for (const u of [N + "/", N + "/manuals/", N + "/api/licence/check", "http://127.0.0.1:8787/"]) check(moved(new Request(u)) === null, `${u} stays`);
console.log(bad ? `${bad} failed` : "all ok"); process.exit(bad ? 1 : 0);
