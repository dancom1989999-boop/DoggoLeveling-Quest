# The Crystal Caverns exactly as the game has them, with better pictures: the same walls, floors and pillars, all in blue crystal. Only a look: what you bump into stays the game's own.
#   python3 caves4.py <cave.pkl> <folder of the game's meshes: 33 and 38 are the pillars> <work folder> <out file> ...
import os,sys; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE); OUTS=sys.argv[4:]; MESH=sys.argv[2]; sys.argv=sys.argv[:4]
import caves; from caves import *
HALLS=[];TUN=[];WAYS=[];PONDS=[];caves.HALLS=HALLS; WHICH=4; SRC=open(HERE+'/cavemesh.py').read().split('\n')
def part(a,b): i=[k for k,l in enumerate(SRC) if l.startswith(a)][0]; j=[k for k,l in enumerate(SRC) if k>i and l.startswith(b)][0]; return '\n'.join(SRC[i:j])
G=np.full(N,30.,np.float32); np.save(OUT+'/G.npy',G); exec(part('from scipy import ndimage','# ---- air that')); rg=np.random.default_rng(7)
g3=np.stack(np.meshgrid(*[LO[i]+np.arange(N[i])*STEP for i in range(3)],indexing='ij'),-1); INS=np.concatenate([inside(g3[i].reshape(-1,3)).reshape(N[1],N[2])[None] for i in range(N[0])]); FREE=(-INS).astype(np.float32)
# the walls: the game's own shape, only with more corners for the light
exec(part('def refine','near=lambda')); v,t=refine(WV,WT[30],lambda p: np.where(p[:,1]>112,15.,np.where(p[:,1]>60,11.,8.5))); SHELL=(v,t); exec(part('def ground():','FLOOR=')); FLOOR=ground(); rest=[(WV[WT[k]],m) for k,m in((31,'brick'),(32,'floor'),(33,'brick'),(34,'planks'))]; log('walls',len(t))
def mesh(i):
    b=open(MESH+'/sharedassets8.assets_%d.bin'%i,'rb').read(); vn,sn=np.frombuffer(b[:8],'<i4'); v=np.frombuffer(b[8:8+vn*12],'<f4').reshape(-1,3).astype(float); at_=8+vn*12; T=[]
    for k in range(sn): m=np.frombuffer(b[at_:at_+4],'<i4')[0]; T.append(np.frombuffer(b[at_+4:at_+4+m*4],'<i4').reshape(-1,3)); at_+=4+m*4
    return v,np.concatenate(T)
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
# the picture itself is blue (bluetex.py)
BLUE=np.array([(.80,.90,1.),(.88,.98,1.),(.72,.84,1.),(.94,1.,1.),(.82,.92,1.)]); GEM=[]; LIGHTS=[]
for i,off in((33,(0,0,-18.6951)),(38,(0,0,596.25))):
    v,t=mesh(i); v=v+V(*off); u,w=np.unique(np.round(v*200).astype(np.int64),axis=0,return_inverse=True); v=u/200.; t=w.reshape(-1)[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]; full=len(t)
    print('   pillars',full)      # every one of them stays exactly where it is: it must fit what you bump into
    k,c=connected_components(coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),shape=(len(v),)*2),directed=False); c=c[t[:,0]]
    p=v[t]; n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]); n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]; mid=p.mean(1)
    lo=np.full((k,3),1e9); hi=-lo
    for j in range(3): np.minimum.at(lo,c,p[:,j]); np.maximum.at(hi,c,p[:,j])
    cen=(lo+hi)/2; big=(hi-lo).max(1); az=np.floor((np.degrees(np.arctan2(n[:,2],n[:,0]))+180)/30).astype(int)%12; flat_=abs(n[:,1])>.85
    side=np.stack([-n[:,2],np.zeros(len(n)),n[:,0]],1); side[flat_]=(1,0,0); side/=np.maximum(np.linalg.norm(side,axis=1),1e-9)[:,None]
    rnd=lambda a,s: (np.sin(a*127.1+s*311.7)*43758.5453)%1; strip=np.floor(rnd(c*1.+az*.37,3.)*8); wid=np.maximum(1.2,np.minimum(5.,np.linalg.norm((hi-lo)[c][:,[0,2]],axis=1)))
    col=BLUE[(rnd(c*1.,9.)*5).astype(int)]*(.92+.16*rnd(c*1.,5.))[:,None]; L=.74+.34*(n@V(.36,.80,.30))+.05*(rnd(np.arange(len(t))*1.,1.)-.5)
    q=p.reshape(-1,3); s3=np.repeat(side,3,0); x=((q-np.repeat(cen[c],3,0))*s3).sum(1)/np.repeat(wid,3)+.5; y=q[:,1]*.05+np.repeat(rnd(c*1.,2.),3); y=np.where(np.repeat(flat_,3),q[:,2]*.05,y); y=y-np.floor(np.repeat(y.reshape(-1,3).min(1),3)); uv=np.stack([(np.repeat(strip,3)+.03+.94*np.clip(x,0,1))/8,y],1)
    h=(q[:,1]-np.repeat(lo[c][:,1],3))/np.maximum(np.repeat((hi-lo)[c][:,1],3),1e-6); glow=.66+.30*abs(2*np.clip(h,0,1)-1)**2; deep=np.repeat(col,3,0); w_=.16+.30*np.clip(glow-.7,0,1)[:,None]; C=(deep*(1-w_)+w_)*(deep*.35+.65)*(np.repeat(L,3)*glow)[:,None]*1.9
    a=np.round(np.c_[q*64,uv*1024,C*96]).astype(np.int64); _,f,inv=np.unique(a,axis=0,return_index=True,return_inverse=True); GEM.append((q[f],inv.reshape(-1,3),C[f],uv[f]))
    for j in np.where(big>30)[0]:                          # each pillar throws blue light on the rock around it
        if lo[j,1]<4: LIGHTS+=[(cen[j,0],6.,cen[j,2],.36,.70,1.,.72,22.),(cen[j,0],46.,cen[j,2],.34,.66,1.,.5,24.),(cen[j,0],98.,cen[j,2],.40,.74,1.,.6,28.)]
