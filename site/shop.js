// The shop: one package, all seven machines. Stripe takes the payment and is the seller towards the buyer (Managed Payments), so Stripe also
// handles VAT and sales tax. This file starts the purchase, makes the licence when it is paid, mails it, and blocks it after a refund.
//
// Nothing about the buyer is stored here. The licence id is worked out from the payment, so the same payment always gives the same licence,
// however many times Stripe tells us about it. "Lost your licence" asks Stripe. We only remember that the email has been sent (Durable Object).
//
// Secrets in Cloudflare: LICENCE_KEY, STRIPE_KEY (restricted key, Checkout Sessions: write), STRIPE_WEBHOOK_SECRET, RESEND_KEY.
// Without them the shop answers that it is not open. Test payments (Stripe sandbox) give a licence for the product "test", which opens nothing.
import { seal } from "./licence-server.js";

export const PRICE = 4900;                       // cents, tax included, the same for everyone
const NAME = "Falk Instruments, all seven machines";
const TAX_CODE = "txcd_10202000";                // downloadable software, personal use
const STRIPE_VERSION = "2026-12-16.endive";
const FROM = "Falk Instruments <licence@falkinstruments.com>", REPLY = "hello@falkinstruments.com", SITE = "https://falkinstruments.com";
const SHOW_FOR = 48 * 3600;                      // the thanks page shows the licence for two days from the start of the purchase

const enc = new TextEncoder(), hex = b => [...new Uint8Array(b)].map(x => x.toString(16).padStart(2, "0")).join("");
const sha = async t => hex(await crypto.subtle.digest("SHA-256", enc.encode(t)));
const no = message => ({ ok: false, message });
const open = env => env.LICENCE_KEY && env.LICENCES && env.STRIPE_KEY && env.STRIPE_WEBHOOK_SECRET && env.RESEND_KEY;
const box = (env, name) => env.LICENCES.get(env.LICENCES.idFromName(name));

async function stripe(env, path, form) {
  const r = await fetch((env.STRIPE_API ?? "https://api.stripe.com") + "/v1/" + path, {
    method: form ? "POST" : "GET",
    headers: { authorization: "Bearer " + env.STRIPE_KEY, "stripe-version": STRIPE_VERSION, ...(form && { "content-type": "application/x-www-form-urlencoded" }) },
    body: form && new URLSearchParams(form).toString(),
  });
  const j = await r.json();
  if (!r.ok) { const e = new Error("Stripe " + r.status + " " + (j.error?.code ?? j.error?.type ?? "")); e.status = r.status; throw e; }
  return j;
}

async function buy(env, origin) {
  const s = await stripe(env, "checkout/sessions", {
    mode: "payment",
    "managed_payments[enabled]": "true",
    "line_items[0][quantity]": "1",
    "line_items[0][price_data][currency]": "usd",
    "line_items[0][price_data][unit_amount]": String(PRICE),
    "line_items[0][price_data][tax_behavior]": "inclusive",
    "line_items[0][price_data][product_data][name]": NAME,
    "line_items[0][price_data][product_data][description]": "Six instruments and one effect. VST3 for Mac and Windows, AU for Mac. Three computers.",
    "line_items[0][price_data][product_data][tax_code]": TAX_CODE,
    "metadata[shop]": "falk",
    integration_identifier: "falk_shop_kqzvtmwa",
    success_url: origin + "/thanks/?s={CHECKOUT_SESSION_ID}",
    cancel_url: origin + "/buy/",
  });
  return { ok: true, url: s.url };
}

// Is this a finished payment for our package? Anything else in the same Stripe account is left alone.
const paid = s => s?.metadata?.shop === "falk" && s.payment_status === "paid" && !!s.payment_intent && !!s.customer_details?.email;
const intent = x => typeof x.payment_intent === "string" ? x.payment_intent : x.payment_intent?.id;
const licenceId = async pi => (await sha("falk licence|" + pi)).slice(0, 16);

