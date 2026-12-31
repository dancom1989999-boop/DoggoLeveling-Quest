# Ember Caverns, the third map of the Crystal Caverns: as big as the old one, on the same two floors, but with no forest of crystal pillars: thick columns of rock, a ring of
# stone hanging in the middle of each hall, bridges, ledges along the walls, hanging rocks, and amber and rose crystals.
#   python3 caves3.py <cave.pkl> <folder of Columns1.npy, Columns2.npy> <work folder> <out file> ...
# With STAR=1 it makes Starfall Caverns, the fourth map: stone mushrooms with flat tops to land on, at many heights, spiral ledges around them, fans of silver and teal crystal, and a
# ceiling of small golden crystals like stars.
# Titans keep to the ways of the game, so every column stands where one of its pillars stood.
import os,sys,re; STAR=os.environ.get('STAR')=='1'; WHICH=4 if STAR else 3; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE); OUTS=sys.argv[4:]; sys.argv=sys.argv[:4]
import caves; from caves import *
HALLS=[];TUN=[];WAYS=[];PONDS=[];caves.HALLS=HALLS
SRC=open(HERE+'/cavemesh.py').read().split('\n')
def part(a,b): i=[k for k,l in enumerate(SRC) if l.startswith(a)][0]; j=[k for k,l in enumerate(SRC) if k>i and l.startswith(b)][0]; return '\n'.join(SRC[i:j])
G=np.full(N,30.,np.float32); np.save(OUT+'/G.npy',G); exec(part('from scipy import ndimage','# ---- air that')); rg=np.random.default_rng(44 if STAR else 33); G=np.full(N,30.,np.float32)
g3=np.stack(np.meshgrid(*[LO[i]+np.arange(N[i])*STEP for i in range(3)],indexing='ij'),-1); INS=np.concatenate([inside(g3[i].reshape(-1,3)).reshape(N[1],N[2])[None] for i in range(N[0])])
# ---- rock inside the halls ----
COL=np.concatenate([np.load(os.path.join(COLS,f))[:,:2] for f in('Columns1.npy','Columns2.npy')]); COL=COL[inside(np.c_[COL[:,0],np.full(len(COL),20.),COL[:,1]])>16]; used=[]
for i in rg.permutation(len(COL)):
    if all(np.hypot(*(COL[i]-COL[j]))>(47 if STAR else 39) for j in used): used.append(i)
BIG=[(*COL[i],rg.uniform(4.2,7.8),rg.uniform(.3,.62)) for i in used]      # x, z, how thick, where it is thinnest
RINGS=[(cx,46.+6*h,cz,58.-6*h,5.2) for h,(cx,cz) in enumerate(MID)]
BR=[]; XZ=np.array([b[:2] for b in BIG])
for cx,y,cz,R,r in RINGS:                                  # the ring hangs on the nearest columns
    a0=np.arctan2(XZ[:,1]-cz,XZ[:,0]-cx); d=np.hypot(XZ[:,0]-cx,XZ[:,1]-cz)
    for q in range(7):
        w=q*2*math.pi/7; k=[i for i in range(len(BIG)) if abs((a0[i]-w+math.pi)%(2*math.pi)-math.pi)<.45 and d[i]>R+6]
        if k: i=min(k,key=lambda i:d[i]); BR.append((V(cx+math.cos(a0[i])*R,y,cz+math.sin(a0[i])*R),V(XZ[i][0],y+rg.uniform(-9,16),XZ[i][1]),3.6,2.3,rg.uniform(1,5)))
for i in range(len(BIG)):                                  # bridges from column to column
    d=np.hypot(*(XZ-XZ[i]).T); 
    for j in np.argsort(d)[1:5]:
        if j>i and d[j]<78 and rg.random()<.42 and (XZ[i][1]<250)==(XZ[j][1]<250): y=rg.uniform(18,88); BR.append((V(XZ[i][0],y,XZ[i][1]),V(XZ[j][0],y+rg.uniform(-12,12),XZ[j][1]),rg.uniform(3.,4.6),rg.uniform(1.8,2.6),rg.uniform(1,7)))
