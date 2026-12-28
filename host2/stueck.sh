#!/bin/zsh
# Rechnet nur die Bilder a bis b-1 der Zimmerspur neu und setzt sie ein: [TEIL=ende|anfang] ./stueck.sh name größe spp a b
cd "${0:A:h}"; n=$1;sz=$2;sp=$3;a=$4;b=$5; b0=-48; [[ "$TEIL" == ende ]] && b0=384; [[ "$TEIL" == anfang ]] && b0=-160.49; z(){ python3 -c "print(.17132+(160+$b0)*60/172.59+$1/25)"; }
./host2 --lin --from $(z $a) --to $(z $b) --size $sz --spp $sp --out out/_st.mkv 2>out/_st.log || exit 1
ffmpeg -v error -y -i out/_$n.mkv -i out/_st.mkv -filter_complex "[0:v]trim=end_frame=$a,setpts=PTS-STARTPTS[v0];[1:v]setpts=PTS-STARTPTS[v1];[0:v]trim=start_frame=$b,setpts=PTS-STARTPTS[v3];[v0][v1][v3]concat=n=3:v=1,setpts=N/25/TB[v]" -map "[v]" -r 25 -c:v ffv1 out/_${n}_neu.mkv || exit 1
for f in out/_st.mkv out/_${n}_neu.mkv; do ffprobe -v error -count_frames -show_entries stream=nb_read_frames -of csv=p=0 $f; done
