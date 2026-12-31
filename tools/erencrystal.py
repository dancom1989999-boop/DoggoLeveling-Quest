# The ice the Attack Titan grows: only on his calves, his ankles and his nape. Thick pieces with flat faces that follow his muscles, so it can grow and break
# away part by part. Made for this mod. The picture on it: erenhard.py.
#   python3 erencrystal.py <eren.pak> <out.pak> [plates on a leg] [seed]
# The file: "ERC1", corners (like the skin's: place, normal, picture, tangent, 4 bones, 4 weights), triangles, pieces (where: 0 left leg 1 right leg 2 nape, bone, its middle in the
# bone, when it grows 0..1, with which hit it breaks 0..2, first index, how many).
import sys,struct,numpy as np; sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.')
from erenpak import *; 
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import dijkstra
SRC,OUT=sys.argv[1:3]; PLATES=int(sys.argv[3]) if len(sys.argv)>3 else 26; SEED=int(sys.argv[4]) if len(sys.argv)>4 else 5
p=ErenPak(SRC); v=p.V['v'].astype(float); K=dict(zip('Hips Head LArm RArm LFore RFore LHand RHand LUp RUp LLeg RLeg LFoot RFoot Chest Neck'.split(),p.key)); up=lambda i:p.rest[i][0]
def under(b):
    s={b}
    for i in range(p.nb):
        if up(i) in s: s.add(i)
    return s
B4=np.tile(np.eye(4),(p.nb,1,1)); B4[:,:3]=p.B; home=lambda b:np.linalg.inv(B4[b])[:3,3]
nape=np.linalg.inv(B4[K['Neck']])[:3,:3]@p.nape+home(K['Neck']); fz=-np.sign(nape[2]-home(K['Neck'])[2]); print('nape',nape.round(2),'he looks towards z',fz)
_,first,wel=np.unique(np.round(v,3),axis=0,return_index=True,return_inverse=True); wel=wel.ravel(); pv=v[first]; lead=p.V['b'][first,0]; T=wel[p.T[0]]; T=T[(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2])]
fn=np.cross(pv[T[:,1]]-pv[T[:,0]],pv[T[:,2]]-pv[T[:,0]]); pn=np.zeros_like(pv); [np.add.at(pn,T[:,k],fn) for k in range(3)]; pn/=np.maximum(np.linalg.norm(pn,axis=1,keepdims=True),1e-9)
out_=((pv[T].mean(1)-[0,10,0])*fn).sum(1).mean(); print('skin faces out' if out_>0 else 'skin faces in: turned'); pn*=np.sign(out_)
r=np.random.RandomState(SEED); C=[]; I=[]; G=[]                 # corners, triangles, pieces
def corner(at,n,uv,src): C.append((at,n,uv,src,None)); return len(C)-1
def face_uv(k,x,y): return ((12+52*(k%8+.07+.86*x))/1024,1-(885-340*y)/1024)      # the faces of the crystals in the picture (erenhard.py), each from its foot to its tip
COLS,ROWS=8,1
def tri(a,b,c,ua,ub,uc,out,src):
    """a flat triangle with its own corners, seen from outside (it goes round the same way as his skin does)"""
    n=np.cross(b-a,c-a); l=np.linalg.norm(n)
    if l<1e-6: return
    if n@out<0: b,c,ub,uc,n=c,b,uc,ub,-n
    for at,u in((a,ua),(b,ub),(c,uc)): I.append(corner(at,n/l,u,src))
def piece(where,grow,hit,mid,src,start): G.append([where,int(p.V['b'][first[src],0]),mid,float(np.clip(grow,0,1)),hit,start,len(I)-start])
full=p.T[0]; W4=wel[full]                                   # his skin, with its places in the picture
def shell(where,parts,grow,hit,high):
    """the skin itself, a little further out: one piece for each part, with walls where the next part breaks at another time"""
    lab=np.full(len(pv),-1); [lab.__setitem__(ids,k) for k,(ids,_) in enumerate(parts)]; q=lab[W4]; whole=(q>=0).all(1); own=np.where(q[:,1]==q[:,2],q[:,1],q[:,0]); own[~whole]=-1; vn=p.V['n'].astype(float); vn/=np.maximum(np.linalg.norm(vn,axis=1,keepdims=True),1e-9)
    side={}
    for t in np.nonzero(own>=0)[0]:
        for a,b in((0,1),(1,2),(2,0)): side.setdefault(tuple(sorted((W4[t,a],W4[t,b]))),[]).append((t,a,b))
    for k,(ids,mid) in enumerate(parts):
        ts=np.nonzero(own==k)[0]
        if not len(ts): continue
        start=len(I); new={}; h=high[hit[k]]
        for i in np.unique(full[ts]): C.append((v[i]+pn[wel[i]]*h,vn[i],p.V['uv'][i],wel[i],p.V['t'][i])); new[i]=len(C)-1
        for t in ts: I.extend(new[i] for i in full[t])
        for e,l in side.items():
            mine=[x for x in l if own[x[0]]==k]
            if not mine or any(own[x[0]]!=k and hit[own[x[0]]]==hit[k] for x in l) or len(mine)>1: continue
            t,a,b=mine[0]; i,j=full[t][a],full[t][b]; A,B=v[i]+pn[wel[i]]*h,v[j]+pn[wel[j]]*h; A0,B0=v[i]-pn[wel[i]]*.05,v[j]-pn[wel[j]]*.05; w=(A+B)/2-v[full[t]].mean(0); n=pn[wel[i]]+pn[wel[j]]; n/=np.linalg.norm(n); w=w-n*(w@n); f=r.randint(8); U=[face_uv(f,.2,.80),face_uv(f,.8,.80),face_uv(f,.8,.98),face_uv(f,.2,.98)]; tri(A0,B0,B,U[0],U[1],U[2],w,wel[i]); tri(A0,B,A,U[0],U[2],U[3],w,wel[i])
        piece(where,grow[k],hit[k],pv[mid]+pn[mid]*h,mid,start)
