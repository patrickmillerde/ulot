#!/bin/zsh
# Stellt die beiden echt gefilmten Männer frei (macOS Vision) und schreibt data/dusche/mann.raw (640x360, 90 Bilder) und data/euphorie/mann.raw (960x540, 100 Bilder).
# Braucht archiv/neu/mk50755.mp4 und mk1038.mp4. Aufruf: tools/mann.sh [dusche] [euphorie]   Anderes Ziel: ZIEL=ordner tools/mann.sh
cd "${0:A:h}/.."; Z=${ZIEL:-data}; T=$(mktemp -d); trap "rm -rf $T" EXIT; mkdir -p $T/{e,m} $Z/dusche $Z/euphorie; [[ $# == 0 ]] && set -- dusche euphorie
swiftc -O tools/matte.swift -o $T/matte || exit 1
for w in "$@"; do rm -f $T/e/*(N) $T/m/*(N)
 if [[ $w == dusche ]]; then ffmpeg -v error -y -ss 11.4 -t 3.6 -i archiv/neu/mk50755.mp4 -vf fps=25 $T/e/%04d.png
 else ffmpeg -v error -y -t 13 -i archiv/neu/mk1038.mp4 -vf "fps=25,scale=1280:720" $T/e/%04d.png; fi
 F=($T/e/*(N)); $T/matte $T/e/%04d.png $T/m/%04d.png $#F || exit 1
 if [[ $w == dusche ]]; then ffmpeg -v error -y -framerate 25 -i $T/m/%04d.png -vf "scale=640:360:flags=area,format=gray" -f rawvideo $Z/dusche/mann.raw
 else ffmpeg -v error -y -framerate 25 -start_number 220 -i $T/m/%04d.png -frames:v 100 -vf "scale=960:540:flags=area,curves=all='0/0 0.12/0 0.5/1 1/1',format=gray" -f rawvideo $Z/euphorie/mann.raw; fi
 ls -la $Z/$w/mann.raw; done
