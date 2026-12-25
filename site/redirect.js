// We were called Falk Instruments until ver.1.0.0. Everything on the old address moves to the new one.
// No licences were sold under the old name, so the licence server is only on the new address. A 1.0.0 that asks here is told to update.
const OLD = ["falkinstruments.com", "www.falkinstruments.com"], NEW = "https://instruments.ijoli.se";
export function moved(request) {
  const u = new URL(request.url);
  if (!OLD.includes(u.hostname)) return null;
  if (u.pathname.startsWith("/api/")) return Response.json({ ok: false, message: "This version is too old for licenses. Download the new one at instruments.ijoli.se." });
  return Response.redirect(NEW + u.pathname + u.search, 301);
}
