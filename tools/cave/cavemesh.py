# Second step of caves.py: shapes, crystals, light, what is seen from where, and the test that nothing is open.   python3 cavemesh.py <the same three as caves.py>
import os,sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from caves import *
from scipy import ndimage as nd
rg=np.random.default_rng(5); G=np.load(OUT+'/G.npy')
at=lambda g,P,out=30.: nd.map_coordinates(g,((P-LO)/STEP).T,order=1,mode='constant',cval=out)
PAL=dict(violet=[(.74,.42,1.),(.95,.45,.92),(.55,.42,1.)],ice=[(.45,.86,1.),(.62,.94,1.),(.36,.66,1.)],green=[(.30,1.,.62),(.40,.95,.85),(.62,1.,.45)],amber=[(1.,.66,.28),(1.,.50,.30),(1.,.80,.42)],blue=[(.42,.74,1.),(.50,.84,1.),(.40,.62,1.)],rose=[(1.,.60,.86),(.90,.55,1.)],teal=[(.32,.86,.98),(.40,1.,.86)])
PAL['mixed']=PAL['ice']+PAL['violet']+PAL['amber'][:1]; PAL={k:np.array(v) for k,v in PAL.items()}
# ---- air that nobody can reach is filled, rock that hangs free in the air goes ----
g3=np.stack(np.meshgrid(*[LO[i]+np.arange(N[i])*STEP for i in range(3)],indexing='ij'),-1); INS=np.concatenate([inside(g3[i].reshape(-1,3)).reshape(N[1],N[2])[None] for i in range(N[0])]); GX=(abs(g3[...,0])<18)&(g3[...,1]>9)&(g3[...,1]<30)&(g3[...,2]>200)&(g3[...,2]<350)
air=(G<0)|(INS>0)|GX; lab,k=nd.label(air); main=lab[tuple(((V(0,60,0)-LO)/STEP).round().astype(int))]; lost=(lab!=main)&air; G[lost]=np.maximum(G[lost],1.); log('pockets of air closed',k-1)
lab,k=nd.label(~air|lost); big=np.argmax(np.bincount(lab.ravel())[1:])+1; loose=(lab>0)&(lab!=big); G[loose&(G>=0)]=-1.; log('loose rocks gone',k-1)
FREE=np.minimum(G,-INS); FREE[GX]=np.minimum(FREE[GX],-8)
# every hall and every way must be reached by somebody who needs 9 metres of room
lab,k=nd.label((G<-3.)|(INS>4.5)|GX); main=lab[tuple(((V(0,60,0)-LO)/STEP).round().astype(int))]; probe=lambda p: main in np.unique(lab[tuple(slice(int(a),int(a)+3) for a in (V(*p)-LO)/STEP-1)])
for h in HALLS: assert probe((h[1],h[3]+28,h[2])) or probe((h[1]+20,h[3]+28,h[2]+20)),h[0]
assert probe((SHAFT[0],60,SHAFT[1])) and probe((SHAFT[0],200,SHAFT[1]))
for t,w in zip(TUN,WAYS):
    bad=[tuple(q.round()) for q in w[::4] if not probe(q+V(0,5.5 if t[4] else 0,0))]; 
    if bad: print('   narrow:',t[0],len(bad),bad[:3])
log('all halls and ways are joined')
# ---- the rock of the new caves ----
v,t,_,_=marching_cubes(G.astype(np.float32),0.); v=v*STEP+LO; n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); c=v[t].mean(1); n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]
if (at(G,c+n)-at(G,c-n)).mean()>0: t=t[:,::-1]
g=(v-LO)/STEP; nod=np.round(g); by=abs(g-nod).max(1)<.36; k=np.where(by,(nod@V(1,N[0]+2,(N[0]+2.)*(N[1]+2))).astype(np.int64),-1-np.arange(len(v)))        # corners close to the same knot become one: half as many sides, and it stays closed
u,i=np.unique(k,return_inverse=True); w=np.zeros((len(u),3)); np.add.at(w,i,v); v=w/np.bincount(i)[:,None]; t=i[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
e=np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1); _,k=np.unique(e,axis=0,return_counts=True); assert (k%2==0).all(),'open edges'; v,t,_=trisel(v,t)
v,t=clip(v,t,1.2-inside(v)); log('rock',len(v),'corners',len(t),'sides'); DEEP=(v,t)
# ---- the walls, ceilings and floors of the two halls ----
def refine(v,t,most):                                     # every edge that is too long is halved, always at its middle, so neighbours fit
    v,i=np.unique(np.round(v*64)/64,axis=0,return_inverse=True); t=i.reshape(-1)[t]
    while 1:
        t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]; a=v[t]; b=a[:,[1,2,0]]; L=np.linalg.norm(b-a,axis=2); lim=most(((a+b)/2).reshape(-1,3)).reshape(-1,3); q=np.where(L>lim,np.round(L,3),0); j=np.argmax(q,1); cut=q.max(1)>0
        if not cut.any(): return trisel(v,t)[:2]
        k=t[cut]; j=j[cut]; r=np.arange(len(k)); A,B,C=k[r,j],k[r,(j+1)%3],k[r,(j+2)%3]; m=np.round((v[A]+v[B])*32)/64; u=np.concatenate([v,m]); M=len(v)+r; u,i=np.unique(u,axis=0,return_inverse=True); i=i.reshape(-1); t=i[np.concatenate([t[~cut],np.stack([A,M,C],1),np.stack([M,B,C],1)])]; v=u
