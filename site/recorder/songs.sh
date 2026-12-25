#!/usr/bin/env bash
# The eight songs in full quality, from the scores, finished exactly like the MP3 files on the site. Run from the repo root:
#   site/recorder/songs.sh <demo program> <out folder>       (needs our VST3 files in build/VST3)
# Gives "Title.flac" and "Title.jpg", which is what site/brand/video.py wants.
set -euo pipefail
export D=$1 OUT=$2; mkdir -p "$OUT/raw" "$OUT/png"
one() { IFS='|' read -r id gain title <<< "$1"; local w="$OUT/raw/$id.wav" bass="highpass=f=28"
  xvfb-run -a "$D" "site/demos/$id.txt" "$w" > "$OUT/raw/$id.log" 2>&1; ! grep SAKNAS "$OUT/raw/$id.log"
  [[ $id = pulse* ]] && bass="highpass=f=30,lowshelf=f=58:g=-2"
  local len; len=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$w")
  ffmpeg -v error -y -i "$w" -af "$bass,volume=${gain}dB,alimiter=limit=0.794:level=false:attack=5:release=120,afade=t=in:d=1,afade=t=out:st=$(python3 -c "print($len-5)"):d=5" -sample_fmt s32 "$OUT/$title.flac"
  (cd site && BIG="$OUT/png" node covers.js "$id"); ffmpeg -v error -y -i "$OUT/png/$id.png" -q:v 2 "$OUT/$title.jpg"; echo "$title"; }
export -f one
printf '%s\n' 'seven|1.5|Desolate and slow' 'seven-1|1.5|Restless and melancholic' 'seven-7|1.5|Dark and hypnotic' 'seven-8|1.5|Mournful and drifting' \
 'pulse-1|1.5|Cold and vast' 'pulse-3|.6|Weightless and pulsing' 'pulse-5|1.2|Deep and brooding' 'pulse-9|1.5|Fragile and uneasy' | xargs -d '\n' -P4 -I{} bash -c 'one "$1"' _ {}
