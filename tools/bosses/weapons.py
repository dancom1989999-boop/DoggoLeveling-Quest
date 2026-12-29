# New weapons for the Warhammer Titan: hammer, spear, whip and sword in one shape that changes from one into the other, like the game's own one. And the lash.
import numpy as np,math,cv2,pickle
from scipy.spatial import cKDTree
V=[];F=[];U=[];K=[]          # corners, triangles, picture places, which part
def quad(a,b,c,d,k):
    i=len(V); V.extend([a,b,c,d]); F.extend([(i,i+1,i+2),(i,i+2,i+3)]); K.extend([k]*4)
def tri(a,b,c,k): i=len(V); V.extend([a,b,c]); F.append((i,i+1,i+2)); K.extend([k]*3)
def loft(rings,k,cap0=True,cap1=True):
    """rings: lists of points with the same count, one after the other. Every face is flat, like cut crystal."""
    rings=[np.array(r,float) for r in rings]; n=len(rings[0])
    f0,v0=len(F),len(V)
    for a,b in zip(rings[:-1],rings[1:]):
        for i in range(n): j=(i+1)%n; quad(a[i],a[j],b[j],b[i],k)
    for r,on,s in((rings[0],cap0,1),(rings[-1],cap1,-1)):
        if on:
            c=r.mean(0)
            for i in range(n): j=(i+1)%n; tri(c,r[j],r[i],k) if s>0 else tri(c,r[i],r[j],k)
    c=np.mean(V[v0:],0)
    if sum(np.dot(V[x]-c,np.cross(V[y]-c,V[z]-c)) for x,y,z in F[f0:])<0: F[f0:]=[(x,z,y) for x,y,z in F[f0:]]      # faces look outside
def ring(y,rx,rz,n,turn=0,off=(0,0)): a=np.arange(n)*2*math.pi/n+turn; return np.stack([off[0]+rx*np.cos(a),np.full(n,y),off[1]+rz*np.sin(a)],1)
def shard(at,way,size,wide,k,n=4,seed=0):
    way=np.array(way,float); way/=np.linalg.norm(way); s=np.cross(way,[.31,.2,.93]); s/=np.linalg.norm(s); t=np.cross(way,s); a=np.arange(n)*2*math.pi/n+seed; at=np.array(at,float)
    r=lambda d,w:[at+way*d+(s*math.cos(x)+t*math.sin(x))*w for x in a]
    loft([r(-.12*size,wide*.7),r(.3*size,wide),r(.98*size,wide*.05)],k)
def shaft(k,y0,y1,r):
    R=[]; n=8; ys=[y0,y0+.25,y0+.32,y0+.62,y0+.7]+list(np.linspace(y0+1.2,y1-1,11)); rs=[r*.8,r*1.75,r*1.9,r*1.75,r*1.05]+[r*(1+.10*math.sin(i*1.9)) for i in range(11)]
    for i,(y,x) in enumerate(zip(ys,rs)): R.append(ring(y,x,x,n,y*.32))
    R.append(ring(y1,r,r,n,y1*.32)); loft(R,k)
