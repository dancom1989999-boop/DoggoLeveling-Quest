# Second step of deep.py: shapes, crystals, mushrooms, stations and light of the big Deep Caverns.   python3 deepmesh.py <the same four as deep.py>
# The crystals, the water and the halls of the old caves come as they are out of the caves.pkl of caves.py; only the rock is made anew, in one go with the new one.
import os,sys,ast; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
BASE=sys.argv[4]; sys.argv=sys.argv[:4]
import caves; from caves import *
from scipy import ndimage as nd
W=pickle.load(open(OUT+'/ways.pkl','rb')); WAY,DEAD,STATION,DEEPH,DPONDS,SHAFT2,SECRET=W['way'],W['dead'],W['station'],W['halls'],W['ponds'],W['shaft'],W['secret']
G=np.load(OUT+'/G.npy'); ADD=G.shape[1]-N[1]; LO_OLD=LO; LO=LO-V(0,ADD*STEP,0); N=np.array(G.shape); OLDG=np.load(BASE+'/G.npy'); OLD=pickle.load(open(BASE+'/caves.pkl','rb')); rg=np.random.default_rng(8)
at=lambda g,P,out=30.: nd.map_coordinates(g,((P-LO)/STEP).T,order=1,mode='constant',cval=out).astype(float)
PAL=dict(violet=[(.74,.42,1.),(.95,.45,.92),(.55,.42,1.)],ice=[(.45,.86,1.),(.62,.94,1.),(.36,.66,1.)],green=[(.30,1.,.62),(.40,.95,.85),(.62,1.,.45)],amber=[(1.,.66,.28),(1.,.50,.30),(1.,.80,.42)],blue=[(.42,.74,1.),(.50,.84,1.),(.40,.62,1.)],rose=[(1.,.60,.86),(.90,.55,1.)],teal=[(.32,.86,.98),(.40,1.,.86)])
PAL['mixed']=PAL['ice']+PAL['violet']+PAL['amber'][:1]; PAL={k:np.array(v) for k,v in PAL.items()}
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cavemesh.py')).read(); KEEP={'Gems','Box_','prism','lit','light','rock','flat','hit','cluster','pick'}
exec(compile(ast.Module([n for n in ast.parse(src).body if isinstance(n,(ast.FunctionDef,ast.ClassDef)) and n.name in KEEP],[]),'cavemesh.py','exec'))      # the same tools as for the old caves
DARK=.05                                                   # how much light is left at the very bottom. The same curve is in Cave.cs and cave.inc for the mist and for what moves
def dim(y): d=np.clip((-4-y)/586.,0,1); return DARK+(1-DARK)*(1-d)**2.2
# ---- air that nobody can reach is filled, rock that hangs free goes ----
INS=np.full(G.shape,-99.,np.float32); GX=np.zeros(G.shape,bool); ax_=[LO_OLD[i]+np.arange(G.shape[i]-(ADD if i==1 else 0))*STEP for i in range(3)]      # slice by slice, for the memory
for i in range(N[0]):
    q=np.stack(np.meshgrid(ax_[0][i:i+1],ax_[1],ax_[2],indexing='ij'),-1)[0]; INS[i,ADD:]=inside(q.reshape(-1,3)).reshape(q.shape[:2]); GX[i,ADD:]=(abs(q[...,0])<18)&(q[...,1]>9)&(q[...,1]<30)&(q[...,2]>200)&(q[...,2]<350)
cell=lambda p: tuple(((np.asarray(p,float)-LO)/STEP).round().astype(int))
air=(G<0)|(INS>0)|GX; lab,k=nd.label(air); main=lab[cell((0,60,0))]; lost=(lab!=main)&air; G[lost]=np.maximum(G[lost],1.); log('pockets of air closed',k-1,int(lost.sum()))
lab,k=nd.label(~air|lost); big=np.argmax(np.bincount(lab.ravel())[1:])+1; loose=(lab>0)&(lab!=big); G[loose&(G>=0)]=-1.; log('loose rocks gone',k-1)
FREE=np.minimum(G,-INS); FREE[GX]=np.minimum(FREE[GX],-8); np.save(OUT+'/FREE.npy',FREE.astype(np.float32))
lab,k=nd.label((G<-3.)|(INS>4.5)|GX); main=lab[cell((0,60,0))]; probe=lambda p: main in np.unique(lab[tuple(slice(max(int(a),0),int(a)+3) for a in (V(*p)-LO)/STEP-1)]); narrow=0
for h in DEEPH: assert probe((h[1]+(74 if h[8]=='ring' else 0),h[3]+h[6]*.4,h[2])) or probe((h[1]+20,h[3]+h[6]*.4,h[2]+12)),h[0]
for w in WAY:
    bad=[q.round() for q in w['p'][::4] if not probe(q+V(0,5.5 if w['fl'] else 0,0))]; narrow+=len(bad)
    if bad: print('   narrow:',w['kind'],w['name'],len(bad),'of',len(w['p'][::4]),bad[:2])
for t in STATION: assert any(probe(t['at']+t['look']*k+V(0,5,0)) for k in(4,6,8,10)),('station shut',t)
log('all halls, ways and stations are joined for somebody who needs 9 m of room'); del lab,air,lost,loose
# ---- the rock ----
v,t,_,_=marching_cubes(G.astype(np.float32),0.); v=v*STEP+LO; n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); c=v[t].mean(1); n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]
if (at(G,c+n)-at(G,c-n)).mean()>0: t=t[:,::-1]
BIG=np.where(True,.42,0)
g=(v-LO)/STEP; nod=np.round(g); by=abs(g-nod).max(1)<.36; k=np.where(by,(nod@V(1,N[0]+2,(N[0]+2.)*(N[1]+2))).astype(np.int64),-1-np.arange(len(v)))
u,i=np.unique(k,return_inverse=True); w=np.zeros((len(u),3)); np.add.at(w,i,v); v=w/np.bincount(i)[:,None]; t=i[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
e=np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1); _,k=np.unique(e,axis=0,return_counts=True); assert (k%2==0).all(),'open edges'; v,t,_=trisel(v,t)
v,t=clip(v,t,1.2-inside(v)); log('rock',len(v),'corners',len(t),'sides'); DEEP=(v,t)
# ---- what stays of the old caves ----
PIECES=[]; pk=OLD['pieces']; seen1=False; skip=False; cut=0
def crystalwise(p):                                        # a crystal whose rock is gone goes too
    global cut
    v,t=p['v'],p['t']; _,w=np.unique(np.round(v*100).astype(int),axis=0,return_inverse=True); w=w.ravel()[t]; n=w.max()+1
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    _,c=connected_components(coo_matrix((np.ones(len(w)*2),(np.r_[w[:,0],w[:,1]],np.r_[w[:,1],w[:,2]])),(n,n)),directed=False); c=c[w[:,0]]; m=v[t].reshape(-1,3); cc=np.repeat(c,3)
    gone=(at(OLDB,m)>.2)&(at(G,m)<-.2)|(at(OLDB,m)>.0)&(at(G,m)<-2.); near=np.zeros(len(m),bool)
    for s in STATION: near|=np.linalg.norm(m-(s['at']+s['look']*1),axis=1)<9.5
    bad=np.bincount(cc,gone|near,n)>0; k=~bad[c]; cut+=int(bad.sum())
    if k.all(): return p
    if not k.any(): return None
    a,b,s=trisel(v,t[k]); return dict(p,v=a,t=b,c=p['c'][s],uv=p['uv'][s])
OLDB=np.full(G.shape,40.,np.float32); OLDB[:,ADD:]=OLDG; NOLD=0
for p in pk:
    if p['which']==1: seen1=True
    if p['which']==0: PIECES.append(p)
    if p['which']!=2: continue
    if skip: skip=False; continue
    if p['mat']=='planks': skip=True; continue              # the seven tables of before, and the light on each
    if p['mat']=='rock' and not seen1: continue
    if p['mat']=='gem': p=crystalwise(p)
    if p is not None: PIECES.append(p); NOLD+=1
