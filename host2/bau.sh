#!/bin/zsh
# schneller Bau: jede Datei einzeln, nur geänderte, sechs zugleich
cd "${0:A:h}"; mkdir -p obj; neu=(src/*.h(om[1])); L=()
for f in src/*.cpp src/*.mm; do o=obj/${f:t}.o; [[ ! -f $o || $f -nt $o || ( $neu -nt $o ) ]] && L+=($f); done
(( $#L )) && print -l $L | xargs -P 6 -I{} sh -c 'nice clang++ -std=c++20 -O3 -ffast-math -march=native -fobjc-arc -c "$1" -o "obj/$(basename "$1").o" 2>&1 || echo "FEHLER $1"' _ {}
clang++ obj/*.o -framework Metal -framework Foundation -framework CoreGraphics -framework ImageIO -framework CoreText -o host2.neu && mv host2.neu host2 && echo gebaut
