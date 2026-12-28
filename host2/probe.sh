#!/bin/zsh
# Je Einstellung ein Probebild, fertig entwickelt wie im Film: [TEIL=...] ./probe.sh name [spp]  ->  out/probe_name.png (drei je Reihe)
cd "${0:A:h}"; n=$1; sp=${2:-10}; W=480;H=270; read t0 N <<< "$(./schneiden --teil)"; d=out/_probe_$n; mkdir -p $d; ./schneiden --plan > $d/plan.txt
typeset -A st; while read i cam lage a e x; do m=$(( (a+e)/2 )); if [[ $lage == - ]]; then t=$(python3 -c "print($t0+$m/25+.0005)"); st[-]+=" --still $t $d/$m.g16"; else t=$(python3 -c "print($x+($m-$a)/25)"); st[$lage]+=" --still $t $d/$m.g16 $cam"; fi; done < $d/plan.txt
for l in ${(k)st}; do [[ $l == - ]] && L=() || L=(LAGE=$l); env $L ./host2 --lin ${=st[$l]} --size ${W}x$H --spp $sp </dev/null 2>$d/log_$l || { echo "Fehler $l"; tail -3 $d/log_$l; }; done
F=$(python3 - $d $N $W $H $t0 <<'P'
import sys,os,glob,subprocess
d,N,W,H,t0=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]),float(sys.argv[5])
b={int(os.path.basename(p)[:-4]):p for p in glob.glob(d+'/*.g16')};z=bytes(W*H*2)
p=subprocess.Popen(f"ffmpeg -v error -y -f rawvideo -pix_fmt gray16le -s {W}x{H} -r 25 -i - -c:v ffv1 {d}/host.mkv".split(),stdin=subprocess.PIPE)
for f in range(N):p.stdin.write(open(b[f],'rb').read() if f in b else z)
p.stdin.close();p.wait()
r=[l.split('|') for l in subprocess.run(['./schneiden','--alles'],capture_output=True,text=True).stdout.splitlines()]
D=.17132+160*60/172.59;fr=[]
for l in r:
    a,e=float(l[0]),float(l[1])
    if int(l[2])>0:
        k=[f for f in b if t0+f/25>=D+a*60/172.59-.3 and t0+f/25<D+e*60/172.59+.3];m=((D+(a+e)/2*60/172.59)-t0)*25;fr.append(min(k,key=lambda f:abs(f-m)))
    else:fr.append(round(((D+(a+e)/2*60/172.59)-t0)*25))
print(','.join(map(str,sorted(set(fr)))))
P
)
FRAMES=$F ./schneiden $d/host.mkv out/probe_$n.png ${W}x$H; rm -r $d
