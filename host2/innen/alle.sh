#!/bin/zsh
# alle.sh [szenen...] : rechnet die Clips fertig (1280x720, 25 B/s) nach host2/archiv/neu/innen_*.mp4
cd "${0:A:h}"; S=../out/_innen; mkdir -p $S; [[ -x innen && innen -nt innen.mm ]] || ./bau.sh || exit 1
typeset -A L; L=(einstieg 88 rasen 188 leer 100 spalt_weiss 125 spalt_leer 100 hirn 100 sturm 138 hirn_leer 88)
A=($@); (( $#A )) || A=(hirn sturm hirn_leer einstieg leer spalt_weiss spalt_leer rasen)
for m in $A; do rm -rf $S/c_$m; cp innen innen.metal $S/bin_$m/ 2>/dev/null || { mkdir -p $S/bin_$m; cp innen innen.metal $S/bin_$m/ }
 $S/bin_$m/innen $m $L[$m] 0 .04 $S/c_$m 1280x720 ${SPP:-12} && ffmpeg -v error -y -framerate 25 -i $S/c_$m/%05d.pgm -vf "format=gray,lut=y='255*pow(val/255,$([[ $m == spalt_leer ]] && echo 0.80 || echo 1))'" -c:v libx264 -crf 12 -preset fast -pix_fmt yuv420p ../archiv/neu/innen_$m.mp4 && echo "$m fertig $(date +%T)"; done