LEDGE=[(h,y,rg.uniform(0,6.28),rg.uniform(.35,.8),rg.uniform(11,19)) for h in(0,1) for y in(15,31,48,66,84) for _ in range(2)]
HANG=[]
while len(HANG)<46:
    h=int(rg.integers(2)); w,d=rg.uniform(0,6.28),rg.uniform(12,205); p=(MID[h][0]+math.cos(w)*d,MID[h][1]+math.sin(w)*d)
    if min(np.hypot(XZ[:,0]-p[0],XZ[:,1]-p[1]))>15 and all(math.hypot(p[0]-q[0],p[1]-q[1])>22 for q in HANG): HANG.append((*p,rg.uniform(3.5,8),rg.uniform(16,52)))
def seg(P,a,b,lift): e=b-a; u=np.clip(((P-a)@e)/(e@e),0,1); c=a+u[:,None]*e; c[:,1]+=4*u*(1-u)*lift; return P-c,u
S=np.full(N,40.,np.float32)
MUSH=[]
if STAR:                                                   # nothing reaches the ceiling here but a few: the rest are mushrooms of stone
    KEEP=[b for i,b in enumerate(BIG) if i%6==0]; MUSH=[(x,z,r*.62+1.2,(14.,24.,36.,50.,66.,82.)[int(rg.integers(6))]+rg.uniform(-3,3),rg.uniform(11,19)) for i,(x,z,r,m) in enumerate(BIG) if i%6]; BIG=[(x,z,r*1.35,m) for x,z,r,m in KEEP]; RINGS=[]; LEDGE=[l for l in LEDGE if rg.random()<.6]; HANG=HANG[:22]
    BR=[]; XM=np.array([q[:2] for q in MUSH])
    for i,(x,z,r,h,w) in enumerate(MUSH):                  # thin bridges between tops that are nearly as high
        d=np.hypot(*(XM-XM[i]).T)
        for j in np.argsort(d)[1:6]:
            if j>i and d[j]<72 and abs(MUSH[j][3]-h)<20 and rg.random()<.55 and (z<250)==(XM[j][1]<250): BR.append((V(x,h-1.6,z),V(XM[j][0],MUSH[j][3]-1.6,XM[j][1]),2.6,1.5,rg.uniform(1,4)))
def carve(lo,hi,f):
    i=np.maximum(0,np.floor((V(*lo)-LO)/STEP).astype(int)); j=np.minimum(N,np.ceil((V(*hi)-LO)/STEP).astype(int)+1); s=tuple(slice(a,b) for a,b in zip(i,j)); P=g3[s].reshape(-1,3)
    if len(P): S[s]=np.minimum(S[s],f(P).reshape(S[s].shape))
for x,z,r,m in BIG:
    def f(P,x=x,z=z,r=r,m=m): h=P[:,1]/112; w=r*(1+1.9*np.maximum(0,(m-h)/m)**3.2+2.4*np.maximum(0,(h-m)/(1-m))**3.); return np.hypot(P[:,0]-x,P[:,2]-z)-w+noise(P*V(1,.6,1),13.,211,2)*r*.42+noise(P,5.,212)*.7
    carve((x-34,-9,z-34),(x+34,122,z+34),f)
for x,z,r,h,w in MUSH:                                     # a stem, a round belly under the top, and a flat top; a ledge winds up around the stem
    def f(P):
        rr=np.hypot(P[:,0]-x,P[:,2]-z)+noise(P,9.,214,2)*.9; y=P[:,1]; u=np.clip(y/h,0,1.2); stem=rr-r*(1+1.7*np.maximum(0,.22-u)/.22+.5*np.maximum(0,u-.6)); belly=w*np.clip((y-(h-w*.62))/(w*.62),0,1)**.42; cap=np.maximum(rr-belly,y-h-noise(P*V(1,0,1),7.,215)*.35)
        a=np.arctan2(P[:,2]-z,P[:,0]-x); t=(y-4)/9.5*2*math.pi-a; t=(t+math.pi)%(2*math.pi)-math.pi; wind=np.maximum(np.maximum(abs(t)*9.5/(2*math.pi)-1.3,rr-r-4.2),np.maximum(3-y,y-(h-w*.6)))
        return np.minimum(np.minimum(stem,cap),wind) if h>30 else np.minimum(stem,cap)
    carve((x-w-9,-9,z-w-9),(x+w+9,h+6,z+w+9),lambda P: np.maximum(f(P),P[:,1]-h-1.2))