near=lambda p: np.where(abs(at(G,p))<5,4.0,1e9)
ceil=lambda p: (p[:,1]>112)&(at(G,p)>7)
v,t=refine(WV,WT[30],lambda p: np.minimum(near(p),np.where(ceil(p),13.,np.where(p[:,1]>60,9.5,7.5)))); n,_=normals(v,t)
gate=(abs(v[:,0])<34)&(v[:,2]>190)&(v[:,2]<365)&(v[:,1]<52)|(v[:,2]>838)&(abs(v[:,0]-15)<60)|(v[:,2]<-262)&(abs(v[:,0])<45)&(v[:,1]<45)
amp=sm(6,24,v[:,1])*np.where(gate,0,1)*sm(5,18,at(G,v))*np.where(v[:,1]>112,.55,1); rid=(1-abs(noise(v*V(1,.45,1),34.,61,2)))**2*5.2+(1-abs(noise(v,13.,71,2)))**2*2.2; v=v+n*(amp*rid)[:,None]; SHELL=(v,t); log('halls',len(v),'corners',len(t),'sides')
def ground():
    v=[];t=[]
    for (cx,cz),R in zip(MID,RAD):
        rr=R[:,0].max()+14; m=int(2*rr/6.6)+2; a=np.linspace(-rr,rr,m); X,Z=np.meshgrid(a+cx,a+cz,indexing='ij'); X=X+rg.uniform(-1.3,1.3,X.shape); Z=Z+rg.uniform(-1.3,1.3,Z.shape); p=np.stack([X,np.zeros_like(X)+.02,Z],-1).reshape(-1,3); i=np.arange(m*m).reshape(m,m); a,b,c,d=i[:-1,:-1].ravel(),i[1:,:-1].ravel(),i[1:,1:].ravel(),i[:-1,1:].ravel(); q=np.concatenate([np.stack([a,c,b],1),np.stack([a,d,c],1)]); e=p[q].mean(1); s=e.copy(); s[:,1]=2; ok=(inside(s)>-3.5)|(abs(e[:,0])<32)&(e[:,2]<-262)|(abs(e[:,0]-12)<48)&(e[:,2]>845); q=q[ok]; p,q,_=trisel(p,q); t.append(q+sum(map(len,v))); v.append(p)
    return np.concatenate(v),np.concatenate(t)
FLOOR=ground(); _,k=normals(*FLOOR); assert (k[:,1]>0).all(); log('floors',len(FLOOR[1]))
rest=[(WV[WT[k]],m) for k,m in((31,'brick'),(32,'floor'),(33,'brick'),(34,'planks'))]
# ---- crystals ----
LIGHTS=[]                                                 # where, colour, how strong, how far
class Gems(Tri):
    def face(s,q,ax,col,b,u):                             # q: corners; b: how bright each corner is; u: where across the picture
        q=np.asarray(q,float); n=np.cross(q[1]-q[0],q[2]-q[0]); n/=max(np.linalg.norm(n),1e-9); L=.70+.34*(n@V(.36,.80,.30))+rg.normal()*.05; k=int(rg.integers(8)); h=q@ax*.07+rg.random(); h=h-math.floor(h.min()); m=len(q); b=np.asarray(b)[:,None]; w=.18+.42*np.clip(b-.7,0,1); c=(col*(1-w)+w)*(col*.35+.65)*L*b*1.95
        s.add(q,[(0,i,i+1) for i in range(1,m-1)],c,np.stack([(k+.02+.96*np.asarray(u))/8,h],1))
def prism(B,base,ax,L,r,col,k=5,start=.92,cut=True,foot=0.,glow=1.):
    ax=ax/np.linalg.norm(ax); a=np.cross(ax,V(0,1,0) if abs(ax[1])<.9 else V(1,0,0)); a/=np.linalg.norm(a); b=np.cross(ax,a); an=np.sort((np.arange(k)+rg.uniform(-.25,.25,k))/k*2*math.pi)+rg.uniform(0,6); ra=r*rg.uniform(.82,1.12,k); C=np.stack([np.cos(an)*ra,np.sin(an)*ra],1); base=np.asarray(base,float)-ax*foot
    R=lambda c,h: base+c[:,:1]*a+c[:,1:]*b+ax*np.asarray(h).reshape(-1,1); tip=min(L*.45,r*rg.uniform(1.4,2.8)); sh=C@rg.uniform(-.5,.5,2); hs=[(0,start)]
    if L>r*14:
        for h in np.sort(rg.uniform(.2,.75,2)): s0=hs[-1][1]; hs+=[(h,s0),(h+.003,s0*rg.uniform(.90,.96))]
    rs=[R(C*s,np.full(k,h*L)) for h,s in hs]+[R(C*hs[-1][1]*.97,L-tip+sh)]; br=[.62+.30*abs(2*h-1)**2 if L>r*14 else .62+.3*h for h,_ in hs]+[1.02 if cut else .9]
    for i0,(u,w) in enumerate(zip(rs[:-1],rs[1:])):
        if np.linalg.norm(u[0]-w[0])<.6 and L>r*14: 
            pass
        for i in range(k): j=(i+1)%k; B.face([u[i],u[j],w[j],w[i]],ax,col,[br[i0]*glow]*2+[br[i0+1]*glow]*2,(0,1,1,0))
    if cut:
        p=base+ax*L+a*rg.uniform(-.3,.3)*r+b*rg.uniform(-.3,.3)*r
        for i in range(k): j=(i+1)%k; B.face([rs[-1][i],rs[-1][j],p],ax,col,[1.02*glow,1.02*glow,1.3*glow],(0,1,.5))
