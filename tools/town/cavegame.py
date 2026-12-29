# The crystal pillars of the caverns for the game: one of its own for each of the game's 236 columns, round the same trunk, with few faces.
#   python3 cavegame.py <out.pak> [preview.png]
import numpy as np,math,struct,zlib,sys,os,pickle
from scipy.spatial import cKDTree
HERE=os.path.dirname(os.path.abspath(__file__)); V=lambda *a:np.array(a,float); nv=lambda v:v/max(np.linalg.norm(v),1e-9); Zu=V(0,0,1); LIGHT=V(.42,.30,.857)
class Tri:
    def __init__(s): s.p=[];s.uv=[]
    def face(s,q,ax,off,us,rg):
        # the game lights this cavern the same from all sides, so a face takes its light from the picture: eight strips, from dark to light, each with bright edges
        q=np.asarray(q,float); n=np.zeros(3)
        for i in range(1,len(q)-1): n+=np.cross(q[i]-q[0],q[i+1]-q[0])
        n=nv(n); k=int(np.clip((.5+.5*(n@LIGHT)+rg.normal()*.10)*8,0,7)); h=q@ax*.07+off; h-=math.floor(h.min()); uv=np.stack([(k+.02+.96*np.asarray(us,float))/8,h],1)
        for i in range(1,len(q)-1): s.p+=[q[0],q[i],q[i+1]]; s.uv+=[uv[0],uv[i],uv[i+1]]
def prism(B,base,ax,L,r,rg,k=None,start=.94,cut=True,foot=0.):
    ax=nv(np.asarray(ax,float)); k=k or int(rg.integers(5,7)); a=nv(np.cross(ax,Zu if abs(ax[2])<.9 else V(1,0,0))); b=np.cross(ax,a); an=np.sort((np.arange(k)+rg.uniform(-.25,.25,k))/k*2*math.pi)+rg.uniform(0,6); ra=r*rg.uniform(.82,1.12,k); C=np.stack([np.cos(an)*ra,np.sin(an)*ra],1); base=np.asarray(base,float)-ax*foot; R=lambda c,h:base+c[:,:1]*a+c[:,1:]*b+ax*np.asarray(h).reshape(-1,1)
    tip=min(L*.45,r*rg.uniform(1.4,2.8)); sh=C@rg.uniform(-.5,.5,2); hs=[(0,start)]
    if L>r*14:
        for h in np.sort(rg.uniform(.2,.75,2 if L>60 else 1)): s0=hs[-1][1]; hs+=[(h,s0),(h+.003,s0*rg.uniform(.90,.96))]
    rs=[R(C*s,np.full(k,h*L)) for h,s in hs]+[R(C*hs[-1][1]*.97,L-tip+sh)]
    for u,v in zip(rs[:-1],rs[1:]):
        o=rg.random(k)
        for i in range(k): j=(i+1)%k; B.face([u[i],u[j],v[j],v[i]],ax,o[i],(0,1,1,0),rg)
    if cut:
        t=base+ax*L+a*rg.uniform(-.3,.3)*r+b*rg.uniform(-.3,.3)*r
        for i in range(k): j=(i+1)%k; B.face([rs[-1][i],rs[-1][j],t],ax,rg.random(),(0,1,.5),rg)
    return base
def pillar(B,x,y,r0,z0,z1,rg):
    r=r0*rg.uniform(.92,1.04); lean=rg.normal(size=2)*.35; bot=V(x-lean[0],y-lean[1],z0-2); top=V(x+lean[0],y+lean[1],z1+2); ax=nv(top-bot); L=np.linalg.norm(top-bot); kind=rg.integers(4)
    prism(B,bot,ax,L,r,rg,k=int(rg.integers(6,9)),cut=False)
    for i in range((0,2,3,1)[kind]): w=rg.uniform(0,6.28); d=r*rg.uniform(.45,.62); o=V(math.cos(w)*d,math.sin(w)*d,0); up=rg.random()<.6; l=L*rg.uniform(.25,.75); prism(B,(bot if up else top)+o,ax if up else -ax,l,r*rg.uniform(.5,.68),rg)
    for i in range(int(rg.integers(1,4))): hh=rg.uniform(.10,.78)*L; w=rg.uniform(0,6.28); o=V(math.cos(w),math.sin(w),0); l=rg.uniform(3.5,6); prism(B,bot+ax*hh+o*r*.4,nv(o*rg.uniform(.3,.6)+Zu*rg.choice([1,1,-1])),l,l*rg.uniform(.09,.13),rg,k=5)
    for i in range(int(rg.integers(7,10))): w=rg.uniform(0,6.28); d=r*rg.uniform(.7,2.0); o=V(math.cos(w)*d,math.sin(w)*d,0); l=max(1.5,(r*3.9-d*.95)*rg.uniform(.65,1.25)); prism(B,V(x+o[0],y+o[1],z0),nv(o/r*rg.uniform(.10,.35)+Zu),l+.8,l*rg.uniform(.14,.21),rg,k=5,foot=.8)
    for i in range(int(rg.integers(6,9))): w=rg.uniform(0,6.28); o=V(math.cos(w),math.sin(w),0); s=z1*rg.uniform(.68,.84); d=rg.uniform(5,17); a0=bot+ax*(s-z0+2)+o*r*.4; e=V(a0[0]+o[0]*d,a0[1]+o[1]*d,z1+2); prism(B,a0,nv(e-a0),np.linalg.norm(e-a0),rg.uniform(1.1,2.2),rg,k=5,start=.55,cut=False)
    for i in range(int(rg.integers(1,4))): w=rg.uniform(0,6.28); d=rg.uniform(4,16); l=rg.uniform(7,17); prism(B,V(x+math.cos(w)*d,y+math.sin(w)*d,z1+1),nv(V(rg.normal()*.1,rg.normal()*.1,-1)),l,l*rg.uniform(.08,.12),rg,k=5)
