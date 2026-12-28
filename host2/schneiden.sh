#!/bin/zsh
cd "${0:A:h}" && clang++ -std=c++20 -O3 -ffast-math -march=native schnitt/schnitt.cpp -framework Foundation -o schneiden.neu && mv schneiden.neu schneiden # mv: ein laufendes Programm bleibt heil
