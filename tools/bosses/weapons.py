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
# the lash: a chain of bones along the way of the old flat one
lv,lt,_,_=pickle.load(open('/tmp/bb/Lash.pkl','rb')); o=np.argsort(lv[:,1]); ys=np.linspace(2.4,35.6,48); cx=np.array([lv[np.argsort(np.abs(lv[:,1]-y))[:6],0].mean() for y in ys]); cx=np.convolve(np.pad(cx,2,'edge'),[.1,.2,.4,.2,.1],'valid')
SV,SF,SK=V,F,K; V=[];F=[];K=[]
for i in range(47):
    a=np.array([cx[i],ys[i],0]); b=np.array([cx[i+1],ys[i+1],0]); d=(b-a)/np.linalg.norm(b-a); s=np.array([d[1],-d[0],0]); L=np.linalg.norm(b-a); w=.21*(1-.6*i/47); an=np.arange(5)*2*math.pi/5; r=lambda f,q:[a+d*L*f+(s*math.cos(x)+np.array([0,0,1])*math.sin(x))*q for x in an]
    loft([r(-.05,w*.55),r(.25,w),r(.7,w*.8),r(1.08,w*.5)],0,False,False)
    if i%2: shard(a+d*L*.35+s*w*.6*(1 if i%4>1 else -1),s*(1 if i%4>1 else -1)-d*.5,w*2.1,w*.45,0,3)
LV,LF=np.array(V),np.array(F); LN=flat(LV,LF); LU=place(LV,LN)
def closed_out(V,F,N):
    c=0
    for f in F: c+=np.dot(V[f[0]],np.cross(V[f[1]],V[f[2]]))
    return c
print('weapon',len(SV),'points',len(SF),'triangles, inside out?',{k:round(closed_out(SV,SF[SK[SF[:,0]]==k],N),1) for k in range(5)},'lash',len(LV),len(LF),round(closed_out(LV,LF,LN),1))
pickle.dump(dict(weapon=(base,N,UV,SF,shapes),lash=(LV,LN,LU,LF)),open('/tmp/bb/weapons.out','wb'))
# ---- the crystal, a picture that goes on for ever ----
S=1024; yy,xx=np.mgrid[0:S,0:S]/S; rg=np.random.default_rng(7)
def cloud(f,seed,sx=1,sy=1):
    q=np.random.default_rng(seed).normal(size=(S,S)); k=np.fft.fftfreq(S)*S; r=np.hypot(k[None]*sx,k[:,None]*sy); o=np.real(np.fft.ifft2(np.fft.fft2(q)*np.exp(-(r/f)**2))); return o/o.std()
def cells(n,seed):
    p=np.random.default_rng(seed).random((n,2)); p=np.concatenate([p+[i,j] for i in(-1,0,1) for j in(-1,0,1)]); q=np.stack([xx+.012*cloud(7,seed+1),yy+.012*cloud(7,seed+2)],2).reshape(-1,2); d,i=cKDTree(p).query(q,2); return d.reshape(S,S,2),(i[:,0]%n).reshape(S,S)
sm=lambda a,b,x:np.clip((x-a)/(b-a),0,1)**2*(3-2*np.clip((x-a)/(b-a),0,1))
d,i=cells(26,1); tone=rg.random(26)[i]; tx,ty=rg.normal(size=(2,26)); e=1-sm(0,.012,d[...,1]-d[...,0]); d2,i2=cells(170,5); e2=(1-sm(0,.006,d2[...,1]-d2[...,0]))*sm(.0,1.0,cloud(4,9)); st=cloud(60,11,1,.12)
H=.5*(tx[i]*(xx-.5)+ty[i]*(yy-.5))*.05-.010*e-.004*e2+.0009*st+.004*cloud(9,13)
gx=(np.roll(H,-1,1)-np.roll(H,1,1))*S/2; gy=(np.roll(H,-1,0)-np.roll(H,1,0))*S/2; gx=np.clip(gx,-1.2,1.2); gy=np.clip(gy,-1.2,1.2); z=1/np.sqrt(1+gx**2+gy**2); nr=np.stack([-gx*z,gy*z,z],2)
c=np.array([.70,.78,.84])*(1+.20*(tone-.5)+.05*cloud(5,15)+.03*st)[...,None]; deep=sm(.3,1.6,cloud(3,17)); mix=lambda c,k,t:c*(1-k[...,None])+np.array(t)*k[...,None]
c=mix(c,deep*.38,[.42,.56,.68]); c=mix(c,e2*.55,[.93,.97,1]); c=mix(c,e*.65,[.95,.98,1]); c=mix(c,sm(1.2,2.4,cloud(6,19))*.30,[.97,.99,1])
for n,a in(('',c),('_n',nr*.5+.5)): cv2.imwrite('/tmp/bb/out/WarWeapon%s.png'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8)); cv2.imwrite('/tmp/bb/out/WarWeapon%s.jpg'%n,(np.clip(a,0,1)[...,::-1]*255).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,88])
