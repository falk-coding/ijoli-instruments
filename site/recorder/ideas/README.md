# Idea clips for the site

`clips7.py` writes 50 short scripts per machine to `k/`, `run7.sh <machine>` records them, `one7.sh` sets the level. The numbers in the MP3 files match `clips.txt`. `comp3.py`, `comp4.py` and `comp5.py` are the full demo tracks (rounds 2, 3 and the techno round).

Note: before 2026-12-23, AD-6, mdl4 and LS-40 read a typed "30 %" as 100 %. `main.cpp` works around it for older builds. Tracks from rounds 2 and 3 were recorded before that.

AD-6 was redone dry: `ad8.py` + `kit8.py` + `one8.sh`, numbers in `clips-ad6-v2.txt`. No reverb, echo, filter or Rumble; only the compressor in FX-1.

`pick_clips.py` drew eight clips per machine for the site (2026-12-23, seed 20261223). The first one in each list is on the front page. To swap one, change it in `gen.py`.

2026-12-24: the AD-6 clips were redone with body (`djup.py`: more kick drive, a short tuned tom under each kick, Rumble, tube drive in FX-1). The eight songs were redone by `synk.py`: every pattern starts over on the first beat of the bar, drums are tuned and have body, everything else is as in `comp3.py` and `comp4.py`.
