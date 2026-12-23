i=$1; W=d/$i.wav; read L <<< $(ffmpeg -hide_banner -nostats -i $W -af ebur128 -f null - 2>&1 | grep "I:" | tail -1 | awk '{print $2}'); g=$(python3 -c "print(-17-($L))")
ffmpeg -v error -y -i $W -af "aresample=192000,volume=${g}dB,alimiter=limit=0.84:level=false:attack=1:release=35,aresample=48000,apad=pad_dur=0.5" -c:a pcm_s16le p8/$i.wav
o=$(ffmpeg -hide_banner -nostats -i p8/$i.wav -af ebur128=peak=true -f null - 2>&1 | grep -E "I:|Peak:" | tail -2 | awk '{printf "%s ",$2}'); echo "$i in $L ut $o"
