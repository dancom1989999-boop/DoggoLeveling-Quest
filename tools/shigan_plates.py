# The armour that breaks off the Armoured Titan in Fight for Shiganshina, cut out of his own body: python3 shigan_plates.py
# Needs /tmp/shig/arm/body.npz and body.png: his mesh in the bind pose and his picture, out of the game (UnityPy; see readbody.py beside this file).
# Writes armour.bin for both mods: "DGA1", colours, pieces; for each piece: bone (0 left shin, 1 right shin, 2 back), kind (0 armour, 1 the muscle under it), part (0 1 a leg, 2 3 4 the nape), its middle, corners, numbers of triangles.
# All in the axes of the bone. The colours are a ramp from dark to light, first his armour, then the muscle, so that what lies between two corners is a colour in between.
import numpy as np,struct
from PIL import Image
D=np.load('/tmp/shig/arm/body.npz'); V,UV,BI,BW,T,BP=(D[k] for k in('V','UV','BI','BW','T','BP')); names=list(D['names']); IM=np.asarray(Image.open('/tmp/shig/arm/body.png').resize((1024,1024),Image.LANCZOS)).astype(float)
TONES,REDS=10,6; rng=np.random.default_rng(7)
unit=lambda a:a/np.maximum(1e-9,np.linalg.norm(a,axis=-1,keepdims=True))
def weight(b): return (BW*(BI==names.index(b))).sum(1)
def space(b): M=BP[names.index(b)]; return (np.c_[V,np.ones(len(V))]@M.T)[:,:3]
def smooth(P):                                                 # the same place, the same normal: the mesh is cut open along its picture
    _,inv=np.unique(np.round(V,4),axis=0,return_inverse=True); inv=inv.ravel(); f=np.cross(P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]]); n=np.zeros((inv.max()+1,3))
    for k in range(3): np.add.at(n,inv[T[:,k]],f)
    return unit(n)[inv]
def tone(uv): x=(uv[:,0]%1*1023).astype(int); y=((1-uv[:,1]%1)*1023).astype(int); return np.array([IM[max(0,b-3):b+4,max(0,a-3):a+4].reshape(-1,3).mean(0) for a,b in zip(x,y)])
def finer(P,N,U,t):                                            # every triangle in four, bulged the way its normals say
    Q,M,W,o=list(P),list(N),list(U),[]; mid={}
    def m(a,b):
        k=(min(a,b),max(a,b))
        if k not in mid:
            p=(P[a]+P[b])/2; pa=p-np.dot(p-P[a],N[a])*N[a]; pb=p-np.dot(p-P[b],N[b])*N[b]; mid[k]=len(Q); Q.append(p*.4+.3*(pa+pb)); M.append(unit(N[a]+N[b])); W.append((U[a]+U[b])/2)
        return mid[k]
    for a,b,c in t: x,y,z=m(a,b),m(b,c),m(c,a); o+=[(a,x,z),(x,b,y),(z,y,c),(x,y,z)]
    return np.array(Q),np.array(M),np.array(W),np.array(o)
def some(P,N,U,t):                                             # only the big triangles in four: the small ones are round enough
    a=np.linalg.norm(np.cross(P[t[:,1]]-P[t[:,0]],P[t[:,2]]-P[t[:,0]]),axis=1); big=a>np.median(a)*(1.5 if len(t)>60 else .8); es={tuple(sorted(e)) for x in t[big] for e in((x[0],x[1]),(x[1],x[2]),(x[2],x[0]))}
    Q,M,W,o,mid=list(P),list(N),list(U),[],{}
    def m(i,j):
        k=(min(i,j),max(i,j))
        if k not in es: return None
        if k not in mid: p=(P[i]+P[j])/2; pa=p-np.dot(p-P[i],N[i])*N[i]; pb=p-np.dot(p-P[j],N[j])*N[j]; mid[k]=len(Q); Q.append(p*.4+.3*(pa+pb)); M.append(unit(N[i]+N[j])); W.append((U[i]+U[j])/2)
        return mid[k]
    for a_,b_,c_ in t:
        r=[x for i,j in((a_,b_),(b_,c_),(c_,a_)) for x in(i,m(i,j)) if x is not None]
        if len(r)==6: o+=[(r[0],r[1],r[5]),(r[1],r[2],r[3]),(r[5],r[3],r[4]),(r[1],r[3],r[5])]; continue
        k=next((i for i in range(len(r)) if r[i] not in(a_,b_,c_)),0); r=r[k:]+r[:k]; o+=[(r[0],r[i],r[i+1]) for i in range(1,len(r)-1)]
    return np.array(Q),np.array(M),np.array(W),np.array(o)