def cells(use,N,axis,stretch=.62,tight=None):
    """parts of about the same size on this piece of his skin, a little longer along the limb"""
    ok=np.zeros(len(pv),bool); ok[use]=True; t=T[ok[T].all(1)]; E=np.unique(np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1),axis=0); d=pv[E[:,0]]-pv[E[:,1]]; al=d@axis; w=np.sqrt(np.maximum((d*d).sum(1)-al*al*(1-stretch*stretch),1e-8))*(tight(pv[E].mean(1)) if tight else 1); M=coo_matrix((np.r_[w,w],(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),shape=(len(pv),)*2).tocsr(); use=np.unique(t); seeds=[use[r.randint(len(use))]]; D=dijkstra(M,indices=seeds[0])[use]
    for _ in range(N-1): D[~np.isfinite(D)]=-1; k=use[D.argmax()]; seeds.append(k); D=np.minimum(np.where(D<0,1e9,D),dijkstra(M,indices=k)[use])
    for _ in range(4):
        lab=dijkstra(M,indices=seeds)[:,use].argmin(0); seeds=[use[lab==k][np.linalg.norm(pv[use[lab==k]]-pv[use[lab==k]].mean(0),axis=1).argmin()] if (lab==k).any() else seeds[k] for k in range(N)]
    lab=dijkstra(M,indices=seeds)[:,use].argmin(0); return [(use[lab==k],seeds[k]) for k in range(N) if (lab==k).sum()>5]
from scipy.spatial import ConvexHull
cr=lambda a,b:a[0]*b[1]-a[1]*b[0]
def chunks(where,use,N,grow,hit,high,axis,tight=None,seed=1):
    """Ice: thin frost right on his skin, and on it thick pieces with flat faces and sharp edges, set close to each other like stones in a wall. None of them sticks out like a spike."""
    parts=cells(use,N,axis,.72,tight); rr=np.random.RandomState(seed)
    shell(where,parts,[grow(pv[k]) for _,k in parts],[hit(pv[k]) for _,k in parts],[.055,.05,.045])
    for ids,mid in parts:
        n=pn[ids].mean(0); n/=np.linalg.norm(n); c=pv[ids].mean(0); a=axis-n*(axis@n); a/=max(1e-6,np.linalg.norm(a)); b=np.cross(n,a); q=np.stack([(pv[ids]-c)@a,(pv[ids]-c)@b],1)
        if len(ids)<6: continue
        try: hull=ConvexHull(q).vertices
        except Exception: continue
        # five to seven corners: the ones that keep the most of the outline
        k=list(hull)
        while len(k)>rr.randint(5,8):
            ar=[abs(cr(q[k[i]]-q[k[i-1]],q[k[(i+1)%len(k)]]-q[k[i]])) for i in range(len(k))]; k.pop(int(np.argmin(ar)))
        size=np.sqrt(abs(ConvexHull(q[k]).volume)); h=high*np.clip(size/1.5,.55,1.25)*rr.uniform(.8,1.2); src=ids[k]; start=len(I); grow_=(1.07,1.0)
        low=np.array([c+(pv[s_]-c)*1.05-pn[s_]*.06 for s_ in src]); tilt=rr.uniform(-.16,.16,2)*h; top=[]; ring=[]
        for s_ in src:
            d=pv[s_]-c; e=d*rr.uniform(.90,1.0); ring.append(c+e+pn[s_]*h*rr.uniform(.45,.62)); t_=d*rr.uniform(.56,.72); u_=np.array([t_@a,t_@b]); top.append(c+t_+n*(h*1.02+u_@tilt)+pn[s_]*.03)
        peak=c+n*(h*rr.uniform(1.04,1.16))+(a*rr.uniform(-.14,.14)+b*rr.uniform(-.14,.14))*size; f=rr.randint(8); m=len(k); U=lambda x,y: face_uv(f,x,y)
        for i in range(m):
            i2=(i+1)%m; w=(low[i]+low[i2])/2-c; f2=rr.randint(8); V_=lambda x,y,f2=f2: face_uv(f2,x,y); s0,s1=src[i],src[i2]
            for p0,p1,p2,p3,y0,y1 in((low[i],low[i2],ring[i2],ring[i],.05,.45),(ring[i],ring[i2],top[i2],top[i],.45,.8)): tri(p0,p1,p2,V_(0,y0),V_(1,y0),V_(1,y1),w+n*.3,s0); tri(p0,p2,p3,V_(0,y0),V_(1,y1),V_(0,y1),w+n*.3,s0)
            tri(top[i],top[i2],peak,U(.1+.8*i/m,.75),U(.1+.8*i2/m,.75),U(.5,.98),n,s0)
        piece(where,min(1,grow(pv[mid])+.12),hit(pv[mid]),c,mid,start)
def leg(where,s):
    toes=[i for i in range(p.nb) if up(i)==K[s+'Foot']]; knee,foot=home(K[s+'Leg']),home(K[s+'Foot']); bones=under(K[s+'Up'])-set(toes); y=pv[:,1]; top=foot[1]+(knee[1]-foot[1])*.80
    edge=.35*np.sin(np.arctan2(pv[:,0]-knee[0],pv[:,2]-knee[2])*3+where)                       # its upper end goes up and down
    use=np.nonzero(np.isin(lead,list(bones))&(y<top+edge)&(y>foot[1]-.95)&~((y<foot[1]+.1)&((pv[:,2]-foot[2])*fz>.75)))[0]; print(s,'ice from %.1f to %.1f m'%(pv[use][:,1].min(),pv[use][:,1].max()),len(use),'corners')
    grow=lambda q:float(np.clip((q[1]-foot[1]+.9)/(top-foot[1]+1.2)*.86+r.uniform(-.05,.05),0,1)); mid=(foot[1]+top)/2
    def hit(q):                                              # a third with every hit: his shin, his calf, his ankle
        if q[1]<foot[1]+1.1: return 2
        return 0 if (q[2]-knee[2])*fz>-.1 else 1
    chunks(where,use,PLATES,grow,hit,.40,np.array([0,1.,0]),lambda q:np.interp(q[:,1],[foot[1]-.9,foot[1]+.8,mid,top],[1.5,1.6,1.05,1.0]),SEED+where)
leg(0,'L'); leg(1,'R')
# his nape: only the back of his neck
near=np.nonzero((np.linalg.norm((pv-nape)*[.80,1,1],axis=1)<1.32+.10*np.sin(np.arctan2(pv[:,1]-nape[1],pv[:,0])*7))&(pn[:,2]*fz<.15)&(pv[:,2]*fz<.45)&(pv[:,1]<nape[1]+.75)&~np.isin(lead,list(under(K['LArm'])|under(K['RArm']))))[0]; print('nape',len(near),'corners')
chunks(2,near,7,lambda q:float(r.uniform(0,.45)),lambda q:0,.36,np.array([0,1.,0]),None,SEED+9)
# ---- write ----
n=len(C); at=np.array([c[0] for c in C]); no=np.array([c[1] for c in C]); uv=np.array([c[2] for c in C]); src=first[[c[3] for c in C]]; tan=np.zeros((n,4)); tan[:,3]=1
for t in range(0,len(I),3):
    if C[I[t]][4] is None: d=at[I[t+1]]-at[I[t]]; tan[I[t:t+3],:3]=d/max(1e-9,np.linalg.norm(d))
for i,c in enumerate(C):
    if c[4] is not None: tan[i]=c[4]
o=[b'ERC1',struct.pack('<i',n)]
for i in range(n): o.append(struct.pack('<12f',*at[i],*no[i],*uv[i],*tan[i])+p.V['b'][src[i]].tobytes()+p.V['w'][src[i]].tobytes())
o.append(struct.pack('<i',len(I))+np.array(I,'<u2').tobytes()+(b'\0\0' if len(I)%2 else b'')); o.append(struct.pack('<i',len(G)))
for w,b,mid,grow,hit,a,c in G: m=(B4[b]@np.r_[mid,1])[:3]; o.append(struct.pack('<2i4f3i',w,b,*m,grow,hit,a,c))
d=b''.join(o); open(OUT,'wb').write(d); print(OUT,len(d)//1024,'KB corners',n,'triangles',len(I)//3,'pieces',[sum(g[0]==w for g in G) for w in(0,1,2)],'by hit',[[sum(g[0]==w and g[4]==h for g in G) for h in range(3)] for w in(0,1)])
