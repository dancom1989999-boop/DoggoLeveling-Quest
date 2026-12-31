# Turns the PC mod's handle patterns (Skins.cs, Art.cs) into C, so both show the same.   python3 skins.py <folder with the .cs files>
import sys,re,os
D=sys.argv[1]; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')
A=open(D+'/Skins.cs',encoding='utf8').read(); B=open(D+'/Art.cs',encoding='utf8').read()
first=A[A.index('first =\n'):]; first=first[first.index('{')+1:first.index('\n        };')]
more=B[B.index('More =\n'):]; more=more[more.index('{')+1:more.index('\n        };')]
def split(s):                                                   # calls at the top level
    s=re.sub(r'//.*','',s); out=[];dep=0;cur=''
    for c in s:
        if c in '({': dep+=1
        if c in ')}': dep-=1
        if c==',' and dep==0: out.append(cur.strip()); cur=''
        else: cur+=c
    return [x for x in out+[cur.strip()] if x]
def args(call):
    n=call[:call.index('(')]; s=call[call.index('(')+1:-1]; out=[];dep=0;cur='';q=False
    for c in s:
        if c=='"': q=not q
        if not q:
            if c in '({': dep+=1
            if c in ')}': dep-=1
        if c==',' and dep==0 and not q: out.append(cur.strip()); cur=''
        else: cur+=c
    return n,out+[cur.strip()]
def c(e):
    e=re.sub(r'new Color\(',r'C3(',e); e=e.replace('Color.white','C3(1f, 1f, 1f)').replace('Color.HSVToRGB','Hsv').replace('Color.Lerp','Lerp').replace('Mathf.PI','3.14159265f')
    e=re.sub(r'Mathf\.(\w+)',lambda m:'m'+m[1],e); e=re.sub(r'(?<![\w.])(\d+)f\b',r'\1.f',e); return e
fns=[];rows=[]
def add(i,name,grip,index=0,named=0,ach=-1,main='0',body=None,painted=0):
    k=len(rows); f='0'
    if body:
        f='paint_%d'%k; b=c(body.strip()); fns.append('static Col %s(float x, float y) %s\n'%(f,b if b[0]=='{' else '{ return %s; }'%b))
    rows.append('    { "%s", %s, %d, %d, %d, %d, %s, %s, %d },'%(i,name,grip,index,named,ach,main,f,painted))
def lam(a): return a[a.index('=>')+2:]
def hexmain(m):
    if m.startswith('Rgb('): return m[4:-1]
    v=[float(x.strip().rstrip('f')) for x in m[m.index('(')+1:-1].split(',')]; return '0x%02X%02X%02X'%tuple(int(x*255+.5) for x in v)
for s in split(first):
    n,a=args(s)
    if n=='G': add(a[0][1:-1],a[1],1,int(a[2]),0,int(a[3]))
    elif n=='H': add(a[0][1:-1],a[1],0,int(a[2]),0,int(a[3]))
    elif n=='C': j=s.index(a[2])+len(a[2]); add(a[0][1:-1],a[1],0,main=hexmain(a[2]),body=lam(s[j:-1]) if '=>' in s else 'Carbon(x, y)')
    elif n=='P': add(a[0][1:-1],a[1],1,body=lam(s[:-1]) if '=>' in s else 'Carbon(x, y)')
    elif n=='W': add(a[0][1:-1],a[1],1,body='Wrap2(x, y, %s, %s)'%(a[2],a[3]))
    elif n=='N': add('named_'+a[0],a[1],0,named=int(a[0]))
    else: raise SystemExit(s)
painted_=0
for s in split(more):
    if s.startswith('Reward('): s=s[7:-1]                 # the game's side of it is skin_reward() in skins.c
    n,a=args(s)
    if n=='H': add(a[0][1:-1],a[1],0,main=a[2],body=lam(s[:-1]))
    elif n=='G': add(a[0][1:-1],a[1],1,body=lam(s[:-1]))
    elif n=='Painted': painted_+=1; add(a[0][1:-1],a[1],0,main=a[2],painted=painted_)
    else: raise SystemExit(s)
def grab(src,start,end): t=src[src.index(start):]; return t[:t.index(end)] if end else t
h=grab(A,'internal static float Wave(','private const int Pixels'); h2=grab(B,'private static Color Blend(','\n    }\n}')
t=h+h2
t=re.sub(r'\s*/// .*','',t); t=re.sub(r'//.*','',t); t=re.sub(r'\b(private|internal) static ','static ',t); t=re.sub(r'\bColor\b(?=\s+\w+\()','Col',t); t=re.sub(r'\bColor (\w)',r'Col \1',t)
t=re.sub(r'static Col Rgb\(int c\) =>.*','',t)
t=re.sub(r'^(\s*static [^\n]*?\)) =>\s*([^;]*);',r'\1 { return \2; }',t,flags=re.M|re.S) if False else t
out=[]
for m in re.finditer(r'static (\w+) (\w+)\(([^)]*)\)\s*(=>\s*(.*?);[ \t]*\n|\{)',t,re.S):
    head='static %s %s(%s)'%(m[1].replace('Vector3','P3').replace('Vector2','P2'),m[2],m[3])
    if m[4][0]=='=': out.append(head+' { return %s; }'%c(m[5]))
    else:
        i=m.end();dep=1
        while dep: dep+={'{':1,'}':-1}.get(t[i],0); i+=1
        b=c(t[m.end()-1:i]); b=re.sub(r'\bconst float','const float',b).replace('new Vector3(','P3(').replace('var p','P p')
        out.append(head+' '+b)
t='\n'.join(out)
t=re.sub(r'new Vector2\(',r'(P2){ ',t)
# the few places where C needs other words
t=t.replace('static P2 Spot(float x, float y, float n) { return (P2){ Rep(x * n + mRepeat(mFloor(y * n), 2.f) * 0.5f) - 0.5f, Rep(y * n) - 0.5f); }','static P2 Spot(float x, float y, float n) { return (P2){ Rep(x * n + mRepeat(mFloor(y * n), 2.f) * 0.5f) - 0.5f, Rep(y * n) - 0.5f }; }')
t=t.replace('return P3(one, two, number);','return (P3){ one, two, number };').replace('Points(x, y, n); return p.y - p.x','Points(x, y, n); return p.y - p.x').replace('Spot(x, y, n).magnitude','Len(Spot(x, y, n))').replace('p.magnitude','Len(p)').replace('Spot(x, y, n) * 3.2f','Times(Spot(x, y, n), 3.2f)').replace('Rgb(dark) * 0.5f','Dim(Rgb(dark))')
t=t.replace('row % 2.f','mRepeat(row, 2.f)')
t=re.sub(r'(static float Crack[^\n]*?)P p',r'\1P3 p',t); t=re.sub(r'\bP p\b','P2 p',t)
fix=[f.replace('Rgb(dark) * 0.5f','Dim(Rgb(dark))') for f in fns]
order=['Turn','Wave','Edge','Dot','Hash','Rep','Abs','Min','Blend','Mix','Over','Hue','Cloud','Carbon']
protos='\n'.join(re.match(r'static [^{]*\)',l)[0]+';' for l in t.split('\n') if l.startswith('static '))
open(OUT+'/skins.inc','w').write('// Made by tools/skins.py from the PC mod\n'+protos+'\n'+t+'\n'+''.join(fix)+'const Skin skins[] = {\n'+'\n'.join(rows)+'\n};\n')
print(len(rows),'handles and grips')
