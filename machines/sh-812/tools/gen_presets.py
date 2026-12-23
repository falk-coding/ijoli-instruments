#!/usr/bin/env python3
"""Genererar Source/PresetBank.inc – 100 extra fabrikspresets.

Kör:  python3 tools/gen_presets.py
Varje preset = mall (grundkaraktär) + egna avvikelser. Värden i riktiga enheter
(Hz, sekunder, 0..1, halvtoner, index för valparametrar). Lägg ALLTID nya presets
sist – programnumren används i sparade projekt.
"""
from pathlib import Path

# Index för valparametrar
SAW, SQ, TRI, SIN = 0, 1, 2, 3
POLY, MONO, LEG = 0, 1, 2
LADDER, PLP, PBP = 0, 1, 2
L_SINE, L_TRI, L_SAW, L_SQ, L_SH = 0, 1, 2, 3, 4
ARP, SEQ = 1, 2
R4, R8, R8T, R8D, R16, R16T, R16D, R32 = range(8)
UP, DOWN, UPDOWN, RANDOM, ASPLAYED = range(5)

# Mallar
MONO_BASS = dict(voiceMode=MONO, aSustain=1.0, aRelease=0.1, spread=0.0, keyTrack=0.4, drift=0.35)
LEAD = dict(voiceMode=LEG, aSustain=0.95, aRelease=0.3, spread=0.0, glide=0.05, delayMix=0.2, reverbMix=0.12)
KEYS = dict(aAttack=0.002, aDecay=1.8, aSustain=0.0, aRelease=0.5, ampVel=0.6, filterVel=0.5)
PAD = dict(aAttack=0.8, aSustain=0.9, aRelease=2.0, fAttack=0.8, fDecay=2.0, fSustain=0.5, ampVel=0.2,
           spread=0.7, reverbMix=0.35, filterEnv=0.2)
BRASS = dict(filterEnv=0.6, fAttack=0.05, fDecay=0.5, fSustain=0.45, fRelease=0.3, aAttack=0.02,
             aSustain=0.85, aRelease=0.3, chorus=1, spread=0.5, osc2Fine=-8)
PLUCK = dict(aAttack=0.001, aDecay=0.6, aSustain=0.0, aRelease=0.35, fDecay=0.25, fSustain=0.0,
             filterEnv=0.65, filterVel=0.5, reverbMix=0.12)
FX = dict(spread=0.5)

P = []  # (namn, kategori, mall, avvikelser, mönster)


def add(name, cat, base, pattern="", **kw):
    P.append((name, cat, base, kw, pattern))


# ---------------------------------------------------------------- Bas (22)
add("Deep Saw Bass", "Bass", MONO_BASS, cutoff=350, resonance=0.25, filterEnv=0.45, fDecay=0.3, fSustain=0.2,
    mixOsc3=0.6, drive=0.4, warmth=0.3)
add("Square Thump", "Bass", MONO_BASS, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=-12, osc2Fine=0, cutoff=280,
    filterEnv=0.55, fDecay=0.18, fSustain=0.05, aDecay=0.4, aSustain=0.6)
add("Rubber Bass", "Bass", MONO_BASS, voiceMode=LEG, osc1Wave=TRI, osc2Wave=SQ, osc2Semi=-12, osc2Fine=0,
    mixOsc2=0.5, cutoff=500, resonance=0.45, filterEnv=0.5, fDecay=0.22, glide=0.04)
add("Pluck Ladder Bass", "Bass", MONO_BASS, aDecay=0.5, aSustain=0.3, cutoff=300, resonance=0.35, filterEnv=0.7,
    fDecay=0.2, fSustain=0.0, feedback=0.3, warmth=0.3)
add("Reese Ladder", "Bass", MONO_BASS, osc2Fine=25, unison=2, uniDetune=0.4, cutoff=600, resonance=0.2,
    filterEnv=0.15, warmth=0.4, drive=0.4, lfoFilter=0.1, lfoRate=0.2)
add("Sub Sine Bass", "Bass", MONO_BASS, osc1Wave=SIN, mixOsc2=0.0, mixSub=0.6, cutoff=600, resonance=0.0,
    filterEnv=0.0, warmth=0.3, master=-4.0)
add("Growl Wobble", "Bass", MONO_BASS, filterType=PLP, cutoff=220, resonance=0.7, filterEnv=0.0, lfoWave=L_TRI,
    lfoRate=2.0, lfoFilter=0.6, drive=0.7, feedback=0.3)
add("Acid Line", "Bass", MONO_BASS, voiceMode=LEG, mixOsc2=0.0, cutoff=300, resonance=0.85, filterEnv=0.75,
    fDecay=0.15, fSustain=0.0, drive=0.6, glide=0.06, filterVel=0.6, delayMix=0.15)
add("Acid Square", "Bass", MONO_BASS, voiceMode=LEG, osc1Wave=SQ, mixOsc2=0.0, cutoff=350, resonance=0.8,
    filterEnv=0.7, fDecay=0.18, fSustain=0.05, drive=0.5, glide=0.05, filterVel=0.6)
add("Steppe Stab Bass", "Bass", MONO_BASS, filterType=PLP, cutoff=400, resonance=0.55, filterEnv=0.6,
    fDecay=0.2, aDecay=0.35, aSustain=0.4, drive=0.6)
add("Dirty Drive Bass", "Bass", MONO_BASS, drive=0.9, warmth=0.6, cutoff=700, resonance=0.2, filterEnv=0.3,
    feedback=0.5)
add("Fifth Bass", "Bass", MONO_BASS, osc2Semi=7, osc2Fine=0, mixOsc2=0.5, cutoff=450, filterEnv=0.4, fDecay=0.3)
add("Octave Saw Bass", "Bass", MONO_BASS, osc2Semi=-12, osc2Fine=3, mixOsc2=0.8, cutoff=380, filterEnv=0.5,
    fDecay=0.25, fSustain=0.15)
add("Soft Round Bass", "Bass", MONO_BASS, osc1Wave=TRI, osc2Wave=SIN, osc2Semi=-12, osc2Fine=0, cutoff=800,
    resonance=0.1, filterEnv=0.1, warmth=0.5)
add("Funk Pluck Bass", "Bass", MONO_BASS, osc1Wave=SQ, osc1PW=0.3, mixOsc2=0.4, cutoff=350, resonance=0.4,
    filterEnv=0.65, fDecay=0.12, fSustain=0.1, filterVel=0.7, ampVel=0.7)
add("Slide Bass", "Bass", MONO_BASS, voiceMode=LEG, glide=0.12, cutoff=420, resonance=0.4, filterEnv=0.4,
    mixOsc3=0.4)
add("Detuned Mono Bass", "Bass", MONO_BASS, unison=3, uniDetune=0.25, cutoff=500, resonance=0.25, filterEnv=0.4,
    warmth=0.3)
add("Feedback Bass", "Bass", MONO_BASS, feedback=0.7, resonance=0.45, cutoff=320, filterEnv=0.5, drive=0.5,
    fDecay=0.3)
add("Bandpass Bass", "Bass", MONO_BASS, filterType=PBP, cutoff=600, resonance=0.6, filterEnv=0.45, fDecay=0.25,
    drive=0.5)
