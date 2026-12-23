#!/usr/bin/env python3
"""Skapar en licens. Den hemliga nyckeln finns ALDRIG i repot: Hans har filen falk-licence-key.pem.
   python3 tools/licence.py falk-licence-key.pem all "Namn" nummer          (alla maskiner)
   python3 tools/licence.py falk-licence-key.pem ad-6,kl-27 "Namn" nummer   (utvalda)"""
import base64, sys
from cryptography.hazmat.primitives.serialization import load_pem_private_key

known = {"all", "ad-6", "sh-812", "mdl4", "ls-40", "kl-27", "vo-84", "fx-1"}
if len(sys.argv) != 5: sys.exit(__doc__)
pem, products, name, number = sys.argv[1:]
if not set(products.split(",")) <= known: sys.exit("Okänd maskin: " + products)
if any(c in name + number for c in "|\r\n") or not name.strip(): sys.exit("Namnet får inte vara tomt eller innehålla |")
text = f"1|{products}|{name.strip()}|{number}".encode()
key = load_pem_private_key(open(pem, "rb").read(), None)
print("FALK-" + base64.urlsafe_b64encode(text + key.sign(text)).decode().rstrip("="))
