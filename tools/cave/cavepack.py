# Last step: what is seen from where, and the one file that both versions of the mod read.   python3 cavepack.py <the same three as caves.py> <out file> ...
import os,sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from caves import *
import struct,zlib
from scipy import ndimage as nd
FREE=np.load(OUT+'/FREE.npy').astype(np.float32); D=pickle.load(open(OUT+'/caves.pkl','rb')); P=D['pieces']; rg=np.random.default_rng(3)
MATS=['rock','floor','gem','water','brick','planks','air']; SIZE=dict(rock=14.,floor=11.,brick=5.,planks=5.)
# every crystal longer than 1.8 metres is something to bump into and to hook on: those go into pieces of their own, and only those are solid
def crystals(p):
    v,t=p['v'],p['t']; _,w=np.unique(np.round(v*100).astype(int),axis=0,return_inverse=True); w=w.ravel()[t]; n=w.max()+1
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    _,c=connected_components(coo_matrix((np.ones(len(w)*2),(np.r_[w[:,0],w[:,1]],np.r_[w[:,1],w[:,2]])),(n,n)),directed=False); c=c[w[:,0]]; lo=np.full((n,3),1e9); hi=-lo
    for i in range(3): np.minimum.at(lo,c,v[t[:,i]]); np.maximum.at(hi,c,v[t[:,i]])
    big=((hi-lo).max(1)>1.8)[c]; o=[]
    for k,h in((big,1),(~big,0)):
        if k.any(): a,b,s=trisel(v,t[k]); o.append(dict(p,v=a,t=b,c=p['c'][s],uv=p['uv'][s],hard=h))
    return o
