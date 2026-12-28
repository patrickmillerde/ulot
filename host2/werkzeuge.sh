#!/bin/zsh
# Baut die Helfer: augen (Glitch-Streifen, sucht Gesichter mit macOS Vision), clipbogen (Prüfbogen), look (Farbstile)
cd "${0:A:h}"; F="-std=c++20 -O3 -ffast-math -march=native"
clang++ ${=F} -fobjc-arc schnitt/augen.mm -framework Vision -framework Foundation -framework CoreGraphics -framework CoreVideo -o augen && clang++ ${=F} schnitt/clipbogen.cpp -framework Foundation -o clipbogen && clang++ ${=F} look/look.cpp -framework Foundation -o look/look && echo gebaut
