#!/bin/zsh
# Rechnet die fünf mittleren Teile nacheinander: ./alle_teile.sh größe spp [Teile...]
cd "${0:A:h}"; sz=$1; sp=$2; shift 2; T=($@); [[ -z "$T" ]] && T=(strophe1 roller strophe2 bruecke final)
for t in $T; do s=$SECONDS; TEIL=$t ./zimmer.sh $t $sz $sp || { echo "FEHLER in $t"; exit 1; }; echo "$t fertig nach $((SECONDS-s)) s"; done