add("Velocity Bass", "Bass", MONO_BASS, filterVel=0.9, ampVel=0.8, cutoff=250, filterEnv=0.6, fDecay=0.25)
add("Pulse Width Bass", "Bass", MONO_BASS, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=-12, osc2Fine=0, lfoPW=0.4,
    lfoRate=0.3, cutoff=500, filterEnv=0.35)
add("Analog Low End", "Bass", MONO_BASS, osc2Wave=SQ, osc2Semi=-12, osc2Fine=0, mixSub=0.5, mixOsc3=0.4,
    osc3Wave=TRI, cutoff=380, warmth=0.5, drift=0.5, filterEnv=0.35)

# ---------------------------------------------------------------- Lead (22)
add("Soaring Lead", "Lead", LEAD, osc2Fine=9, mixOsc3=0.4, osc3Semi=12, osc3Fine=0, cutoff=2200, resonance=0.3,
    drive=0.4, lfoPitch=0.3, lfoFade=0.8, delayMix=0.3, reverbMix=0.2)
add("Square Whistle", "Lead", LEAD, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=12, osc2Fine=0, mixOsc2=0.3,
    cutoff=4000, resonance=0.1, filterEnv=0.1, lfoPitch=0.2, lfoFade=0.6)
add("Steppe Scream", "Lead", LEAD, filterType=PLP, resonance=0.75, drive=0.7, cutoff=1500, filterEnv=0.4,
    delayMix=0.3)
add("Bandpass Lead", "Lead", LEAD, filterType=PBP, resonance=0.6, cutoff=1200, filterEnv=0.5, fDecay=0.4)
add("Fifth Lead", "Lead", LEAD, osc2Semi=7, osc2Fine=0, mixOsc2=0.7, cutoff=2000, resonance=0.3, filterEnv=0.3,
    glide=0.06)
add("Octave Lead", "Lead", LEAD, osc2Semi=12, osc2Fine=2, mixOsc2=0.6, mixOsc3=0.5, cutoff=2400)
add("Hollow Tri Lead", "Lead", LEAD, osc1Wave=TRI, osc2Wave=TRI, osc2Semi=12, osc2Fine=0, cutoff=5000,
    resonance=0.0, filterEnv=0.0, lfoPitch=0.25, lfoFade=0.7, reverbMix=0.25)
add("Wide Saw Lead", "Lead", LEAD, unison=4, uniDetune=0.5, chorus=2, cutoff=3000, warmth=0.3)
add("Gritty Mono Lead", "Lead", LEAD, voiceMode=MONO, drive=0.8, warmth=0.5, feedback=0.4, cutoff=1800,
    resonance=0.35)
add("Portamento Lead", "Lead", LEAD, glide=0.25, cutoff=2500, resonance=0.25, mixOsc3=0.3)
add("Vibrato Flute", "Lead", LEAD, osc1Wave=TRI, mixOsc2=0.0, mixNoise=0.15, cutoff=3000, resonance=0.1,
    lfoPitch=0.35, lfoFade=1.0, aAttack=0.05, reverbMix=0.3, filterEnv=0.1)
add("Brassy Lead", "Lead", LEAD, filterEnv=0.6, fAttack=0.04, fDecay=0.5, fSustain=0.45, cutoff=900,
    resonance=0.2, osc2Fine=-8)
add("Thin Pulse Lead", "Lead", LEAD, osc1Wave=SQ, osc1PW=0.15, osc2Wave=SQ, osc2PW=0.2, osc2Fine=6, cutoff=3500)
add("Resonant Sweep Lead", "Lead", LEAD, cutoff=600, resonance=0.7, filterEnv=0.7, fAttack=0.3, fDecay=1.0,
    fSustain=0.4)
add("Feedback Howl", "Lead", LEAD, filterType=PLP, feedback=0.9, resonance=0.6, drive=0.6, cutoff=1400)
add("Detuned Lead", "Lead", LEAD, osc2Fine=25, cutoff=2600, warmth=0.2)
add("S&H Lead", "Lead", LEAD, lfoWave=L_SH, lfoRate=6.0, lfoFilter=0.4, resonance=0.5, cutoff=1500)
add("Echo Lead", "Lead", LEAD, delayMix=0.45, delayFb=0.55, delayTime=0.375, cutoff=2400, reverbMix=0.2)
add("Dark Lead", "Lead", LEAD, cutoff=900, resonance=0.2, filterEnv=0.2, warmth=0.5, mixOsc3=0.5)
add("Bright Saw Lead", "Lead", LEAD, cutoff=6000, resonance=0.15, filterEnv=0.1, drive=0.3)
add("Talking Lead", "Lead", LEAD, filterType=PBP, lfoFilter=0.5, lfoRate=3.0, lfoWave=L_TRI, resonance=0.55,
    cutoff=900)
add("Iron Curtain Lead", "Lead", LEAD, filterType=PLP, resonance=0.65, drive=0.75, warmth=0.4, feedback=0.3,
    cutoff=1300, mixOsc3=0.5)

# ---------------------------------------------------------------- Keys (11)
add("Soft Keys", "Keys", KEYS, osc1Wave=TRI, osc2Wave=SIN, osc2Semi=12, osc2Fine=0, mixOsc2=0.4, cutoff=3000,
    filterEnv=0.2, fDecay=1.0, chorus=1)
add("Funky Clav", "Keys", KEYS, osc1Wave=SQ, osc1PW=0.25, mixOsc2=0.0, cutoff=1500, resonance=0.3, filterEnv=0.5,
    fDecay=0.2, fSustain=0.0, aDecay=0.5, aRelease=0.1, filterVel=0.7)
add("Square Organ", "Keys", KEYS, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=12, osc2Fine=0, mixOsc2=0.5, mixOsc3=0.4,
    osc3Wave=SQ, osc3Semi=19, osc3Fine=0, cutoff=6000, filterEnv=0.0, aAttack=0.005, aDecay=0.1, aSustain=1.0,
    aRelease=0.05, chorus=2, ampVel=0.1)
add("Analog Piano", "Keys", KEYS, osc2Wave=TRI, osc2Semi=12, cutoff=1800, filterEnv=0.4, fDecay=1.5,
    fSustain=0.1, filterVel=0.6)
add("Toy Keys", "Keys", KEYS, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=24, osc2Fine=0, mixOsc2=0.3, aDecay=0.8,
    cutoff=5000, reverbMix=0.2)
add("Muted Keys", "Keys", KEYS, cutoff=600, filterEnv=0.3, fDecay=0.3, aDecay=1.0)
add("Chord Stab", "Keys", KEYS, aDecay=0.25, aRelease=0.15, cutoff=1200, filterEnv=0.5, fDecay=0.2, chorus=1,
    reverbMix=0.2)
add("Glass Keys", "Keys", KEYS, osc1Wave=SIN, osc2Wave=SIN, osc2Semi=24, osc2Fine=0, mixOsc2=0.5, mixOsc3=0.3,
    osc3Wave=TRI, osc3Semi=19, osc3Fine=0, aDecay=2.0, reverbMix=0.35, cutoff=8000, filterEnv=0.0)
add("Warm Tine Keys", "Keys", KEYS, osc1Wave=SIN, osc2Wave=TRI, osc2Semi=12, osc2Fine=0, mixOsc2=0.3,
    warmth=0.4, aDecay=2.5, aRelease=0.6, chorus=1, cutoff=2500)
