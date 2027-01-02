# Turns the PC mod's awards and challenges (Goals.cs) into C.   python3 awards.py <folder with the .cs files>
import re,sys,os
s=open(sys.argv[1]+'/Goals.cs',encoding='utf8').read(); OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')
steps=[100,200,400,600,800,1000,1500,2000,3000,5000]
body=s[s.index('            A("first"'):s.index('return l;')]
const={'Progress.TopForce':'1400','Progress.PerkIds.Length':'PERKS','l.Count':'0'}
def val(e):
    m=re.match(r'S\("(\w+)"\)$',e.strip())
    if m: return 'V_STAT','"%s"'%m[1]
    for k,v in (('BossKinds(false)','V_KINDS'),('BossKinds(true)','V_HARDS'),('PerkLevels','V_PERKLEVELS'),('Progress.Level','V_LEVEL'),('PerksAt(1)','V_PERKSAT1'),('PerksAt(Progress.MaxPerk)','V_PERKSAT5'),('a.Got','V_GOT'),('Pets.Bought','V_PETS'),('Skins.Bought','V_SKINS')):
        if k in e: return v,'0'
    raise SystemExit(e)
out=[];cur=None;curid=0;before=None;step=0;group=0;uid=0
for line in body.split('\n'):
    line=line.strip()
    if m:=re.match(r'group = Groups\[(\d)\]',line): group=int(m[1])
    elif m:=re.match(r'(?:var )?v = (.*);$',line): uid+=1;cur=m[1];curid=uid
    elif line.startswith('Func<int> got'): uid+=1;gotid=uid
    elif m:=re.match(r'A\("(\w+)", ([\w., ]+?), (v|got|S\("\w+"\)|\(\) => .*?), ("[^"]*"), ("[^"]*")(?:, (\d+))?\);',line):
        i,g,v,n,h,c=m.groups()
        if v=='v': e,k=cur,curid
        elif v=='got': e,k='a.Got',gotid
        else: uid+=1;e,k=v,uid
        step=min(step+1,9) if k==before else 0
        before=k; t,st=val(e)
        out.append('    { "%s", %d, %s, %d, %s, %s, %s, %s },'%(i,group,const.get(g,g),int(c) if c else steps[step],t,st,n,h))
    elif line.startswith('A('): raise SystemExit(line)
open(OUT+'/awards.inc','w').write('\n'.join(out)+'\n')
ch=['    { %s, "%s", "%s", { %s }, %d },'%(m[1],m[2],m[3],m[4],len(m[4].split(','))) for m in re.finditer(r'C\((\d+), "(\w+)", "([^"]*)", ([\d, ]+)\)',s)]
open(OUT+'/challenges.inc','w').write('\n'.join(ch)+'\n'); print(len(out),'awards',len(ch),'challenges')
