#!/usr/bin/env python3
"""Förhandsvisning av mdl4s panel utan JUCE: läser Source/ui/Layout.h och assets/*.png och ritar
samma sak som editorn (bakgrund, slitage, rattar, knappar, silkscreen, klaviatur).
Displayen visar exempeltext (seed 001, glid, fri, latch, 5 toner).

Kör:  python3 tools/preview.py [utfil.png] [--skala 2]
"""
import math
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_assets import Blend

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SILK = (221, 211, 187)
SILK_LABEL = (196, 184, 156)
SILK_DIM = (161, 151, 127)
PLATE_DARK = (44, 39, 34)
KEY_WHITE = (216, 208, 188)
KEY_BLACK = (31, 28, 25)
KEY_MAT = (201, 167, 122)
LED_ON = (214, 124, 38)
LED_OFF = (40, 29, 21)
A0, A1 = math.radians(-135), math.radians(135)
TICK_GAP = 8
DISP_COLS = (12, 96, 156, 206)   # displayns fasta kolumner (samma som Editor.cpp)

# Standardvärden normaliserade 0..1 (som i Parameters.cpp).
DEFAULTS = dict(droneLvl=.55, droneTone=.35, sub=.5, width=.4, padLvl=.5, padTone=.4, glide=.55, change=.435,
                pulseLvl=.3, steps=1.0, hits=.267, rot=0, dens=.7, klang=.4, rain=0, wind=.15, crick=0, sea=0,
                rum=.7, size=.7, dark=.5, eko=.3, ekoTid=.25, fb=.5, warm=.3, ljus=.5, rorelse=.4, vol=.8, seed=0, byte=0,
                fieldSmp=.7, pulseTune=.5, cutoff=1.0, reso=0.0)
TOGGLES_ON = {"fxOn": True, "latch": True, "oktav": False, "pulseSrc": True}
SLOT_NAMES = {0: "FOREST-RAIN.WAV", 1: "KALIMBA-C4.WAV"}
TICKS = {"byte": ["GLIDE", "DIRECT", "BAR"]}
EXAMPLE_MAT = {45, 57, 60, 64, 71}
EXAMPLE_SOUND = {45, 57, 64, 71, 76}


def parse_layout():
    src = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    num = r"(-?[\d.]+)f?"
    knobs = [(m[0], m[1], float(m[2]), float(m[3]), m[4]) for m in
             re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*Kind::(\w+)\s*\}", src)]
    sections = [(m[0], *map(float, m[1:])) for m in
                re.findall(r'\{\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r"\s*\}", src)]
    toggles = [(m[0], m[1], float(m[2]), float(m[3])) for m in
               re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r"\s*\}", src)]
    head = src[src.index("constexpr PanelLayout kLayout"):]
    head = re.sub(r"//[^\n]*", "", head)
    head = head[:head.index("{{")]
    v = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", head)]
    disp = v[14:18]
    return dict(refW=v[0], refH=v[1], small=v[2], large=v[3], stepped=v[4], toggle=v[5], pad=v[6], gap=v[7],
                logo=(v[8], v[9]), mark=(v[10], v[11]), led=(v[12], v[13]), knobs=knobs, sections=sections, toggles=toggles, disp=disp)


def _f(name, px):
    return ImageFont.truetype(os.path.join(ROOT, "fonts", name), max(6, int(round(px / 1.17))))


def label(px, bold=True):   # Helvetica Condensed-typ
    return _f("texgyreheroscn-bold.otf" if bold else "texgyreheroscn-regular.otf", px)


def head(px):               # Helvetica Bold-typ
    return _f("texgyreheros-bold.otf", px)


def brand(px):              # Eurostile/Microgramma-typ
    return _f("Michroma-Regular.ttf", px)


def mono(px):               # bara displayen
    return _f("DejaVuSansMono-Bold.ttf", px)


TRACK = {}  # font -> extra spärrning (andel av storlek), som withExtraKerningFactor i JUCE


def font(px, bold=True):
    return label(px, bold)


def asset(name):
    p = os.path.join(ROOT, "assets", name)
    return Image.open(p).convert("RGBA") if os.path.exists(p) else None


def frame(strip, pos):
    w = strip.width
    n = strip.height // w
    i = max(0, min(n - 1, round(pos * (n - 1))))
    return strip.crop((0, i * w, w, (i + 1) * w))


# --- liten kopia av Source/music/Theory.cpp för förhandsvisningen ---
MODES = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 6, 7, 9, 11], [0, 2, 4, 5, 7, 9, 10], [0, 2, 4, 5, 7, 9, 11]]
MODE_NAMES = ["MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD.", "MAJOR"]
SHARP = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
FLAT = ["C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"]
ROM_UP = ["I", "II", "III", "IV", "V", "VI", "VII"]; ROM_LO = [r.lower() for r in ROM_UP]
PROGS = [[0, 5, 2, 6], [0, 3, 5, 4], [0, 6, 5, 6], [5, 3, 0, 4]]