add("Harpsi Pulse", "Keys", KEYS, osc1Wave=SQ, osc1PW=0.15, osc2Wave=SQ, osc2Semi=12, osc2PW=0.3, osc2Fine=0,
    aDecay=0.9, cutoff=4000, filterEnv=0.2)
add("Bell Keys", "Keys", KEYS, osc1Wave=TRI, osc2Wave=SIN, osc2Semi=19, osc2Fine=0, mixOsc2=0.6, aDecay=2.5,
    reverbMix=0.3, cutoff=7000, filterEnv=0.0)

# ---------------------------------------------------------------- Pad (13)
add("Analog Strings", "Pad", PAD, osc2Fine=10, chorus=2, cutoff=2800)
add("Dark Pad", "Pad", PAD, cutoff=600, resonance=0.2, warmth=0.3)
add("Sweep Pad", "Pad", PAD, cutoff=400, resonance=0.5, filterEnv=0.6, fAttack=3.0, fDecay=4.0, reverbMix=0.5)
add("Breathing Pad", "Pad", PAD, lfoFilter=0.3, lfoRate=0.15, cutoff=1000)
add("PWM Choir", "Pad", PAD, osc1Wave=SQ, osc2Wave=SQ, osc2Fine=5, lfoPW=0.5, lfoRate=0.4, chorus=1, cutoff=1800)
add("Steppe Drone", "Pad", PAD, filterType=PLP, resonance=0.6, cutoff=500, drive=0.5, aAttack=2.0,
    lfoFilter=0.2, lfoRate=0.1)
add("Glass Pad", "Pad", PAD, osc1Wave=TRI, osc2Wave=SIN, osc2Semi=12, osc2Fine=0, reverbMix=0.5, cutoff=4000)
add("Unison Pad", "Pad", PAD, unison=4, uniDetune=0.45, chorus=2, cutoff=2000)
add("Wind Pad", "Pad", PAD, mixNoise=0.6, mixOsc1=0.3, mixOsc2=0.0, filterType=PBP, resonance=0.6, cutoff=800,
    lfoFilter=0.4, lfoRate=0.1)
add("Warm Blanket", "Pad", PAD, cutoff=900, warmth=0.6, filterEnv=0.1, mixOsc3=0.3)
add("Fifth Pad", "Pad", PAD, osc2Semi=7, osc2Fine=0, cutoff=1600, chorus=1)
add("Shimmer Pad", "Pad", PAD, osc2Semi=12, osc2Fine=3, mixOsc3=0.4, osc3Semi=24, osc3Fine=0, delayMix=0.3,
    reverbMix=0.5, cutoff=3500)
add("Space Pad", "Pad", PAD, aRelease=3.0, reverbMix=0.6, delayMix=0.3, lfoPitch=0.1, lfoRate=0.2, cutoff=1400)

# ---------------------------------------------------------------- Brass (7)
add("Poly Brass", "Brass", BRASS, cutoff=700)
add("Bright Brass", "Brass", BRASS, cutoff=1400, filterEnv=0.5)
add("Unison Brass", "Brass", BRASS, unison=3, uniDetune=0.3, cutoff=800)
add("Fanfare", "Brass", BRASS, osc2Semi=7, osc2Fine=0, mixOsc2=0.5, cutoff=900)
add("Soft Horns", "Brass", BRASS, fAttack=0.15, aAttack=0.1, cutoff=500, filterEnv=0.4, reverbMix=0.25)
add("Steppe Brass", "Brass", BRASS, filterType=PLP, resonance=0.4, cutoff=600, drive=0.4)
add("Sweeping Brass", "Brass", BRASS, fAttack=0.4, fDecay=1.2, filterEnv=0.7, cutoff=400)

# ---------------------------------------------------------------- Pluck (9)
add("Basic Pluck", "Pluck", PLUCK, cutoff=500, resonance=0.3)
add("Square Pluck", "Pluck", PLUCK, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=12, osc2Fine=0, mixOsc2=0.4, cutoff=600)
add("Resonant Pluck", "Pluck", PLUCK, resonance=0.7, cutoff=400)
add("Echo Pluck", "Pluck", PLUCK, delayMix=0.4, delayFb=0.5, cutoff=700)
add("Wood Pluck", "Pluck", PLUCK, osc1Wave=TRI, osc2Wave=SIN, osc2Semi=12, osc2Fine=0, mixOsc2=0.3, aDecay=0.4,
    cutoff=1500, filterEnv=0.4)
add("Harp Pluck", "Pluck", PLUCK, osc1Wave=TRI, osc2Semi=12, mixOsc2=0.3, aDecay=1.2, aRelease=1.0,
    reverbMix=0.35, cutoff=1200)
add("Steppe Pluck", "Pluck", PLUCK, filterType=PBP, resonance=0.6, cutoff=700)
add("Thumb Piano", "Pluck", PLUCK, osc1Wave=SIN, osc2Wave=TRI, osc2Semi=24, osc2Fine=0, mixOsc2=0.3, aDecay=0.7,
    cutoff=3000, filterEnv=0.2, reverbMix=0.2)
add("Chord Pluck", "Pluck", PLUCK, chorus=2, reverbMix=0.3, unison=2, cutoff=900)

# ---------------------------------------------------------------- FX (7)
add("Laser Zap", "FX", FX, osc1Wave=SQ, cutoff=6000, resonance=0.7, filterEnv=-0.8, fDecay=0.3, fSustain=0.0,
    aDecay=0.4, aSustain=0.0)
add("Siren", "FX", FX, voiceMode=MONO, lfoPitch=7.0, lfoRate=0.5, lfoWave=L_TRI, cutoff=3000, aSustain=1.0)
add("Robot Talk", "FX", FX, filterType=PBP, lfoWave=L_SH, lfoRate=9.0, lfoFilter=0.6, resonance=0.7,
    cutoff=1000, aSustain=1.0)
add("Noise Riser", "FX", FX, mixNoise=0.9, mixOsc1=0.0, mixOsc2=0.0, cutoff=200, resonance=0.7, filterEnv=0.9,
    fAttack=4.0, fDecay=1.0, fSustain=1.0, aAttack=3.0, aSustain=1.0, reverbMix=0.4)
add("Alarm", "FX", FX, osc1Wave=SQ, osc2Wave=SQ, osc2Semi=1, osc2Fine=0, mixOsc2=0.8, lfoPitch=2.0,
    lfoWave=L_SQ, lfoRate=4.0, aSustain=1.0)
add("Feedback Chaos", "FX", FX, feedback=1.0, resonance=0.8, drive=1.0, warmth=0.7, lfoFilter=0.5, lfoWave=L_SH,
    lfoRate=3.0, aSustain=1.0)
add("Drip", "FX", FX, osc1Wave=SIN, mixOsc2=0.0, cutoff=800, resonance=0.9, filterEnv=0.8, fDecay=0.08,
    fSustain=0.0, aDecay=0.2, aSustain=0.0, delayMix=0.4)

# ---------------------------------------------------------------- Sekvenser (9)
add("Odd Five Bass", "Sequence", MONO_BASS, "0! 0 12 . 7~",
    seqMode=SEQ, seqRate=R16, seqLength=5, seqAccLen=3, cutoff=380, resonance=0.5, filterEnv=0.55, fDecay=0.2,
    fSustain=0.1, drive=0.5, voiceMode=LEG, glide=0.04)
