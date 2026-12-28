#!/bin/zsh
# Prüfbild: Arbeitslicht nah + ganz, dazu echtes Licht
cd "${0:A:h}"; HELL=1 ./host2 --nogrow --still 53 out/_a.png 0 --still 53 out/_b.png 2 --size 960x540 --spp 48 2>&1 | grep -E "Decke|Puffer|error"; ./host2 --nogrow --still 53 out/_c.png 0 --size 960x540 --spp 96 2>/dev/null
ffmpeg -v error -y -i out/_a.png -i out/_b.png -i out/_c.png -filter_complex vstack=inputs=3 out/ab.png
