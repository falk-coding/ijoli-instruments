f=$1; W=k/$f.wav; L=$(ffmpeg -hide_banner -nostats -i $W -af ebur128 -f null - 2>&1 | grep "I:" | tail -1 | awk '{print $2}'); d=$(ffprobe -v error -show_entries format=duration -of csv=p=0 $W)
read g e <<< $(python3 -c "print(-17-($L), min($d,20))")
ffmpeg -v error -y -i $W -af "highpass=f=28,volume=${g}dB,alimiter=limit=0.84:level=false:attack=5:release=120,atrim=0:$e,afade=t=in:d=0.02,afade=t=out:st=$(python3 -c "print($e-2.5)"):d=2.5,apad=pad_dur=0.6" -c:a pcm_s16le p7/$f.wav; echo "$f $L $e"