add("Thirteen Steps Lead", "Sequence", LEAD, "0! 3 7 12 . 10 7 3~ 5 . 0 -5 7?60",
    seqMode=SEQ, seqRate=R16, seqLength=13, seqAccLen=4, cutoff=1800, resonance=0.35, delayMix=0.3)
add("Euclid 3 of 8 Bass", "Sequence", MONO_BASS, "0! . . 0 . . 12 .",
    seqMode=SEQ, seqRate=R16, seqLength=8, seqAccLen=2, cutoff=300, resonance=0.4, filterEnv=0.6, fDecay=0.2,
    feedback=0.3, warmth=0.3)
add("Triplet Arp Up", "Sequence", KEYS, seqMode=ARP, seqRate=R8T, arpOctaves=2, seqLength=12, aDecay=0.6,
    delayMix=0.25)
add("Random Arp", "Sequence", PLUCK, "0 0?50 0 0?70",
    seqMode=ARP, seqRate=R16, arpOrder=RANDOM, arpOctaves=3, seqLength=16, delayMix=0.3, reverbMix=0.25)
add("Down Arp Seven", "Sequence", PLUCK, seqMode=ARP, seqRate=R16, arpOrder=DOWN, arpOctaves=2, seqLength=7,
    seqAccLen=4)
add("Swing Seq Bass", "Sequence", MONO_BASS, "0! . 0 12 . 0 . 7 0! . 3 . 0 12 . 10",
    seqMode=SEQ, seqRate=R16, seqSwing=0.5, seqLength=16, cutoff=420, resonance=0.4, filterEnv=0.5, fDecay=0.2,
    voiceMode=LEG)
add("Probability Plucks", "Sequence", PLUCK, "0?80 7?40 12?60 0?90 3?50 . 5?70 10?30 0! 7 .",
    seqMode=SEQ, seqRate=R16, seqLength=11, seqAccLen=4, delayMix=0.3)
add("Steppe Gallop", "Sequence", MONO_BASS, "0! 0 0 0! 0 0",
    seqMode=SEQ, seqRate=R16, seqLength=6, seqAccLen=3, filterType=PLP, cutoff=350, resonance=0.6,
    filterEnv=0.55, fDecay=0.15, fSustain=0.05, drive=0.6, aDecay=0.3, aSustain=0.5)

assert len(P) == 100, len(P)
names = [p[0] for p in P]
assert len(set(names)) == len(names), "dubbla namn"

# ================================================================ v2.1: 60 nya (PresetBank2.inc)
# Läggs efter alla äldre presets (även Polyrhythm, Subharmonic och Song), så att programnumren aldrig flyttas.
BANK1 = list(P)
P.clear()

# Modulationsmatrisen: källor och mål (samma ordning som i Parameters.h)
LFO1, LFO2, FENV, VEL, WHEEL, TOUCH, KEY, RAND = range(1, 9)
PITCH, OSC2, OSC3, PW, CUT, RES, FB, NOISE, VOL, PAN = range(1, 11)
# LFO 2 / delay-synk
B16, B8, B4, B2, B1, H2, Q4, E8D, E8, E8T, S16 = range(1, 12)
D32, D16T, D16, D8T, D16D, D8, D4T, D8D, D4, D4D, D2 = range(1, 12)
# Ackordföljder (1 = I VI III VII ...) och takter per ackord
I_VI_III_VII, I_IV_VI_V, I_VII_VI_VII, VI_IV_I_V, I_VI, I_II, I_I_IV_VI, I_III_VI_IV, LONG8 = range(1, 10)
MINOR, DORIAN, PHRYGIAN, LYDIAN, MIXO, MAJOR = range(6)
BARS1, BARS2, BARS4, BARS8 = range(4)


def mods(*slots):
    out = {}
    for i, (src, dst, amt) in enumerate(slots, 1):
        out.update({f"mod{i}Src": src, f"mod{i}Dst": dst, f"mod{i}Amt": float(amt)})
    return out


def chords(prog, mode=MINOR, bars=BARS2):
    return dict(chordProg=prog, chordMode=mode, chordBars=bars)


# ---------------------------------------------------------------- Progression (16): håll en tangent, spela en låt
add("Midnight Changes", "Progression", MONO_BASS, "0! . 0 12 . 0 7~ 0 0! . 12 0 . 7 0 10",
    seqMode=SEQ, seqRate=R16, **chords(I_VI_III_VII), voiceMode=LEG, glide=0.03, cutoff=360, resonance=0.45,
    filterEnv=0.55, fDecay=0.18, fSustain=0.05, drive=0.45, mixSub=0.3, **mods((LFO2, CUT, 0.25)), lfo2Sync=B8)
add("Neon Rain Arp", "Progression", PLUCK, "0! 7 12 15 19 15 12 7 0! 7 12 14 19 14 12 7",
    seqMode=SEQ, seqRate=R16, **chords(I_IV_VI_V), cutoff=700, resonance=0.35, delaySync=D8D, delayMix=0.35,
    delayFb=0.5, reverbMix=0.3, **mods((LFO2, CUT, 0.35), (RAND, PAN, 0.6)), lfo2Sync=B8, spread=0.2)
add("Dorian Night Drive", "Progression", MONO_BASS, "0! 0 12 0 0 12 0! 12 0 0 12 0 0! 12 10 12",
    seqMode=SEQ, seqRate=R16, **chords(I_I_IV_VI, DORIAN, BARS2), osc2Wave=SQ, osc2Semi=-12, osc2Fine=3, cutoff=420,
    resonance=0.35, filterEnv=0.5, fDecay=0.16, fSustain=0.1, warmth=0.3, chorus=1)
add("Phrygian Tension", "Progression", MONO_BASS, "0! . 0 . 0 1 . 0! . 0 . 3~ 1 . 0 .",
    seqMode=SEQ, seqRate=R16, **chords(I_II, PHRYGIAN, BARS4), filterType=PLP, cutoff=300, resonance=0.6, drive=0.6,
    filterEnv=0.5, fDecay=0.14, fSustain=0.05, **mods((LFO2, FB, 0.4), (VEL, RES, 0.2)), lfo2Sync=B4)
add("Lydian Morning", "Progression", KEYS, "0! . 7 . 12 . 16 . 19! . 16 . 14 . 7 .",
    seqMode=SEQ, seqRate=R16, **chords(I_II, LYDIAN, BARS2), osc1Wave=TRI, osc2Wave=SIN, osc2Semi=12, osc2Fine=0,
    cutoff=2400, delaySync=D4, delayMix=0.3, reverbMix=0.4, chorus=1)
add("Rolling Minor", "Progression", MONO_BASS, ". 0 0 0! . 0 0 12 . 0 0 0! . 0 12 0",
    seqMode=SEQ, seqRate=R16, **chords(I_VI, MINOR, BARS4), osc1Wave=SIN, osc2Wave=SAW, osc2Semi=0, mixOsc2=0.35, mixSub=0.4,
    cutoff=260, resonance=0.2, filterEnv=0.45, fDecay=0.12, fSustain=0.0, warmth=0.4)
add("Slow Procession", "Progression", PAD, "0_~ 0_~ 0_~ 0_ 7_~ 7_~ 7_~ 7_",
    seqMode=SEQ, seqRate=R4, seqLength=8, **chords(LONG8, MINOR, BARS2), osc2Semi=7, osc2Fine=4, mixOsc3=0.5, cutoff=600,
    aAttack=0.5, lfo2Sync=B16, **mods((LFO2, CUT, 0.3), (LFO2, PW, 0.5)))
