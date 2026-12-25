// Tests the licence server for real, in Cloudflare's own local runtime. From site/:
//   node licence.test.mjs key > /tmp/dev.vars && npx wrangler dev --port 8787 --env-file /tmp/dev.vars &   then   node licence.test.mjs
// The test key is made from a fixed text, so it opens nothing real. The same key is used by shared/license/Tests.h.
import crypto from "node:crypto";
const seed = crypto.createHash("sha256").update("ijoli instruments licence test").digest();
const der = Buffer.concat([Buffer.from("302e020100300506032b657004220420", "hex"), seed]);
const key = crypto.createPrivateKey({ key: der, format: "der", type: "pkcs8" });
if (process.argv[2] === "key") { console.log(`LICENCE_KEY="${key.export({ format: "pem", type: "pkcs8" }).trim().replace(/\n/g, "\\n")}"`); process.exit(); }

const base = process.env.IJOLI_LICENCE_SERVER ?? "http://127.0.0.1:8787";
const seal = (p, t, k = key) => p + Buffer.concat([Buffer.from(t), crypto.sign(null, Buffer.from(t), k)]).toString("base64url");
const post = async (path, body, raw) => (await fetch(`${base}/api/licence/${path}`, { method: "POST", body: raw ?? JSON.stringify(body) })).json();
const code = n => crypto.createHash("md5").update("computer " + n).digest("hex");
const lic = (id = crypto.randomBytes(8).toString("hex"), k = key) => ({ id, text: seal("IJOLI-", `2|all|Åsa Öberg|asa@example.com|${id}`, k) });
const admin = (c, id, at = Date.now() / 1000, k = key) => post("admin", { command: seal("IJOLIX-", `X|${c}|${id}|${Math.floor(at)}`, k) });
let bad = 0; const check = (ok, what) => { if (!ok) bad++; console.log(ok ? "ok  " : "FAIL", what); };

const a = lic(), act = (l, n, system = "Mac") => post("activate", { licence: l?.text ?? l, code: code(n), system });
let r = await act(a, 1);
check(r.ok && r.activation === seal("IJOLIA-", `A|${a.id}|${code(1)}`), "first computer, correctly signed answer");
r = await act(a, 1); check(r.ok && r.computers.length === 1, "same computer again takes no new place");
r = await act("\u201c" + a.text.slice(0, 20) + "\u200b\u00a0\r\n" + a.text.slice(20) + "\ufeff\u201d", 1); check(r.ok && r.computers.length === 1, "invisible characters and curly quotes from a mail app are ignored");
await act(a, 2, "Windows"); r = await act(a, 3, "<b>"); check(r.ok && r.computers.length === 3 && r.computers[2].system === "Computer", "three computers");
r = await act(a, 4); check(!r.ok && !r.activation && /3 computers/.test(r.message), "the fourth is refused");
r = await act(a, 2); check(r.ok, "an old computer still works when the licence is full");
r = await post("remove", { licence: a.text, code: code(1) }); check(r.ok && r.computers.length === 2 && r.removals === 2, "remove one");
r = await post("remove", { licence: a.text, code: code(1) }); check(r.ok && r.removals === 2, "removing it twice costs nothing");
r = await act(a, 4); check(r.ok, "then there is room again");
await post("remove", { licence: a.text, code: code(2) }); r = await post("remove", { licence: a.text, code: code(3) }); check(r.ok && r.removals === 0, "three removals");
r = await post("remove", { licence: a.text, code: code(4) }); check(!r.ok, "the fourth removal in a year is refused");
r = await admin("clear", a.id); check(r.ok && !r.computers.length && r.removals === 3, "clear");
const m = lic(), ask = (l, n) => post("check", { licence: l.text, code: code(n), system: "Mac" });
await act(m, 1); await act(m, 2);
check((await ask(m, 1)).active === true, "monthly check: yes");
await post("remove", { licence: m.text, code: code(1) }); check((await ask(m, 1)).active === false && (await ask(m, 2)).active === true, "monthly check: no for the removed computer only");
await act(m, 1); check((await ask(m, 1)).active === true, "monthly check: activated again");
await admin("clear", m.id); check((await ask(m, 2)).active === true && (await post("computers", { licence: m.text })).computers.length === 1, "monthly check: an unknown computer gets a yes and a place");
await act(m, 3); await act(m, 4); check((await ask(m, 9)).active === true && (await post("computers", { licence: m.text })).computers.length === 3, "monthly check: a full licence never grows");
await admin("block", m.id); check((await ask(m, 2)).active === false, "monthly check: no when blocked");
await admin("unblock", m.id); check((await ask(m, 2)).active === true, "monthly check: yes again");
check((await post("check", { licence: "IJOLI-x", code: code(1) })).active === undefined, "monthly check: rubbish is neither yes nor no");
const b = lic(); const many = await Promise.all([...Array(12)].map((_, n) => act(b, "race" + n)));
check(many.filter(x => x.ok).length === 3, "twelve at the same moment: exactly three");
r = await admin("block", b.id); check(r.ok && r.blocked, "block");
r = await act(b, "race0"); check(!r.ok && /blocked/.test(r.message), "blocked: no activation"); check(!(await post("computers", { licence: b.text })).ok, "blocked: no list");
await admin("unblock", b.id); check((await post("computers", { licence: b.text })).computers.length === 3, "unblock");
check((await act(a, 9)).computers.length === 1, "licences do not affect each other");
const other = crypto.generateKeyPairSync("ed25519").privateKey, t = a.text;
for (const [l, what] of [[lic(a.id, other).text, "another key"], [t.slice(0, 30) + (t[30] === "A" ? "B" : "A") + t.slice(31), "one changed character"], [t.slice(0, -5), "cut short"], ["", "empty"], [null, "null"], ["IJOLI-!!", "rubbish"],
  [seal("IJOLI-", "1|all|Old|1"), "the old kind without a limit"], [seal("IJOLIA-", `A|${a.id}|${code(1)}`), "an activation"], [seal("IJOLI-", `A|${a.id}|${code(1)}`), "an activation dressed as a licence"]])
  check(!(await act(l, 1)).ok, "refused: " + what);
check(!(await post("activate", { licence: t, code: "x" })).ok && !(await post("activate", { licence: t })).ok, "refused: wrong code");
check((await act(t.slice(0, 40) + "\r\n  " + t.slice(40) + " ", 9)).ok, "a licence broken over two lines by the email program works");
check(!(await admin("block", a.id, Date.now() / 1000 - 400)).ok && !(await admin("block", a.id, Date.now() / 1000, other)).ok && !(await admin("eat", a.id)).ok, "refused: old, forged and unknown commands");
check(!(await post("activate", 0, "{")).ok && !(await post("activate", 0, "null")).ok && !(await post("activate", 0, JSON.stringify({ x: "y".repeat(5000) }))).ok && !(await post("nothing", { licence: t, code: code(1) })).ok, "refused: broken, too long and unknown requests");
check((await fetch(`${base}/api/licence/activate`)).status === 405, "refused: GET");
check(!JSON.stringify(await admin("show", a.id)).includes("asa@"), "the email is not stored");
check((await fetch(base + "/")).ok, "the site still works");
const au = await fetch(base + "/" + process.env.IJOLI_AUDIO, { headers: { range: "bytes=0-99" } }); if (process.env.IJOLI_AUDIO) check(au.status === 206, "sound still answers byte ranges");
console.log(bad ? `${bad} FAILED` : "ALL OK"); process.exit(bad ? 1 : 0);