def weld(P,N,U,t):
    q,i,inv=np.unique(np.round(P,3),axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); t=inv[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]; use,t=np.unique(t,return_inverse=True); i=i[use]; return P[i],N[i],U[i],t.reshape(-1,3)
def cells(P,N,U,t,n,stretch):                                  # cut into n pieces: long ones, along the muscle
    S=np.array([1,stretch,1]); mid=P[t].mean(1)*S; s=[int(np.argmax(mid[:,1]))]
    while len(s)<n: s.append(int(np.argmax(np.min([np.linalg.norm(mid-mid[k],axis=1) for k in s],0))))
    seed=mid[s]
    for _ in range(6): own=np.argmin(((mid[:,None]-seed[None])**2).sum(2),1); seed=np.array([mid[own==k].mean(0) if (own==k).any() else seed[k] for k in range(n)])
    seed=seed+rng.normal(0,.10,seed.shape); R=[]
    for k in range(n):
        p_,n_,u_,t_=[],[],[],[]
        for tri in t:
            poly=[(P[i],N[i],U[i]) for i in tri]
            for j in range(n):
                if j==k or len(poly)<3: continue
                w=seed[j]-seed[k]; c=np.dot(w,(seed[j]+seed[k])/2); d=[np.dot(w,x[0]*S)-c for x in poly]; out=[]
                for a in range(len(poly)):
                    b=(a+1)%len(poly)
                    if d[a]<=0: out.append(poly[a])
                    if d[a]*d[b]<0: f=d[a]/(d[a]-d[b]); out.append(tuple(poly[a][z]*(1-f)+poly[b][z]*f for z in range(3)))
                poly=out
            if len(poly)<3: continue
            o=len(p_); [(p_.append(x[0]),n_.append(unit(x[1])),u_.append(x[2])) for x in poly]; t_+=[(o,o+a,o+a+1) for a in range(1,len(poly)-1)]
        if len(t_)>3: R.append(weld(np.array(p_),np.array(n_),np.array(u_),np.array(t_)))
    return R
def plate(P,N,U,t,high,bevel):                                 # thick, with a bevelled edge all round
    e={}
    for a,b,c in t:
        for x,y in((a,b),(b,c),(c,a)): e[(x,y)]=1
    rim=[(a,b) for a,b in e if (b,a) not in e]; into=np.zeros_like(P); edge=np.zeros(len(P),bool)
    for a,b in rim: w=unit(np.cross(unit(N[a]+N[b]),P[b]-P[a])); into[a]+=w; into[b]+=w; edge[[a,b]]=True
    into=unit(into); top=P+N*high; top[edge]=P[edge]+into[edge]*bevel+N[edge]*(high-.03)
    c=shade(U); Q,M,C,o=[top],[np.where(edge[:,None],unit(N-into*.35),N)],[np.where(edge,np.minimum(TONES-1,c+2),c)],[t]; k=len(top)
    for a,b in rim:
        q=np.array([top[a],top[b],P[b]+N[b]*.035,P[a]+N[a]*.035]); m=unit(np.cross(q[1]-q[0],q[3]-q[0])); m=-m if np.dot(m,into[a]+into[b])>0 else m
        Q.append(q); M.append(np.repeat(unit(m+.5*N[a])[None],4,0)); C.append(np.array([min(TONES-1,c[a]+2),min(TONES-1,c[b]+2),max(0,c[b]-3),max(0,c[a]-3)])); w=np.array([(0,1,2),(0,2,3)]); w=w if np.dot(np.cross(q[1]-q[0],q[2]-q[0]),m)>0 else w[:,::-1]; o.append(w+k); k+=4
    return np.concatenate(Q),np.concatenate(M),np.concatenate(C),np.concatenate(o)
ramp=None
def shade(U): l=tone(U)@[.3,.59,.11]; return np.clip(np.round((l-LO)/(HI-LO)*(TONES-1)),0,TONES-1).astype(int)
def trim(P,N,U,t,planes):                                    # clean cuts: keeps what has n.p <= c
    Q,M,W,o=[],[],[],[]
    for tri in t:
        poly=[(P[i],N[i],U[i]) for i in tri]
        for n,c in planes:
            d=[np.dot(n,x[0])-c for x in poly]; out=[]
            for a in range(len(poly)):
                b=(a+1)%len(poly)
                if d[a]<=0: out.append(poly[a])
                if d[a]*d[b]<0: f=d[a]/(d[a]-d[b]); out.append(tuple(poly[a][z]*(1-f)+poly[b][z]*f for z in range(3)))
            poly=out
            if len(poly)<3: break
        if len(poly)<3: continue
        k=len(Q); [(Q.append(x[0]),M.append(unit(x[1])),W.append(x[2])) for x in poly]; o+=[(k,k+a,k+a+1) for a in range(1,len(poly)-1)]
    return weld(np.array(Q),np.array(M),np.array(W),np.array(o))
