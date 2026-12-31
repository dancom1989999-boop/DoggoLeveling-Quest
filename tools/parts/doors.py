# Makes the doors between DoggoLeveling and the mods that belong to it (Doggo Bosses, Doggo Games, Doggo Dungeon).
#   python3 doors.py <folder "mods"> <part> Class Class ..     writes DoggoLeveling/Door<part>.cs and Doggo<part>/Here.cs
# A door has the name of the class that moved out, and what the others use of it. Without the mod behind it, it says "nothing is here". Names and numbers that never change are copied.
import re,glob,os,sys,collections
M,PART=sys.argv[1:3]; CL=sys.argv[3:]; CORE=M+'/DoggoLeveling/'; MINE=M+'/Doggo'+PART+'/'
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from special import KEEP,COPY,NOT_HERE,SKIP
rd=lambda f:open(f,encoding='utf-8').read(); strip=lambda s:re.sub(r'(?<![:"\w])//[^\n]*','',s)
src={os.path.basename(f):strip(rd(f)) for f in glob.glob(MINE+'*.cs') if os.path.basename(f) not in('Here.cs',)}
out={f:strip(rd(f)) for f in glob.glob(M+'/*/*.cs') if not f.startswith(MINE) and '/DoggoExtras/' not in f and os.path.basename(os.path.dirname(f)) in('DoggoLeveling','DoggoGames','DoggoDungeon','DoggoBosses','DoggoMaps') and not os.path.basename(f).startswith('Door') and os.path.basename(f)!='Here.cs'}
def body(c): return '\n'.join(s for s in src.values() if re.search(r'^    internal static (?:partial )?class %s\b'%c,s,re.M))
def balance(s,i,a,b):
    d=0; q=False
    while i<len(s):
        ch=s[i]
        if ch=='"' and s[i-1]!='\\': q=not q
        elif not q:
            if ch==a: d+=1
            elif ch==b:
                d-=1
                if d==0: return i
        i+=1
def cut(s):                                                     # split at commas outside brackets
    r=[];d=0;q=False;w=''
    for i,ch in enumerate(s):
        if ch=='"' and s[i-1]!='\\': q=not q
        if not q:
            if ch in '([{': d+=1
            if ch in ')]}': d-=1
            if ch==',' and d==0: r.append(w); w=''; continue
        w+=ch
    return r+[w]
def plain(c,t):                                                 # numbers instead of the names of the class that moved out
    K={}
    for m in re.finditer(r'^        (?:(?:internal|public|private) )?const (\w+) ([^;]*);',body(c),re.M):
        for p in cut(m[2]):
            if '=' in p: k,v=p.split('=',1); K[k.strip()]=v.strip()
    bits=re.split(r'("(?:\\.|[^"\\])*")',t)
    for i in range(0,len(bits),2):
        bits[i]=re.sub(r'(?<![\w.])([A-Z]\w*)(?![\w.(])',lambda m:plain(c,K[m[1]]) if m[1] in K and K[m[1]]!=m[1] else m[1],bits[i])
    return ''.join(bits)
def find(c,n):
    s=body(c); R=[]
    for m in re.finditer(r'^        (?:\[[^\]\n]*\]\s*)?(?:internal|public) ((?:static|const) [^\n]*)',s,re.M):
        l=m[1]; at=m.start(1)
        if re.match(r'const ',l):
            e=s.index(';',at); t=s[at:e]; ty=re.match(r'const (\w+) ',t); 
            for p in cut(t[ty.end():]):
                k,v=p.split('=',1)
                if k.strip()==n: R.append(('const',ty[1],v.strip()))
            continue
        if re.match(r'static (?:readonly )?(?:partial )?(class|struct|event)',l): continue
        g=re.match(r'static (readonly )?((?:[\w.]+|\([^)]*\))(?:<[^=;({]*?>)?(?:\[,?\])*\??) (\w+)\s*(\(|=>|\{|=(?!=)|,|;|$)',l)
        if not g: continue
        ty,name,k=g[2],g[3],g[4]
        if k=='(':
            if name!=n: continue
            o=s.index('(',at+l.index(name)); e=balance(s,o,'(',')'); R.append(('method',ty,s[o+1:e]))
        elif k in('=>','{','') :
            if name!=n: continue
            x=s[at:at+4000]; w=False
            if k!='=>':
                o=s.index('{',at); e=balance(s,o,'{','}'); w=bool(re.search(r'(?<!private )\bset\b',s[o:e]))
            R.append(('prop',ty,w))
        else:
            e=at; d=0;q=False
            while True:
                ch=s[e]
                if ch=='"' and s[e-1]!='\\': q=not q
                if not q:
                    if ch in '([{': d+=1
                    elif ch in ')]}': d-=1
                    elif ch==';' and d==0: break
                e+=1
            t=s[at+l.index(name):e]
            for p in cut(t):
                a=p.split('=',1)
                if a[0].strip()==n: R.append(('readonly' if g[1] else 'field',ty,a[1].strip() if len(a)>1 else ''))
    return R