for a,b,w,t,lift in BR:
    def f(P,a=a,b=b,w=w,t=t,lift=lift): d,u=seg(P,a,b,lift); big=1+1.0*abs(2*u-1)**3; return (np.sqrt((np.hypot(d[:,0],d[:,2])/(w*big))**2+(d[:,1]/(t*big))**2)-1)*t*big+noise(P,7.,221,2)*.8
    carve(np.minimum(a,b)-14,np.maximum(a,b)+14,f)
for cx,y,cz,R,r in RINGS: carve((cx-R-14,y-12,cz-R-14),(cx+R+14,y+12,cz+R+14),lambda P: np.hypot((np.hypot(P[:,0]-cx,P[:,2]-cz)-R)*.62,P[:,1]-y)-r*.72+noise(P,11.,231,2)*1.5)
for h,y,a,half,deep in LEDGE:
    cx,cz=MID[h]
    def f(P): w=np.arctan2(P[:,2]-cz,P[:,0]-cx); da=abs((w-a+math.pi)%(2*math.pi)-math.pi); e=inside(P); return np.maximum(np.maximum(e-deep*np.clip((half-da)*3,0,1),abs(P[:,1]-y)-2.4-np.clip(8-e,0,8)*.35),(da-half)*150)+noise(P,9.,241,2)*1.3
    carve((cx-290,y-9,cz-290),(cx+290,y+9,cz+290),f)
for x,z,r,l in HANG: carve((x-16,113-l-6,z-16),(x+16,122,z+16),lambda P: np.hypot(P[:,0]-x,P[:,2]-z)-r*np.clip((P[:,1]-(113-l))/l,0,1.2)**.75+noise(P*V(1,.5,1),6.,251,2)*1.1)
door=(abs(g3[...,0])<48)&(g3[...,2]>176)&(g3[...,2]<380)&(g3[...,1]<62)|(g3[...,2]>815)&(abs(g3[...,0]-15)<78)&(g3[...,1]<75)|(g3[...,2]<-238)&(abs(g3[...,0])<60)&(g3[...,1]<60); S[door]=40.      # the doors, the start and the way between the halls stay free
lab,k=nd.label((S<0)|(INS<0)); big=np.argmax(np.bincount(lab.ravel())[1:])+1; S[(lab>0)&(lab!=big)&(S<0)]=1.; log('rock: columns',len(BIG),'bridges',len(BR),'hanging',len(HANG),'loose pieces gone',k-1)
FREE=np.maximum(-INS,-S).astype(np.float32)
v,t,_,_=marching_cubes(S,0.); v=v*STEP+LO; n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); c=v[t].mean(1); n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]
if (at(S,c+n)-at(S,c-n)).mean()<0: t=t[:,::-1]
import fast_simplification; v,t=fast_simplification.simplify(v.astype(np.float32),t.astype(np.int32),target_count=108000,agg=5); v=v.astype(float); t=np.asarray(t,int)
m=inside(v[t].reshape(-1,3)).reshape(-1,3).max(1)>-7; t=t[m&(v[t][:,:,1].max(1)>-1.5)&(v[t][:,:,1].min(1)<114)]; v,t,_=trisel(v,t); SOLID=(v,t); log('rock inside',len(v),'corners',len(t),'sides')
# ---- the walls and floors ----
exec(part('def refine','near=lambda')); near=lambda p: np.full(len(p),1e9); exec(part('ceil=lambda','gate=')); exec(part('gate=','FLOOR=').replace(',34.,61,2',',46.,361,2').replace(',13.,71,2',',17.,371,2').replace('*5.2+','*8.5+').replace('*2.2; v=v','*3.4; v=v').replace('9.5,7.5','13.,9.5').replace('13.,np.where','17.,np.where')); FLOOR=ground(); rest=[(WV[WT[k]],m) for k,m in((31,'brick'),(32,'floor'),(33,'brick'),(34,'planks'))]
# ---- crystals ----
exec(part('LIGHTS=[]','def pillar(').replace('CELL=160.','CELL=258.')); KEY=key; key=lambda p,c=258.: KEY(p,c)
PAL['silver']=np.array([(.78,.88,1.),(.90,.95,1.),(.66,.80,.98)]); PAL['gold']=np.array([(1.,.84,.46),(1.,.92,.62)]); tones=('silver','teal','green','silver','teal') if STAR else ('amber','amber','rose','amber','teal')
def tone(p): return tones[int((noise(np.array([p]),95.,383)[0]+1)*2.49)]
v,t=np.concatenate([SHELL[0],SOLID[0]]),np.concatenate([SHELL[1],SOLID[1]+len(SHELL[0])]); _,k=normals(v,t); ar=np.linalg.norm(k,axis=1); c=v[t].mean(1); fn=k/np.maximum(ar,1e-9)[:,None]; got=[]; free=lambda p: ~((abs(p[:,0])<44)&(p[:,2]>180)&(p[:,2]<375)|(p[:,2]>825)&(abs(p[:,0]-15)<70))
ok=np.where((c[:,1]>1.5)&free(c)&(ar>.5)&(at(FREE,c+fn*7)<-3))[0]
for i in rg.choice(ok,2200 if STAR else 3000,p=ar[ok]/ar[ok].sum()):
    p,nn=c[i],fn[i]
    if nn[1]>.85 and rg.random()<.5 or any(np.linalg.norm(p-q)<g for q,g in got[-500:]): continue
    size=rg.choice([3.4,5.5,9.,13.],p=[.35,.35,.22,.08]); got.append((p,17+size*1.6)); cluster(OLD[key(p)],p-nn*.4,nn+V(0,rg.uniform(0,.4),0) if nn[1]>-.5 else nn,size,int(rg.integers(4,8)),tone(p))
