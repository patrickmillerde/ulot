#!/bin/zsh
# Vergleichsvideo und Übersichtsbild: ./look/vergleich.sh ordner_mit_stilen ordner_mit_beschriftungen ton.mp4 ausgabe_ohne_endung
d=$1;l=$2;in=();f="";for k in 1 2 3 4 5 6 7 8;do in+=(-i $d/${k}_*.mp4(N[1]));done;for k in 1 2 3 4 5 6 7 8;do in+=(-i $l/$k.png);done
for k in 0 1 2 3 4 5 6 7;do f+="[$k:v]scale=800:450:flags=lanczos[a$k];[a$k][$((k+8)):v]overlay[b$k];";done
f+="[b0][b1][b2][b3]hstack=inputs=4[x];[b4][b5][b6][b7]hstack=inputs=4[y];[x][y]vstack[v]"
ffmpeg -v error -y $in -i $3 -filter_complex "$f" -map "[v]" -map 16:a -r 25 -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p -c:a copy -movflags +faststart $4.mp4
