#!/bin/zsh
# Kontaktbogen: ./sheet.sh ausgabe.png größe spp  t[:einstellung] ...
cd "${0:A:h}"; o=$1;sz=$2;sp=$3;shift 3;a=();in=();f="";n=0
for x in $@;do t=${x%%:*};s=();[[ $x == *:* ]]&&s=(${x##*:});a+=(--still $t out/_$n.png $s);in+=(-i out/_$n.png);((n++));done
./host2 $=EXTRA $a --size $sz --spp $sp 2>&1 | grep -E "gesamt|Puffer|error|Wachs" ; r=$((n/2))
l="";for i in {0..$((r-1))};do f+="[$((2*i))][$((2*i+1))]hstack[r$i];";l+="[r$i]";done
[[ $r == 1 ]] && f="[0][1]hstack" || f+="${l}vstack=inputs=$r"
ffmpeg -v error -y $in -filter_complex "$f" $o