add("Stadium Eighths", "Progression", LEAD, "0! 0 0 0 0! 0 0 0",
    seqMode=SEQ, seqRate=R8, seqLength=8, **chords(VI_IV_I_V, MINOR, BARS1), voiceMode=POLY, unison=3, uniDetune=0.35, osc2Semi=12,
    osc2Fine=5, cutoff=1500, filterEnv=0.35, fDecay=0.3, fSustain=0.3, aRelease=0.15, delaySync=D8D, delayMix=0.25)
add("Glass Procession", "Progression", PLUCK, "0! . 12 19 . 24 . 19 12! . 7 . 19 . 12 .",
    seqMode=SEQ, seqRate=R16, **chords(I_III_VI_IV, MINOR, BARS2), osc1Wave=SIN, osc2Wave=TRI, osc2Semi=24, osc2Fine=0,
    mixOsc2=0.25, cutoff=3500, filterEnv=0.2, aDecay=0.9, aRelease=0.8, reverbMix=0.45, delaySync=D8D, delayMix=0.3)
add("Mixolydian Engine", "Progression", MONO_BASS, "0! 12 . 10 0 12 7 . 0! . 12 10 . 7 5 7",
    seqMode=SEQ, seqRate=R16, seqSwing=0.2, **chords(I_VII_VI_VII, MIXO, BARS2), osc1Wave=SQ, osc1PW=0.35, cutoff=500,
    resonance=0.4, filterEnv=0.5, fDecay=0.15, fSustain=0.1, **mods((LFO2, PW, 0.6)), lfo2Rate=0.3)
add("Chord Rider Arp", "Progression", PLUCK, "0! 0 0 0", seqMode=ARP, seqRate=R16, seqLength=4, arpOrder=UPDOWN, arpOctaves=2,
    **chords(I_VI_III_VII, MINOR, BARS2), cutoff=900, resonance=0.4, delaySync=D8D, delayMix=0.3, reverbMix=0.2,
    **mods((LFO2, CUT, 0.4)), lfo2Sync=B16)
add("Major Lift", "Progression", PLUCK, "0! 4 7 12 7 4 0 7 0! 4 7 11 7 4 0 7",
    seqMode=SEQ, seqRate=R16, **chords(I_IV_VI_V, MAJOR, BARS2), unison=2, uniDetune=0.3, chorus=1, cutoff=1100,
    delaySync=D4T, delayMix=0.25, reverbMix=0.25)
add("Song - Four Chord Night", "Progression", MONO_BASS, "0! . 0 12 0 . 7 0 0! 0 . 12 0 7 . 3",
    seqMode=SEQ, seqRate=R16, **chords(I_VI_III_VII, MINOR, BARS4), songEvolve=0.6, songFills=0.5, songPhrase=1, arrForm=1,
    voiceMode=LEG, glide=0.03, cutoff=380, resonance=0.5, filterEnv=0.6, fDecay=0.17, fSustain=0.05, filterVel=0.6, drive=0.5)
add("Song - Hypnotic Two", "Progression", PLUCK, "0! 7 . 12 . 7 0 . 15! . 12 7 . 0 . 7",
    seqMode=SEQ, seqRate=R16, **chords(I_VI, MINOR, BARS8), songEvolve=0.7, songFills=0.3, songPhrase=2, arrForm=3,
    filterType=PBP, cutoff=700, resonance=0.55, filterVel=0.7, delaySync=D8D, delayMix=0.35, delayFb=0.55, reverbMix=0.25)
add("Song - Long Break Arp", "Progression", PLUCK, "0! 12 7 19 12 24 19 12 0! 12 7 15 12 24 15 7",
    seqMode=SEQ, seqRate=R16, **chords(LONG8, MINOR, BARS2), songEvolve=0.55, songFills=0.4, songPhrase=1, arrForm=2,
    unison=2, uniDetune=0.25, cutoff=650, resonance=0.35, filterVel=0.7, delaySync=D8D, delayMix=0.3, reverbMix=0.35)
add("Song - Dorian Haze", "Progression", KEYS, "0! . 3 7 . 10 . 14 12! . 10 . 7 3 . 7?60",
    seqMode=SEQ, seqRate=R16, **chords(I_I_IV_VI, DORIAN, BARS2), songEvolve=0.6, songFills=0.3, songPhrase=1, arrForm=1,
    osc1Wave=TRI, osc2Semi=12, mixOsc2=0.3, chorus=2, cutoff=1400, filterVel=0.7, delaySync=D4, delayMix=0.35, reverbMix=0.35)

# ---------------------------------------------------------------- Motion (16): LFO 2 och matrisen gör att ljudet lever
add("Two Moons Pad", "Motion", PAD, cutoff=700, unison=2, lfoRate=0.13, lfoFilter=0.2, lfo2Rate=0.07,
    **mods((LFO2, CUT, 0.3), (LFO2, PW, 0.5), (RAND, PAN, 0.5)), osc1Wave=SQ, osc2Wave=SQ)
add("Breathing Choir", "Motion", PAD, filterType=PBP, resonance=0.4, cutoff=900, lfo2Sync=B2, lfo2Wave=L_TRI,
    **mods((LFO2, CUT, 0.25), (LFO2, VOL, 0.3), (KEY, CUT, 0.2)), chorus=2, mixNoise=0.08)
add("Orbit Panner", "Motion", PAD, lfo2Sync=B1, spread=0.0, **mods((LFO2, PAN, 0.9), (LFO1, CUT, 0.2)), lfoRate=0.2,
    cutoff=1200, aAttack=0.3)
add("Gate Machine", "Motion", PAD, lfo2Sync=S16, lfo2Wave=L_SQ, **mods((LFO2, VOL, 1.0)), cutoff=1800, aAttack=0.05,
    aRelease=0.6, unison=3, uniDetune=0.4, delaySync=D8D, delayMix=0.3)
add("Eighth Pump", "Motion", PAD, lfo2Sync=Q4, lfo2Wave=L_SAW, **mods((LFO2, VOL, 0.8), (LFO2, CUT, 0.3)), cutoff=1100,
    aAttack=0.1, aRelease=0.8, chorus=1)
add("Sample Hold Garden", "Motion", PLUCK, lfo2Sync=E8, lfo2Wave=L_SH, **mods((LFO2, CUT, 0.4), (LFO2, PAN, 0.5)),
    aDecay=1.5, aSustain=0.4, cutoff=900, resonance=0.55, delaySync=D8D, delayMix=0.35, reverbMix=0.3)
add("Slow Tide Drone", "Motion", PAD, mixSub=0.4, osc2Semi=-12, cutoff=400, lfo2Sync=B16, lfoRate=0.08, lfoPW=0.3,
    **mods((LFO2, CUT, 0.35), (LFO2, RES, 0.3), (LFO1, FB, 0.3)), aAttack=2.0, aRelease=3.0, warmth=0.3)
add("Unstable Tape", "Motion", KEYS, lfo2Wave=L_SH, lfo2Rate=3.0, lfoRate=0.6, aSustain=0.4, aRelease=0.9,
    **mods((LFO2, PITCH, 0.06), (LFO1, PITCH, 0.08), (RAND, CUT, 0.15)), cutoff=1600, warmth=0.5, chorus=1, drift=0.8)
