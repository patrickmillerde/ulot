# Nummern der Schnitt-Einträge mit einem bestimmten Clip (für ./schneiden --holen): python3 tools/nummern.py mk51801 hackney_abriss
import sys
W=sys.argv[1:]
import re
def eintraege(p,name):
    s=open(p,encoding='utf-8',errors='surrogateescape').read()
    i=s.index(name+'[]');s=s[i:s.index('};',i)+1]
    return [l for l in s.split('\n') if re.match(r'\s*(?:um\(|bogen\()?\{-?\.?\d',l)]
for t,p,n in (('','src/schnitt.h','PLAN_A'),('ende','src/schnitt.h','PLAN_E'),('roller','src/plan_mitte.h','PLAN_R'),('strophe2','src/plan_mitte.h','PLAN_Z'),('bruecke','src/plan_mitte.h','PLAN_K'),('final','src/plan_mitte.h','PLAN_F')):
    L=eintraege(p,n);w=[i for i,l in enumerate(L) if any(w in l for w in W)]
    print(t or '-',len(L),' '.join(map(str,w)))