def _pitch(m, i): return 12 * (i // 7) + MODES[m][i % 7]


def flats(key, m): return ((key + [3, -2, -4, -5, -7, 0][m]) % 12) in (5, 10, 3, 8, 1, 6)


def diatonic(key, m, d):
    root = _pitch(m, d); i3 = _pitch(m, d + 2) - root; i5 = _pitch(m, d + 4) - root; i7 = _pitch(m, d + 6) - root
    i2 = _pitch(m, d + 8) - root - 12; f9 = i2 == 1
    if f9: i2 = _pitch(m, d + 3) - root
    bass = 36 + key % 12 + root
    while bass > 47: bass -= 12
    notes = sorted(set([bass, bass + i5 + 12, bass + i7 + 12, bass + i2 + 24, bass + i3 + 24]))
    minor, dim = i3 == 3, i5 == 6
    q = "m7b5" if dim else ("m11" if f9 else "m9") if minor else (("maj7(add11)" if i7 == 11 else "7(add11)") if f9 else ("maj9" if i7 == 11 else "9"))
    name = (FLAT if flats(key, m) else SHARP)[(key + root) % 12] + q
    rom = (ROM_LO if (minor or dim) else ROM_UP)[d] + ("°" if dim else "")
    return notes, name, rom


def chord_page(img, d, S, L, key=9, mode=0, selected=0):
    """Ritar ACKORD-sidan ovanpå panelen (samma koordinater som Layout.h kChord)."""
    src = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    head = src[src.index("constexpr ChordLayout kChord"):]
    v = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", re.sub(r"//[^\n]*", "", head))[:32]]
    pb, page, ks, ms, hint = v[0:4], v[4:8], v[8:12], v[12:16], v[16:20]
    chY = v[20]; cx, cy, cw, ch, cg = v[21:26]; prY = v[26]; px, py, pw, ph, pg = v[27:32]
    s = lambda q: q * S
    bg = asset("panel_bg.png")
    crop = bg.resize((int(L["refW"] * S), int(L["refH"] * S)), Image.LANCZOS).crop((int(s(page[0])), int(s(page[1])), int(s(page[0] + page[2])), int(s(page[1] + page[3]))))
    img.alpha_composite(crop, (int(s(page[0])), int(s(page[1]))))
    d.rounded_rectangle([s(page[0] + 4), s(page[1] + 8), s(page[0] + page[2] - 4), s(page[1] + page[3] - 10)], radius=s(5), outline=SILK_DIM + (230,), width=max(1, int(1.4 * S)))
    d.rounded_rectangle([s(page[0] + 8), s(page[1] + 12), s(page[0] + page[2] - 8), s(page[1] + page[3] - 14)], radius=s(3), outline=SILK_DIM + (90,), width=max(1, int(0.8 * S)))
    return dict(pb=pb, ks=ks, ms=ms, hint=hint, chY=chY, c=(cx, cy, cw, ch, cg), prY=prY, p=(px, py, pw, ph, pg), key=key, mode=mode, sel=selected)


def main():
    args = [a for a in sys.argv[1:]]
    ackord = "--ackord" in args
    if ackord: args.remove("--ackord")
    S = 2.0
    if "--skala" in args:
        i = args.index("--skala"); S = float(args[i + 1]); del args[i:i + 2]
    out = args[0] if args else os.path.join(ROOT, "preview.png")
    L = parse_layout()
    src_layout = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    W, H = int(L["refW"] * S), int(L["refH"] * S)

    bg = asset("panel_bg.png")
    img = bg.resize((W, H), Image.LANCZOS) if bg else Image.new("RGBA", (W, H), (59, 52, 45, 255))
    wear = asset("wear_overlay.png")
    if wear: img.alpha_composite(wear.resize((W, H), Image.LANCZOS))
    base = img
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))   # tryck-lager (får ojämnhet)
    d = Blend(img)
    s = lambda v: v * S

    def text(x, y, w, h, t, f, col, align="c", track=None):
        if track is None:
            track = 0.14 if "heros-bold" in f.path else (0.06 if "heroscn" in f.path else 0.0)
        extra = track * f.size * 1.17
        widths = [d.textlength(ch, font=f) for ch in t]
        tw = sum(widths) + extra * max(0, len(t) - 1)
        bb = d.textbbox((0, 0), t, font=f)
        th = bb[3] - bb[1]
        tx = s(x) + (s(w) - tw) / 2 if align == "c" else (s(x + w) - tw if align == "r" else s(x))
        ty = s(y) + (s(h) - th) / 2 - bb[1]
        for ch, cw in zip(t, widths):
            d.text((tx, ty), ch, font=f, fill=col)
            tx += cw + extra

    def led(cx, cy, dia, on):
        r = s(dia) / 2
        d.ellipse([s(cx) - r - S, s(cy) - r - S, s(cx) + r + S, s(cy) + r + S], fill=(0, 0, 0, 128))
        d.ellipse([s(cx) - r, s(cy) - r, s(cx) + r, s(cy) + r], fill=LED_ON if on else LED_OFF)
        if on:
            d.ellipse([s(cx) - r * 0.7, s(cy) - r * 0.7, s(cx) + r * 0.7, s(cy) + r * 0.7], fill=(238, 156, 64))
            d.ellipse([s(cx) - r * 0.52, s(cy) - r * 0.64, s(cx) + r * 0.1, s(cy) - r * 0.04], fill=(252, 214, 150))

    # logomärke: monogrammet om det finns, annars sol över horisont
    lx, ly, ms = L["logo"][0], L["logo"][1], 36
    mark = asset("logo_mark.png")
    if mark:
        mw = ms * mark.width / mark.height
        img.alpha_composite(mark.resize((int(s(mw)), int(s(ms))), Image.LANCZOS), (int(s(L["mark"][0])), int(s(L["mark"][1]))))
    nf, sf = brand(26 * S), label(10 * S, False)
    name, sub = "MDL4", "GENERATIVE AMBIENT"
    nw, sw = d.textlength(name, font=nf) / S, d.textlength(sub, font=sf) / S
    target = max(nw, sw)
    text(lx, ly - 1, target + 40, 28, name, nf, SILK, "l", track=(target - nw) / (len(name) - 1) / (nf.size * 1.17 / S))
    text(lx, ly + 27, target + 20, 12, sub, sf, SILK_DIM, "l", track=(target - sw) / (len(sub) - 1) / (sf.size * 1.17 / S))
    text(L["led"][0] + 9, L["led"][1] - 7, 40, 14, "MIDI", label(10 * S), SILK_DIM, "l")
    # sektioner: sliten ram med rubrik i överkanten; DRONE/MAKRO tydligare + infälld platta
    for (lab, x, y, w, h, fr) in L["sections"]:
        f = head(12 * S)
        tw = (d.textlength(lab, font=f) + 0.14 * f.size * 1.17 * (len(lab) - 1)) / S + 16
        cx = x + w / 2
        x0, x1, y0, y1 = x + 4, x + w - 4, y, y + h
        if fr >= 2:
            ins = Image.new("RGBA", (W, H), (0, 0, 0, 0))
            idr = ImageDraw.Draw(ins)
            idr.rounded_rectangle([s(x0), s(y0), s(x1), s(y1)], radius=s(5), fill=(0, 0, 0, 26))
            idr.line([s(x0 + 5), s(y0 + 1), s(x1 - 5), s(y0 + 1)], fill=(0, 0, 0, 64), width=int(S))
            idr.line([s(x0 + 5), s(y1 - 1), s(x1 - 5), s(y1 - 1)], fill=(255, 255, 255, 13), width=int(S))
            base.alpha_composite(ins)
        col = SILK_DIM + (int(255 * (0.9 if fr >= 2 else 0.6)),)
        lw = max(1, int(S * (1.4 if fr >= 2 else 1.0)))
        r = 5
        d.line([s(cx + tw / 2), s(y0), s(x1 - r), s(y0)], fill=col, width=lw)
        d.line([s(x0 + r), s(y0), s(cx - tw / 2), s(y0)], fill=col, width=lw)
        d.line([s(x1), s(y0 + r), s(x1), s(y1 - r)], fill=col, width=lw)
        d.line([s(x0), s(y0 + r), s(x0), s(y1 - r)], fill=col, width=lw)
        d.line([s(x0 + r), s(y1), s(x1 - r), s(y1)], fill=col, width=lw)
        for (ax, ay, st) in ((x1 - 2 * r, y0, 270), (x1 - 2 * r, y1 - 2 * r, 0), (x0, y1 - 2 * r, 90), (x0, y0, 180)):
            d.arc([s(ax), s(ay), s(ax + 2 * r), s(ay + 2 * r)], st, st + 90, fill=col, width=lw)
        if fr >= 2:
            d.rounded_rectangle([s(x0 + 4), s(y0 + 4), s(x1 - 4), s(y1 - 4)], radius=s(3), outline=SILK_DIM + (90,), width=max(1, int(0.8 * S)))
        text(cx - tw / 2, y0 - 9, tw, 18, lab, f, SILK)

    # kopplingar sektion → ljudlucka: ramens sidor fortsätter ner (tryckt, samma linje som ramarna)
    lk = src_layout[src_layout.index("kLinks"):]
    lv = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", re.sub(r"//[^\n]*", "", lk[:lk.index("}};")]))]
    for i in range(0, len(lv) - 3, 4):
        x, y, w, h = lv[i:i + 4]
        for xx in (x, x + w):
            d.line([s(xx), s(y - 2), s(xx), s(y + h + 2)], fill=SILK_DIM + (150,), width=max(1, int(S)))

    # ojämnt tryck: korn + slitna fläckar på tryck-lagret
    import random
    from PIL import ImageFilter, ImageChops
    rnd = random.Random(5)
    grain = Image.effect_noise((W, H), 60).convert("L").point(lambda v: int(200 + 55 * (v / 255)))
    blot = Image.effect_noise((W // 60 + 2, H // 60 + 2), 90).convert("L").resize((W, H), Image.BICUBIC)
    blot = blot.point(lambda v: 255 if v < 170 else int(255 - (v - 170) * 1.4))
    alpha = ImageChops.multiply(ImageChops.multiply(img.getchannel("A"), grain), blot)
    img.putalpha(alpha)
    base.alpha_composite(img)
    img = base
    d = Blend(img)
    led(L["led"][0], L["led"][1], 9, True)
    # försänkt bärnstensdisplay
    dx, dy, dw, dh = L["disp"]
    d.rounded_rectangle([s(dx - 3), s(dy - 3), s(dx + dw + 3), s(dy + dh + 3)], radius=s(3), fill=(0, 0, 0, 140))
    d.line([s(dx - 2), s(dy + dh + 3), s(dx + dw + 2), s(dy + dh + 3)], fill=(255, 255, 255, 15), width=max(1, int(S)))
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + dh)], fill=(22, 15, 10))
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + 3)], fill=(0, 0, 0, 115))
    fd = mono(14 * S)
    for (fx, t) in zip(DISP_COLS, ("SEED 001", "GLIDE", "FREE", "LATCH")):
        text(dx + fx, dy, 80, dh, t, fd, (224, 148, 60), "l")
    bb = d.textbbox((0, 0), "Am9", font=fd)
    d.text((s(dx + dw - 10) - (bb[2] - bb[0]) - bb[0], s(dy) + (s(dh) - (bb[3] - bb[1])) / 2 - bb[1]), "Am9", font=fd, fill=(224, 148, 60))


    small, large = asset("knob_small_strip.png"), asset("knob_large_strip.png")
    for (pid, lab, cx, cy, kind) in L["knobs"]:
        dia = L["large"] if kind == "Large" else (L["stepped"] if kind == "Stepped" else L["small"])
        strip = large if kind == "Large" else small
        pos = DEFAULTS.get(pid, 0.5)
        if strip:
            fr = frame(strip, pos).resize((int(s(dia)), int(s(dia))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(cx - dia / 2)), int(s(cy - dia / 2))))
        big = kind == "Large"
        text(cx - 50, cy + dia / 2 + L["gap"] - 6, 100, 13, lab, head(11 * S) if big else label(10.5 * S), SILK if big else SILK_LABEL)
        if pid in TICKS:
            names = TICKS[pid]
            R = dia / 2 + TICK_GAP
            for i, nm in enumerate(names):
                a = A0 + (A1 - A0) * i / max(1, len(names) - 1)
                px, py = cx + R * math.sin(a), cy - R * math.cos(a)
                sx_ = math.sin(a)
                if sx_ < -0.3:   text(px - 60, py - 12, 60, 12, nm, label(9 * S, False), SILK_DIM, "r")
                elif sx_ > 0.3:  text(px, py - 12, 60, 12, nm, label(9 * S, False), SILK_DIM, "l")
                else:            text(px - 30, py - 12, 60, 12, nm, label(9 * S, False), SILK_DIM)

    tg = asset("switch_toggle_strip.png")
    for (pid, lab, x, y) in L["toggles"]:
        t = L["toggle"]
        if tg:
            fr = frame(tg, 1.0 if TOGGLES_ON.get(pid) else 0.0).resize((int(s(t)), int(s(t))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(x)), int(s(y))))
        f = label(10 * S)
        tw = (d.textlength(lab, font=f) + 0.06 * f.size * 1.17 * (len(lab) - 1)) / S + 8
        bx = x + t / 2 - tw / 2
        d.rectangle([s(bx), s(y + t + 3), s(bx + tw), s(y + t + 15)], fill=SILK_LABEL)
        text(bx, y + t + 3, tw, 12, lab, f, (59, 52, 45))

    # ljudluckor: display överst, LOAD under (+ "OR DROP FILE")
    sv = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", re.sub(r"//[^\n]*", "", src_layout[src_layout.index("constexpr SampleLayout kSamples"):]))[:10]]
    lw, lh = sv[8], sv[9]
    for k, (sx, sy, sw, sh) in enumerate((sv[0:4], sv[4:8])):
        d.rounded_rectangle([s(sx - 2.5), s(sy - 2.5), s(sx + sw + 2.5), s(sy + lh + 2.5)], radius=s(3), fill=(0, 0, 0, 140))
        d.rectangle([s(sx), s(sy), s(sx + sw), s(sy + lh)], fill=(22, 15, 10))
        d.rectangle([s(sx), s(sy), s(sx + sw), s(sy + 2)], fill=(0, 0, 0, 115))
        text(sx + 7, sy, sw - 30, lh, SLOT_NAMES[k], mono(11 * S), (224, 148, 60), "l")
        text(sx + sw - 22, sy, 22, lh, "×", mono(11 * S), (224, 148, 60))
        by, bh = sy + lh + 8, sh - lh - 8
        d.rounded_rectangle([s(sx), s(by), s(sx + lw), s(by + bh)], radius=s(2), fill=(0, 0, 0, 140))
        d.rounded_rectangle([s(sx + 1.5), s(by + 1.5), s(sx + lw - 1.5), s(by + bh - 1.5)], radius=s(1.5), fill=(37, 34, 31))
        d.rectangle([s(sx + 6), s(by + 8), s(sx + lw - 6), s(by + bh - 8)], fill=SILK_LABEL)
        text(sx + 6, by + 8, lw - 12, bh - 16, "LOAD", label(9.5 * S), (59, 52, 45))
        if k == 0:
            text(sx + lw + 8, by, 100, bh, "OR DROP FILE", label(9 * S, False), SILK_DIM, "l")
        else:   # SAMPLE-knapp (pulseSrc): nedtryckt + tänd LED när på
            on = TOGGLES_ON.get("pulseSrc", False)
            kx0, kx1 = sx + lw + 6, sx + sw
            d.rounded_rectangle([s(kx0), s(by), s(kx1), s(by + bh)], radius=s(2), fill=(0, 0, 0, 155))
            if on:
                d.rounded_rectangle([s(kx0 + 2.5), s(by + 3.5), s(kx1 - 2.5), s(by + bh - 2.5)], radius=s(1.5), fill=(26, 24, 21))
                d.rectangle([s(kx0 + 4), s(by + 3.5), s(kx1 - 4), s(by + 5)], fill=(0, 0, 0, 130))
            else:
                d.rounded_rectangle([s(kx0 + 1.5), s(by + 1.5), s(kx1 - 1.5), s(by + bh - 1.5)], radius=s(1.5), fill=(41, 37, 33))
                d.line([s(kx0 + 3), s(by + 2.5), s(kx1 - 3), s(by + 2.5)], fill=(255, 245, 225, 20), width=max(1, int(S)))
            led(kx0 + 11.5, by + bh / 2 + (0.5 if on else 0), 7, on)
            text(kx0 + 18, by + (0.5 if on else 0), kx1 - kx0 - 18, bh, "SAMPLE", label(9.5 * S), SILK if on else SILK_DIM)

    # ACKORD-knappen i topplisten
    src = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    hv = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", re.sub(r"//[^\n]*", "", src[src.index("constexpr ChordLayout kChord"):]))[:4]]
    if tg:
        img.alpha_composite(frame(tg, 1.0 if ackord else 0.0).resize((int(s(hv[2])), int(s(hv[3]))), Image.LANCZOS), (int(s(hv[0])), int(s(hv[1]))))
    f = label(10 * S)
    tw = (d.textlength("CHORDS", font=f) + 0.06 * f.size * 1.17 * 5) / S + 8
    bx = hv[0] + hv[2] / 2 - tw / 2
    d.rectangle([s(bx), s(hv[1] + hv[3] + 2), s(bx + tw), s(hv[1] + hv[3] + 14)], fill=SILK_LABEL)
    text(bx, hv[1] + hv[3] + 2, tw, 12, "CHORDS", f, (59, 52, 45))

    if ackord:
        P = chord_page(img, d, S, L)
        key, mode = P["key"], P["mode"]
        def inset(x, y, w, h):
            d.rounded_rectangle([s(x), s(y), s(x + w), s(y + h)], radius=s(3), fill=(0, 0, 0, 56))
            d.line([s(x + 3), s(y + 0.5), s(x + w - 3), s(y + 0.5)], fill=(0, 0, 0, 115), width=max(1, int(S)))
            d.line([s(x + 3), s(y + h - 0.5), s(x + w - 3), s(y + h - 0.5)], fill=(255, 255, 255, 15), width=max(1, int(S)))
        def selector(r, lab, val):
            x, y, w, h = r
            text(x, y - 14, w, 12, lab, label(10 * S), SILK_LABEL, "l")
            d.rounded_rectangle([s(x - 2.5), s(y - 2.5), s(x + w + 2.5), s(y + h + 2.5)], radius=s(3), fill=(0, 0, 0, 140))
            d.rectangle([s(x), s(y), s(x + w), s(y + h)], fill=(22, 15, 10))
            for (t, xx, ww, al) in (("<", x, 22, "c"), (">", x + w - 22, 22, "c"), (val, x + 22, w - 44, "c")):
                text(xx, y, ww, h, t, mono(14 * S), (224, 148, 60), al)
        names = FLAT if flats(key, mode) else SHARP
        selector(P["ks"], "KEY", names[key]); selector(P["ms"], "MODE", MODE_NAMES[mode])
        hx, hy, hw, hh = P["hint"]
        text(hx, hy, hw, hh, "DRAG A TILE TO THE SEQUENCER  ·  EVERY NOTE WRITTEN OUT  ·  OR SELECT AND SAVE .MID", label(10 * S, False), SILK_DIM, "r")
        cx, cy, cw, ch, cg = P["c"]; px, py, pw, ph, pg = P["p"]
        for (yy, t) in ((P["chY"], "CHORDS  (4 BARS)"), (P["prY"], "PROGRESSIONS  (2 BARS PER CHORD)")):
            fh = head(12 * S)
            tw = (d.textlength(t, font=fh) + 0.14 * fh.size * 1.17 * (len(t) - 1)) / S + 16
            d.line([s(cx + tw), s(yy), s(956), s(yy)], fill=SILK_DIM + (150,), width=max(1, int(S)))
            text(cx, yy - 9, tw, 18, t, fh, SILK, "l")
        blackk = lambda n: n % 12 in (1, 3, 6, 8, 10)
        for i in range(7):
            x = cx + i * (cw + cg)
            notes, nm, rom = diatonic(key, mode, i)
            inset(x, cy, cw, ch)
            led(x + cw - 9.5, cy + 9.5, 7, P["sel"] == i)
            text(x, cy + 6, cw, 26, rom, head(15 * S), SILK)
            text(x, cy + 34, cw, 18, nm, label(13 * S), SILK_LABEL)
            kx, ky, kw, kh = x + 8, cy + 62, cw - 16, 22
            wh = [n for n in range(36, 84) if not blackk(n)]; kww = kw / len(wh)
            for j, n in enumerate(wh):
                d.rectangle([s(kx + j * kww + 0.25), s(ky), s(kx + (j + 1) * kww - 0.25), s(ky + kh)], fill=(224, 148, 60) if n in notes else (196, 184, 156))
            j = 0
            for n in range(36, 84):
                if not blackk(n): j += 1; continue
                bw = kww * 0.62
                d.rectangle([s(kx + j * kww - bw / 2), s(ky), s(kx + j * kww + bw / 2), s(ky + kh * 0.6)], fill=(180, 120, 50) if n in notes else (24, 22, 19))
            nn = " ".join(names[n % 12] + str(n // 12 - 1) for n in notes)
            text(x + 6, cy + 88, cw - 12, 22, nn, label(9 * S, False), SILK_DIM)
        for i in range(4):
            x = px + i * (pw + pg)
            degs = PROGS[i]
            inset(x, py, pw, ph)
            led(x + pw - 9.5, py + 9.5, 7, P["sel"] == 7 + i)
            text(x, py + 8, pw, 26, " - ".join(diatonic(key, mode, dg)[2] for dg in degs), head(14 * S), SILK)
            text(x, py + 38, pw, 18, "  ·  ".join(diatonic(key, mode, dg)[1] for dg in degs), label(11.5 * S), SILK_LABEL)
            text(x, py + 60, pw, 14, "8 BARS", label(9 * S, False), SILK_DIM)
        sbx, sby, sbw, sbh = 816, 398, 144, 32
        d.rounded_rectangle([s(sbx), s(sby), s(sbx + sbw), s(sby + sbh)], radius=s(2), fill=(0, 0, 0, 140))
        d.rounded_rectangle([s(sbx + 1.5), s(sby + 1.5), s(sbx + sbw - 1.5), s(sby + sbh - 1.5)], radius=s(1.5), fill=(37, 34, 31))
        d.rectangle([s(sbx + 10), s(sby + 9), s(sbx + sbw - 10), s(sby + sbh - 9)], fill=SILK_LABEL)
        text(sbx + 10, sby + 9, sbw - 20, sbh - 18, "SAVE .MID", label(10 * S), (59, 52, 45))

    img.convert("RGB").save(out)
    print(out)


if __name__ == "__main__":
    main()
