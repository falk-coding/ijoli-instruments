#!/usr/bin/env python3
"""Skapar och sköter licenser. Den hemliga nyckeln finns ALDRIG i repot: Hans har filen ijoli-license-key.pem.

   python3 tools/licence.py ijoli-license-key.pem new all "Namn" e-post            ny licens, alla maskiner
   python3 tools/licence.py ijoli-license-key.pem new ad-6,kl-27 "Namn" e-post     ny licens, utvalda
   python3 tools/licence.py ijoli-license-key.pem read IJOLI-...                     vem har licensen, och vilket id?
   python3 tools/licence.py ijoli-license-key.pem show|block|unblock|clear ID       fråga servern: visa datorer, spärra, öppna, töm datorlistan

En licens gäller tre datorer. Servern: site/licence-server.js. IJOLI_LICENCE_SERVER byter adress (för tester)."""
import base64, json, os, secrets, sys, time, urllib.request
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives.serialization import load_pem_private_key

KNOWN = {"all", "ad-6", "sh-812", "mdl4", "ls-40", "kl-27", "vo-84", "fx-1"}
SERVER = os.environ.get("IJOLI_LICENCE_SERVER", "https://instruments.ijoli.se")

def seal(key, prefix, text):
    b = text.encode()
    return prefix + base64.urlsafe_b64encode(b + key.sign(b)).decode().rstrip("=")

def licence(key, products, name, email, ident=None):
    name, email = name.strip(), email.strip()
    if not set(products.split(",")) <= KNOWN: sys.exit("Okänd maskin: " + products)
    if not name or any(c in name + email for c in "|\r\n"): sys.exit("Namnet får inte vara tomt eller innehålla |")
    if "@" not in email: sys.exit("E-postadressen ser fel ut: " + email)
    ident = ident or secrets.token_hex(8)
    return ident, seal(key, "IJOLI-", f"2|{products}|{name}|{email}|{ident}")

def main(a):
    if len(a) < 3: sys.exit(__doc__)
    key = load_pem_private_key(open(a[0], "rb").read(), None)
    if a[1] == "new" and len(a) == 5:
        ident, text = licence(key, *a[2:])
        print(f"id: {ident}\n{text}")
    elif a[1] == "read" and len(a) == 3:
        s = "".join(a[2].split()).removeprefix("IJOLI-")
        try:
            b = base64.urlsafe_b64decode(s + "=" * (-len(s) % 4)); key.public_key().verify(b[-64:], b[:-64])
        except (InvalidSignature, ValueError): sys.exit("Inte en äkta licens.")
        print(b[:-64].decode().replace("|", "\n"))
    elif a[1] in ("show", "block", "unblock", "clear") and len(a) == 3:
        q = json.dumps({"command": seal(key, "IJOLIX-", f"X|{a[1]}|{a[2]}|{int(time.time())}")}).encode()
        r = urllib.request.Request(SERVER + "/api/licence/admin", q, {"content-type": "application/json", "user-agent": "ijoli-license"})
        r = json.load(urllib.request.urlopen(r, timeout=20))
        if not r["ok"]: sys.exit(r["message"])
        print("SPÄRRAD" if r["blocked"] else "Öppen", f'- {len(r["computers"])} av {r["max"]} datorer, {r["removals"]} byten kvar i år')
        for c in r["computers"]: print(" ", c["system"], time.strftime("%Y-%m-%d", time.localtime(c["since"] / 1000)), c["code"][:4].upper())
    else: sys.exit(__doc__)

if __name__ == "__main__": main(sys.argv[1:])