add("Metal Weather", "Motion", PAD, osc2Semi=11, osc2Wave=SQ, osc3Semi=18, mixOsc3=0.4, lfo2Rate=0.11, lfo2Wave=L_TRI,
    **mods((LFO2, OSC2, 0.25), (LFO2, OSC3, -0.2), (LFO1, CUT, 0.2)), lfoRate=0.17, cutoff=1000, resonance=0.3,
    reverbMix=0.5)
add("Triplet Swirl", "Motion", PAD, lfo2Sync=E8T, lfo2Wave=L_TRI, **mods((LFO2, CUT, 0.35), (LFO2, PAN, 0.3)),
    aAttack=0.1, cutoff=800, resonance=0.45, delaySync=D4T, delayMix=0.3)
add("Pulse Width Ocean", "Motion", PAD, osc1Wave=SQ, osc2Wave=SQ, osc3Wave=SQ, mixOsc3=0.5, osc3Semi=0, osc3Fine=9,
    lfoPW=0.5, lfoRate=0.31, lfo2Rate=0.19, **mods((LFO2, PW, 0.5), (LFO2, PAN, 0.4)), cutoff=2200)
add("Dub Siren Chord", "Motion", KEYS, aDecay=0.35, aSustain=0.0, filterType=PLP, resonance=0.5, cutoff=600, filterEnv=0.5,
    fDecay=0.25, unison=2, delaySync=D8D, delayFb=0.7, delayMix=0.5, reverbMix=0.35, lfo2Sync=B4,
    **mods((LFO2, CUT, 0.3), (RAND, RES, 0.15)))
add("Wobble Sixteen", "Motion", MONO_BASS, lfo2Sync=E8, lfo2Wave=L_TRI, **mods((LFO2, CUT, 0.45), (WHEEL, RES, 0.4)),
    filterType=PLP, cutoff=350, resonance=0.45, drive=0.6, filterEnv=0.1, mixSub=0.4)
add("Reverse Swell", "Motion", PAD, lfo2Sync=B1, lfo2Wave=L_SAW, **mods((LFO2, VOL, 0.9), (LFO2, CUT, 0.4)),
    cutoff=900, aAttack=0.02, aRelease=1.2, reverbMix=0.5)
add("Feedback Bloom", "Motion", PAD, feedback=0.3, lfo2Rate=0.09, **mods((LFO2, FB, 0.6), (FENV, RES, 0.3)),
    fAttack=2.5, cutoff=600, drive=0.4, warmth=0.4, aAttack=1.2)
add("Noise Breather", "Motion", PAD, mixNoise=0.25, lfo2Sync=B2, **mods((LFO2, NOISE, 0.35), (LFO2, CUT, 0.3)),
    filterType=PBP, resonance=0.5, cutoff=1100, mixOsc1=0.5, mixOsc2=0.4)

# ---------------------------------------------------------------- Expression (14): modhjul, tryck, anslag och slump
add("Pressure Lead", "Expression", LEAD, **mods((TOUCH, CUT, 0.4), (TOUCH, FB, 0.5), (WHEEL, RES, 0.4)), cutoff=1100,
    resonance=0.3, lfoPitch=0.1, lfoFade=0.6)
add("Touch Vibrato Strings", "Expression", PAD, lfo2Rate=5.2, lfoRate=0.4, lfoFilter=0.08, aAttack=0.25,
    **mods((TOUCH, CUT, 0.35), (WHEEL, VOL, 0.4), (LFO2, PITCH, 0.05)), cutoff=1300, unison=2)
add("Wheel Opens Up", "Expression", MONO_BASS, **mods((WHEEL, CUT, 0.7), (WHEEL, RES, 0.35), (WHEEL, FB, 0.4)),
    cutoff=250, filterEnv=0.3, fDecay=0.2, drive=0.5, mixOsc3=0.4)
add("Velocity Pitch Zap", "Expression", MONO_BASS, **mods((FENV, PITCH, 0.6), (VEL, RES, 0.3)), osc1Wave=SIN, mixOsc2=0.0,
    fDecay=0.06, fSustain=0.0, filterEnv=0.3, cutoff=1200, aDecay=0.5, aSustain=0.0)
add("Round Robin Keys", "Expression", KEYS, **mods((RAND, CUT, 0.15), (RAND, PAN, 0.5), (RAND, PW, 0.3)), osc1Wave=SQ,
    osc2Wave=TRI, osc2Semi=12, osc2Fine=2, cutoff=1500, reverbMix=0.2)
add("Bright Up High", "Expression", KEYS, **mods((KEY, CUT, 0.4), (KEY, PAN, 0.6), (VEL, FB, 0.3)), cutoff=1300, chorus=1)
add("Soft To Savage", "Expression", MONO_BASS, **mods((VEL, FB, 0.7), (VEL, RES, 0.4), (VEL, NOISE, 0.15)), cutoff=300,
    filterEnv=0.5, fDecay=0.2, filterVel=0.8, drive=0.5)
add("Sync-ish Sweep Lead", "Expression", LEAD, osc2Wave=SQ, osc2Semi=12, **mods((FENV, OSC2, 0.5), (WHEEL, OSC2, 0.6)),
    fDecay=0.7, fSustain=0.0, cutoff=2600, resonance=0.2, drive=0.5)
add("Aftertouch Growl", "Expression", MONO_BASS, lfo2Rate=13.0, lfo2Wave=L_SQ, filterType=PLP, resonance=0.5,
    **mods((TOUCH, FB, 0.8), (TOUCH, CUT, 0.4), (LFO2, CUT, 0.08)), cutoff=320, drive=0.6)
add("Percussive Organ", "Expression", KEYS, osc1Wave=SIN, osc2Wave=SIN, osc2Semi=12, osc3Wave=SIN, osc3Semi=19, osc3Fine=0,
    osc2Fine=0, mixOsc3=0.5, aSustain=0.8, aDecay=0.3, aRelease=0.08, cutoff=6000, filterEnv=0.0, chorus=2, lfo2Rate=6.3,
    **mods((LFO2, VOL, 0.15), (LFO2, PAN, 0.3)))
add("Fall Away", "Expression", KEYS, **mods((FENV, PITCH, -0.35), (RAND, PITCH, 0.05)), fAttack=1.5, fDecay=2.0,
    fSustain=1.0, filterEnv=-0.2, cutoff=2500, aDecay=2.5, reverbMix=0.4, delaySync=D4, delayMix=0.25)
add("Random Harmonics", "Expression", PLUCK, osc2Semi=12, osc3Semi=19, mixOsc3=0.3, **mods((RAND, OSC3, 0.7), (RAND, CUT, 0.3)),
    cutoff=900, resonance=0.4, delaySync=D16D, delayMix=0.3, reverbMix=0.3)
add("Expressive Brass", "Expression", BRASS, **mods((TOUCH, CUT, 0.4), (VEL, CUT, 0.2), (TOUCH, VOL, 0.3)), cutoff=650,
    unison=2, uniDetune=0.25)
add("Detune Wheel", "Expression", LEAD, osc2Fine=2, mixOsc3=0.6, osc3Semi=0, osc3Fine=-2, voiceMode=POLY,
    **mods((WHEEL, OSC2, 0.12), (WHEEL, OSC3, -0.12)), cutoff=2800, chorus=1)

