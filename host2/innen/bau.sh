#!/bin/zsh
cd "${0:A:h}" && clang++ -std=c++20 -O3 -ffast-math -march=native -fobjc-arc innen.mm -framework Metal -framework Foundation -framework CoreGraphics -o innen.neu && mv innen.neu innen