class Box_(dict):
    def __missing__(s,k): s[k]=Gems(); return s[k]
OLD=Box_(); NEW=Box_(); HARD=Box_(); CELL=160.; key=lambda p,c=CELL: (int((p[0]+616)//c),0,int((p[2]+400)//c))
def pick(p,pal=None):
    if pal is None:
        a,b=noise(np.array([p]),130.,81)[0],noise(np.array([p]),90.,91)[0]; pal='violet' if a>.42 else 'teal' if a<-.5 else 'violet' if b>.62 else 'blue'
    c=PAL[pal]; return c[rg.integers(len(c))]*rg.uniform(.94,1.04)
def cluster(B,p,n,size,cnt,pal=None,fat=1.):
    n=n/np.linalg.norm(n); a=np.cross(n,V(0,1,0) if abs(n[1])<.9 else V(1,0,0)); a/=np.linalg.norm(a); b=np.cross(n,a); col=pick(p,pal)
    for i in range(cnt): f=i/max(cnt-1,1); d=f**.8*size*.6; w=rg.uniform(0,6.28); o=a*math.cos(w)*d+b*math.sin(w)*d; l=size*(1-f*.7)*rg.uniform(.65,1.1); prism(B,p+o,n+o/size*rg.uniform(.7,1.4)+rg.normal(size=3)*.08,l,l*rg.uniform(.10,.17)*fat,col if rg.random()<.75 else pick(p,pal),foot=size*.12,glow=rg.uniform(.9,1.12))
    LIGHTS.append((*(p+n*size*.45),*col,.34+.055*size,8+size*2.6))
def pillar(B,x,z,r0,top,col):
    r=r0*rg.uniform(.92,1.04); lean=rg.normal(size=2)*.35; bot=V(x-lean[0],-2,z-lean[1]); up=V(x+lean[0],top+2,z+lean[1]); ax=up-bot; L=np.linalg.norm(ax); ax/=L; prism(B,bot,ax,L,r,col,k=int(rg.integers(6,8)),cut=False)
    ring=lambda: (lambda w: V(math.cos(w),0,math.sin(w)))(rg.uniform(0,6.28))
    for i in range((0,1,2,1)[rg.integers(4)]): o=ring()*r*rg.uniform(.45,.62); u=rg.random()<.6; prism(B,(bot if u else up)+o,ax if u else -ax,L*rg.uniform(.25,.7),r*rg.uniform(.5,.68),col)
    for i in range(int(rg.integers(1,3))): o=ring(); l=rg.uniform(3.5,6); prism(B,bot+ax*L*rg.uniform(.1,.7)+o*r*.4,o*rg.uniform(.3,.6)+V(0,rg.choice([1,1,-1]),0),l,l*rg.uniform(.09,.13),pick(V(x,40,z)))
    for i in range(int(rg.integers(5,8))): d=r*rg.uniform(.7,2.); o=ring()*d; l=max(1.5,(r*3.9-d*.95)*rg.uniform(.65,1.25)); prism(B,V(x,0,z)+o,o/r*rg.uniform(.10,.35)+V(0,1,0),l+.8,l*rg.uniform(.14,.21),col if rg.random()<.7 else pick(V(x,9,z)),foot=.8,glow=1.1)
    for i in range(int(rg.integers(3,6))): o=ring(); a=bot+ax*(top*rg.uniform(.68,.84)+2)+o*r*.4; e=a+o*rg.uniform(5,17); e[1]=top+2; prism(B,a,e-a,np.linalg.norm(e-a),rg.uniform(1.1,2.2),col,start=.55,cut=False)
    for i in range(int(rg.integers(0,3))): o=ring()*rg.uniform(4,16); l=rg.uniform(7,17); prism(B,V(x,top+1,z)+o,V(rg.normal()*.1,-1,rg.normal()*.1),l,l*rg.uniform(.08,.12),pick(V(x,90,z)))
    LIGHTS.append((x,5.,z,*col,.62,19.)); LIGHTS.append((x,top*.9,z,*col,.42,26.))
for h,f in enumerate(('Columns1.npy','Columns2.npy')):
    for x,z,y0,y1,rx,*_ in np.load(os.path.join(COLS,f)): pillar(OLD[key((x,0,z))+(h,)],x,z,rx,y1,pick(V(x,20,z)))
v,t=SHELL; n,k=normals(v,t); ar=np.linalg.norm(k,axis=1); c=v[t].mean(1); wall=(c[:,1]<108)&(at(G,c)>14)&~((abs(c[:,0])<40)&(c[:,2]>190)&(c[:,2]<365))&~((c[:,2]>838)&(abs(c[:,0]-15)<62)); idx=np.where(wall)[0]; m=0
for i in rg.choice(idx,150,p=ar[idx]/ar[idx].sum()):
    p=c[i]; nn=k[i]/ar[i]+V(0,rg.uniform(-.1,.5),0); size=rg.choice([4.5,7,11],p=[.4,.4,.2]); cluster(OLD[key(p)+(int(p[2]>280),)],p-nn*.3,nn,size,int(rg.integers(4,8)))
# the same in the new caves: on every kind of side, more of them where it is wide, and every place has its own colours
v,t=DEEP; n,k=normals(v,t); ar=np.linalg.norm(k,axis=1); c=v[t].mean(1); fn=k/np.maximum(ar,1e-9)[:,None]
def tone(p):
    best=min(((math.hypot((p[0]-h[1])/h[4],(p[2]-h[2])/h[5])+(abs(p[1]-h[3]-20)>70)*3,h[7]) for h in HALLS))
    if best[0]<1.35 or rg.random()<1/(best[0]*best[0]): return best[1]
    return ('blue','teal','ice','violet','rose')[int((noise(np.array([p]),110.,83)[0]+1)*2.49)]
for tn_,w in zip(TUN,WAYS):                                 # two big groups beside every opening, so it is seen from far away
    for q in (w,w[::-1]):
        if inside(q[:1])[0]<0 or not tn_[4]: continue
        i=np.argmin(abs(inside(q)-1.)); p=q[i]; d=q[min(i+6,len(q)-1)]-p; d[1]=0; d/=np.linalg.norm(d); s_=V(-d[2],0,d[0]); pal=min(HALLS,key=lambda h: math.hypot(h[1]-p[0],h[2]-p[2]))[7]
        for e in(-1,1):
            f=p+s_*e*rg.uniform(13.5,15.5)-d*2.5; f[1]=0; cluster(NEW[key(f,104.)+(0,)],f,V(0,1,0)-d*.35+s_*e*.25,rg.uniform(10,13),7,pal,1.15); LIGHTS.append((*(f+V(0,9,0)-d*4),*PAL[pal][0],.9,30.))
walk=np.concatenate([w+V(0,5 if q[4] else 0,0) for w,q in zip(WAYS,TUN)]); mouth=inside(c)>-7; got=[]
for i in rg.choice(np.where(~mouth)[0],5200,p=ar[~mouth]/ar[~mouth].sum()):
    p,nn=c[i],fn[i]
    if any(np.linalg.norm(p-q)<g for q,g in got[-400:]) : continue
    if nn[1]>.8 and rg.random()<.55 and np.min(np.linalg.norm(walk-p,axis=1))<8: continue      # not in the middle of a way
    if any(math.hypot(p[0]-x,p[2]-z)<w*.9 and p[1]<6 for x,z,w,*_ in PONDS): continue
    room=-at(G,(p+nn*9)[None])[0]; size=rg.choice([3.2,5.,8.],p=[.4,.4,.2]) if room>5 else rg.choice([2.2,3.4])
    got.append((p,17+size*1.5)); cluster(NEW[key(p,104.)+(int(p[1]//100),)],p-nn*.3,nn+V(0,rg.uniform(0,.4),0) if nn[1]>-.5 else nn,size,int(rg.integers(4,7)),tone(p))
def hit(p,d,far=200):                                     # the wall in that direction
    s=np.arange(0,far,.5)[:,None]; q=p+d*s; g=at(G,q); i=np.argmax(g>=0); return q[i] if g[i]>=0 else None
m=0
for nm,cx,cz,f,rx,rz,h,pal in HALLS:                      # crystals as thick as a house, to hook on: these are hard
    for i in range(40):
        w=rg.uniform(0,6.28); d=rg.uniform(.35,.95); p=V(cx+math.cos(w)*rx*d,f+14,cz+math.sin(w)*rz*d)
        if at(G,p[None])[0]>-7 or any(math.hypot(p[0]-q[0],p[2]-q[2])<24 for q in got if len(q)==3) or min(np.hypot(walk[:,0]-p[0],walk[:,2]-p[2]))<13 or any(math.hypot(p[0]-x,p[2]-z)<ww+4 for x,z,ww,*_ in PONDS): continue
        q=hit(p,V(0,-1,0))
        if q is None: continue
        ax=V(rg.normal()*.35,1,rg.normal()*.35); L=rg.uniform(20,38); r=rg.uniform(2.,3.4); b=HARD[key(p,208.)+(int(p[1]//100),)]; col=pick(p,pal); prism(b,q,ax,L,r,col,k=6,foot=3.); prism(b,q+V(r,0,0),ax+V(.5,0,.2),L*.55,r*.7,pick(p,pal),k=6,foot=3.); prism(b,q-V(r,0,r)*.6,ax+V(-.4,0,-.5),L*.4,r*.6,col,foot=3.); LIGHTS.append((*(q+V(0,7,0)),*col,1.05,34.)); got.append((q[0],0,q[2])); m+=1
        if sum(len(x)==3 for x in got)>=6*(1+[h[0] for h in HALLS].index(nm)): break
got2=[g for g in got if len(g)==3]; log('crystals: groups',len(got)-len(got2),'giants',m,'sides old',sum(len(np.concatenate(g.t)) for g in OLD.values()),'new',sum(len(np.concatenate(g.t)) for g in NEW.values()),'lights',len(LIGHTS))
# ---- light on the rock ----
LIGHTS+=[(x,y+4.5,z,1.,.68,.34,.9,17.) for x,z,y in((384,-60,.5),(384,618,3.4),(-478,72,.6),(-470,612,.6),(-66,300,150.6),(412,303,3.4),(0,-333,38.5))]; LI=np.array(LIGHTS)
@njit(parallel=True)
def lit(P,Nn,L,start,ids,cs,lo,G,glo,step):
    o=np.zeros((len(P),3))
    for i in prange(len(P)):
        cx,cy,cz=int((P[i,0]-lo[0])//cs),int((P[i,1]-lo[1])//cs),int((P[i,2]-lo[2])//cs); h=(cx*73856093^cy*19349663^cz*83492791)&65535
        for q in range(start[h],start[h+1]):
            l=L[ids[q]]; dx,dy,dz=l[0]-P[i,0],l[1]-P[i,1],l[2]-P[i,2]; d2=dx*dx+dy*dy+dz*dz; R=l[7]
            if d2>R*R*4: continue
            d=math.sqrt(d2)+1e-6; w=max(0.,.22+.78*(dx*Nn[i,0]+dy*Nn[i,1]+dz*Nn[i,2])/d); f=1-d/(2*R); a=l[6]*w*f*f*2.2/(1+d2/(R*R*.12)); 
            if a<.004: continue
            s=1.
            for k in range(1,6):                          # is there rock between
                u=k/6.; x=(P[i,0]+dx*u+Nn[i,0]-glo[0])/step; y=(P[i,1]+dy*u+Nn[i,1]-glo[1])/step; z=(P[i,2]+dz*u+Nn[i,2]-glo[2])/step; X,Y,Z=int(x+.5),int(y+.5),int(z+.5)
                if 0<=X<G.shape[0] and 0<=Y<G.shape[1] and 0<=Z<G.shape[2] and G[X,Y,Z]>1.2: s*=.45
            for c in range(3): o[i,c]+=l[3+c]*a*s*1.15
    return o
def light(P,Nn):
    cs=76.; lo=LO-cs*2; E={}
    for i,l in enumerate(LI):
        for a in range(int((l[0]-2*l[7]-lo[0])//cs),int((l[0]+2*l[7]-lo[0])//cs)+1):
            for b in range(int((l[1]-2*l[7]-lo[1])//cs),int((l[1]+2*l[7]-lo[1])//cs)+1):
                for c in range(int((l[2]-2*l[7]-lo[2])//cs),int((l[2]+2*l[7]-lo[2])//cs)+1): E.setdefault((a*73856093^b*19349663^c*83492791)&65535,set()).add(i)
    st=np.zeros(65537,np.int64); ids=[]
    for h in range(65536): ids+=sorted(E.get(h,())); st[h+1]=len(ids)
    return lit(P,Nn,LI,st,np.array(ids),cs,lo,FREE.astype(np.float32),LO,STEP)
def rock(v,n,kind):                                       # how the rock looks: light, corners, layers, stains, moss
    ao=np.zeros(len(v))
    for d in(3.,7.,14.): ao+=np.clip(-at(FREE,v+n*d,-d)/d,0,1)/3
    ao=.42+.58*sm(.15,.95,ao) if kind!='floor' else np.ones(len(v))
    L=light(v,n); amb=V(.50,.60,.77)*(1+.22*n[:,1:2]); 
    for nm,cx,cz,f,rx,rz,h,pal in HALLS: w=np.exp(-((v[:,0]-cx)/rx/1.05)**4-((v[:,2]-cz)/rz/1.05)**4-((v[:,1]-f-h/2)/h/.9)**4)[:,None]*.55; m=PAL[pal].mean(0); amb=amb*(1-w)+m*.60*w
    lay=noise(v*V(.25,1,.25)+noise(v,40.,41)[:,None]*V(0,7,0),7.,43,2); big=noise(v,48.,44,3); fine=noise(v,8.,45,2); wet=sm(.12,.55,noise(v*V(1,.16,1),10.,46,2)+.15*(1-abs(n[:,1]))) if kind!='floor' else sm(.1,.5,noise(v,30.,46,2))
    m=1+.20*lay+.30*big+.16*fine; moss=sm(.12,.5,noise(v,26.,47,3)+(.25*n[:,1]-.12 if kind!='floor' else -.06))*sm(-.2,.5,n[:,1]+.25)*(.75 if kind!='floor' else .5)
    C=(amb+L)*(ao*m)[:,None]; C*=(1-.38*wet)[:,None]*(1+wet[:,None]*V(-.02,.03,.08)); C=C*(1-moss[:,None])+C*moss[:,None]*V(.62,1.18,.60)
    return C
def flat(v,t,S,n):                                        # from which of three sides the picture lies on it. Corners between two sides are there twice
    q=n[t].sum(1); q*=V(1,1.12,1); ax=np.argmax(abs(q),1); 
    e=np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1); f=np.tile(np.arange(len(t)),3); o=np.lexsort((e[:,1],e[:,0])); e,f=e[o],f[o]; s=(e[1:]==e[:-1]).all(1); A,B=f[:-1][s],f[1:][s]
    for _ in range(6):                                    # small islands take the side of their neighbours
        cnt=np.zeros((len(t),3)); np.add.at(cnt,(A,ax[B]),1); np.add.at(cnt,(B,ax[A]),1); ax=np.where(cnt.max(1)>=2,np.argmax(cnt+np.eye(3)[ax]*.5,1),ax)
    k=t*3+ax[:,None]; u,i=np.unique(k,return_inverse=True); vi=u//3; a=u%3; p=v[vi]; uv=np.where((a==0)[:,None],p[:,[2,1]],np.where((a==1)[:,None],p[:,[0,2]],p[:,[0,1]]))/S; return vi,i.reshape(-1,3),uv,a
PIECES=[]                                                 # which map (0 both, 1 only the new look, 2 only Deep Caverns), picture, hard, corners, sides, colours, where the picture lies
def put(which,mat,hard,v,t,c,uv,cell,axis=None,cells3=False):
    m=v[t].mean(1); k=np.stack([((m[:,0]+616)//cell),(m[:,1]//100)*cells3,((m[:,2]+400)//cell)],1).astype(int); u,i=np.unique(k,axis=0,return_inverse=True); i=i.reshape(-1)
    for j in range(len(u)):
        q=t[i==j]; a,b,s=trisel(v,q); PIECES.append(dict(which=which,mat=mat,hard=hard,v=a,t=b,c=c[s],uv=uv[s],axis=None if axis is None else axis[s]))
v,t=DEEP; n,_=normals(v,t); C=rock(v,n,'deep'); vi,tt,uv,ax=flat(v,t,14.,n); put(2,'rock',1,v[vi],tt,C[vi],uv,104.,ax,True)
v,t=SHELL; n,_=normals(v,t); C=rock(v,n,'hall'); vi,tt,uv,ax=flat(v,t,14.,n)
g=at(G,v[vi]); open_=(g[tt].min(1)<4)&(at(G,v[t].mean(1))<9); m=v[vi][tt].mean(1); u,i=np.unique(np.stack([(m[:,0]+616)//CELL,(m[:,2]+400)//CELL],1),axis=0,return_inverse=True); i=i.reshape(-1); has=np.bincount(i,open_)>0; sp=has[i]       # squares of the halls that have an opening are there twice, with and without it
put(0,'rock',1,v[vi],tt[~sp],C[vi],uv,CELL,ax); put(1,'rock',1,v[vi],tt[sp],C[vi],uv,CELL,ax)
a=np.concatenate([v[vi],C[vi],uv,ax[:,None].astype(float)],1)
def clipall(a,t,f):                                       # like clip(), and the colours come along
    out=[]; nw=[a]; k=len(a); inn=f>=0; n=inn[t].sum(1); T=[t[n==3]]
    for w,q in((1,t[n==1]),(2,t[n==2])):
        if not len(q): continue
        i=np.argmax(inn[q]==(w==1),1); q=np.stack([q[np.arange(len(q)),(i+j)%3] for j in range(3)],1); A,B,D=q.T; x=a[A]+(a[B]-a[A])*(f[A]/(f[A]-f[B]))[:,None]; y=a[A]+(a[D]-a[A])*(f[A]/(f[A]-f[D]))[:,None]; X=k+np.arange(len(q)); Y=X+len(q); k+=2*len(q); nw+=[x,y]; T+=[np.stack([A,X,Y],1)] if w==1 else [np.stack([X,B,D],1),np.stack([X,D,Y],1)]
    a=np.concatenate(nw); u,i=np.unique(np.round(a*500).astype(np.int64),axis=0,return_inverse=True); t=i.reshape(-1)[np.concatenate(T)]; return u/500.,t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
b,tb=clipall(a,tt[sp],g+.6); put(2,'rock',1,b[:,:3],tb,b[:,3:6],b[:,6:8],CELL,np.round(b[:,8]).astype(int)); log('openings',int(open_.sum()),'sides, squares',int(has.sum()))
v,t=FLOOR; n=np.zeros_like(v); n[:,1]=1; C=rock(v,n,'floor')*.92; put(0,'floor',0,v,t,C,v[:,[0,2]]/11.,264.,np.ones(len(v),int))
for q,m in rest:
    p=q.reshape(-1,3); t=np.arange(len(p)).reshape(-1,3); fnn=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]); ok=np.linalg.norm(fnn,axis=1)>1e-5; fnn/=np.maximum(np.linalg.norm(fnn,axis=1),1e-9)[:,None]; nn=np.repeat(fnn,3,0); C=(light(p,nn)*.8+V(.55,.55,.62)*(.8+.3*nn[:,1:2]))*1.45; vi,tt,uv,ax=flat(p,t[ok],5. if m!='floor' else 11.,nn); put(0,m,1,p[vi],tt,C[vi],uv,1e5,ax)
for D,w,h in((OLD,0,0),(NEW,2,0),(HARD,2,1)):
    for k,b in sorted(D.items()): v,t,c,uv=b.all(); PIECES.append(dict(which=w,mat='gem',hard=h,v=v,t=t,c=c,uv=uv,axis=None))
# ---- water that shines a little, mist over it, and rays of light ----
def disc(x,z,a,b,y,rings,seg,f): 
    w=np.arange(seg)/seg*2*math.pi; v=[(x,y,z)]; t=[]
    for j in range(1,rings+1): v+=[(x+math.cos(q)*a*j/rings,y,z+math.sin(q)*b*j/rings) for q in w]
    for i in range(seg): t.append((0,1+(i+1)%seg,1+i))
    for j in range(rings-1):
        for i in range(seg): p,q=1+j*seg+i,1+j*seg+(i+1)%seg; t+=[(p,q,p+seg),(q,q+seg,p+seg)]
    v=np.array(v,float); return v,np.array(t),np.array([f(np.hypot((p[0]-x)/a,(p[2]-z)/b)) for p in v])
for x,z,a,b,y in PONDS: v,t,c=disc(x,z,a*1.22,b*1.22,y,6,28,lambda r: V(.20,.62,.74)*(1.05-.35*r)); PIECES.append(dict(which=2,mat='water',hard=0,v=v,t=t,c=c,uv=v[:,[0,2]]/13.,axis=None))
w=WV[WT[36]]; lo,hi=w.reshape(-1,3).min(0)-V(5,0,0),w.reshape(-1,3).max(0)+V(5,0,0); X,Z=np.meshgrid(np.linspace(lo[0],hi[0],9),np.linspace(lo[2],hi[2],8),indexing='ij'); v=np.stack([X,X*0+lo[1],Z],-1).reshape(-1,3); i=np.arange(72).reshape(9,8); a,b,c,d=i[:-1,:-1].ravel(),i[1:,:-1].ravel(),i[1:,1:].ravel(),i[:-1,1:].ravel(); t=np.concatenate([np.stack([a,c,b],1),np.stack([a,d,c],1)]); PIECES.append(dict(which=0,mat='water',hard=0,v=v,t=t,c=np.tile(V(.17,.50,.66),(72,1)),uv=v[:,[0,2]]/13.,axis=None))
AIRY=Gems.__new__(Gems); 
def rays(which,x,z,y0,y1,r,col,many,b=None):                     # rays that fall through holes in the ceiling: thin sheets, seen from both sides, brightest at the top
    one=b is None; b=b or Tri()
    for i in range(many):
        w=rg.uniform(0,3.14); o=V(rg.normal()*r*.8,0,rg.normal()*r*.8); dr=V(rg.normal()*5,0,rg.normal()*5); wd=rg.uniform(.35,.8)*r; s=V(math.cos(w),0,math.sin(w)); T=V(x,y1,z)+o; F=V(x,y0,z)+o*1.4+dr; p=[T-s*wd*.6,T+s*wd*.6,F+s*wd*1.5,F-s*wd*1.5]
        m=[(p[0]+p[3])/2,(p[1]+p[2])/2]; q=np.array([p[0],p[1],m[1],m[0],p[2],p[3]]); c=np.array([.16,.16,.10,.10,0,0])[:,None]*np.asarray(col)*rg.uniform(.7,1.1); uv=np.array([(0,.02),(1,.02),(1,.5),(0,.5),(1,.98),(0,.98)])*V(.46,1)+V(.02,0); f=np.array([(0,1,2),(0,2,3),(3,2,4),(3,4,5)]); b.add(q,f,c,uv); b.add(q,f[:,::-1],c,uv)
    if one: v,t,c,uv=b.all(); PIECES.append(dict(which=which,mat='air',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
for h,(cx,cz) in enumerate(MID):
    b=Tri()
    for i in range(4): w=i*1.57+h*.8+.4; x,z=cx+math.cos(w)*rg.uniform(70,150),cz+math.sin(w)*rg.uniform(70,150); rays(0,x,z,2,111,8,(.62,.82,1.),5,b)
    v,t,c,uv=b.all(); PIECES.append(dict(which=0,mat='air',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
for nm,cx,cz,f,rx,rz,h,pal in HALLS: rays(2,cx+rx*.15,cz-rz*.1,f+2,f+h*.95,8,PAL[pal].mean(0)*.75+.25,5)
rays(2,SHAFT[0],SHAFT[1],3,215,9,(.55,.78,1.),7)
def mist(which,x,z,a,y,col):                              # flat clouds just over the water
    b=Tri()
    for i in range(3): r=a*rg.uniform(.7,1.); o=V(rg.normal()*a*.3,i*1.4,rg.normal()*a*.3); q=V(x,y+1.2,z)+o+np.array([(-r,0,-r),(r,0,-r),(r,0,r),(-r,0,r)]); uv=np.array([(0,0),(1,0),(1,1),(0,1)],float); f=np.array([(0,1,2),(0,2,3)]); c=np.tile(np.asarray(col)*.13,(4,1)); uv=uv*V(.46,.96)+V(.52,.02); b.add(q,f,c,uv); b.add(q,f[:,::-1],c,uv)
    v,t,c,uv=b.all(); PIECES.append(dict(which=which,mat='air',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
for x,z,a,b,y in PONDS: mist(2,x,z,a,y,(.5,.85,.95))
mist(0,-2,262,22,7.4,(.45,.7,.95))
# ---- stations with gas and blades: a table, two bottles, a sign of amber light ----
def ground(x,y,z):
    s=np.arange(0,60,.1); q=np.stack([np.full(600,float(x)),y-s,np.full(600,float(z))],1); f=field(q); i=np.argmax(f>=0); assert f[0]<-.5 and i,(x,y,z,f[0]); return q[i,1]
FILL=[(x,ground(x,y,z),z,a) for x,y,z,a in((384,10,-60,40),(384,12,618,120),(-478,10,72,200),(-470,10,612,30),(-66,160,300,90),(412,12,303,0),(0,46,-333,0))]
def block(b,o,a,lo,hi,col,k=1.):                            # a box, turned by a
    c,s=math.cos(a),math.sin(a); q=np.array([(x,y,z) for x in(lo[0],hi[0]) for y in(lo[1],hi[1]) for z in(lo[2],hi[2])],float); m=(q[0]+q[7])/2
    for ids,L in(((0,1,3,2),.8),((4,6,7,5),.9),((0,4,5,1),.5),((2,3,7,6),1.1),((0,2,6,4),.75),((1,5,7,3),.85)):
        f=q[list(ids)]; n=np.cross(f[1]-f[0],f[2]-f[0]); f=f[::-1] if n@(f.mean(0)-m)<0 else f; e=f[1]-f[0]; g=f[3]-f[0]; uv=np.array([(0,0),(np.linalg.norm(e),0),(np.linalg.norm(e),np.linalg.norm(g)),(0,np.linalg.norm(g))])/2.2; w=np.stack([f[:,0]*c-f[:,2]*s,f[:,1],f[:,0]*s+f[:,2]*c],1)+o; b.add(w,[(0,1,2),(0,2,3)],np.tile(np.asarray(col)*L*k,(4,1)),uv)
for x,y,z,a in FILL:
    b=Tri(); o=V(x,y-.1,z); a=math.radians(a); w=(1.25,1.05,.85)
    block(b,o,a,(-1.3,.75,-.6),(1.3,.9,.6),w); [block(b,o,a,(e-.09,0,f-.09),(e+.09,.8,f+.09),w,.8) for e in(-1.15,1.15) for f in(-.45,.45)]; block(b,o,a,(-1.9,0,-.4),(-1.4,1.5,.1),(.55,.75,.85)); block(b,o,a,(1.4,0,-.4),(1.9,1.5,.1),(.55,.75,.85)); block(b,o,a,(-.08,.8,-.6),(.08,3.2,-.44),w); [block(b,o,a,(-.9+i*.3,.9,-.3),(-.84+i*.3,1.02,.5),(1.5,1.6,1.7)) for i in range(7)]
    v,t,c,uv=b.all(); PIECES.append(dict(which=2,mat='planks',hard=0,v=v,t=t,c=c,uv=uv,axis=None)); g=NEW['fill',x]; prism(g,o+V(0,3.15,-.0)+V(-math.sin(a),0,math.cos(a))*-.52,V(0,1,0),1.5,.34,PAL['amber'][0],glow=1.4); v,t,c,uv=g.all(); PIECES.append(dict(which=2,mat='gem',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
mats={}; 
for p in PIECES: k=(p['which'],p['mat'],p['hard']); q=mats.setdefault(k,[0,0,0]); q[0]+=1; q[1]+=len(p['v']); q[2]+=len(p['t'])
for k,q in sorted(mats.items()): log(k,'pieces %d corners %d sides %d'%tuple(q))
pickle.dump(dict(pieces=PIECES,lights=LI,fill=FILL),open(OUT+'/caves.pkl','wb')); np.save(OUT+'/FREE.npy',FREE)
