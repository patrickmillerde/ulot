#!/bin/zsh
# Alle Stile auf ein fertiges Video: ./look/alle.sh ein.mp4 zielordner
cd "${0:A:h}/.."; i=1
for s in dunkel nacht kalt laterne silber rotlicht camcorder nachtsicht; do ./look/look $s "$1" "$2/${i}_$s.mp4" & i=$((i+1)); (( (i-1)%4==0 )) && wait; done; wait