LI=np.array(LIGHTS); log('lights',len(LI))
exec(part('@njit(parallel=True)','PIECES=[]').replace('V(.50,.60,.77)','V(.44,.58,.80)')); exec('CELL=258.\n'+part('PIECES=[]',"v,t=DEEP"))
v,t=SHELL; n,_=normals(v,t); C=rock(v,n,'hall'); f=flat(v,t,14.,n); put(4,'rock',0,v[f[0]],f[1],C[f[0]],f[2],CELL,f[3])
v,t=FLOOR; n=np.zeros_like(v); n[:,1]=1; C=rock(v,n,'floor')*.95; put(4,'floor',0,v,t,C,v[:,[0,2]]/11.,264.,np.ones(len(v),int))
exec(part('for q,m in rest:','for D,w,h in').replace('put(0,m,1','put(4,m,0'))
for q,t,c,uv in GEM: put(4,'gem',0,q,t,c,uv,200.)
exec(part('def disc(','for x,z,a,b,y in PONDS')); exec(part("w=WV[WT[36]]","AIRY").replace('which=0','which=4')); exec(part('def rays(','for h,(cx,cz)'))
for h,(cx,cz) in enumerate(MID):
    b=Tri()
    for i in range(4): w=i*1.57+h*.8+.4; rays(4,cx+math.cos(w)*110,cz+math.sin(w)*110,2,111,8,(.55,.78,1.),4,b)
    v,t,c,uv=b.all(); PIECES.append(dict(which=4,mat='air',hard=0,v=v,t=t,c=c,uv=uv,axis=None))
exec(part('def mist(','for x,z,a,b,y in PONDS: mist')); mist(4,-2,262,22,7.4,(.45,.70,1.))
FILL=[]; pickle.dump(dict(pieces=PIECES,lights=LI,fill=FILL),open(OUT+'/caves.pkl','wb')); np.save(OUT+'/FREE.npy',FREE); log('pieces',len(PIECES),'sides',sum(len(p['t']) for p in PIECES))
P_=open(HERE+'/cavepack.py').read().split('\n'); sys.argv+=OUTS; i=P_.index('import struct,zlib'); exec('\n'.join(l for l in P_[i:] if not l.startswith('P[:]=')))