async function licenceFor(env, s) {
  const clean = t => String(t ?? "").replace(/[|\u0000-\u001f\u007f]/g, " ").replace(/\s+/g, " ").trim().slice(0, 80);
  const email = String(s.customer_details.email).replace(/[|\s]/g, ""), name = clean(s.customer_details.name) || clean(email.split("@")[0]);
  const id = await licenceId(intent(s));
  return { id, name, email, text: await seal(env, "FALK-", `2|${s.livemode === true ? "all" : "test"}|${name}|${email}|${id}`) };
}

const html = t => t.replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" })[c]);
async function mail(env, l, key) {
  const steps = [`Download and install the machines from ${SITE}.`, "Open any of them in your DAW and click the Falk logo, then LICENCE.", "Copy the licence above and press PASTE LICENCE. All seven are open."];
  const more = [`It works on three computers. See or change them at ${SITE}/licence`, `Lost this email? Get it again at ${SITE}/lost`, "Something wrong? Just reply to this email."];
  const text = `Hello ${l.name},\n\nThank you. This is your licence for all seven machines:\n\n${l.text}\n\n${steps.map((t, i) => `${i + 1}. ${t}`).join("\n")}\n\n${more.join("\n")}\n\nFalk Instruments\n`;
  const body = `<div style="font:16px/1.5 Helvetica,Arial,sans-serif;color:#121413;max-width:560px"><p>Hello ${html(l.name)},</p><p>Thank you. This is your licence for all seven machines:</p>`
    + `<p style="font:14px/1.5 Menlo,Consolas,monospace;background:#1b0f05;color:#ffb257;padding:16px;border-radius:5px;word-break:break-all">${l.text}</p>`
    + `<ol>${steps.map(t => `<li>${html(t)}</li>`).join("")}</ol>${more.map(t => `<p>${html(t)}</p>`).join("")}<p>Falk Instruments</p></div>`;
  const r = await fetch((env.RESEND_API ?? "https://api.resend.com") + "/emails", {
    method: "POST", headers: { authorization: "Bearer " + env.RESEND_KEY, "content-type": "application/json", "idempotency-key": key },
    body: JSON.stringify({ from: FROM, to: [l.email], reply_to: REPLY, subject: "Your Falk Instruments licence", text, html: body }),
  });
  if (!r.ok) throw new Error("Resend " + r.status);
}

async function fulfil(env, s) {
  if (!paid(s)) return;
  const l = await licenceFor(env, s), b = box(env, l.id), state = await b.order();
  if (state.blocked || state.mailed) return;
  await mail(env, l, "licence-" + l.id);   // fails = Stripe asks again later, and the key stops doubles
  await b.order(true);
}

// Stripe signs "time.body" with the webhook secret. Without a correct and fresh signature nothing is read.
async function signed(secret, header, body) {
  const parts = String(header ?? "").split(",").map(x => x.split("=")), t = parts.find(p => p[0] === "t")?.[1];
  if (!/^\d+$/.test(t ?? "") || Math.abs(Date.now() / 1000 - Number(t)) > 300) return false;
  const key = await crypto.subtle.importKey("raw", enc.encode(secret), { name: "HMAC", hash: "SHA-256" }, false, ["verify"]);
  for (const [k, v] of parts) if (k === "v1" && /^[0-9a-f]{64}$/.test(v ?? ""))
    if (await crypto.subtle.verify("HMAC", key, Uint8Array.from(v.match(/../g), x => parseInt(x, 16)), enc.encode(t + "." + body))) return true;
  return false;
}

async function event(env, e) {
  const o = e?.data?.object;
  if (!o) return;
  if (e.type === "checkout.session.completed" || e.type === "checkout.session.async_payment_succeeded") return fulfil(env, o);
  const lost = e.type === "charge.dispute.closed" && o.status === "lost";
  if ((lost || (e.type === "charge.refunded" && o.refunded === true)) && o.payment_intent) await box(env, await licenceId(intent(o))).admin("block");   // money back = licence back
}

