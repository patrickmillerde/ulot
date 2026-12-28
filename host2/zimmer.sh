#!/bin/zsh
# Rechnet das Zimmer und die eigenen Orte (LAGE), nur wo der Schnitt sie braucht: [TEIL=ende|anfang] ./zimmer.sh name größe spp [nur diese Einstellungen, z. B. 47 48]
# n12 wählt die Einstellung Nr. 12 des Plans (./schneiden --plan, erste Spalte). Ohne vierten Wert alles. Mit Auswahl werden nur diese Stücke neu gerechnet und in out/_name.mkv eingesetzt.
cd "${0:A:h}"; [[ src/schnitt.h -nt host2 || src/plan_mitte.h -nt host2 || src/main.mm -nt host2 ]] && { ./bau.sh || exit 1; }; [[ src/schnitt.h -nt schneiden || src/plan_mitte.h -nt schneiden || schnitt/schnitt.cpp -nt schneiden ]] && ./schneiden.sh; n=$1;sz=$2;sp=$3;shift 3;nur=($@); read t0 N <<< "$(./schneiden --teil)"
z(){ python3 -c "print($t0+$1/25)"; }
d=out/_teile_$n; mkdir -p $d; alt=0; : > $d/liste.txt; k=0
schwarz(){ (( $2 > $1 )) && { if [[ -n "$nur" && -f out/_$n.mkv ]]; then ffmpeg -v error -y -i out/_$n.mkv -vf "trim=start_frame=${1}:end_frame=${2},setpts=PTS-STARTPTS" -c:v ffv1 -pix_fmt gray16le $d/$k.mkv </dev/null; else ffmpeg -v error -y -f lavfi -i "color=c=black:s=${sz}:r=25" -frames:v $(($2-$1)) -pix_fmt gray16le -c:v ffv1 $d/$k.mkv </dev/null; fi; echo "file '$k.mkv'" >> $d/liste.txt; ((k++)); }; }
./schneiden --plan > $d/plan.txt
while read i cam lage a e x; do [[ -n "$nur" ]] && (( ! ${nur[(Ie)$cam]} && ! ${nur[(Ie)n$i]} )) && continue; [[ " $OHNE " == *" $cam "* ]] && continue; schwarz $alt $a
  L=(); w=(--from $(z $a) --to $(z $e)); [[ $lage != - ]] && { L=(LAGE=$lage SINGT=$(python3 -c "print($t0+$a/25-($x))")); w=(--cam $cam --from $x --to $(python3 -c "print($x+($e-$a+.5)/25)")); } # LAGE rechnet in Zeit seit Beginn der Einstellung
  if [[ " $VERSCHLUSS " == *" $cam "* ]]; then # Bewegungsunschärfe: vier Aufnahmen innerhalb von 1/50 s, gemittelt
    for q in 0 1 2 3; do v=($w); v[(($v[(i)--from]+1))]=$(python3 -c "print($w[(($w[(i)--from]+1))]+$q*.0055)"); v[(($v[(i)--to]+1))]=$(python3 -c "print($w[(($w[(i)--to]+1))]+$q*.0055)"); env $L ./host2 --lin $v --size $sz --spp $((sp/2)) --out $d/$k.v$q.mkv </dev/null 2>$d/$k.log || { echo "Fehler bei Einstellung $cam"; exit 1; }; done
    ffmpeg -v error -y -i $d/$k.v0.mkv -i $d/$k.v1.mkv -i $d/$k.v2.mkv -i $d/$k.v3.mkv -filter_complex "mix=inputs=4:weights=1 1 1 1" -pix_fmt gray16le -c:v ffv1 $d/$k.roh.mkv </dev/null; rm $d/$k.v?.mkv
  else
  env $L ./host2 --lin $w --size $sz --spp $sp --out $d/$k.roh.mkv </dev/null 2>$d/$k.log || { echo "Fehler bei Einstellung $cam, siehe $d/$k.log"; exit 1; }
  fi
  ffmpeg -v error -y -i $d/$k.roh.mkv -frames:v $((e-a)) -pix_fmt gray16le -c:v ffv1 $d/$k.mkv </dev/null; rm $d/$k.roh.mkv; echo "file '$k.mkv'" >> $d/liste.txt; ((k++)); alt=$e
done < $d/plan.txt; schwarz $alt $N
ffmpeg -v error -y -f concat -i $d/liste.txt -vf "setpts=N/25/TB" -r 25 -c:v ffv1 -pix_fmt gray16le out/_${n}_fertig.mkv </dev/null && mv out/_${n}_fertig.mkv out/_$n.mkv && rm -r $d
ffprobe -v error -count_frames -show_entries stream=nb_read_frames,width,height,pix_fmt -of compact out/_$n.mkv
