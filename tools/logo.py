"""Ritar ijoli-märket (två i, det andra upp och ned) som slitet tryck till panelernas bilder. Kör: python3 tools/logo.py
dark = svartbruna streck (AD-6, LS-40), light = smutsvita (övriga), båda med roströda punkter. plain = smutsvita punkter: VO-84 är själv röd (Hans, 2026-12-25).
Bilden är 129 x 144 med märket i mitten, samma mått som den tidigare loggan. Samma slump varje gång, så bilden blir alltid likadan.
Formerna är desamma som i shared/assets/ijoli-mark.svg."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
A = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../shared/assets/")
W, H, S = 129, 144, 8
INK = {"light": (196, 184, 156), "dark": (43, 36, 29)}      # smutsvitt och svartbrunt
RED = {"light": (142, 58, 42), "dark": (128, 47, 34)}       # rostrött, matt

def noise(rng, cell):
    small = Image.fromarray((rng.random((H // cell + 3, W // cell + 3)) * 255).astype("uint8"))
    return np.asarray(small.resize((W, H), Image.BICUBIC), float) / 255

def shape(draw):
    m = Image.new("L", (W * S, H * S)); d = ImageDraw.Draw(m); k = 140 / 144; ox, oy = (W - 90 * k) / 2, 2
    p = lambda *v: [((x * k + (ox if i % 2 == 0 else oy)) * S) for i, x in enumerate(v)]
    draw(d, p); return np.asarray(m.resize((W, H), Image.LANCZOS), float) / 255

bars = shape(lambda d, p: (d.rectangle(p(5, 51, 35, 144), 255), d.rectangle(p(55, 0, 85, 93), 255)))
dots = shape(lambda d, p: (d.ellipse(p(0, 0, 40, 40), 255), d.ellipse(p(50, 104, 90, 144), 255)))
for folder, look, red in (("dark", "dark", True), ("light", "light", True), ("plain", "light", False)):
    rng = np.random.default_rng(812)
    grime, patches, chips = noise(rng, 22), noise(rng, 9), noise(rng, 4)
    cover = bars + dots
    soft = np.asarray(Image.fromarray((np.clip(cover, 0, 1) * 255).astype("uint8")).filter(ImageFilter.GaussianBlur(4)), float) / 255
    edge = np.clip((0.86 - soft) * 2.2, 0, 1)                                              # aningen mer i kanterna
    worn = np.clip((chips * 0.60 + patches * 0.40 + edge * 0.04 - 0.72) * 5, 0, 1)         # små bortfall
    alpha = np.clip(cover, 0, 1) * (1 - 0.55 * worn) * (0.84 + 0.14 * patches)
    tone = (0.82 + 0.26 * grime + 0.12 * (patches - 0.5))[..., None]
    c = np.where((dots > bars)[..., None] & red, RED[look], INK[look]) * tone
    Image.fromarray(np.dstack([np.clip(c, 0, 255), alpha * 255]).astype("uint8"), "RGBA").save(A + folder + "/logo_mark.png")