def collar(k,y,r,h=.32,n=8): loft([ring(y-h/2,r*.82,r*.82,n),ring(y-h*.3,r,r,n),ring(y+h*.3,r,r,n),ring(y+h/2,r*.82,r*.82,n)],k)
SH,HA,SP,WH,SW=range(5); rng=np.random.default_rng(4)
# the shaft of hammer and spear
shaft(SH,-10.2,9.9,.20); shard([0,-10.1,0],[0,-1,0],.75,.24,SH,5)
for y in(-3.2,3.2): collar(SH,y,.31)
for y in(-2.6,-2.0,2.0,2.6): collar(SH,y,.265,.18)
# the hammer: two heads out of one block, plates over the edges, a crown of teeth on each face
hy=10.55
def side(s):
    def r(z,a,n=8): t=np.arange(n)*2*math.pi/n+math.pi/n; p=np.stack([a*np.cos(t),hy+a*1.02*np.sin(t),np.full(n,z*s)],1); return p if s>0 else p[::-1]
    prof=[(.0,.62),(.42,.62),(.50,.88),(.82,.90),(.92,.70),(1.12,.66),(1.22,.76),(1.62,.76),(1.72,.66),(1.90,.68),(2.02,.90),(2.52,.94),(2.62,.80),(2.66,.52)]
    loft([r(z,a) for z,a in prof][::-1],HA,True,False)
    for i in range(8):
        a=i*math.pi/4+math.pi/8; c,d=math.cos(a),math.sin(a); shard([.68*c,hy+.70*d,2.50*s],[.10*c,.10*d,s],.74+.16*(i%2),.20,HA,4,a)
    shard([0,hy,2.5*s],[0,0,s],.62,.30,HA,5)
    for i,(a,z) in enumerate([(1.1,1.1),(2.0,1.4),(4.3,1.2),(5.2,1.5)]): shard([.6*math.cos(a),hy+.6*math.sin(a),z*s],[math.cos(a),math.sin(a),.55*s],.55,.14,HA,4,a)
side(1); side(-1)
collar(HA,9.35,.42,.5); collar(HA,9.72,.34,.22); shard([0,hy+.55,0],[0,1,0],1.0,.30,HA,5)
for z in(-.34,.34): shard([0,hy+.5,z],[0,1,z*1.1],.62,.17,HA,4)
# the spear: a long blade with an edge, with barbs of crystal below it
def blade(k,secs,mid=0):
    """secs: y, half width, half thickness, how far the ridge is flat"""
    R=[]
    for y,w,t,f in secs: R.append([[t,y,f],[t*.35,y,w*.82],[0,y,w],[-t*.35,y,w*.82],[-t,y,f],[-t,y,-f],[-t*.35,y,-w*.82],[0,y,-w],[t*.35,y,-w*.82],[t,y,-f]][::-1])
    loft(R,k)
blade(SP,[(4.9,.24,.24,.06),(5.5,.52,.25,.08),(6.2,.74,.24,.10),(7.0,.66,.22,.09),(8.4,.56,.20,.08),(9.8,.44,.17,.06),(11.0,.27,.12,.04),(12.0,.02,.01,.004)])
for i in range(10):
    s=1 if i%2 else -1; y=2.2+.36*i; shard([.10*math.cos(i*2.1),y,.13*s],[.5*math.cos(i*2.1),.95 if i>3 else -.75,.85*s],.75+.12*(i%3),.13,SP,4,i)
collar(SP,4.75,.40,.4); collar(SP,4.2,.32,.22)
# the whip: only the grip, with a claw the lash comes out of
loft([ring(y,r,r,8,y*.5) for y,r in[(-1.24,.12),(-1.12,.27),(-.92,.28),(-.82,.19),(-.3,.21),(.3,.19),(.9,.21),(1.5,.20),(1.72,.38),(2.0,.52),(2.2,.42),(2.35,.24)]],WH)
for i in range(6): a=i*math.pi/3; shard([.34*math.cos(a),1.95,.34*math.sin(a)],[.45*math.cos(a),1,.45*math.sin(a)],.95,.15,WH,4,a)
# the sword
loft([ring(y,r*.8,r,8,y*.4) for y,r in[(-2.97,.05),(-2.8,.30),(-2.5,.36),(-2.3,.22),(-1.4,.25),(-.4,.22),(.5,.25),(1.3,.23),(1.6,.30)]],SW)
loft([ring(y,a,b,8,math.pi/8) for y,a,b in[(1.55,.26,.55),(1.72,.36,.80),(2.05,.36,.80),(2.25,.24,.60)]],SW)
for s in(1,-1):
    shard([0,1.9,.45*s],[0,.28,s],1.62,.24,SW,5); shard([0,1.75,.35*s],[0,-.45,s],.95,.17,SW,4); shard([0,2.1,.3*s],[0,1.4,s],.95,.17,SW,4)
