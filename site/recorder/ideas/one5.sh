i=$1; W=(x One Two Three Four Five Six Seven Eight Nine Ten Eleven Twelve Thirteen Fourteen Fifteen Sixteen Seventeen Eighteen Nineteen Twenty)
flite -voice slt -t "Number ${W[$i]}." -o m5/r$i.wav; ffmpeg -v error -y -i m5/r$i.wav -af "aresample=48000,volume=-9dB,apad=pad_dur=0.5" -ac 2 -c:a pcm_s16le m5/n$i.wav
L=$(ffmpeg -hide_banner -nostats -i s5/$i.wav -af ebur128 -f null - 2>&1 | grep "I:" | tail -1 | awk '{print $2}'); d=$(ffprobe -v error -show_entries format=duration -of csv=p=0 s5/$i.wav)
ffmpeg -v error -y -i s5/$i.wav -af "highpass=f=30,lowshelf=f=58:g=-2,volume=$(python3 -c "print(-17-($L))")dB,alimiter=limit=0.84:level=false:attack=5:release=120,afade=t=in:d=1,afade=t=out:st=$(python3 -c "print($d-5)"):d=5,apad=pad_dur=0.7" -c:a pcm_s16le m5/p$i.wav; echo "$i $L"