async function order(env, id) {
  if (!/^cs_[A-Za-z0-9_]{10,200}$/.test(id ?? "")) return no("This page belongs to a purchase. Your licence is in your email.");
  let s;
  try { s = await stripe(env, "checkout/sessions/" + id); } catch (e) { if (e.status === 404) return no("This purchase was not found. Your licence is in your email."); throw e; }
  if (s.metadata?.shop !== "falk") return no("This purchase was not found. Your licence is in your email.");
  if (!paid(s)) return { ok: true, waiting: true };
  if (Date.now() / 1000 - s.created > SHOW_FOR) return no("Your licence is in your email. If you cannot find it, get it again at falkinstruments.com/lost.");
  const l = await licenceFor(env, s);
  if ((await box(env, l.id).order()).blocked) return no("This purchase has been refunded.");
  return { ok: true, licence: l.text, email: l.email, test: s.livemode !== true };
}

// Always the same answer, so nobody can find out who has bought. The mail goes only to the address in the purchase.
const SENT = { ok: true, message: "If there is a licence for that address, it is in your inbox in a minute. Look in the spam folder too." };
async function lost(env, email, ip) {
  email = String(email ?? "").trim();
  if (!/^[^\s@|]{1,64}@[^\s@|]{3,190}$/.test(email)) return no("That does not look like an email address.");
  if (!(await box(env, "ip:" + await sha("falk|" + ip)).allow(10)) || !(await box(env, "mail:" + await sha("falk|" + email.toLowerCase())).allow(3))) return no("That is enough for today. Try again tomorrow, or write to " + REPLY + ".");
  const seen = new Set();
  for (const a of new Set([email, email.toLowerCase()])) {
    const r = await stripe(env, "checkout/sessions?" + new URLSearchParams({ "customer_details[email]": a, status: "complete", limit: "20" }));
    for (const s of r.data) {
      if (!paid(s) || s.customer_details.email.toLowerCase() !== email.toLowerCase()) continue;
      const l = await licenceFor(env, s);
      if (seen.has(l.id) || (await box(env, l.id).order()).blocked) continue;
      seen.add(l.id);
      await mail(env, l, `lost-${l.id}-${crypto.randomUUID()}`);
    }
  }
  return SENT;
}

export async function shopApi(request, env) {
  const send = (o, status = 200) => Response.json(o, { status, headers: { "cache-control": "no-store" } });
  const url = new URL(request.url), path = url.pathname.slice("/api/shop/".length);
  if (!open(env)) return send(no("The shop is not open yet."), 503);
  const hook = path === "stripe";
  if (request.method !== "POST") return send(no("Use POST."), 405);
  try {
    const body = await request.text();
    if (body.length > (hook ? 500000 : 2000)) return send(no("The request is too long."), 413);
    if (hook) {
      if (!await signed(env.STRIPE_WEBHOOK_SECRET, request.headers.get("stripe-signature"), body)) return send(no("Not allowed."), 400);
      await event(env, JSON.parse(body));
      return send({ ok: true });
    }
    if (request.headers.get("origin") !== url.origin) return send(no("Not allowed."), 403);   // only our own pages
    let q; try { q = JSON.parse(body || "{}"); } catch { q = null; }
    if (!q || typeof q !== "object") return send(no("The request could not be read."), 400);
    if (path === "buy") return send(await buy(env, url.origin));
    if (path === "order") return send(await order(env, q.s));
    if (path === "lost") return send(await lost(env, q.email, request.headers.get("cf-connecting-ip") ?? ""));
    return send(no("Unknown address."), 404);
  } catch (e) {
    console.error("shop", path, e.message);   // no names or addresses in the log
    return send(no("Something went wrong on our side. Nothing has been lost. Try again in a minute."), 500);
  }
}