blade(SW,[(2.1,.40,.17,.10),(2.7,.62,.17,.12),(4.0,.54,.16,.11),(5.6,.58,.155,.11),(8.0,.52,.15,.10),(10.5,.55,.14,.10),(13.0,.47,.13,.09),(15.2,.42,.11,.07),(16.8,.27,.08,.04),(17.95,.01,.005,.002)])
V=np.array(V);F=np.array(F);K=np.array(K)
def flat(V,F):
    n=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); N=np.zeros_like(V); [np.add.at(N,F[:,i],n) for i in range(3)]; return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def place(V,N):
    """Where the crystal picture lies: straight onto each flat face."""
    a=np.abs(N); u=np.where((a[:,0]>a[:,2])[:,None],V[:,[2,1]],V[:,[0,1]]); u=np.where(((a[:,1]>a[:,0])&(a[:,1]>a[:,2]))[:,None],V[:,[0,2]],u); return u/3.2
def outward(V,F,parts):
    """Turns a closed piece round if its faces look inside."""
    return F
N=flat(V,F); UV=place(V,N)
gone=lambda P,y:np.stack([P[:,0]*0,np.full(len(P),float(y)),P[:,2]*0],1)
def bent(P,k): s=P[:,1]; th=k*s; return np.stack([P[:,0],np.sin(th)/k-P[:,2]*np.sin(th),(1-np.cos(th))/k+P[:,2]*np.cos(th)],1)
def state(*on): return np.where(np.isin(K,on)[:,None],V,np.where((K==HA)[:,None],gone(V,9),gone(V,1)))
base=state(SH,HA); shapes={'HammerLeft':np.where(np.isin(K,[SH,HA])[:,None],bent(base,.069),base)-base,'HammerRight':np.where(np.isin(K,[SH,HA])[:,None],bent(base,-.069),base)-base,'Spear':state(SH,SP)-base,'Whip':state(WH)-base,'Sword':state(SW)-base}
SV,SF,SK=V,F,K
# ---- the spikes: his cocoon and his attacks out of the ground are fifteen of these ----
def fresh():
    global V,F,U,K
    V,F,U,K=[],[],[],[]
def done(scale): v,f,k=np.array(V),np.array(F),np.array(K); n=flat(v,f); return v,n,place(v*scale,n),f,k[f[:,0]]
fresh(); rs=np.random.default_rng(11)
def horn(a,b,r,n,turn,k,rings=5,seed=0,bump=.16):
    """A crystal from a to b: thick, a little twisted, with uneven edges, and a point that is cut at a slant."""
    a,b=np.array(a,float),np.array(b,float); d=b-a; L=np.linalg.norm(d); d/=L; s=np.cross(d,[.21,.13,.97]); s/=np.linalg.norm(s); t=np.cross(d,s); q=np.random.default_rng(seed); e=1+bump*q.uniform(-1,1,n); R=[]
    for f,w in zip(np.linspace(0,.80,rings),np.interp(np.linspace(0,.80,rings),[0,.18,.5,.8],[.92,1,.74,.40])): R.append([a+d*L*f+(s*math.cos(x+turn*f)+t*math.sin(x+turn*f))*r*w*e[i] for i,x in enumerate(np.arange(n)*2*math.pi/n)])
    R.append([a+d*L*(.93+.05*q.uniform(-1,1))+(s*math.cos(x+turn)+t*math.sin(x+turn))*r*.10*e[i] for i,x in enumerate(np.arange(n)*2*math.pi/n)]); loft(R,k)
horn([0,-.02,0],[0,2.0,0],.44,7,.55,0,6,3)
for i in range(7):
    a=i*2.4+.4; y=.10+.13*i; out=np.array([math.cos(a),0,math.sin(a)]); w=np.interp(y,[0,.36,1,1.6],[.42,.44,.32,.18]); horn(out*w*.45+[0,y,0],out*(w+.16+.05*(i%2))+[0,y+.62+.10*(i%3),0],.125-.007*i,5,.3,0,3,i+20)