def whole(c,n):                                                # the text of a member as it stands, also private ones and types
    s=body(c)
    for m in re.finditer(r'^        (?:\[[^\]\n]*\]\s*)?(internal|private|public) [^\n]*',s,re.M):
        l=m[0]; h=re.split(r'\{|=>|=(?!=)|;|\(',l)[0]
        if not re.search(r'\b%s\s*$'%n,h.rstrip()): continue
        i=m.start(); e=i; d=0; q=False; seen=False
        while True:
            ch=s[e]
            if ch=='"' and s[e-1]!='\\': q=not q
            if not q:
                if ch=='{': d+=1; seen=True
                elif ch=='}':
                    d-=1
                    if d==0 and not re.match(r'\s*;',s[e+1:e+40]) and '= ' not in s[i:s.index('{',i)].replace('=>',''): e+=1; break
                elif ch==';' and d==0: e+=1; break
            e+=1
        return s[i:e].replace('private ','internal ',1)
    raise SystemExit(f'{c}.{n} not found to copy')
core=[]; api=[]; here=[]; todo=[]
for c in CL:
    used=collections.defaultdict(set)
    for f,s in out.items():
        for m in re.finditer(r'(?<![\w.])(?:DoggoLeveling\.)?%s\.(\w+)(\s*=(?![=>])|\+\+|\s*[-+]=)?'%c,s): used[m[1]].add(bool(m[2]))
    A=[];S=[];H=[]
    cp=COPY.get(c,'').split()
    for n in cp: S.append(plain(c,whole(c,n)) if n not in('Init',) else whole(c,n))
    for n in sorted(used):
        if (c,n) in SKIP or n in cp: continue
        if (c,n) in KEEP: S.append('        '+KEEP[(c,n)]); continue
        d=find(c,n)
        if not d: todo.append(f'{c}.{n}'); continue
        for kind,ty,x in d:
            no=NOT_HERE.get((c,n))
            if ty.startswith('ConfigEntry'): S.append(f'        internal static {ty} {n};')
            elif kind=='const': S.append(f'        internal const {ty} {n} = {plain(c,x)};')
            elif kind=='readonly': S.append(f'        internal static readonly {ty} {n} = {plain(c,x)};')
            elif kind in('prop','field'):
                w=(x is True or kind=='field') and True in used[n]
                z=no or ('""' if ty=='string' else 'default')
                if w: A.append(f'        internal virtual {ty} {n} {{ get => {z}; set {{ }} }}'); S.append(f'        internal static {ty} {n} {{ get => M.{n}; set => M.{n} = value; }}'); H.append(f'        internal override {ty} {n} {{ get => {c}.{n}; set => {c}.{n} = value; }}')
                else: A.append(f'        internal virtual {ty} {n} => {z};'); S.append(f'        internal static {ty} {n} => M.{n};'); H.append(f'        internal override {ty} {n} => {c}.{n};')
            else:
                ps=[p.strip() for p in cut(x)] if x.strip() else []; ar=[]
                for p in ps:
                    v=p.split('=')[0].split(); ar.append(('out ' if v[0]=='out' else 'ref ' if v[0]=='ref' else '')+v[-1])
                outs=''.join(f'{v[4:]} = default; ' for v in ar if v.startswith('out ')); bare=', '.join(re.sub(r'\s*=.*','',re.sub(r'^params ','',p)) for p in ps); call=', '.join(ar)
                if ty=='void': A.append(f'        internal virtual void {n}({bare}) {{ {outs}{(no or "")} }}')
                else: A.append(f'        internal virtual {ty} {n}({bare}) {{ {outs}return {no or (chr(34)*2 if ty=="string" else "default")}; }}')
                S.append(f'        internal static {ty} {n}({", ".join(ps)}) => M.{n}({call});'); H.append(f'        internal override {ty} {n}({bare}) => {c}.{n}({call});')
    api.append(f'    internal class {c}Api\n    {{\n'+'\n'.join(A)+'\n    }'); core.append(f'    internal static class {c}\n    {{\n        internal static {c}Api M = new {c}Api();\n'+'\n'.join(S)+'\n    }'); here.append(f'    internal sealed class {c}Here : {c}Api\n    {{\n'+'\n'.join(H)+'\n    }')
U='using System;\nusing System.Text;\nusing System.Collections.Generic;\nusing AoQShared;\nusing BepInEx.Configuration;\nusing HarmonyLib;\nusing Photon.Pun;\nusing UnityEngine;\nusing PunPlayer = Photon.Realtime.Player;\nusing Object = UnityEngine.Object;\n\nnamespace DoggoLeveling\n{\n'
open(CORE+'Door'+PART+'.cs','w',encoding='utf-8').write(f'// The door to Doggo {PART}. Made by quest/tools/parts/doors.py: do not change it here. What is behind it is in the mod Doggo{PART}; without that mod it says that nothing is here.\n'+U+'\n\n'.join(a+'\n'+b for a,b in zip(core,api))+'\n}\n')
open(MINE+'Here.cs','w',encoding='utf-8').write(f'// What Doggo {PART} hands over to DoggoLeveling. Made by quest/tools/parts/doors.py: do not change it here.\n'+U+f'    internal static class Hand\n    {{\n        internal static void Over(bool here)\n        {{\n'+''.join(f'            DoorsOf.Put("{c}", here ? new {c}Here() : null);\n' for c in CL)+'        }\n    }\n\n'+'\n\n'.join(here)+'\n}\n')
print(PART,'members',sum(a.count('virtual') for a in api),'NOT FOUND',todo)
