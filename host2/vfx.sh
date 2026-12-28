#!/bin/zsh
# Baut die Übergabe für den Anfang: ./vfx.sh [nah] [kapuze]   schreibt archiv/neu/vfx_nah.mp4 und archiv/neu/vfx_kapuze.mp4
cd "${0:A:h}"; clang++ -std=c++20 -O3 -ffast-math -march=native schnitt/vfx.cpp -o vfx || exit 1
[[ $# == 0 ]] && set -- nah kapuze
for n in "$@"; do ./vfx $n archiv/neu/vfx_$n.mp4 & done; wait