SPIKE=done(6.)
# ---- the egg he hides in while his cocoon stands ----
C0=pickle.load(open('/tmp/bb/crystals0.pkl','rb')); fresh()
def egg(y,th,k=1.): h=(y+.35)/5.35; r=1.28*math.sin(math.pi*min(1,max(0,h))**.80)**.72*k; return np.array([r*math.cos(th)-.05,y,r*math.sin(th)+.08])
ys=np.linspace(-.30,4.92,9); n=10; loft([[egg(y,2*math.pi*i/n+(.31 if q%2 else 0),.90) for i in range(n)] for q,y in enumerate(ys)],1)             # the core, it glows between the plates
for row,(y0,y1,m,ph) in enumerate([(-.35,1.9,7,0.),(.95,3.35,8,.42),(2.35,4.65,7,.1),(3.7,5.35,5,.5)]):                                          # plates like the leaves of a bud
    for i in range(m):
        th=ph+2*math.pi*i/m; w=math.pi/m*.80; R=[]
        for f,ww in((0,.72),(.35,1.),(.72,.80),(1.,.06)):
            y=y0+(y1-y0)*f; lift=1.0+.10*f+.05*(row%2); R.append([egg(y,th-w*ww,lift),egg(y,th,lift+.10),egg(y,th+w*ww,lift),egg(y,th,lift-.12)])
        loft(R,0)
for i in range(9): a=i*2.4; horn([.75*math.cos(a),-.5,.75*math.sin(a)+.08],[1.75*math.cos(a),.55+.35*(i%3),1.75*math.sin(a)+.08],.20,5,.3,0,3,i+40)      # roots that hold it
def line(v,z0):
    v=v[v[:,2]>z0]; o=np.argsort(v[:,2]); v=v[o]; cut=np.where(np.diff(v[:,2])>.9)[0]+1; c=np.array([x.mean(0) for x in np.split(v,cut) if len(x)>=3]); return c
def cord(c,start=None):
    if start is not None: c=np.vstack([start,c])
    d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]; m=int(d[-1]/1.05); x=np.linspace(0,d[-1],m); p=np.stack([np.interp(x,d,c[:,k]) for k in range(3)],1); p=np.stack([np.convolve(np.pad(p[:,k],2,'edge'),[.1,.22,.36,.22,.1],'valid') for k in range(3)],1); T=np.gradient(p,axis=0); T/=np.linalg.norm(T,axis=1,keepdims=True)
    fr=[]; s=np.cross(T[0],[.2,1,.1]); 
    for t in T: s=s-t*(s@t); s/=np.linalg.norm(s); fr.append((s,np.cross(t,s)))
    tube=lambda off,r,k,n,ph=0:loft([[p[i]+s*(off*math.cos(i*.42+ph)+r[i]*math.cos(a))+u*(off*math.sin(i*.42+ph)+r[i]*math.sin(a)) for a in np.arange(n)*2*math.pi/n] for i,(s,u) in enumerate(fr)],k)
    tube(0,[.115]*m,1,5); [tube(.15,[.085+.035*(i%4==0) for i in range(m)],0,4,ph) for ph in(0,2.09,4.19)]
    for i in range(3,m-2,4): s,u=fr[i]; a=i*1.7; w=s*math.cos(a)+u*math.sin(a); horn(p[i]+w*.10,p[i]+w*.62+T[i]*.35,.085,4,.2,0,2,i+60)
cord(line(C0[('WarhammerCrystal',295)][0],5.),[[-.05,.25,.9],[-.15,.1,3.2]]); EGG=done(1.)
fresh(); cord(line(C0[('WarhammerCrystal',85)][0],0.)); CORD=done(1.)
def closed_out(V,F,N):
    c=0
    for f in F: c+=np.dot(V[f[0]],np.cross(V[f[1]],V[f[2]]))
    return c