giant=0
if STAR:
    for x,z,r,h,w in MUSH:                                 # a fan of long crystals on the edge of many tops, and some under them
        if rg.random()<.55:
            a=rg.uniform(0,6.28); o=V(math.cos(a),0,math.sin(a)); sd=V(-o[2],0,o[0]); p=V(x,h-.8,z)+o*w*.78; col=pick(p,tone(p)); L=rg.uniform(7,15)
            for q in range(5): f=(q-2)/2; prism(OLD[key(p)],p+sd*f*2.2,V(0,1,0)+sd*f*.75+o*.22,L*(1-.32*abs(f)),L*.075,col,k=6,foot=1.,glow=1.12)
            LIGHTS.append((*(p+V(0,L*.5,0)),*col,1.0,30.)); giant+=5
        if rg.random()<.5: p=V(x,h-w*.45,z); LIGHTS.append((*p,.45,.95,.88,.8,24.)); cluster(OLD[key(p)],p+V(r+2.,0,0),V(.5,-1,.2),rg.uniform(4,7),5,'teal')
    up_=[]                                                 # the stars: small golden crystals in the ceiling
    for q in range(1400):
        hh=int(rg.integers(2)); a,d=rg.uniform(0,6.28),235*math.sqrt(rg.random()); p=V(MID[hh][0]+math.cos(a)*d,111.6,MID[hh][1]+math.sin(a)*d)
        if inside(p[None])[0]<.8 or at(S,(p-V(0,3,0))[None])[0]<2: continue
        l=rg.choice([1.1,1.7,2.8],p=[.6,.3,.1]); prism(OLD[key(p)],p,V(rg.normal()*.3,-1,rg.normal()*.3),l+1.5,l*.2,pick(p,'gold'),k=4,foot=1.2,glow=1.35); up_.append(p)
    for p in up_[::14]: LIGHTS.append((p[0],106.,p[2],1.,.82,.45,.55,26.))