def cluster(B,p,n,size,cnt,rg):
    n=nv(n); a=nv(np.cross(n,Zu if abs(n[2])<.9 else V(1,0,0))); b=np.cross(n,a)
    for i in range(cnt): f=i/max(cnt-1,1); d=f**.8*size*.6; w=rg.uniform(0,6.28); o=a*math.cos(w)*d+b*math.sin(w)*d; l=size*(1-f*.7)*rg.uniform(.65,1.1); prism(B,p+o,nv(n+o/size*rg.uniform(.7,1.4)+rg.normal(size=3)*.08),l,l*rg.uniform(.10,.17),rg,k=5,foot=size*.1)
rows=[]
for h,f in enumerate(('Columns1.npy','Columns2.npy')): rows+=[(h,k,*r) for k,r in enumerate(np.load(os.path.join(HERE,f)))]
CH={}
def chunk(x,y,h): return CH.setdefault((h,int(math.floor((x+280)/112)),int(math.floor((y+320)/112))),Tri())
for h,k,x,y,y0,y1,rx,*_ in rows: pillar(chunk(x,y,h),x,y,rx,0,y1,np.random.default_rng(9000+h*500+k))
# groups on the walls: on the game's own wall, found by looking outwards
I=pickle.load(open(os.path.join(HERE,'cave.pkl'),'rb')); o=[o for o in I[0] if o['path']=='/Environment/Walls'][0]; nm,mv,mt=I[1][o['mesh']]; w=np.asarray(mt[30]).reshape(-1,3); q=mv[w][:,:,[0,2,1]]; n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]); ar=np.linalg.norm(n,axis=1)/2; n/=np.maximum(2*ar,1e-9)[:,None]; c=q.mean(1)
hall=(c[:,1]>280).astype(int); mid=np.array([[0,-34,55.],[0,599,55.]])[hall]; inward=((mid-c)*n).sum(1); n[inward<0]*=-1; far=np.hypot(c[:,0],c[:,1]-mid[:,1]); ok=(ar>.5)&(far>200)&(far<300)&((c[:,1]<232)|(c[:,1]>336)); idx=np.where(ok)[0]; rg=np.random.default_rng(77); m=0
for g in range(80):
    t=rg.choice(idx,p=ar[idx]/ar[idx].sum()); f=rg.dirichlet((1,1,1)); p=f@q[t]
    if p[2]>104 or abs(p[0])<34 and(180<p[1]<390 or p[1]<-240) or abs(p[0]-20)<50 and p[1]>815: continue
    size=rg.choice([4,6.5,10],p=[.4,.4,.2]); ch=chunk(p[0],p[1],int(hall[t])); cluster(ch,p-n[t]*.3,n[t]+Zu*rg.uniform(-.1,.5),size,int(rg.integers(4,9)),rg); m+=1
    for j in range(int(rg.integers(0,3))): e=nv(np.cross(n[t],rg.normal(size=3))); cluster(ch,p+e*size*rg.uniform(.7,1.2)-n[t]*.3,n[t]+Zu*rg.uniform(-.1,.5),size*rg.uniform(.35,.6),int(rg.integers(3,6)),rg)
def write(fn,ch):
    out=[]; tot=0
    for k,b in sorted(ch.items()):
        p=np.array(b.p)[:,[0,2,1]]; uv=np.array(b.uv); p=p.reshape(-1,3,3)[:,::-1].reshape(-1,3); uv=uv.reshape(-1,3,2)[:,::-1].reshape(-1,2); ce=np.round((p.min(0)+p.max(0))/2)
        for a in range(0,len(p),64998): P=np.round((p[a:a+64998]-ce)*256).astype('<i2'); U=np.round(uv[a:a+64998]*2048).astype('<i2'); d=np.concatenate([P,U],1).T; d=np.diff(np.pad(d,((0,0),(3,0))).reshape(5,-1,3),axis=1).reshape(5,-1).astype('<i2') if False else d; raw=np.ascontiguousarray(d).astype('<i2'); by=raw.tobytes(); by=by[0::2]+by[1::2]; out.append((ce,P.shape[0],by)); tot+=P.shape[0]
    head=struct.pack('<i',len(out))+b''.join(struct.pack('<3fi',*c,n) for c,n,_ in out); body=b''.join(b for *_,b in out); r=head+body; z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+z.compress(r)+z.flush(); open(fn,'wb').write(k+b'\0'*(-len(k)%4)); print('pieces',len(out),'triangles',tot//3,'KB',len(k)//1024,'raw',len(r)//1024)
write(sys.argv[1],CH); pickle.dump({k:(np.array(b.p),np.array(b.uv)) for k,b in CH.items()},open('/tmp/map/cavegame.pkl','wb'))