for n,(v,nn,u,f,k) in(('spike',SPIKE),('egg',EGG),('cord',CORD)): print(n,len(v),'points',len(f),'triangles',v.min(0).round(2),v.max(0).round(2),'out',round(closed_out(v,f,nn),2))
pickle.dump(dict(weapon=(base,N,UV,SF,shapes),spike=SPIKE,egg=EGG,cord=CORD),open('/tmp/bb/weapons.out','wb'))
# ---- the crystal, a picture that goes on for ever ----
S=1024; yy,xx=np.mgrid[0:S,0:S]/S; rg=np.random.default_rng(7)
def cloud(f,seed,sx=1,sy=1):
    q=np.random.default_rng(seed).normal(size=(S,S)); k=np.fft.fftfreq(S)*S; r=np.hypot(k[None]*sx,k[:,None]*sy); o=np.real(np.fft.ifft2(np.fft.fft2(q)*np.exp(-(r/f)**2))); return o/o.std()
def cells(n,seed):
    p=np.random.default_rng(seed).random((n,2)); p=np.concatenate([p+[i,j] for i in(-1,0,1) for j in(-1,0,1)]); q=np.stack([xx+.012*cloud(7,seed+1),yy+.012*cloud(7,seed+2)],2).reshape(-1,2); d,i=cKDTree(p).query(q,2); return d.reshape(S,S,2),(i[:,0]%n).reshape(S,S)
sm=lambda a,b,x:np.clip((x-a)/(b-a),0,1)**2*(3-2*np.clip((x-a)/(b-a),0,1))
d,i=cells(26,1); tone=rg.random(26)[i]; tx,ty=rg.normal(size=(2,26)); e=1-sm(0,.012,d[...,1]-d[...,0]); d2,i2=cells(170,5); e2=(1-sm(0,.006,d2[...,1]-d2[...,0]))*sm(.0,1.0,cloud(4,9)); st=cloud(60,11,1,.12)
H=.5*(tx[i]*(xx-.5)+ty[i]*(yy-.5))*.05-.005*e-.0015*e2+.0004*st+.002*cloud(9,13)
gx=(np.roll(H,-1,1)-np.roll(H,1,1))*S/2; gy=(np.roll(H,-1,0)-np.roll(H,1,0))*S/2; gx=np.clip(gx,-1.2,1.2); gy=np.clip(gy,-1.2,1.2); z=1/np.sqrt(1+gx**2+gy**2); nr=np.stack([-gx*z,gy*z,z],2)
c=np.array([.80,.85,.885])*(1+.13*(tone-.5)+.05*cloud(5,15)+.03*st)[...,None]; deep=sm(.3,1.6,cloud(3,17)); mix=lambda c,k,t:c*(1-k[...,None])+np.array(t)*k[...,None]
c=mix(c,deep*.26,[.56,.68,.78]); c=mix(c,e2*.28,[.93,.97,1]); c=mix(c,e*.40,[.97,.99,1]); c=mix(c,sm(1.2,2.4,cloud(6,19))*.30,[.97,.99,1])
for n,a in(('',c),('_n',nr*.5+.5)): cv2.imwrite('/tmp/bb/out/WarWeapon%s.png'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8)); cv2.imwrite('/tmp/bb/out/WarWeapon%s.jpg'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,88])

# what glows inside the egg and the cord
v1=np.abs(cloud(5,31)); v2=np.abs(cloud(12,33)); g=np.exp(-(v1/.16)**2)+.6*np.exp(-(v2/.14)**2); d,i=cells(60,35); e=1-sm(0,.02,d[...,1]-d[...,0]); c=np.array([.30,.10,.09])*(1+.25*cloud(9,37))[...,None]; c=mix(c,np.clip(g,0,1)*.9,[.98,.45,.16]); c=mix(c,np.clip(g-.75,0,1),[1,.86,.55]); c=mix(c,e*.5,[.16,.05,.06]); H=.006*np.clip(g,0,1.4)-.004*e; gx=np.clip((np.roll(H,-1,1)-np.roll(H,1,1))*S/2,-1,1); gy=np.clip((np.roll(H,-1,0)-np.roll(H,1,0))*S/2,-1,1); z=1/np.sqrt(1+gx**2+gy**2); nr=np.stack([-gx*z,gy*z,z],2)
for n,a in(('',c),('_n',nr*.5+.5)): cv2.imwrite('/tmp/bb/out/WarCore%s.png'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8)); cv2.imwrite('/tmp/bb/out/WarCore%s.jpg'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,88])