# ---------------------------------------------------------------- Mörk techno och ambient (14)
add("Warehouse Stab", "Techno", KEYS, aDecay=0.28, osc2Semi=3, osc2Fine=0, osc3Semi=7, osc3Fine=0, mixOsc3=0.6, mixOsc2=0.7,
    cutoff=500, resonance=0.35, filterEnv=0.6, fDecay=0.2, drive=0.5, delaySync=D8D, delayMix=0.35, delayFb=0.55,
    reverbMix=0.3, **mods((RAND, CUT, 0.12)))
add("Dub Chord Minor Nine", "Techno", KEYS, aDecay=0.45, osc2Semi=10, osc2Fine=0, osc3Semi=15, osc3Fine=0, mixOsc3=0.6,
    filterType=PBP, cutoff=650, resonance=0.4, filterEnv=0.35, fDecay=0.3, delaySync=D8D, delayFb=0.75, delayMix=0.5,
    reverbMix=0.45, lfo2Sync=B8, **mods((LFO2, CUT, 0.25)))
add("Bunker Sub", "Techno", MONO_BASS, osc1Wave=SIN, osc2Wave=TRI, osc2Semi=0, mixOsc2=0.3, mixSub=0.3, cutoff=220, drive=0.7,
    warmth=0.6, filterEnv=0.25, fDecay=0.1, aDecay=0.4, aSustain=0.7)
add("Turbine Hall", "Techno", PAD, voiceMode=MONO, osc2Semi=-12, osc3Semi=1, mixOsc3=0.3, mixNoise=0.2, filterType=PLP,
    cutoff=300, resonance=0.55, lfo2Sync=Q4, lfo2Wave=L_SAW, **mods((LFO2, CUT, -0.25), (LFO1, FB, 0.4)), lfoRate=0.05,
    reverbMix=0.5)
add("Corroded Lead", "Techno", LEAD, filterType=PLP, drive=0.8, warmth=0.5, resonance=0.5, cutoff=900, osc2Semi=1, osc2Fine=0,
    mixOsc2=0.35, lfo2Sync=E8D, lfo2Wave=L_SH, **mods((LFO2, CUT, 0.3)), delaySync=D8D, delayMix=0.3)
add("Peak Time Rave Stab", "Techno", BRASS, unison=4, uniDetune=0.5, osc2Semi=7, osc2Fine=0, osc3Semi=12, mixOsc3=0.5, cutoff=1200,
    aDecay=0.4, aSustain=0.0, reverbMix=0.25, delaySync=D8D, delayMix=0.2)
add("Rail Yard", "Techno", MONO_BASS, "0! . . 0 . . 0 . 0! . 1 . . 0 . -12",
    seqMode=SEQ, seqRate=R16, filterType=PLP, cutoff=350, resonance=0.65, filterEnv=0.55, fDecay=0.12, fSustain=0.0,
    drive=0.7, feedback=0.4, lfo2Sync=B4, **mods((LFO2, CUT, 0.3), (LFO2, RES, 0.15)))
add("Hypnosis Five", "Techno", PLUCK, "0! 0 3 0 7?80", seqMode=SEQ, seqRate=R16, seqLength=5, seqAccLen=7, filterType=PBP,
    cutoff=600, resonance=0.6, lfo2Sync=B16, **mods((LFO2, CUT, 0.45)), delaySync=D8D, delayMix=0.35, delayFb=0.5,
    reverbMix=0.25)
add("Acid Rain Check", "Techno", MONO_BASS, "0! 0 12~ 0 . 3 0! 10~ 0 . 0 12 7~ 5 0 .",
    seqMode=SEQ, seqRate=R16, voiceMode=LEG, glide=0.05, mixOsc2=0.0, cutoff=280, resonance=0.82, filterEnv=0.7, fDecay=0.16,
    fSustain=0.0, drive=0.65, filterVel=0.6, lfo2Sync=B8, **mods((LFO2, CUT, 0.3), (WHEEL, CUT, 0.4)), delaySync=D8D,
    delayMix=0.2)
add("Fog Machine", "Ambient", PAD, mixNoise=0.12, cutoff=450, aAttack=2.5, aRelease=3.2, lfo2Rate=0.05, unison=3, uniDetune=0.5,
    **mods((LFO2, CUT, 0.25), (RAND, PAN, 0.7), (LFO1, PITCH, 0.03)), lfoRate=0.3, reverbMix=0.6)
add("Northern Glass", "Ambient", KEYS, osc1Wave=SIN, osc2Wave=SIN, osc2Semi=24, osc2Fine=6, mixOsc2=0.2, osc3Wave=TRI, osc3Semi=12,
    mixOsc3=0.2, aDecay=3.5, aRelease=3.0, cutoff=4500, filterEnv=0.1, delaySync=D4D, delayMix=0.4, delayFb=0.6, reverbMix=0.55,
    **mods((RAND, PAN, 0.8)))
add("Harbour Lights", "Ambient", PAD, osc1Wave=TRI, osc2Wave=TRI, osc2Semi=7, osc2Fine=3, mixSub=0.3, cutoff=900, lfo2Sync=B4,
    **mods((LFO2, VOL, 0.35), (LFO2, PAN, -0.4)), aAttack=1.5, aRelease=3.5, chorus=2, reverbMix=0.5)
add("Last Transmission", "Ambient", LEAD, osc1Wave=SIN, osc2Wave=TRI, osc2Semi=12, mixOsc2=0.2, mixNoise=0.06, glide=0.2,
    cutoff=2200, lfo2Wave=L_SH, lfo2Rate=7.0, **mods((LFO2, PITCH, 0.07), (LFO2, VOL, 0.2)), delaySync=D4, delayFb=0.7,
    delayMix=0.5, reverbMix=0.5)
add("Endless Descent", "Ambient", PAD, osc2Semi=12, osc3Semi=-12, mixOsc3=0.6, lfo2Sync=B16, lfo2Wave=L_SAW,
    **mods((LFO2, CUT, -0.4), (LFO2, OSC2, -0.1)), cutoff=1000, resonance=0.4, aAttack=1.0, reverbMix=0.55)

assert len(P) == 60, len(P)
BANK2 = list(P)
P.clear()

# ================================================================ v2.2: trior (PresetBank3.inc)
# Tre presets som spelas samtidigt i var sin instans, på samma tangent. Längderna möts var meetBars:e takt.
# Namnet slutar med mönsterlängden. Alla toner ur a-moll pentatonisk (0 3 5 7 10 från grundtonen).


def trio(steps, meet, **kw):
    out = dict(seqMode=SEQ, seqRate=R16, meetBars=meet)
    for k in ("seqLength", "seqAccLen", "seqGateLen"):      # accenter och gate följer mönstret, så att steg 1 alltid betonas
        out[k] = min(steps, 32)
        out[k + "X"] = max(0, steps - 32)
    out.update(kw)
    return out


def sparse(length, notes):
    return " ".join(notes.get(i, ".") for i in range(length))


GLASS = dict(KEYS, osc1Wave=SIN, osc2Wave=SIN, osc2Semi=12, osc2Fine=4, mixOsc2=0.25, aDecay=2.6, aRelease=2.2, ampVel=0.6,
             cutoff=3200, filterEnv=0.1, reverbMix=0.5, spread=0.4)
