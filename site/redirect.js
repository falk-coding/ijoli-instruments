// We were called Falk Instruments until ver.1.0.0. Pages on the old address move to the new one.
// Never /api/: released versions ask the licence server on the old address, and a redirect would turn their POST into a GET.
const OLD = ["falkinstruments.com", "www.falkinstruments.com"], NEW = "https://instruments.ijoli.se";
export function moved(request) {
  const u = new URL(request.url);
  return OLD.includes(u.hostname) && !u.pathname.startsWith("/api/") ? Response.redirect(NEW + u.pathname + u.search, 301) : null;
}