P[:]=[q for p in P for q in (crystals(p) if p['mat']=='gem' and not p['hard'] else [p])]
P.sort(key=lambda p:(p['which'],MATS.index(p['mat']))); C=32.; OX=V(-640,-32,-384); DIM=(40,9,42)
cells=lambda q: np.floor((q-OX)/C).astype(int)
# ---- from each room of 32 metres: lines in all directions, and every room they pass is seen from it ----
@njit(parallel=True)
def look(spots,rows,dirs,F,lo,step,ox,c,dx,dy,dz,out):
    for i in prange(len(out)):
        for k in range(rows[i],rows[i+1]):
            for q in range(len(dirs)):
                x,y,z=spots[k]; t=0.
                while t<620:
                    a,b,e=int((x-lo[0])/step+.5),int((y-lo[1])/step+.5),int((z-lo[2])/step+.5)
                    f=F[a,b,e] if 0<=a<F.shape[0] and 0<=b<F.shape[1] and 0<=e<F.shape[2] else 1.
                    X,Y,Z=int((x-ox[0])//c),int((y-ox[1])//c),int((z-ox[2])//c)
                    if 0<=X<dx and 0<=Y<dy and 0<=Z<dz: out[i,(X*dy+Y)*dz+Z]=1
                    if f>=.4: break
                    s=min(12.,max(1.7,-f*.8)); x+=dirs[q,0]*s; y+=dirs[q,1]*s; z+=dirs[q,2]*s; t+=s
ii=np.argwhere(FREE<-.6); w=LO+ii*STEP; ci=cells(w); idx=(ci[:,0]*DIM[1]+ci[:,1])*DIM[2]+ci[:,2]; o=np.argsort(idx,kind='stable'); u,s=np.unique(idx[o],return_index=True); s=np.r_[s,len(o)]; spots=[];rows=[0]
for a,b in zip(s[:-1],s[1:]): q=w[o[rg.choice(np.arange(a,b),min(26,b-a),replace=False)]]; spots.append(q+rg.uniform(-1,1,q.shape)*.8); rows.append(rows[-1]+len(q))
g=np.arange(700)+.5; ph=np.arccos(1-2*g/700); th=math.pi*(1+5**.5)*g; dirs=np.stack([np.cos(th)*np.sin(ph),np.cos(ph),np.sin(th)*np.sin(ph)],1); see=np.zeros((len(u),DIM[0]*DIM[1]*DIM[2]),np.uint8); look(np.concatenate(spots),np.array(rows),dirs,FREE,LO,STEP,OX,C,*DIM,see); log('rooms',len(u))
num=np.full(DIM[0]*DIM[1]*DIM[2],-1); num[u]=np.arange(len(u)); xyz=np.stack(np.unravel_index(u,DIM),1); both=see.copy()
for d in((1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1)):       # and what the rooms beside it see: nobody notices when something comes or goes
    q=xyz+d; ok=((q>=0)&(q<DIM)).all(1); j=np.where(ok,num[np.ravel_multi_index(np.clip(q,0,np.array(DIM)-1).T,DIM)],-1); m=j>=0; both[m]|=see[j[m]]
W_=(len(P)+31)//32; bits=np.zeros((len(u),W_*32),np.uint8)
for i,p in enumerate(P):
    q=np.unique(cells(np.concatenate([p['v'],p['v'][p['t']].mean(1)])),axis=0); q=q[((q>=0)&(q<DIM)).all(1)]; k=np.ravel_multi_index(q.T,DIM); bits[:,i]=both[:,k].max(1); d=np.linalg.norm(np.maximum(0,np.maximum(p['v'].min(0)-(OX+xyz*C+C),OX+xyz*C-p['v'].max(0))),axis=1); bits[d<6,i]=1
    if p['which']==2 and not p['hard'] and p['mat']!='water': bits[d>150,i]=0      # small crystals and rays far away: nobody misses them
which=np.array([p['which'] for p in P]); inh=inside(OX+xyz*C+C/2)>0; n=lambda m: bits[:,:len(P)][:,m].sum(1); log('pieces seen (all around): new look',np.percentile(n(which!=2)[inh],(50,95)),'of',(which!=2).sum(),' Deep, in the halls',np.percentile(n(which!=1)[inh],(50,95)),' in the caves',np.percentile(n(which!=1)[~inh],(50,95)),'of',(which!=1).sum())
table=np.full(DIM[0]*DIM[1]*DIM[2],0xffff,np.uint16); table[u]=np.arange(len(u))
FILL=D['fill']
LINK=[]
for t,q in zip(TUN,WAYS):                                 # where titans step over from the ways of the game to ours (PC)
    for e in(q,q[::-1]):
        k=inside(e)
        if k[0]>0 and t[4]: a,b=e[np.argmin(abs(k-6))],e[np.argmin(abs(k+9))]; LINK.append((a[0],0.,a[2],b[0],b[1],b[2],11.))
log('stations',len(FILL),'steps',len(LINK))
# ---- where somebody can be at all: squares of 6.4 metres. Who is outside of them is brought back ----
E_=FREE.copy(); g3=[LO[i]+np.arange(N[i])*STEP for i in range(3)]; Xg,Yg,Zg=np.meshgrid(*g3,indexing='ij',sparse=True); E_[(Xg>-45)&(Xg<65)&(Zg>830)|(abs(Xg)<48)&(Zg<-250)&(Yg<60)|(abs(Xg)<48)&(Zg>190)&(Zg<370)&(Yg<60)]=-1.      # the doors and the way between the halls are the game's
E_=nd.minimum_filter(E_,3); n2=[(a+1)//2 for a in E_.shape]; Q=np.full([2*a for a in n2],9.,np.float32); Q[:E_.shape[0],:E_.shape[1],:E_.shape[2]]=E_; can=(Q.reshape(n2[0],2,n2[1],2,n2[2],2).min((1,3,5))<.6); log('places to be',can.mean().round(3),n2)
low=lambda a: np.ascontiguousarray(a).astype('<i2').tobytes()
def rowsof(a): b=low(a); return b[0::2]+b[1::2]
step_=lambda a,ty: np.diff(a.astype(np.int64),axis=1,prepend=0).astype(ty)
head=b'';body=b'';tris=0
for p in P:
    v,t=p['v'],p['t']; f=np.full(len(v),-1); r=t.ravel(); _,first=np.unique(r,return_index=True); order=r[np.sort(first)]; f[order]=np.arange(len(order)); v=v[order]; t=f[t]; c=np.uint8(np.clip(p['c'][order]*127.5,0,255)+.5); mid=np.round((v.min(0)+v.max(0))/2); ext=abs(v-mid).max(); fine=np.floor(min(512.,32000/ext)); assert len(v)<65000,len(v)
    top=np.maximum.accumulate(np.r_[-1,t.ravel()])[:-1]+1; back=top-t.ravel(); assert (back>=0).all()
    b=rowsof(step_(np.round((v-mid)*fine).T,'<i2')); ax=p['axis'] is not None
    b+=p['axis'][order].astype(np.uint8).tobytes() if ax else rowsof(step_(np.round((p['uv'][order]-np.floor(p['uv'].min(0)))*(1024 if p['mat']!='air' else 16384)).T,'<i2'))
    b+=step_(c.T,np.uint8).tobytes()+rowsof(back.astype(np.int64)[None]); body+=b; tris+=len(t); head+=struct.pack('<4B5f2i',p['which'],MATS.index(p['mat']),p['hard'],int(ax),*mid,fine,SIZE.get(p['mat'],1.),len(v),len(t))
raw=struct.pack('<4s7i4f',b'CAV1',len(P),len(u),W_,len(FILL),len(LINK),len(body),0,*OX,C)+struct.pack('<4i',*DIM,0)+struct.pack('<4f4i',*(LO-STEP/2),STEP*2,*n2,0)+head+np.array(FILL,'<f4').tobytes()+np.array(LINK,'<f4').tobytes()+np.packbits(bits,axis=1,bitorder='little').tobytes()+table.astype('<u2').tobytes()+np.packbits(can.ravel(),bitorder='little').tobytes()+body
z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(raw))+z.compress(raw)+z.flush(); k+=b'\0'*(-len(k)%4)
for f in sys.argv[4:]: open(f,'wb').write(k)
log('file',len(k)//1024,'KB, unpacked',len(raw)//1024,'KB,',len(P),'pieces',tris,'sides'); pickle.dump(dict(bits=bits,table=table,which=which,FILL=FILL,LINK=LINK),open(OUT+'/see.pkl','wb'))