for x,z,r,m in BIG:                                        # beside many columns: crystals as thick as a tree
    if rg.random()<(.2 if STAR else .45): continue
    for q in range(int(rg.integers(1,4))):
        w=rg.uniform(0,6.28); o=V(math.cos(w),0,math.sin(w)); p=V(x,0,z)+o*r*rg.uniform(1.9,2.6); p[1]=-.5; L=rg.uniform(13,34); prism(OLD[key(p)],p,o*rg.uniform(.15,.7)+V(0,1,0),L,L*rg.uniform(.075,.11),pick(p,tone(p)),k=6,foot=2.,glow=1.08); giant+=1
    LIGHTS.append((x+r*2.4,7.,z,*pick(V(x,5,z),tone(V(x,5,z))),1.,34.))
for cx,y,cz,R,r in RINGS:                                  # a crown of light under each ring
    for q in range(26): w=q/26*6.283+rg.normal()*.06; o=V(math.cos(w),0,math.sin(w)); p=V(cx,y-1.5,cz)+o*R; L=rg.uniform(7,17); prism(OLD[key(p)],p,V(0,-1,0)+o*rg.normal()*.2,L,L*rg.uniform(.09,.13),pick(p,'amber' if q%3 else 'rose'),k=6,foot=1.,glow=1.12)
    for q in range(8): w=q/8*6.283; LIGHTS.append((cx+math.cos(w)*R,y-9,cz+math.sin(w)*R,1.,.62,.34,1.1,40.))
log('crystals: groups',len(got),'giants',giant,'lights',len(LIGHTS)); LI=np.array(LIGHTS)
exec(part('@njit(parallel=True)','PIECES=[]').replace('V(.50,.60,.77)','V(.50,.62,.70)' if STAR else 'V(.74,.58,.52)')); exec(part('PIECES=[]',"v,t=DEEP"))
lay=lambda v,t,kind,hard,mat='rock': (lambda n: (lambda C,f: put(WHICH,mat,hard,v[f[0]],f[1],C[f[0]],f[2],CELL,f[3]))(rock(v,n,kind),flat(v,t,14.,n)))(normals(v,t)[0])
lay(*SHELL,'hall',1); lay(*SOLID,'deep',1)
v,t=FLOOR; n=np.zeros_like(v); n[:,1]=1; C=rock(v,n,'floor')*.95; put(WHICH,'floor',0,v,t,C,v[:,[0,2]]/11.,264.,np.ones(len(v),int))
exec(part('for q,m in rest:','for D,w,h in').replace('put(0,m,1','put(WHICH,m,1').replace('V(.55,.55,.62)','V(.66,.58,.54)'))
for k,b in sorted(OLD.items(),key=str): v,t,c,uv=b.all(); PIECES.append(dict(which=WHICH,mat='gem',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
exec(part('def disc(','for x,z,a,b,y in PONDS')); exec(part("w=WV[WT[36]]","AIRY").replace('which=0','which=WHICH')); exec(part('def rays(','for h,(cx,cz)'))
for h,(cx,cz) in enumerate(MID):
    b=Tri(); rays(WHICH,cx,cz,2,111,16,(.80,.90,1.) if STAR else (1.,.74,.46),9,b)
    for i in range(3): w=i*2.1+h; rays(WHICH,cx+math.cos(w)*120,cz+math.sin(w)*120,2,111,8,(1.,.88,.60) if STAR else (1.,.70,.52),4,b)
    v,t,c,uv=b.all(); PIECES.append(dict(which=WHICH,mat='air',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
exec(part('def mist(','for x,z,a,b,y in PONDS: mist')); mist(WHICH,-2,262,22,7.4,(.55,.85,.80) if STAR else (.95,.62,.45))
FILL=[]; pickle.dump(dict(pieces=PIECES,lights=LI,fill=FILL),open(OUT+'/caves.pkl','wb')); np.save(OUT+'/FREE.npy',FREE); log('pieces',len(PIECES),'sides',sum(len(p['t']) for p in PIECES))
P_=open(HERE+'/cavepack.py').read().split('\n'); sys.argv+=OUTS; exec('\n'.join(P_[P_.index('import struct,zlib'):]))