log('pieces kept',len(PIECES),'crystals that had to go',cut)
LIGHTS=[tuple(l) for l in OLD['lights']]; NL=len(LIGHTS)      # all of them, also where the seven tables stood: where titans walk it must not get darker than it was
# ---- crystals of the new caves: fewer and fewer of them ----
v,t=DEEP; n,k=normals(v,t); ar=np.linalg.norm(k,axis=1); c=v[t].mean(1); fn=k/np.maximum(ar,1e-9)[:,None]; new=at(OLDB,c)>4.; new&=c[:,1]<14
NEW=Box_(); HARD=Box_(); key=lambda p,q=104.: (int((p[0]+616)//q),int(p[1]//100),int((p[2]+400)//q)); walk=np.concatenate([w['p']+V(0,5 if w['fl'] else 0,0) for w in WAY]); WT_=cKDTree(walk); ST=np.array([s['at'] for s in STATION])
def tone(p):
    best=min(((math.hypot((p[0]-h[1])/h[4],(p[2]-h[2])/h[5])+(abs(p[1]-h[3]-h[6]/2)>h[6])*3,h[7]) for h in DEEPH))
    if best[0]<1.25: return best[1]
    return ('blue','teal','ice','blue','violet')[int((noise(np.array([p]),170.,83)[0]+1)*2.49)]      # between the halls everything looks alike
idx=np.where(new)[0]; w_=ar[idx]*(.25+.75*dim(c[idx,1])); got=np.zeros((0,4))
for i in rg.choice(idx,9000,p=w_/w_.sum()):
    p,nn=c[i],fn[i]; d=1-dim(p[1]); gap=20+d*46
    if len(got) and (np.linalg.norm(got[:,:3]-p,axis=1)<np.minimum(got[:,3],gap)).any(): continue
    if nn[1]>.8 and WT_.query(p)[0]<8: continue
    if np.linalg.norm(ST-p,axis=1).min()<15 or any(math.hypot(p[0]-x,p[2]-z)<w*.9 and abs(p[1]-y)<7 for x,z,w,_,y in DPONDS): continue
    room=-at(G,(p+nn*9)[None])[0]; size=rg.choice([3.2,5.,8.],p=[.4,.4,.2]) if room>5 else rg.choice([2.2,3.4]); got=np.r_[got,[(*p,gap)]]
    L0=len(LIGHTS); cluster(NEW[key(p)],p-nn*.3,nn+V(0,rg.uniform(0,.4),0) if nn[1]>-.5 else nn,size,int(rg.integers(3,6)),tone(p)); x=LIGHTS.pop(); LIGHTS.append((*x[:6],x[6]*1.05,x[7]*(1+.25*d)))
log('groups of crystals',len(got))
FLOORG=lambda p,far=60: hit(p,V(0,-1,0),far)
giants=0
for h in DEEPH:
    nm,cx,cz,f,rx,rz,hh,pal,kind=h; want={-90:3,-178:2,-264:2,-352:1,-440:1}[int(min((-90,-178,-264,-352,-440),key=lambda l:abs(l-f)))]; m=0
    for i in range(90):
        if m>=want: break
        g=rg.uniform(0,6.28); d=rg.uniform(.35,.85); p=V(cx+math.cos(g)*rx*d,f+14,cz+math.sin(g)*rz*d)
        if at(G,p[None])[0]>-7 or WT_.query(p)[0]<14 or np.linalg.norm(ST-p,axis=1).min()<30 or any(math.hypot(p[0]-x,p[2]-z)<w+4 for x,z,w,*_ in DPONDS): continue
        q=FLOORG(p)
        if q is None: continue
        ax=V(rg.normal()*.35,1,rg.normal()*.35); L=rg.uniform(18,34); r=rg.uniform(2.,3.2); b=HARD[key(p,208.)]; col=pick(p,pal); prism(b,q,ax,L,r,col,k=6,foot=3.); prism(b,q+V(r,0,0),ax+V(.5,0,.2),L*.55,r*.7,pick(p,pal),k=6,foot=3.); prism(b,q-V(r,0,r)*.6,ax+V(-.4,0,-.5),L*.4,r*.6,col,foot=3.); LIGHTS.append((*(q+V(0,7,0)),*col,1.0,34.)); m+=1; giants+=1
# ---- mushrooms that glow, more of them the deeper it gets ----
SH=dict(teal=(.30,1.0,.86),blue=(.36,.66,1.),violet=(.72,.46,1.),amber=(1.,.72,.34))
def shroom(b,p,h,r,col,up):
    up=up/np.linalg.norm(up); a=np.cross(up,V(.3,0,1)); a/=np.linalg.norm(a); e=np.cross(up,a); m=7; w=np.arange(m)/m*6.2832+rg.uniform(0,1); C=np.cos(w)[:,None]*a+np.sin(w)[:,None]*e; top=p+up*h; lean=(a*rg.normal()+e*rg.normal())*h*.08; top=top+lean; col=np.asarray(col)
    V_=[p-up*.5+C*r*.30,top+C*r*.17,top-up*r*.10+C*r,top+up*r*.38+C*r*.66,(top+up*r*.62)[None]]; v=np.concatenate(V_); bright=np.r_[np.full(m,.30),np.full(m,.75),np.full(m,1.25),np.full(m,1.0),[.85]]; c_=col*bright[:,None]+.18*bright[:,None]; t=[]
    for i in range(m):
        j=(i+1)%m; t+=[(i,m+i,j),(j,m+i,m+j),(m+i,2*m+i,m+j),(m+j,2*m+i,2*m+j),(2*m+i,3*m+i,2*m+j),(2*m+j,3*m+i,3*m+j),(3*m+i,4*m,3*m+j)]
    t=np.array(t); q=np.cross(v[t[14*0+2,1]]-v[t[2,0]],v[t[2,2]]-v[t[2,0]]); f=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); mid=v[t].mean(1)-(top if False else p+up*h*.5)
    if (f[0]*(v[t[0]].mean(0)-(p))).sum()<0: t=t[:,::-1]
    uv=np.stack([.05+.02*(np.arange(len(v))%m),np.r_[np.zeros(m),np.full(m,.4),np.full(m,.5),np.full(m,.6),[.7]]],1); b.add(v,t,c_*1.15,uv)
def grove(p,n,size,pal,many):
    col=SH[pal]; a=np.cross(n,V(0,0,1) if abs(n[2])<.9 else V(1,0,0)); a/=np.linalg.norm(a); b=np.cross(n,a); tall=0
    for i in range(many):
        o=(a*rg.normal()+b*rg.normal())*size*(.2+.5*i/many); q=hit(p+n*4+o,-n,9)
        if q is None: continue
        h=size*rg.uniform(.35,1.)*(1 if i else 1.2); tall=max(tall,h); up=n*.5+V(0,1,0) if n[1]>-.3 else n
        shroom((HARD if h>3.2 else NEW)[key(p,208. if h>3.2 else 104.)],q,h,h*rg.uniform(.30,.48),col,up)
    LIGHTS.append((*(p+n*max(2.,tall*.9)),*col,.62+.05*size,9+size*2.6))
shr=np.zeros((0,4)); w_=ar[idx]*np.clip(1.02-dim(c[idx,1]),.03,1)*(fn[idx,1]>.55)
for i in rg.choice(idx,2600,p=w_/w_.sum()):
    p,nn=c[i],fn[i]; gap=64-26*(1-dim(p[1]))
    if len(shr) and (np.linalg.norm(shr[:,:3]-p,axis=1)<gap).any() or len(got) and (np.linalg.norm(got[:,:3]-p,axis=1)<11).any(): continue
    if WT_.query(p)[0]<8.5 or np.linalg.norm(ST-p,axis=1).min()<16 or any(math.hypot(p[0]-x,p[2]-z)<w*1.1 and abs(p[1]-y)<7 for x,z,w,_,y in DPONDS): continue
    room=-at(G,(p+nn*9)[None])[0]; shr=np.r_[shr,[(*p,0)]]; grove(p,nn,float(rg.choice([2.,3.2,5.5,9.],p=[.3,.35,.25,.1])) if room>6 else 2.2,('teal','teal','blue','violet','amber')[int((noise(np.array([p]),190.,87)[0]+1)*2.49)],int(rg.integers(4,8)))
log('groups of mushrooms',len(shr),'giants',giants)
# ---- stations: a small camp of miners round the place where the game fills up gas and blades ----
WOOD=V(1.15,.98,.80); DARKW=V(.72,.60,.50); STEEL=V(.78,.92,1.02); BLADE=V(1.7,1.8,1.9); RED=V(1.25,.38,.28); BRASS=V(1.4,1.05,.5); CLOTH=V(.62,.80,.66)
class Out:
    def __init__(s,o,look,light=1.): s.o=np.asarray(o,float); s.F=look/np.linalg.norm(look); s.S=V(s.F[2],0,-s.F[0]); s.b=Tri(); s.k=light
    def at(s,x,y,z): return s.o+s.S*x+V(0,y,0)+s.F*z
    def pts(s,q): q=np.asarray(q,float); return s.o+q[:,:1]*s.S+q[:,1:2]*V(0,1,0)+q[:,2:]*s.F
    def box(s,lo,hi,col,k=1.,tilt=None):                    # tilt: (round which axis, how far, around which point)
        q=np.array([(x,y,z) for x in(lo[0],hi[0]) for y in(lo[1],hi[1]) for z in(lo[2],hi[2])],float)
        if tilt: ax,w,m=tilt; m=np.asarray(m,float); i,j={'x':(1,2),'y':(2,0),'z':(0,1)}[ax]; d=q-m; C,S=math.cos(w),math.sin(w); q=q.copy(); q[:,i]=m[i]+d[:,i]*C-d[:,j]*S; q[:,j]=m[j]+d[:,i]*S+d[:,j]*C
        m=(q[0]+q[7])/2
        for ids in((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)):
            f=q[list(ids)]; n=np.cross(f[1]-f[0],f[2]-f[0]); f=f[::-1] if n@(f.mean(0)-m)<0 else f; n=np.cross(f[1]-f[0],f[2]-f[0]); n/=max(np.linalg.norm(n),1e-9); e=np.linalg.norm(f[1]-f[0]); g=np.linalg.norm(f[3]-f[0]); uv=np.array([(0,0),(e,0),(e,g),(0,g)])/2.2
            if e<g: uv=uv[:,::-1]
            s.b.add(s.pts(f),[(0,1,2),(0,2,3)],s.shine(f,n,col)*k,uv)
    def shine(s,f,n,col):                                   # lit by the lantern that hangs at the front
        L=V(2.3,3.1,1.3)-f; d=np.linalg.norm(L,axis=1)+1e-6; w=np.maximum(.16,.3+.7*(L@n)/d); return np.asarray(col)*((.34+.10*n[1])*s.k+w[:,None]*1.5/(1+(d[:,None]/3.)**2)*V(1.15,.86,.56)+.10)
    def can(s,p,r,h,col,cap,lie=False,m=6):                 # a gas bottle
        w=np.arange(m)/m*6.2832; C=np.stack([np.cos(w),np.sin(w)],1); prof=[(r,0,STEEL*.5),(r,.60*h,col),(r,.72*h,cap),(r*.62,.90*h,col),(r*.25,.92*h,BRASS),(r*.25,h,BRASS)]
        for (r0,y0,c0),(r1,y1,c1) in zip(prof[:-1],prof[1:]):
            for i in range(m):
                j=(i+1)%m; q=np.array([(C[i,0]*r0,y0,C[i,1]*r0),(C[j,0]*r0,y0,C[j,1]*r0),(C[j,0]*r1,y1,C[j,1]*r1),(C[i,0]*r1,y1,C[i,1]*r1)])
                if r1==0: q=q[:3]
                if y0==0: pass
                n=V(C[i,0]+C[j,0],.3+(y1-y0<1e-6)*9,C[i,1]+C[j,1])
                if lie: q=q[:,[1,0,2]]; n=n[[1,0,2]]
                q=q+np.asarray(p,float); n/=np.linalg.norm(n); k=np.cross(q[1]-q[0],q[2]-q[0]); q=q[::-1] if k@n<0 else q; t=[(0,1,2),(0,2,3)] if len(q)==4 else [(0,1,2)]; s.b.add(s.pts(q),t,s.shine(q,n,c1),np.tile(V(0.665,0.278)[None],(len(q),1))+np.array([(0,0),(.012,0),(.012,.012),(0,.012)])[:len(q)])
GL=[]                                                      # lanterns: where they hang
def lantern(s,x,y,z,gem,air,strong=1.):
    s.box((x-.20,y-.34,z-.20),(x+.20,y-.28,z+.20),DARKW*.5); s.box((x-.22,y+.28,z-.22),(x+.22,y+.36,z+.22),DARKW*.5); [s.box((x+a-.02,y-.3,z+b-.02),(x+a+.02,y+.3,z+b+.02),DARKW*.4) for a in(-.18,.18) for b in(-.18,.18)]
    p=s.at(x,y-.26,z); prism(gem,p,V(0,1,0),.5,.15,V(1.,.74,.36),k=5,glow=1.7)
    c_=s.at(x,y,z)                                           # its shine in the mist: seen from far
    for a,b in((s.S,V(0,1,0)),(s.F,V(0,1,0)),(s.S,s.F)):
        for R,k in((2.6,.30),):
            m=8; w=np.arange(m)/m*6.2832; v=np.concatenate([c_[None],c_+R*.35*(np.cos(w)[:,None]*a+np.sin(w)[:,None]*b),c_+R*(np.cos(w)[:,None]*a+np.sin(w)[:,None]*b)]); cc=np.r_[[1.],np.full(m,.42),np.zeros(m)][:,None]*V(1.,.62,.26)*k*strong; t=[]
            for i in range(m): j=(i+1)%m; t+=[(0,1+i,1+j),(1+i,1+m+i,1+j),(1+j,1+m+i,1+m+j)]
            t=np.array(t); uv=np.tile(V(.25,.03)[None],(len(v),1)); air.add(v,t,cc,uv); air.add(v,t[:,::-1],cc,uv)
    GL.append(c_)
FILL=[]; STP=[]; q_=DEEP[0][DEEP[1]]; ROCKP=np.concatenate([DEEP[0],q_.mean(1),(q_[:,0]+q_[:,1])/2,(q_[:,1]+q_[:,2])/2,(q_[:,2]+q_[:,0])/2]); ROCKT=cKDTree(ROCKP)      # corners, middles and edges of the rock
def crate(s,x,y,z,a,w,turn):
    T=('y',turn,(x,0,z)); h=a/2; s.box((x-h,y,z-h),(x+h,y+w,z+h),WOOD*.8,1,T)
    for e in(-1,1): s.box((x-h-.03,y-.0,z+e*(h-.09)-.07),(x+h+.03,y+w+.03,z+e*(h-.09)+.07),DARKW,1,T); s.box((x+e*(h-.09)-.07,y,z-h-.03),(x+e*(h-.09)+.07,y+w+.03,z+h+.03),DARKW*.9,1,T)
def outpost(st,i):
    o=st['at']+V(0,.28,0)-st['look']*2.; sd=V(st['look'][2],0,-st['look'][0]); tops=[q[1] for a in(-3.5,-1.7,0,1.7,3.5) for b in(-2.5,0,2.5) for q in [hit(o+sd*a+st['look']*b+V(0,3.,0),V(0,-1,0),6)] if q is not None]; rv=ROCKP[ROCKT.query_ball_point(o,6.5)]-o; rv=rv[(abs(rv@sd)<4.6)&(abs(rv@st['look'])<3.6)&(abs(rv[:,1])<2.2)]; o[1]=max(o[1],max(tops,default=-1e9)+.02,(o[1]+rv[:,1].max()-.15) if len(rv) else -1e9)      # never rock through the boards
    s=Out(o,st['look'],float(dim(o[1])*.8+.2)); gem=Gems(); air=Tri(); P=.22; rr=np.random.default_rng(900+i); flip=1 if rr.random()<.5 else -1
    if flip<0: s.S=-s.S
    s.box((-3.5,P-.16,-2.5),(3.5,P,2.5),DARKW*.8)           # the floor: beams, and boards on them
    for k in range(9): s.box((-3.6+k*.8,P,-2.6+rr.uniform(-.06,.06)),(-3.6+k*.8+.75,P+.09,2.6+rr.uniform(-.1,.1)),WOOD*rr.uniform(.82,1.08))
    for x in(-3.3,0,3.3):
        for z in(-2.3,2.3): s.box((x-.16,-3.2,z-.16),(x+.16,P,z+.16),DARKW*.7)
    s.box((-1.3,P-.22,2.6),(1.3,P-.05,3.5),WOOD*.8)          # the step
    for x in(-3.3,3.3): s.box((x-.14,P,-2.35),(x+.14,3.9,-2.07),DARKW); s.box((x-.12,P,1.0),(x+.12,3.5,1.24),DARKW)      # posts and roof
    for x in(-3.3,3.3): s.box((x-.09,3.45,-2.4),(x+.09,3.62,1.6),DARKW)
    for k in range(5): s.box((-3.7,3.62+(k%2)*.03+ (4-k)*.06,-2.7+k*.9),(3.7,3.69+(k%2)*.03+(4-k)*.06,-1.75+k*.9),WOOD*rr.uniform(.6,.85))
    for k in range(4): s.box((-3.2,P+.15+k*.62,-2.42),(3.2,P+.68+k*.62,-2.34),WOOD*rr.uniform(.55,.8))     # the back wall
    s.box((-1.15,P+.09,-1.75),(1.15,P+1.0,-.85),DARKW*1.0); s.box((-1.25,P+1.0,-1.85),(1.25,P+1.1,-.75),WOOD)      # the box itself, with brass and a hose
    for x in(-.95,.95): s.box((x-.06,P+.09,-.86),(x+.06,P+1.0,-.80),BRASS)
    s.box((-.35,P+.42,-.86),(.35,P+.78,-.78),STEEL); s.can((-.55,P+1.1,-1.3),.20,.62,STEEL,RED); s.can((.0,P+1.1,-1.35),.20,.62,STEEL,RED); s.can((.55,P+1.1,-1.3),.20,.62,STEEL,RED)
    s.box((1.45,P+.09,-2.2),(3.05,P+.2,-1.5),DARKW); s.box((1.45,P+1.55,-2.25),(3.05,P+1.68,-2.0),DARKW); [s.box((x-.05,P+.1,-2.3),(x+.05,P+1.7,-2.2),DARKW) for x in(1.5,3.0)]      # the rack with blades
    for k in range(8): x=1.62+k*.185; s.box((x-.035,P+.2,-1.72),(x+.035,P+1.95,-1.70),BLADE,1,('x',-.20,(x,P+.2,-1.7))); s.box((x-.045,P+.12,-1.78),(x+.045,P+.36,-1.64),DARKW*.5)
    for k,(x,z) in enumerate(((-2.9,-1.85),(-2.35,-1.9),(-1.85,-1.8),(-2.65,-1.3))): s.can((x,P+.09,z),.23,1.35+.1*(k%2),STEEL*(.9+.1*(k%2)),RED if k%2 else BRASS*.9)      # gas bottles
    s.can((-3.3,P+.34,.1),.22,1.3,STEEL,RED,True)
    crate(s,2.75,P+.09,-.55,.95,.85,rr.uniform(-.3,.3)); crate(s,2.7,P+.94,-.6,.7,.6,rr.uniform(-.6,.6)); crate(s,-3.0,P+.09,1.55,.8,.7,rr.uniform(-.4,.4))
    s.box((-.9,P+.09,-2.3),(.9,P+.10,-2.0),CLOTH)
    s.box((3.15,P,2.1),(3.33,4.5,2.28),DARKW); s.box((2.2,4.3,2.12),(3.4,4.42,2.26),DARKW); s.box((2.28,3.45+.36,2.17),(2.32,4.3,2.21),DARKW*.4); lantern(s,2.3,3.45,2.19,gem,air,1.); lantern(s,-3.3,3.05,1.12,gem,air,.55)
    v,t,c_,uv=s.b.all(); 
    if flip<0: t=t[:,::-1]
    PIECES.append(dict(which=2,mat='planks',hard=1,v=v,t=t,c=c_,uv=uv,axis=None,tag='station')); v,t,c_,uv=gem.all(); PIECES.append(dict(which=2,mat='gem',hard=0,v=v,t=t,c=c_,uv=uv,axis=None,tag='lamp')); v,t,c_,uv=air.all(); PIECES.append(dict(which=2,mat='air',hard=0,v=v,t=t,c=c_,uv=uv,axis=None,tag='glow'))
    q=s.at(0,P,-1.3); yaw=math.degrees(math.atan2(st['look'][0],st['look'][2]))%360; FILL.append((*q,yaw)); STP.append(s.at(0,P+.1,1.2)); LIGHTS.append((*(s.at(2.3,3.6,2.9)),1.,.66,.32,.95,19.))
for i,st in enumerate(STATION): outpost(st,i)
log('stations',len(FILL),'sides of one',len(PIECES[-3]['t']),len(PIECES[-2]['t']),len(PIECES[-1]['t']))
# ---- the secret rooms ----
class Room(Out):                                           # like Out, lit by lamps of its own. lamps: (x,y,z,colour,how far it reaches)
    def __init__(s,o,look,lamps,amb=.10): Out.__init__(s,o,look); s.lamps=lamps; s.amb=amb; s.br=Tri(); s.main=s.b
    def shine(s,f,n,col):
        k=np.zeros((len(f),3))+s.amb
        for x,y,z,c,far in s.lamps: L=V(x,y,z)-f; d=np.linalg.norm(L,axis=1)+1e-6; k=k+(np.maximum(.12,.25+.75*(L@n)/d)*1.5/(1+(d/far)**2))[:,None]*np.asarray(c)
        return np.minimum(np.asarray(col)*k,1.95)
    def brick(s): s.b=s.br; return s
    def soft(s,f,*a,**k):                                  # the same thing without the grain of the wood: cloth, gold, stone
        n=len(s.b.uv); f(*a,**k)
        for i in range(n,len(s.b.uv)): u=s.b.uv[i]; s.b.uv[i]=np.tile(V(.665,.278)[None],(len(u),1))+(u%1.)*.012
    def wood(s): s.b=s.main; return s
    def sheet(s,p,u,v,nrm,col,cut=2.2,wave=None,tile=2.6):  # a wall, a floor: from p along u and v, cut small so that the light on it is right. wave: how far it bulges
        p,u,v,nrm=[np.asarray(q,float) for q in(p,u,v,nrm)]; a,b=max(1,int(np.linalg.norm(u)/cut+.5)),max(1,int(np.linalg.norm(v)/cut+.5)); i,j=np.meshgrid(np.linspace(0,1,a+1),np.linspace(0,1,b+1),indexing='ij'); q=p+i[...,None]*u+j[...,None]*v
        if wave: q=q+(wave(i*np.linalg.norm(u)))[...,None]*nrm
        q=q.reshape(-1,3); t=[]
        for x in range(a):
            for y in range(b): k=x*(b+1)+y; t+=[(k,k+b+1,k+1),(k+1,k+b+1,k+b+2)]
        t=np.array(t); f=np.cross(q[t[0,1]]-q[t[0,0]],q[t[0,2]]-q[t[0,0]]); t=t[:,::-1] if f@nrm<0 else t; uv=np.stack([i.ravel()*np.linalg.norm(u),j.ravel()*np.linalg.norm(v)],1)/tile
        c_=s.shine(q,nrm,col)
        if wave: c_=c_*(.75+.5*(wave(i*np.linalg.norm(u))/.35+.5).ravel())[:,None]
        W_s=s.S,s.F; s.b.add(s.pts(q),t if np.cross(s.S,V(0,1,0))@s.F>0 else t[:,::-1],c_,uv)
    def hull(s,w,d,h,wall,floor,roof,door=(6.,7.)):
        X,Z=w/2,d/2; s.brick(); s.sheet((-X,0,-Z),(w,0,0),(0,h,0),(0,0,1),wall); s.sheet((-X,0,-Z),(0,0,d),(0,h,0),(1,0,0),wall); s.sheet((X,0,-Z),(0,0,d),(0,h,0),(-1,0,0),wall)
        a,b=door; s.sheet((-X,0,Z),(X-a/2,0,0),(0,h,0),(0,0,-1),wall); s.sheet((a/2,0,Z),(X-a/2,0,0),(0,h,0),(0,0,-1),wall); s.sheet((-a/2,b,Z),(a,0,0),(0,h-b,0),(0,0,-1),wall)
        s.sheet((-X,0,Z+.5),(X-a/2,0,0),(0,h,0),(0,0,1),wall*.6); s.sheet((a/2,0,Z+.5),(X-a/2,0,0),(0,h,0),(0,0,1),wall*.6); s.sheet((-a/2,b,Z+.5),(a,0,0),(0,h-b,0),(0,0,1),wall*.6)      # as seen from the way
        s.sheet((-X,h,-Z),(w,0,0),(0,0,d),(0,-1,0),roof); s.wood(); s.sheet((-X,0,-Z),(w,0,0),(0,0,d+4),(0,1,0),floor)
        for x in(-a/2-.2,a/2+.2): s.box((x-.3,0,Z-.15),(x+.3,b+.3,Z+.75),DARKW*.9)
        s.box((-a/2-.6,b,Z-.2),(a/2+.6,b+.5,Z+.8),DARKW)
    def ball(s,p,r_,col,n=8,m=6,sq=1.):                     # a round thing, sq: how flat
        q=[];t=[]
        for i in range(m+1):
            a=i/m*math.pi
            for j in range(n): b=j/n*6.2832; q.append((math.sin(a)*math.cos(b),math.cos(a)*sq,math.sin(a)*math.sin(b)))
        q=np.array(q); nn=q/np.maximum(np.linalg.norm(q,axis=1),1e-6)[:,None]; q=np.asarray(p)+q*r_
        for i in range(m):
            for j in range(n): a,b,c_,d_=i*n+j,i*n+(j+1)%n,(i+1)*n+j,(i+1)*n+(j+1)%n; t+=[(a,b,c_),(b,d_,c_)]
        t=np.array(t); k=np.cross(q[t[n*2,1]]-q[t[n*2,0]],q[t[n*2,2]]-q[t[n*2,0]]); t=t[:,::-1] if k@(q[t[n*2]].mean(0)-np.asarray(p))<0 else t
        c=np.array([s.shine(q[i:i+1],nn[i],col)[0] for i in range(len(q))]); s.b.add(s.pts(q),t if np.cross(s.S,V(0,1,0))@s.F>0 else t[:,::-1],c,np.tile(V(.3,.3)[None],(len(q),1))+q[:,:2]*.1)
    def out(s,gem,air):
        for b,m,hd in((s.main,'planks',1),(s.br,'brick',1),(gem,'gem',0),(air,'air',0)):
            if b.n if hasattr(b,'n') else True:
                try: a,t_,c_,uv=b.all()
                except Exception: continue
                if len(t_): PIECES.append(dict(which=2,mat=m,hard=hd,v=a,t=t_,c=c_,uv=uv,axis=None,tag='camp'))
AMB=V(1.,.66,.32); MAG=dict()
def dot(b,s,c,r_,col,m=8,y=.05):                            # a flat shining dot on the floor
    w=np.arange(m)/m*6.2832; v=np.concatenate([s.at(c[0],c[1]+y,c[2])[None],[s.at(c[0]+math.cos(a)*r_,c[1]+y,c[2]+math.sin(a)*r_) for a in w]]); t=np.array([(0,1+i,1+(i+1)%m) for i in range(m)]); t=np.concatenate([t,t[:,::-1]]); b.add(v,t,np.tile(np.asarray(col)[None],(m+1,1)),np.tile(V(.06,.5)[None],(m+1,1)))
def paw(b,s,c,k,col,y=.05):
    dot(b,s,c,.42*k,col,10,y)
    for a,d_ in((-.62,.55),(-.22,.80),(.22,.80),(.62,.55)): dot(b,s,(c[0]+a*k,c[1],c[2]-d_*k),.19*k,col,8,y)
SCREEN=None
for t in SECRET:
    w,d,h,o,F_=t['w'],t['d'],t['h'],t['at'],t['look']; gem=Gems(); air=Tri(); rr=np.random.default_rng(700+len(t['kind'])); k=t['kind']
    if k=='cinema':
        warm=V(1.,.62,.30)*.55; lamps=[(0,6.5,-d/2+3,V(.62,.74,1.)*1.0,9.)]+[(x,5.2,z,warm,4.5) for x in(-w/2+1,w/2-1) for z in(-6,4,13)]; s=Room(o,F_,lamps,.05)
        s.hull(w,d,h,V(.62,.20,.22),V(.50,.16,.17),V(.20,.14,.18))
        for x in(-1,1):                                    # curtains beside the screen, and folds of cloth along the walls
            s.soft(s.sheet,(x*9.4,0,-d/2+.9),(x*3.6,0,0),(0,h-.4,0),(0,0,1),V(1.15,.13,.15),.4,lambda u:.28*np.sin(u*5.2))
            for z in(-9.5,-1,8.5): s.soft(s.sheet,(x*(w/2-.25),1.0,z-1.5),(0,0,3.),(0,h-2.5,0),(-x,0,0),V(.95,.14,.16),.5,lambda u:.16*np.sin(u*6.3))
            for z in(-6,4,13): s.box((x*(w/2-.1)-.18,4.4,z-.22),(x*(w/2-.1)+.18,4.9,z+.22),BRASS*.8); prism(gem,s.at(x*(w/2-.45),4.85,z),V(0,1,0),.55,.16,V(1.,.70,.34),k=5,glow=1.5)
        s.soft(s.sheet,(-9.4,h-2.2,-d/2+.8),(18.8,0,0),(0,1.9,0),(0,0,1),V(1.15,.13,.15),.5,lambda u:.25*np.sin(u*4.4))
        W_,H_=17.6,9.9; y0=.95; s.box((-W_/2-.35,y0-.35,-d/2+.05),(W_/2+.35,y0+H_+.1,-d/2+.35),V(.10,.10,.12)); 
        for a in(-1,1): s.box((a*(W_/2+.2)-.15,y0-.35,-d/2+.3),(a*(W_/2+.2)+.15,y0+H_,-d/2+.55),BRASS*.7)
        s.box((-W_/2-.35,y0-.4,-d/2+.3),(W_/2+.35,y0-.1,-d/2+.55),BRASS*.7); s.box((-10.5,0,-d/2+.3),(10.5,.45,-d/2+3.2),DARKW*.8)      # a low stage
        SCREEN=dict(mid=s.at(0,y0+H_/2,-d/2+.42),look=s.F.copy(),w=W_,h=H_,room=o.copy())
        for i in range(7):                                 # rows, each one a little higher than the one before it
            z=-7.2+i*2.6; y=.12+i*.34; s.box((-9.4,0,z-1.3),(9.4,y,z+1.3),V(.42,.20,.20))
            for x in np.arange(-8.5,8.6,1.55):
                if abs(x)<1.1: continue
                c0=V(1.05,.15,.17)*rr.uniform(.85,1.1); s.soft(s.box,(x-.62,y+.25,z-.55),(x+.62,y+.62,z+.45),c0); s.soft(s.box,(x-.62,y+.5,z+.38),(x+.62,y+1.75,z+.62),c0*.9); s.box((x-.76,y+.1,z-.5),(x-.62,y+.98,z+.5),DARKW*.6)
            s.box((8.35,y+.1,z-.5),(8.5,y+.98,z+.5),DARKW*.6)
        s.box((-.9,2.3,12.3),(.9,2.5,14.),DARKW); [s.box((x-.08,0,z-.08),(x+.08,2.3,z+.08),DARKW*.7) for x in(-.75,.75) for z in(12.5,13.8)]      # the projector
        s.box((-.55,2.5,12.5),(.55,3.5,13.9),STEEL*.45); s.box((-.2,2.85,12.05),(.2,3.2,12.5),BRASS); s.soft(s.ball,(0,4.05,12.9),.55,STEEL*.5,10,5,1.); s.soft(s.ball,(0,4.0,13.9),.45,STEEL*.5,10,5,1.)
        for a,b in(((-W_/2,y0),(W_/2,y0)),((-W_/2,y0+H_),(W_/2,y0+H_)),((-W_/2,y0),(-W_/2,y0+H_)),((W_/2,y0),(W_/2,y0+H_)),((0,y0),(0,y0+H_))):      # its light in the dust
            q=np.stack([s.at(0,3.02,12.0),s.at(a[0],a[1],-d/2+.6),s.at(b[0],b[1],-d/2+.6)]); c_=np.array([(.17,.19,.23),(.015,.017,.022),(.015,.017,.022)]); air.add(q,np.array([(0,1,2),(0,2,1)]),c_,np.tile(V(.25,.03)[None],(3,1)))
        x=-w/2+2.4; z=d/2-2.6; s.box((x-1.,.0,z-.7),(x+1.,1.15,z+.7),V(1.15,.16,.16)); [s.box((x-1.02+i*.5,.02,z+.68),(x-.8+i*.5,1.13,z+.74),V(1.5,1.4,1.2)) for i in range(4)]; [s.box((x+a-.05,1.1,z+b-.05),(x+a+.05,2.9,z+b+.05),BRASS) for a in(-.9,.9) for b in(-.6,.6)]; s.box((x-1.2,2.9,z-.9),(x+1.2,3.1,z+.9),V(1.2,.18,.18)); [s.soft(s.ball,(x+rr.uniform(-.75,.75),1.2+rr.uniform(0,.35),z+rr.uniform(-.45,.45)),rr.uniform(.10,.17),V(1.9,1.75,1.3),5,3) for _ in range(46)]      # popcorn
        LIGHTS.append((*s.at(0,6,d/2+3),*AMB,.5,14.)); paw(gem,s,(0,0,d/2+2.6),1.,V(1.,.66,.34)*1.2)
    elif k=='vault':
        gold=V(1.9,1.35,.42); lamps=[(0,4.,0,V(1.,.78,.40),7.)]+[(x,5.,z,AMB,5.) for x in(-8,8) for z in(-8,8)]; s=Room(o,F_,lamps,.09); s.hull(w,d,h,V(.78,.74,.72),V(.72,.66,.60),V(.45,.42,.42))
        for cx,cz,R,H in((0,-4.5,4.2,2.9),(-6.3,-6.2,3.,2.),(6.4,-5.6,3.2,2.2),(-6.8,3.8,2.4,1.5),(6.8,4.4,2.2,1.3)):      # heaps of coins
            for i in range(5): a=1-i/5; s.soft(s.ball,(cx+rr.uniform(-.2,.2),-R*.0+H*(i/5)*.9-.25,cz),R*a+.25,gold*rr.uniform(.72,.95),12,6,.30)
            for _ in range(int(R*26)): g=rr.uniform(0,6.28); a=math.sqrt(rr.uniform(0,1)); x,z=cx+math.cos(g)*R*a,cz+math.sin(g)*R*a; y=max(0,H*(1-a)*.95)+.12; s.soft(s.box,(x-.16,y,z-.16),(x+.16,y+.06,z+.16),gold*rr.uniform(.9,1.15),1,('xz'[_%2],rr.uniform(-.7,.7),(x,y,z)))
            for _ in range(3): g=rr.uniform(0,6.28); a=rr.uniform(.2,.8); prism(gem,s.at(cx+math.cos(g)*R*a,H*(1-a)*.9,cz+math.sin(g)*R*a),V(rr.normal()*.4,1,rr.normal()*.4),rr.uniform(.6,1.1),rr.uniform(.16,.28),PAL[('rose','green','ice','violet')[_%4]][0],k=6)
        for x,z,g in((-3.6,1.5,.4),(3.8,1.2,-.35),(-8.2,-.6,1.4),(8.2,0,-1.5)):      # open chests
            T=('y',g,(x,0,z)); s.box((x-.9,0,z-.6),(x+.9,.85,z+.6),WOOD*.8,1,T); s.box((x-.95,.85,z-.65),(x-.75,.95,z+.65),BRASS,1,T); s.box((x+.75,.85,z-.65),(x+.95,.95,z+.65),BRASS,1,T); s.soft(s.box,(x-.8,.83,z-.5),(x+.8,1.0,z+.5),gold,1,T); s.box((x-.9,.9,z-.75),(x+.9,1.75,z-.55),WOOD*.7,1,T)
        s.box((-1.1,0,4.8),(1.1,1.5,7.),V(.7,.68,.72)); prism(gem,s.at(0,1.5,5.9),V(0,1,0),1.9,.55,PAL['ice'][0],k=6,glow=1.3); LIGHTS.append((*s.at(0,5,d/2+3),1.,.8,.4,.5,14.)); paw(gem,s,(0,0,d/2+2.6),1.,V(1.,.8,.4)*1.2)
        for x in(-8,8):
            for z in(-8,8): lantern(s,x,5.,z,gem,air,.5); s.box((x-.05,5.4,z-.05),(x+.05,h,z+.05),DARKW*.4)
    elif k=='den':
        lamps=[(0,4.6,0,AMB*1.1,6.),(-7.,1.,-6.5,V(1.,.34,.12),4.)]; s=Room(o,F_,lamps,.08); s.hull(w,d,h,V(.80,.72,.66),WOOD*.8,DARKW*.6,(5.,6.)); lantern(s,0,4.8,0,gem,air,.7); s.box((-.04,5.1,-.04),(.04,h,.04),DARKW*.4)
        for z in(-5.5,-1.5,2.5):                           # bunks
            for y in(.5,2.4): s.box((7.2,y,z-1.5),(9.6,y+.15,z+1.5),DARKW); s.soft(s.box,(7.3,y+.15,z-1.4),(9.5,y+.42,z+1.4),CLOTH*rr.uniform(.7,1.1)); s.soft(s.box,(7.5,y+.42,z-1.35),(9.3,y+.62,z-.75),V(1.3,1.25,1.1))
            [s.box((x-.1,0,z+e-.1),(x+.1,4.1,z+e+.1),DARKW*.9) for x in(7.25,9.5) for e in(-1.45,1.45)]
        s.box((-1.6,1.0,-1.1),(1.6,1.14,1.1),WOOD); [s.box((x-.1,0,z-.1),(x+.1,1.,z+.1),DARKW) for x in(-1.4,1.4) for z in(-.9,.9)]
        for x,z in((-2.5,0),(2.5,.2),(0,1.9),(.3,-1.9)): s.box((x-.4,.55,z-.4),(x+.4,.68,z+.4),WOOD*.8); s.box((x-.1,0,z-.1),(x+.1,.55,z+.1),DARKW)
        for i in range(7): x,z=rr.uniform(-1.2,1.2),rr.uniform(-.8,.8); s.soft(s.box,(x-.14,1.15+i*.004,z-.2),(x+.14,1.16+i*.004,z+.2),V(1.6,1.55,1.4) if i%3 else V(1.3,.25,.25),1,('y',rr.uniform(-1,1),(x,0,z)))      # a game of cards, never finished
        s.can((.9,1.14,.5),.13,.3,STEEL,BRASS); s.can((-.8,1.14,-.5),.13,.3,STEEL,BRASS); s.box((-8.,0,-7.4),(-6.,1.9,-5.8),V(.28,.28,.32)); s.soft(s.box,(-7.5,.5,-5.85),(-6.5,1.1,-5.7),V(1.9,.62,.16)); s.box((-7.2,1.9,-6.8),(-6.8,h,-6.4),V(.25,.25,.28))
        for y in(1.2,2.3,3.4): s.box((-9.9,y,-3.5),(-9.1,y+.1,3.5),WOOD*.8); [s.can((-9.5,y+.1,z),.17,rr.uniform(.4,.7),(STEEL,V(.9,.35,.28),V(.4,.7,.5))[int(rr.integers(3))],BRASS) for z in np.arange(-3.1,3.2,.62)]
        for x,z in((-7.,5.6),(-5.6,6.4),(-8.3,6.6)): s.can((x,0,z),.62,1.5,WOOD*.7,DARKW,False,10)
        crate(s,4.6,0,6.2,1.3,1.1,.3); crate(s,4.7,1.1,6.2,.9,.8,-.4); LIGHTS.append((*s.at(0,4,d/2+2),*AMB,.7,15.))
    elif k=='shrine':
        blue=V(.42,.80,1.); lamps=[(0,7.,-d/2+11,blue*1.5,10.)]+[(x,2.2,z,AMB*.8,3.6) for x in(-7.5,7.5) for z in(-7,0,7)]; s=Room(o,F_,lamps,.07); s.hull(w,d,h,V(.55,.60,.70),V(.50,.52,.60),V(.35,.38,.48))
        s.brick()
        for x in(-7.5,7.5):
            for z in(-10.5,-3.5,3.5,10.5): s.box((x-1.2,0,z-1.2),(x+1.2,.8,z+1.2),V(.62,.66,.76)); s.box((x-.8,.8,z-.8),(x+.8,h-1.2,z+.8),V(.55,.60,.70)); s.box((x-1.2,h-1.2,z-1.2),(x+1.2,h,z+1.2),V(.62,.66,.76))
        for i in range(3): s.box((-6.+i*1.1,i*.4,-d/2+.5),(6.-i*1.1,(i+1)*.4,-d/2+9.-i*1.5),V(.60,.64,.74))
        s.wood(); z=-d/2+3.6; stone=V(.55,.85,1.15)          # a paw as high as a house
        s.soft(s.ball,(0,4.1,z),2.9,stone,18,10,.82)
        for x,y in((-3.5,7.3),(-1.3,8.8),(1.3,8.8),(3.5,7.3)): s.soft(s.ball,(x,y,z),1.25,stone*1.05,12,8,1.25)
        for x in(-7.5,7.5):
            for zz in(-7,0,7):
                for j in range(5): a,b=x+rr.uniform(-.7,.7),zz+rr.uniform(-.7,.7); hh=rr.uniform(.35,1.1); s.box((a-.09,0,b-.09),(a+.09,hh,b+.09),V(1.7,1.6,1.35)); prism(gem,s.at(a,hh,b),V(0,1,0),.22,.06,V(1.,.70,.32),k=4,glow=1.8)
        for x in(-4.6,4.6): cluster(gem,s.at(x,.9,z+2.2),V(0,1,0),2.6,5,'ice',1.2)
        while len(LIGHTS) and len(LIGHTS[-1])==8 and np.linalg.norm(np.array(LIGHTS[-1][:3])-o)<20: LIGHTS.pop()
        LIGHTS.append((*s.at(0,5,d/2+3),.42,.8,1.,.6,15.)); paw(gem,s,(0,0,d/2+2.6),1.,blue*1.2)
    else:                                                  # the garden: no walls of stone, only what grows there
        s=Room(o,F_,[(0,5,0,V(.5,1.,.9),8.)],.1); p=o+V(0,4.,0); n0=len(LIGHTS)
        for i in range(26):
            dd=rr.normal(size=3); dd/=np.linalg.norm(dd); q=hit(p,dd,24)
            if q is None or (q-o)@F_>8.5: continue
            (cluster(NEW[key(q)],q+dd*.3,-dd,rr.uniform(2.2,4.6),6,('rose','ice','violet','green','amber')[i%5],1.1) if i%3 else grove(q,-dd if dd[1]>-.7 else V(0,1,0),rr.uniform(2.,4.5),('teal','blue','violet','amber')[i%4],8))
        q=hit(p,V(0,-1,0),12); q=o if q is None else q; s.o=q.copy(); s.box((-1.6,.45,2.),(1.6,.62,2.8),WOOD*1.1); [s.box((x-.1,-.5,2.1),(x+.1,.45,2.7),DARKW) for x in(-1.3,1.3)]; cluster(NEW[key(q)],q-F_*3,V(0,1,0),5.5,9,'rose',1.3)
        LIGHTS[n0:]=[(*l[:6],l[6]*.42,l[7]) for l in LIGHTS[n0:]]
    s.out(gem,air); SEC=s
    a=t['mouth']; n_=t['way']                               # the wall that is only painted there, and a small sign for who looks at the floor
    q=hit(a-n_*(4. if t['host'] else 3.)+V(0,4,0),V(0,-1,0),12)
    if q is not None and t['hide']: g2=Gems(); s2=Out(q,-n_); paw(g2,s2,(0,0,0),.8,V(.55,.9,1.)*1.3,max([.1]+[ROCKP[i][1]-q[1] for i in ROCKT.query_ball_point(q,2.2)])+.12); v_,t_,c_,uv=g2.all(); PIECES.append(dict(which=2,mat='gem',hard=0,v=v_,t=t_,c=c_,uv=uv,axis=None,tag='camp'))
log('secret rooms',len(SECRET),'the screen at',None if SCREEN is None else {k:np.round(x,3).tolist() if not np.isscalar(x) else x for k,x in SCREEN.items()})
import json; json.dump({k:(np.asarray(x).round(4).tolist()) for k,x in SCREEN.items()},open(OUT+'/screen.json','w'))
# ---- what lies in the dead ends ----
def ground(x,y,z): q=hit(V(x,y,z),V(0,-1,0),40); return y-6. if q is None else q[1]
for i,e in enumerate(DEAD):
    p=e['end']+V(0,5,0); q=hit(p,V(0,-1,0),30)
    if q is None: continue
    w=e['what']; back=e['at']-e['end']; back[1]=0; back/=np.linalg.norm(back)
    if w in('crystal','geode'):
        cluster(NEW[key(q)],q-V(0,.4,0),V(0,1,0),7. if w=='crystal' else 4.,8,('violet','rose','amber','green')[i%4],1.3)
        if w=='geode':
            for _ in range(7): d=rg.normal(size=3); d-=back*max(0,d@back)*1.3; d/=np.linalg.norm(d); z=hit(p,d,26); (cluster(NEW[key(z)],z+d*.3,-d,rg.uniform(3,5),5,('rose','amber','green','violet')[i%4],1.2) if z is not None else None)
    elif w=='mushrooms': grove(q,V(0,1,0),6.5,('teal','amber','violet')[i%3],12)
    elif w=='pool':
        z=hit(p,V(0,1,0),30); z=p+V(0,8,0) if z is None else z; cluster(NEW[key(z)],z+V(0,.4,0),V(0,-1,0),8.,7,('ice','green')[i%2],1.2)
    else:
        s=Out(q-back*2,back,.6); gem=Gems(); air=Tri(); rr=np.random.default_rng(50+i)
        if w=='camp': crate(s,-1.6,0,-.8,1.,.9,.3); crate(s,-.4,0,-1.2,.9,.8,-.2); crate(s,-1.2,.88,-1.,.7,.6,.7); s.can((1.,.0,-1.),.23,1.35,STEEL,RED); s.can((1.2,.25,.2),.23,1.3,STEEL*.8,BRASS,True); s.box((-2.2,0,.8),(-.3,.16,1.7),CLOTH,1,('y',.3,(-1,0,1))); s.box((-.15,0,-.5),(.0,2.2,-.35),DARKW); lantern(s,-.07,2.5,-.42,gem,air,.5)
        else:
            y=0
            for k in range(6): a=1.5-k*.2; s.box((-a+rr.uniform(-.1,.1),y,-a*.8),(a,y+.42,a*.8),V(.8,.85,.95),.9,('y',rr.uniform(-.6,.6),(0,0,0))); y+=.42
            lantern(s,0,y+.34,0,gem,air,.5)
        for b,m,hd in((s.b,'planks',1),(gem,'gem',0),(air,'air',0)): a,t_,c_,uv=b.all(); PIECES.append(dict(which=2,mat=m,hard=hd,v=a,t=t_,c=c_,uv=uv,axis=None,tag='camp'))
        LIGHTS.append((*s.at(0,3.2,1.),1.,.66,.32,.7,14.))
# a few lamps of old miners in the deepest halls, far apart
for h in DEEPH:
    if h[3]>-300: continue
    for j in range(2):
        for _ in range(60):
            g=rg.uniform(0,6.28); d=rg.uniform(.3,.8); p=V(h[1]+math.cos(g)*h[4]*d,h[3]+12,h[2]+math.sin(g)*h[5]*d)
            if at(G,p[None])[0]>-5 or np.linalg.norm(ST-p,axis=1).min()<45 or min([np.linalg.norm(x-p) for x in GL])<48: continue
            q=FLOORG(p,30)
            if q is None or any(math.hypot(q[0]-x,q[2]-z)<w*1.1 for x,z,w,*_ in DPONDS): continue
            s=Out(q,V(math.cos(g),0,math.sin(g)),.5); gem=Gems(); air=Tri(); s.box((-.12,-1.5,-.12),(.12,4.2,.12),DARKW); s.box((-.1,4.,-.08),(1.2,4.15,.08),DARKW); s.box((1.0,3.5,-.02),(1.04,4.,.02),DARKW*.4); lantern(s,1.02,3.1,0,gem,air,.9)
            for b,m,hd in((s.b,'planks',1),(gem,'gem',0),(air,'air',0)): a,t_,c_,uv=b.all(); PIECES.append(dict(which=2,mat=m,hard=hd,v=a,t=t_,c=c_,uv=uv,axis=None,tag='lamp'))
            LIGHTS.append((*s.at(1.,3.,.3),1.,.66,.32,.9,20.)); break
# ---- light ----
LI=np.array(LIGHTS); log('lights',len(LI)); HALLS_OLD=list(HALLS)
v,t=DEEP; n,_=normals(v,t); D_=dim(v[:,1])
for h in DEEPH: HALLS.append((h[0],h[1],h[2],h[3],h[4],h[5],h[6],h[7]))
L=np.zeros((len(v),3)); dark_amb=np.ones(len(v))
_light=light
def light(P,Nn): return _light(P,Nn)/dim(P[:,1])[:,None]    # rock() adds the light of the whole place to this; all of it is then dimmed by how deep it lies, but not the light of the lamps
C=rock(v,n,'deep')*D_[:,None]; vi,tt,uv,ax=flat(v,t,14.,n); light=_light
v3,c3=v[vi],C[vi]; m=v3[tt].mean(1); k=np.stack([((m[:,0]+616)//104),m[:,1]//100,((m[:,2]+400)//104)],1).astype(int); u,i=np.unique(k,axis=0,return_inverse=True); i=i.reshape(-1)
for j in range(len(u)): a,b,s=trisel(v3,tt[i==j]); PIECES.append(dict(which=2,mat='rock',hard=1,v=a,t=b,c=c3[s],uv=uv[s],axis=ax[s]))
for s_ in SECRET:                                          # walls that are not there: the same rock as it would be without the way, to walk through
    if not s_['hide']: continue
    a,b,_,_=marching_cubes(np.pad(s_['shut'],0),0.); a=a*STEP+LO+s_['lo']*STEP; nn=np.cross(a[b[:,1]]-a[b[:,0]],a[b[:,2]]-a[b[:,0]]); m=a[b].mean(1); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; sh=lambda P: nd.map_coordinates(s_['shut'],((P-LO)/STEP-s_['lo']).T,order=1,mode='nearest')
    if (sh(m+nn)-sh(m-nn)).mean()>0: b=b[:,::-1]
    k=(at(G,m)<-.25)&(np.linalg.norm(m-s_['mouth']-V(0,4,0),axis=1)<15); k2=np.isin(b,np.unique(b[k])).any(1)&(at(G,m)<1.2)&(np.linalg.norm(m-s_['mouth']-V(0,4,0),axis=1)<18); a,b,_=trisel(a,b[k2]); nn,_=normals(a,b); light=lambda P,Nn: _light(P,Nn)/dim(P[:,1])[:,None]; c_=rock(a,nn,'deep')*dim(a[:,1])[:,None]; light=_light; vi,tt,uv,ax=flat(a,b,14.,nn); PIECES.append(dict(which=2,mat='rock',hard=0,v=a[vi],t=tt,c=c_[vi],uv=uv,axis=ax,tag='hide')); log('   hidden',s_['kind'],len(tt),'sides')
for D__,h in((NEW,0),(HARD,1)):
    for k,b in sorted(D__.items(),key=lambda q:str(q[0])): 
        if b.n: v,t,c_,uv=b.all(); PIECES.append(dict(which=2,mat='gem',hard=h,v=v,t=t,c=c_,uv=uv,axis=None))
def disc(x,z,a,b,y,rings,seg,f):
    w=np.arange(seg)/seg*2*math.pi; v=[(x,y,z)]; t=[]
    for j in range(1,rings+1): v+=[(x+math.cos(q)*a*j/rings,y,z+math.sin(q)*b*j/rings) for q in w]
    for i in range(seg): t.append((0,1+(i+1)%seg,1+i))
    for j in range(rings-1):
        for i in range(seg): p,q=1+j*seg+i,1+j*seg+(i+1)%seg; t+=[(p,q,p+seg),(q,q+seg,p+seg)]
    v=np.array(v,float); return v,np.array(t),np.array([f(np.hypot((p[0]-x)/a,(p[2]-z)/b)) for p in v])
for x,z,a,b,y in DPONDS:
    v,t,c_=disc(x,z,a*1.22,b*1.22,y,6,28,lambda r: V(.18,.56,.68)*(1.0-.35*r)); PIECES.append(dict(which=2,mat='water',hard=0,v=v,t=t,c=c_*(.35+.65*dim(y)),uv=v[:,[0,2]]/13.,axis=None))
mats={}
for p in PIECES: k=(p['which'],p['mat'],p['hard']); q=mats.setdefault(k,[0,0,0]); q[0]+=1; q[1]+=len(p['v']); q[2]+=len(p['t'])
for k,q in sorted(mats.items()): log(k,'pieces %d corners %d sides %d'%tuple(q))
pickle.dump(dict(pieces=PIECES,lights=LI,fill=FILL,stand=STP,narrow=narrow),open(OUT+'/caves.pkl','wb'))
