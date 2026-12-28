#!/bin/zsh
# Baut den ganzen Film: Zimmerszenen rechnen, schneiden, Ansichtsfassung, Prüfung.   ./film.sh fassung [größe] [spp] [Teile...]      z. B. ./film.sh v19 960x540 14
# Abgebrochen? Noch einmal starten: fertige Teile werden übersprungen (Merker in out/_fertig_<fassung>/, zum Neurechnen löschen).
# BEHALTEN="41 42 45 46 47 48" lässt diese Kameras aus der vorhandenen Spur stehen, statt sie neu zu rechnen (nur sinnvoll, wenn out/_<teil>.mkv schon da ist).
cd "${0:A:h}"; export MASKE=1; f=$1; [[ -z $f ]] && { sed -n 2,4p $0; exit 1; }; sz=${2:-960x540}; sp=${3:-14}; shift $(( $# < 3 ? $# : 3 )); T=($@); [[ -z "$T" ]] && T=(ende drop roller strophe2 bruecke final strophe1 anfang)
typeset -A M; M=(anfang anfang strophe1 strophe1 drop vorschau_zimmer roller roller strophe2 strophe2 bruecke bruecke final final ende vorschau_ende)
./bau.sh || exit 1; [[ -x host2 ]] || { echo "host2 wurde nicht gebaut"; exit 1; }; ./schneiden.sh || exit 1; q=out/_fertig_$f; mkdir -p $q
for t in $T; do [[ -f $q/$t ]] && { echo "$t schon fertig"; continue; }; e=$t; [[ $t == drop ]] && e=""; k=()
  if [[ -n "$BEHALTEN" && -f out/_$M[$t].mkv ]]; then for c in $(TEIL=$e ./schneiden --plan | awk '{print $2}' | sort -un); do [[ " $BEHALTEN " == *" $c "* ]] || k+=($c); done; fi
  TEIL=$e ./zimmer.sh $M[$t] $sz $sp $k || { echo "FEHLER in $t"; exit 1; }; touch $q/$t; echo "$t fertig $(date +%H:%M)"; done
Z=out/Mandy_Charly_$f.mp4; ./ganz.sh $Z $sz anfang strophe1 drop roller strophe2 bruecke final ende || { echo "FEHLER beim Schneiden"; exit 1; }
ffmpeg -v error -y -i $Z -c:v libx264 -preset slow -tune grain -b:v 7M -maxrate 12M -bufsize 16M -pix_fmt yuv420p -c:a copy -movflags +faststart ${Z%.mp4}_Ansicht.mp4
PY=python3; [[ -x ../.venv/bin/python ]] && PY=../.venv/bin/python; $PY tools/pruef_film.py $Z
