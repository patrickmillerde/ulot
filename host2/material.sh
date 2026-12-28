#!/bin/zsh
# Alles, was der Film braucht und nicht im Repository liegt (Song, Filmmaterial, große Rechendaten).
#   ./material.sh pruefen            fehlt etwas?
#   ./material.sh packen ziel.tar    packt alles für einen anderen Rechner; dort im Hauptordner des Repositorys: tar xf ziel.tar
#   ./material.sh holen https://…    lädt das Paket von dieser Adresse (Ordner mit SHA256SUMS), prüft es und packt es aus; abgebrochen? noch einmal starten (braucht zstd: brew install zstd)
#   ./material.sh liste              schreibt material.txt neu (Größe, Pfad)
cd "${0:A:h}/.."; L=host2/material.txt
case $1 in
 liste) { find . -maxdepth 1 -name 'Mandy*Mastered.wav'; find host2/archiv/neu -name '*.mp4'; find host2/data -type f ! -path '*/test/*' ! -name '.DS_Store' ! -name vorlage.jpg ! -name muster.rgb; } | sed 's/^\.\///' | sort | while read -r p; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 || printf '%s\t%s\n' $(stat -f %z "$p") "$p"; done > $L; awk -F'\t' '{s+=$1}END{printf "%d Dateien, %.1f GB\n",NR,s/1e9}' $L;;
 packen) [[ -n $2 ]] || { sed -n 2,6p host2/material.sh; exit 1; }; cut -f2 $L | tar -cf $2 -T - && ls -la $2;;
 holen) u=${2%/}; [[ -n $u ]] || { sed -n 2,6p host2/material.sh; exit 1; }; command -v zstd >/dev/null || { echo "zstd fehlt: brew install zstd"; exit 1; }
  d=host2/out/paket; mkdir -p $d; curl -fsS -o $d/SHA256SUMS "$u/SHA256SUMS" || { echo "Adresse nicht erreichbar"; exit 1; }
  while read -r su f; do for v in 1 2 3 4 5; do [[ -f $d/$f && $(shasum -a 256 $d/$f | cut -d' ' -f1) == $su ]] && break; (( v == 5 )) && { echo "FEHLER: $f stimmt nicht"; exit 1; }; echo "lade $f"; (( v == 3 )) && rm -f $d/$f; curl -fS --progress-bar -C - -o $d/$f "$u/$f" || true; done; done < $d/SHA256SUMS
  setopt pipefail; cat $d/material.tar.zst.* | zstd -dc | tar -xf - && host2/material.sh pruefen && echo "Fertig. host2/out/paket kann jetzt weg.";;
 pruefen) n=0; while IFS=$'\t' read -r g p; do [[ -f $p ]] || { echo "fehlt: $p"; n=$((n+1)); }; done < $L; echo "$n von $(wc -l < $L | tr -d ' ') Dateien fehlen"; (( n == 0 ));;
 *) sed -n 2,6p host2/material.sh;; esac