def region(b,keep):
    P=space(b); N=smooth(P); k=keep(P,N); t=T[k]; f=np.cross(P[t[:,1]]-P[t[:,0]],P[t[:,2]]-P[t[:,0]])
    if (f*N[t].mean(1)).sum()<0: t=t[:,::-1]
    return weld(P,N,UV,t)
def leg(side):
    a,u=weight(side+'Leg')+weight(side+'Foot'),weight(side+'UpLeg')
    def keep(P,N): m=P[T].mean(1); w=a[T].mean(1); return (u[T].mean(1)+w>.85)&(m[:,1]>-1.6)&(m[:,1]<4.9)
    return trim(*region(side+'Leg',keep),[((0,-1,.55),.12),((0,1,0),3.75)])      # higher behind than in front
def nape():
    w=weight('Spine2')+weight('Neck')+weight('Spine1')
    def keep(P,N): m=P[T].mean(1); return (w[T].mean(1)>.55)&(np.abs(m[:,0])<1.6)&(m[:,1]>.3)&(m[:,1]<3.2)&(N[T].mean(1)[:,2]<-.15)&(m[:,2]<-.1)
    return trim(*region('Spine2',keep),[((1,.25,0),1.45),((-1,.25,0),1.45),((0,1,0),2.5),((0,-1,0),-.35)])
R=[leg('Left'),leg('Right'),nape()]; allc=np.concatenate([tone(r[2]) for r in R]); lum=allc@[.3,.59,.11]; LO,HI=np.percentile(lum,22),np.percentile(lum,97); print('tones',LO.round(),HI.round(),'mean colour',allc.mean(0).round())
COL=[]
for i in range(TONES): w=np.argsort(np.abs(lum-(LO+(HI-LO)*i/(TONES-1))))[:25]; COL.append(allc[w].mean(0)*(.9+.03*i))
COL+=[np.array(c,float) for c in((74,14,14),(104,20,18),(132,28,24),(160,40,32),(186,62,50),(214,104,84))]
pieces=[]
for b,(P,N,U,t) in enumerate(R):
    F=some(P,N,U,t); cs=cells(*F,6 if b<2 else 6,.55 if b<2 else .8); print(('left shin','right shin','nape')[b],'tris',len(t),'box',P.min(0).round(2),P.max(0).round(2),'pieces',len(cs))
    order=sorted(range(len(cs)),key=lambda i:cs[i][0][:,0].mean())
    for z,i in enumerate(order):
        q,m,c,o=plate(*cs[i],high=.11+.045*rng.random(),bevel=.055); pieces.append((b,0,b if b<2 else 2+min(2,z*3//len(cs)),q,m,c,o))
    a=np.arctan2(P[:,0],P[:,2]); red=TONES+np.clip(np.round(1.6+1.3*np.sin(a*11+P[:,1]*1.3)),0,3); hot=(P[:,1]<1.0)&(P[:,2]<0) if b<2 else np.hypot(P[:,0],P[:,1]-1.6)<.6; red=np.where(hot,np.minimum(red+2,TONES+REDS-1),red).astype(int)
    pieces.append((b,1,b if b<2 else 2,P+N*.022,N,red,t))
with open('/tmp/shig/arm/armour.bin','wb') as f:
    f.write(struct.pack('<4sII',b'DGA1',len(COL),len(pieces))); [f.write(struct.pack('<I',int(c[0])<<16|int(c[1])<<8|int(c[2]))) for c in np.clip(COL,0,255)]
    for b,k,part,P,N,C,t in pieces:
        m=(P.min(0)+P.max(0))/2; f.write(struct.pack('<3I3f2I',b,k,part,*m,len(P),len(t)*3)); f.write(np.round((P-m)*8192).astype('<i2').tobytes()); f.write(np.round(unit(N)*127).astype('i1').tobytes()); f.write(C.astype('u1').tobytes()); f.write(t.astype('<u2').tobytes())
import shutil; [shutil.copy('/tmp/shig/arm/armour.bin',d) for d in('/root/x/quest/src/armour.bin','/root/x/DoggoMods-1.0.0/source/mods/DoggoGames/art/armour.bin')]
print('pieces',len(pieces),'corners',sum(len(p[3]) for p in pieces),'triangles',sum(len(p[6]) for p in pieces),'reach',max(np.abs(p[3]-(p[3].min(0)+p[3].max(0))/2).max() for p in pieces).round(2)); print('colours',[tuple(c.astype(int)) for c in COL])
