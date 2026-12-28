#!/bin/zsh
# Schneidet alle acht Teile und hängt sie bildgenau zum ganzen Song zusammen (5177 Bilder, Ton aus einem Stück): ./ganz.sh ziel.mp4 größe [nur diese Teile neu schneiden]
# Zimmerspuren: out/_anfang, _strophe1, _vorschau_zimmer, _roller, _strophe2, _bruecke, _final, _vorschau_ende (.mkv)
cd "${0:A:h}"; ziel=$1; sz=$2; shift 2; nur=($@); d=out/_ganz_${sz}; mkdir -p $d; : > $d/liste.txt
N=(anfang strophe1 drop roller strophe2 bruecke final ende); M=(_anfang _strophe1 _vorschau_zimmer _roller _strophe2 _bruecke _final _vorschau_ende); k=0
for i in {1..8}; do n=$N[$i]; t=$n; [[ $n == drop ]] && t=""; echo "file '$n.mp4'" >> $d/liste.txt; [[ -n "$nur" ]] && (( ! ${nur[(Ie)$n]} )) && [[ -f $d/$n.mp4 ]] && continue
  (GANZ=1 TEIL=$t ./schneiden out/$M[$i].mkv $d/$n.mp4 $sz || echo "Fehler in $n") & ((++k % 3 == 0)) && wait; done; wait
[[ -f $d/schwarz.mp4 ]] || ffmpeg -v error -y -f lavfi -i "color=black:s=${sz}:r=25" -frames:v 7 -c:v libx264 -preset medium -crf 18 -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 $d/schwarz.mp4
echo "file 'schwarz.mp4'" >> $d/liste.txt
s=0; for n in $N schwarz; do b=$(ffprobe -v error -select_streams v -count_packets -show_entries stream=nb_read_packets -of csv=p=0 $d/$n.mp4); s=$((s+b)); echo "$n $b"; done; echo "zusammen $s (soll 5177)"; (( s == 5177 )) || exit 1
: > $d/liste.txt; for n in $N schwarz; do ffmpeg -v error -y -i $d/$n.mp4 -an -c:v copy $d/v_$n.mp4; echo "file 'v_$n.mp4'" >> $d/liste.txt; done # ohne Ton, sonst verschiebt dessen Länge den nächsten Teil
ffmpeg -v error -y -f concat -i $d/liste.txt -i '../Mandy & Charly Mastered.wav' -map 0:v -map 1:a -c:v copy -c:a aac -b:a 256k -movflags +faststart "$ziel" && rm $d/v_*.mp4
ffprobe -v error -show_entries stream=codec_type,duration,nb_frames,width,height -of compact "$ziel"