LOW = dict(aAttack=0.004, aDecay=1.4, aSustain=0.0, aRelease=0.6, spread=0.0, osc1Wave=TRI, osc2Wave=SAW, osc2Semi=-12, osc2Fine=3,
           mixOsc2=0.35, mixSub=0.25, cutoff=420, resonance=0.25, filterEnv=0.3, fDecay=0.5, fSustain=0.0, filterVel=0.5, ampVel=0.5,
           warmth=0.3, reverbMix=0.18)

add("Far North 16", "Trio", LOW, "-12! . . . . . -5 . . . -12 . . . . .", **trio(16, 63), lfo2Rate=0.03, **mods((LFO2, CUT, 0.2)))
add("Far North 7", "Trio", PLUCK, "0! . 7 . . 3 .", **trio(7, 63), osc1Wave=TRI, osc2Wave=TRI, osc2Semi=12, mixOsc2=0.2, aDecay=0.9,
    aRelease=0.8, cutoff=900, resonance=0.3, delaySync=D8D, delayMix=0.35, delayFb=0.5, reverbMix=0.35, lfo2Rate=0.021,
    **mods((LFO2, CUT, 0.35), (LFO2, PAN, 0.3)))
add("Far North 9", "Trio", GLASS, "12! . . . 10 . . 15?80 .", **trio(9, 63), delaySync=D4, delayMix=0.3, delayFb=0.55, lfo2Rate=0.037,
    **mods((LFO2, PAN, -0.5)))

add("Glass Tide 16", "Trio", LOW, "-12!_ . . . . . . . -12_ . . . -9 . . .", **trio(16, 63), aAttack=0.06, aDecay=2.4, osc2Wave=TRI,
    cutoff=320, chorus=1, lfo2Rate=0.025, **mods((LFO2, CUT, 0.25)))
add("Glass Tide 7", "Trio", PLUCK, "0! . . 7 . 10 .", **trio(7, 63), filterType=PBP, cutoff=700, resonance=0.45, aDecay=0.7, delaySync=D8D,
    delayMix=0.4, delayFb=0.55, reverbMix=0.4, lfo2Rate=0.03, **mods((LFO2, CUT, 0.4)))
add("Glass Tide 63", "Trio", GLASS, sparse(63, {0: "12!", 5: "15", 11: "19", 14: "17", 22: "12", 27: "10", 33: "15", 38: "22", 40: "19",
                                              47: "17", 52: "12", 58: "10"}), **trio(63, 63), delaySync=D4D, delayMix=0.35, delayFb=0.6,
    reverbMix=0.6, lfo2Rate=0.02, **mods((RAND, PAN, 0.7)))

add("Signal Fires 16", "Trio", LOW, "-12! . . -12 . . -12 . . . -12 . . -5 . .", **trio(16, 35), aDecay=0.5, drive=0.45, cutoff=300,
    resonance=0.45, filterEnv=0.5, fDecay=0.2, lfo2Rate=0.04, **mods((LFO2, CUT, 0.3)))
add("Signal Fires 5", "Trio", PLUCK, "0! . 7 . .", **trio(5, 35), osc1Wave=SQ, osc1PW=0.3, mixOsc2=0.0, cutoff=600, resonance=0.5,
    delaySync=D16D, delayMix=0.3, delayFb=0.5, reverbMix=0.25, lfo2Rate=0.033, **mods((LFO2, CUT, 0.4), (LFO1, PW, 0.3)), lfoRate=0.2)
add("Signal Fires 7", "Trio", PLUCK, "12! . . 10 . . 3", **trio(7, 35), osc1Wave=TRI, osc2Wave=SQ, osc2Semi=12, mixOsc2=0.15, cutoff=1300,
    delaySync=D8D, delayMix=0.35, delayFb=0.5, reverbMix=0.35, lfo2Rate=0.027, **mods((LFO2, PAN, 0.6), (LFO2, CUT, -0.25)))

add("Deep Field 16", "Trio", LOW, "-12!_ . . . . . . . . . -5 . . . . .", **trio(16, 45), osc1Wave=SIN, aAttack=0.03, aDecay=2.8, mixSub=0.4,
    cutoff=260, reverbMix=0.3, lfo2Rate=0.022, **mods((LFO2, CUT, 0.2)))
add("Deep Field 9", "Trio", PLUCK, "0! . . 3 . 7 . . .", **trio(9, 45), filterType=PLP, cutoff=500, resonance=0.4, aDecay=1.1, mixNoise=0.05,
    delaySync=D8D, delayMix=0.35, delayFb=0.6, reverbMix=0.45, lfo2Rate=0.031, **mods((LFO2, CUT, 0.4)))
add("Deep Field 15", "Trio", GLASS, "12! . . . 19 . . 15 . . . 10 . . .", **trio(15, 45), osc2Semi=19, osc2Fine=0, delaySync=D4, delayMix=0.35,
    delayFb=0.6, lfo2Rate=0.026, **mods((RAND, PAN, 0.6)))

assert len(P) == 12, len(P)
# Balansen inom triorna: basen bär, klockorna ligger bakom (dB, mätt på summan i testMeet).
TRIO_LEVEL = {'Far North 16': -1.5,
              'Far North 7': -7.0,
              'Far North 9': -12.0,
              'Glass Tide 16': -2.0,
              'Glass Tide 7': 3.0,
              'Glass Tide 63': -10.5,
              'Signal Fires 16': -1.5,
              'Signal Fires 5': -8.0,
              'Signal Fires 7': -6.0,
              'Deep Field 16': -2.5,
              'Deep Field 9': -7.0,
              'Deep Field 15': -12.0}
for p in P:
    p[3]['master'] = TRIO_LEVEL[p[0]]
BANK3 = list(P)
P = BANK1 + BANK2 + BANK3
names = [p[0] for p in P]
assert len(set(names)) == len(names), "dubbla namn"


def fmt(v):
    if isinstance(v, int):
        return str(v)
    s = repr(float(v))
    return s + "f"


# Nivåkalibrering: dB-justering av Master per preset (mätt med testprogrammet, topp ~0.7).
import json
LEVELS_FILE = Path(__file__).resolve().parent / "levels.json"
LEVELS = json.loads(LEVELS_FILE.read_text(encoding="utf-8")) if LEVELS_FILE.exists() else {}



def write(bank, filename):
    lines = ["// GENERERAD AV tools/gen_presets.py – redigera skriptet, inte den här filen.\n"]
    for name, cat, base, kw, pattern in bank:
        vals = dict(base)
        vals.update(kw)
        if name in LEVELS:
            vals["master"] = round(max(-30.0, min(3.0 if bank is BANK1 else 6.0, vals.get("master", -6.0) + LEVELS[name])), 1)
        body = ", ".join("{ %s, %s }" % (key(k), fmt(v)) for k, v in vals.items())
        pat = ', "%s"' % pattern if pattern else ""
        lines.append('        { "%s", "%s", { %s }%s },\n' % (name, cat, body, pat))
    out = Path(__file__).resolve().parent.parent / "Source" / filename
    out.write_text("".join(lines), encoding="utf-8")
    print(f"{len(bank)} presets -> {out}")


def key(k):
    # mod1Src ligger i en tabell (modSrcIds[0]), övriga har egna konstanter.
    return f"modSrcIds[{int(k[3]) - 1}]".replace("Src", k[4:]) if k.startswith("mod") else k


write(BANK1, "PresetBank.inc")
write(BANK2, "PresetBank2.inc")
write(BANK3, "PresetBank3.inc")
