// Tests the shop in Cloudflare's local runtime, against a pretend Stripe and Resend on port 8790. From site/:
//   node licence.test.mjs key > /tmp/dev.vars && node shop.test.mjs vars >> /tmp/dev.vars
//   npx wrangler dev --port 8787 --env-file /tmp/dev.vars &   then   node shop.test.mjs      (stay = keep the pretend services running, for trying the pages)
import crypto from "node:crypto"; import http from "node:http";
if (process.argv[2] === "vars") { console.log("STRIPE_KEY=rk_test_x\nSTRIPE_WEBHOOK_SECRET=whsec_test\nRESEND_KEY=re_x\nSTRIPE_API=http://127.0.0.1:8790\nRESEND_API=http://127.0.0.1:8790"); process.exit(); }
const base = process.env.FALK_LICENCE_SERVER ?? "http://127.0.0.1:8787";
const sessions = new Map(), mails = [], made = []; let mailDown = false, stripeDown = false;
const session = (o = {}) => { const r = crypto.randomBytes(12).toString("hex"), s = { id: "cs_test_" + r, object: "checkout.session", livemode: true, created: Math.floor(Date.now() / 1000), status: "complete", payment_status: "paid", payment_intent: "pi_" + r, metadata: { shop: "falk" }, customer_details: { email: `anna.${r}@example.com`, name: "Åsa Öberg" }, ...o }; sessions.set(s.id, s); return s; };
http.createServer(async (q, a) => {
  let b = ""; for await (const c of q) b += c; const u = new URL(q.url, "http://x"), send = (o, c = 200) => { a.writeHead(c, { "content-type": "application/json" }); a.end(JSON.stringify(o)); };
  if (u.pathname === "/emails") { if (mailDown) return send({}, 500); if (!mails.some(m => m.key === q.headers["idempotency-key"])) mails.push({ key: q.headers["idempotency-key"], ...JSON.parse(b) }); return send({ id: "x" }); }
  if (stripeDown) return send({ error: { type: "api_error" } }, 500);
  if (q.method === "POST") { const f = Object.fromEntries(new URLSearchParams(b)); made.push({ f, h: q.headers }); const s = session(); return send({ ...s, url: f.success_url.replace("{CHECKOUT_SESSION_ID}", s.id) }); }
  if (u.pathname === "/v1/checkout/sessions") return send({ data: [...sessions.values()].filter(s => s.customer_details?.email === u.searchParams.get("customer_details[email]")) });
  const s = sessions.get(u.pathname.split("/").pop()); return s ? send(s) : send({ error: { code: "resource_missing" } }, 404);
}).listen(8790, "127.0.0.1");
if (process.argv[2] === "stay") { console.log("pretend Stripe and Resend on 8790"); } else {
const raw = (path, body, h) => fetch(`${base}/api/shop/${path}`, { method: "POST", body: typeof body === "string" ? body : JSON.stringify(body), headers: { origin: base, ...h } });
const post = async (...a) => (await raw(...a)).json();
const hook = (type, object, { secret = "whsec_test", at = Math.floor(Date.now() / 1000), change = x => x } = {}) => { const b = JSON.stringify({ type, data: { object } }); return raw("stripe", change(b), { "stripe-signature": `t=${at},v1=${"0".repeat(64)},v1=${crypto.createHmac("sha256", secret).update(at + "." + b).digest("hex")}` }); };
const to = s => mails.filter(m => m.to[0] === s.customer_details.email);
const licence = m => m.text.match(/FALK-\S+/)[0], inside = l => Buffer.from(l.slice(5), "base64url").subarray(0, -64).toString();
const lic = async (p, l, extra) => (await fetch(`${base}/api/licence/${p}`, { method: "POST", body: JSON.stringify({ licence: l, ...extra }) })).json();
let bad = 0; const check = (ok, what) => { if (!ok) bad++; console.log(ok ? "ok  " : "FAIL", what); };

let r = await post("buy", {}); const f = made[0].f;
check(r.ok && r.url.includes("/thanks/?s=cs_"), "buy gives an address to pay at");
check(f["line_items[0][price_data][unit_amount]"] === "4900" && f["line_items[0][price_data][currency]"] === "usd" && f["managed_payments[enabled]"] === "true" && f["line_items[0][price_data][tax_behavior]"] === "inclusive", "49 dollars, tax included, Stripe is the seller");
check(!Object.keys(f).some(k => /payment_method_types|automatic_tax|invoice_creation/.test(k)), "nothing that Managed Payments refuses");
r = await raw("buy", { price: 1 }); check(r.ok && made[1].f["line_items[0][price_data][unit_amount]"] === "4900", "the buyer cannot change the price");
check((await raw("buy", {}, { origin: "https://evil.example" })).status === 403, "refused: another site");
const a = session(); check((await hook("checkout.session.completed", a)).status === 200 && to(a).length === 1, "paid: the licence is mailed");
const L = licence(to(a)[0]); check(/^2\|all\|Åsa Öberg\|anna\.[0-9a-f]+@example\.com\|[0-9a-f]{16}$/.test(inside(L)), "the licence has name, email and all machines");
check((await lic("activate", L, { code: "a".repeat(32), system: "Mac" })).ok, "the licence server accepts it");
await Promise.all([1, 2, 3].map(() => hook("checkout.session.completed", a))); await hook("checkout.session.async_payment_succeeded", a); check(to(a).length === 1, "told five times: one email");
r = await post("order", { s: a.id }); check(r.licence === L && r.test === false, "the thanks page shows the same licence");
const late = session({ payment_status: "unpaid" }); await hook("checkout.session.completed", late); check(!to(late).length && (await post("order", { s: late.id })).waiting, "not paid yet: no licence");
late.payment_status = "paid"; await hook("checkout.session.async_payment_succeeded", late); check(to(late).length === 1, "paid later: licence");
const d = session(); mailDown = true; check((await hook("checkout.session.completed", d)).status === 500, "email down: Stripe is told to try again"); mailDown = false; await hook("checkout.session.completed", d); check(to(d).length === 1, "and then it arrives");
const n = session();
for (const [o, w] of [[{ secret: "whsec_other" }, "another secret"], [{ at: Math.floor(Date.now() / 1000) - 400 }, "an old message"], [{ change: b => b.replace("paid", "Paid") }, "a changed message"]]) check((await hook("checkout.session.completed", n, o)).status === 400, "refused: " + w);
check((await raw("stripe", { type: "checkout.session.completed", data: { object: n } })).status === 400 && !to(n).length, "refused: no signature");
const t = session({ livemode: false }); await hook("checkout.session.completed", t); check(inside(licence(to(t)[0])).startsWith("2|test|") && (await post("order", { s: t.id })).test, "test money gives a licence that opens nothing");
const o = session({ metadata: {} }); await hook("checkout.session.completed", o); check(!to(o).length && !(await post("order", { s: o.id })).ok, "other products in the same Stripe account are left alone");
const e = session({ customer_details: { email: "bo|x@example.com", name: "Bo | Ek\n<b>" } }); await hook("checkout.session.completed", e); const em = mails.at(-1); check(inside(licence(em)).split("|").length === 5 && !em.html.includes("<b>"), "strange characters in the name do no harm");
const nn = session(); nn.customer_details.name = null; await hook("checkout.session.completed", nn); check(/\|anna\./.test(inside(licence(to(nn)[0]))), "no name: the start of the email address");
const old = session({ created: Math.floor(Date.now() / 1000) - 3 * 86400 }); r = await post("order", { s: old.id }); check(!r.ok && !r.licence, "the thanks page stops showing the licence after two days");
check(!(await post("order", { s: "cs_test_doesnotexist" })).ok && !(await post("order", { s: "../charges" })).ok && !(await post("order", {})).ok, "refused: unknown purchases");
r = await post("lost", { email: a.customer_details.email.toUpperCase().toLowerCase() }); const same = JSON.stringify(r); check(r.ok && to(a).length === 2 && licence(to(a)[1]) === L, "lost: the same licence again");
check(JSON.stringify(await post("lost", { email: "nobody@example.com" })) === same, "lost: the same answer for an address without a licence");
await post("lost", { email: a.customer_details.email }); await post("lost", { email: a.customer_details.email }); r = await post("lost", { email: a.customer_details.email }); check(!r.ok && to(a).length === 4, "lost: three times a day");
check(!(await post("lost", { email: "x" })).ok, "lost: not an address");
await hook("charge.refunded", { payment_intent: a.payment_intent, refunded: false }); check((await lic("computers", L)).ok, "part of the money back: still open");
await hook("charge.refunded", { payment_intent: a.payment_intent, refunded: true }); check(!(await lic("computers", L)).ok && (await lic("check", L, { code: "a".repeat(32) })).active === false, "all money back: blocked");
check(!(await post("order", { s: a.id })).licence, "refunded: not on the thanks page");
const rf = session(); await hook("charge.refunded", { payment_intent: rf.payment_intent, refunded: true }); await hook("checkout.session.completed", rf); check(!to(rf).length, "refund heard of before the purchase: no licence");
const dp = session(); await hook("checkout.session.completed", dp); const DL = licence(to(dp)[0]); await hook("charge.dispute.closed", { payment_intent: dp.payment_intent, status: "won" }); const won = (await lic("computers", DL)).ok; await hook("charge.dispute.closed", { payment_intent: dp.payment_intent, status: "lost" }); check(won && !(await lic("computers", DL)).ok, "card dispute: blocked only when lost");
check((await hook("something.else", {})).status === 200, "unknown messages are fine");
const w = session(), us = s => mails.filter(m => m.to[0] === "hello@falkinstruments.com" && m.reply_to === s); await hook("checkout.session.completed", w); const W = licence(to(w)[0]), we = w.customer_details.email;
check(/\/withdraw/.test(to(w)[0].text), "the purchase email tells about the 14 days");
r = await post("withdraw", { name: "Åsa <b>\nBcc: x", email: we }); const rc = to(w)[1];
check(r.ok && us(we).length === 1 && us(we)[0].text.includes("/payments/" + w.payment_intent) && /Within 14 days/.test(us(we)[0].text), "withdraw: we get a link to the payment");
check(rc && /I withdraw/.test(rc.text) && /Received: \d{4}-\d\d-\d\d \d\d:\d\d UTC/.test(rc.text) && rc.text.includes("bought ") && !rc.html.includes("<b>") && !/\nBcc/.test(rc.text), "withdraw: the buyer gets a receipt with the time");
check((await lic("computers", W)).ok, "withdraw: nothing is blocked before the refund"); await hook("charge.refunded", { payment_intent: w.payment_intent, refunded: true }); check(!(await lic("computers", W)).ok, "withdraw: blocked after the refund");
r = await post("withdraw", { name: "Bo", email: "nobody2@example.com" }); check(r.ok && !mails.some(m => m.to[0] === "nobody2@example.com") && /No purchase found/.test(us("nobody2@example.com")[0].text), "withdraw: strangers get no email, we are told");
const w2 = session({ created: Math.floor(Date.now() / 1000) - 40 * 86400 }); await post("withdraw", { name: "Bo", email: w2.customer_details.email }); check(/MORE THAN 14/.test(us(w2.customer_details.email)[0].text) && /older than 14 days/.test(to(w2)[0].text), "withdraw: too late is said clearly");
const w3 = session(); mailDown = true; check((await raw("withdraw", { name: "Bo", email: w3.customer_details.email })).status === 500, "withdraw: email down gives an error, not a yes"); mailDown = false;
check(!(await post("withdraw", { email: we })).ok && !(await post("withdraw", { name: "Bo", email: "x" })).ok, "withdraw: name and address are needed");
for (let i = 0; i < 9; i++) r = await post("withdraw", { name: "Bo", email: `v${i}@example.com` }); check(!r.ok, "withdraw: a limit per visitor");
stripeDown = true; r = await raw("buy", {}); check(r.status === 500 && !/stripe/i.test(await r.text()), "Stripe down: a kind answer"); stripeDown = false;
check((await fetch(base + "/api/shop/buy")).status === 405 && (await raw("buy", "{")).status === 400 && (await raw("buy", "x".repeat(3000))).status === 413 && (await raw("nothing", {})).status === 404, "refused: broken requests");
for (let i = 0; i < 12; i++) r = await post("lost", { email: `n${i}@example.com` }); check(!r.ok, "lost: a limit per visitor");
console.log(bad ? `${bad} FAILED` : "ALL OK"); process.exit(bad ? 1 : 0);
}
