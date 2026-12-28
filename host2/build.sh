#!/bin/zsh
cd "${0:A:h}" && clang++ -std=c++20 -O3 -ffast-math -march=native -fobjc-arc src/*.cpp src/*.mm -framework Metal -framework Foundation -framework CoreGraphics -framework ImageIO -framework CoreText -o host2.neu && mv host2.neu host2
