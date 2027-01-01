import ctypes as C,numpy as np,pickle,os,scipy.ndimage as nd,numba as nb
from col import *; from gmesh import polys
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
L=C.CDLL('/root/nav/libnav.so'); L.nav_build.restype=C.c_void_p; L.nav_ms.restype=C.c_double
fp=lambda a:a.ctypes.data_as(C.POINTER(C.c_float)); ip=lambda a:a.ctypes.data_as(C.POINTER(C.c_int)); bp=lambda a:a.ctypes.data_as(C.POINTER(C.c_ubyte))
class Mesh:
    def __init__(s,V,T,area,lo,hi,cs=.4,ch=.2,height=9,climb=1.,radius=0.,wide=0.,minreg=100,simp=1.3,edge=0.,most=0):
        V=np.ascontiguousarray(V,np.float32);T=np.ascontiguousarray(T,np.int32);area=np.ascontiguousarray(area,np.uint8);lo=np.array(lo,np.float32);hi=np.array(hi,np.float32)
        s.h=L.nav_build(fp(V),len(V),ip(T),len(T),bp(area),fp(lo),fp(hi),*[C.c_float(x) for x in(cs,ch,height,climb,radius,wide)],int(minreg),C.c_float(simp),C.c_float(edge),int(most)); assert s.h; s.h=C.c_void_p(s.h); s.ms=L.nav_ms(s.h)
        o=np.zeros(4,np.int32); L.nav_size(s.h,ip(o)); s.np,s.nv,s.nt,_=map(int,o)
    def poly(s,i): v=np.zeros((6,3),np.float32);n=C.c_int();a=C.c_int(); L.nav_poly(s.h,i,C.byref(n),fp(v),C.byref(a)); return v[:n.value].astype(float),a.value
    def polys(s): return [s.poly(i) for i in range(s.np)]
    def detail(s,i): v=np.zeros((256,3),np.float32);t=np.zeros((256,4),np.uint8);n=C.c_int();m=C.c_int(); L.nav_detail(s.h,i,C.byref(n),fp(v),C.byref(m),bp(t)); return v[:n.value].astype(float),t[:m.value,:3].astype(int)
    def islands(s,flags=3): o=np.zeros(s.np,np.int32); k=L.nav_islands(s.h,flags,ip(o)); return k,o
    def sample(s,p,r=30.,flags=3): o=np.zeros(3,np.float32);q=C.c_uint(); ok=L.nav_sample(s.h,fp(np.array(p,np.float32)),C.c_float(r),flags,fp(o),C.byref(q)); return o.astype(float) if ok else None
    def path(s,a,b,r=30.,flags=3,cost=1.): out=np.zeros((2000,3),np.float32);f=C.c_int(); n=L.nav_path(s.h,fp(np.array(a,np.float32)),fp(np.array(b,np.float32)),C.c_float(r),flags,C.c_float(cost),fp(out),2000,C.byref(f)); return out[:n].astype(float),bool(f.value)
    def __del__(s):
        if getattr(s,'h',None): L.nav_free(s.h)
BOX=dict(utg=(-420,560,-380,620),camp=(-420,580,-380,600),shig=(-590,590,-640,640),forest=(-990,990,-985,1000))
SKIP=('Terrain','OuterGrass','RoofCollider')
def parts(o):
    "a collider in the pieces that hang together"
    V,T=tris(o)
    if not len(T): return
    if o['kind']!=1 or len(T)<30: yield V,T; return
    _,w=np.unique((V*100).round().astype(np.int64),axis=0,return_inverse=True); w=w.ravel(); t=w[T]; n=w.max()+1
    k,lab=connected_components(coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),shape=(n,n)),directed=False); lt=lab[t[:,0]]
    od=np.argsort(lt,kind='stable'); sp=np.flatnonzero(np.diff(lt[od]))+1
    for q in np.split(od,sp): yield V,T[q]
LOW=2.3        # what is not higher than this over the ground is stepped over: curbs, fences, barrels
def deck(n,o,V,T):      # may titans walk on this? the stone bridges of the new town
    if n!='shig_new' or 'TownSolid' not in o['path']: return False
    a=V[T].reshape(-1,3); lo,hi=a.min(0),a.max(0); return -322<lo[0]<-320 and -253.5<hi[0]<-251 and hi[1]<5
def solids(n):
    "all triangles that titans must go around, and which of them they may walk on"
    VV=[];TT=[];A=[];k=0; low=0
    for o in load(name(n)):
        if o['rb'] or any(s in o['path'] for s in SKIP): continue
        for V,T in parts(o):
            a=V[T].reshape(-1,3); lo,hi=a.min(0),a.max(0)
            if n.startswith('shig') and o['kind']==1:      # the low walls along the canal hang together with the big wall
                T=T[(V[T][:,:,1].max(1)>LOW)|deck(n,o,V,T)]
                if not len(T): continue
            if hi[1]<=LOW or lo[1]>25: low+=hi[1]<=LOW; continue
            u,i=np.unique(T,return_inverse=True); VV.append(V[u]); TT.append(i.reshape(-1,3)+k); k+=len(u); t=V[T]; nn=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); nn/=np.linalg.norm(nn,axis=1)[:,None]+1e-9
            A.append(np.where(deck(n,o,V,T)&(np.abs(nn[:,1])>.75),63,0))
    if n in('shig_new','shig_game'):      # the two gates of the canal are open below: nobody goes out there
        a=np.radians(np.linspace(-90,90,60)); ring=np.concatenate([np.c_[400*np.sin(a),55+400*np.cos(a)],[[400,-455],[-400,-455],[-400,55]]])
        for p,q in zip(ring[:-1],ring[1:]): VV.append(np.array([[p[0],-1,p[1]],[q[0],-1,q[1]],[q[0],20,q[1]],[p[0],20,p[1]]],float)); TT.append(np.array([[0,1,2],[0,2,3]])+k); k+=4; A.append(np.zeros(2,int))
    return np.concatenate(VV),np.concatenate(TT),np.concatenate(A).astype(np.uint8)
def ground(b): x0,x1,z0,z1=b; return np.array([[x0,0,z0],[x1,0,z0],[x1,0,z1],[x0,0,z1]],float),np.array([[0,2,1],[0,3,2]])
CS=.5
@nb.njit
def _rast(V,T,x0,z0,cs,nx,nz,lo,hi,blk):
    for t in range(len(T)):
        a=V[T[t,0]];b=V[T[t,1]];c=V[T[t,2]]
        if max(a[1],b[1],c[1])<lo or min(a[1],b[1],c[1])>hi: continue
        e1=b-a;e2=c-a; n=max(1,int(max(np.sqrt((e1*e1).sum()),np.sqrt((e2*e2).sum()),np.sqrt(((c-b)**2).sum()))/(cs*.5)))
        if n>6000: n=6000
        for i in range(n+1):
            for j in range(n+1-i):
                p=a+e1*(i/n)+e2*(j/n); ix=int((p[0]-x0)/cs);iz=int((p[2]-z0)/cs)
                if 0<=ix<nx and 0<=iz<nz and lo<p[1]<hi: blk[iz,ix]=1
def truth(n,V=None,T=None,A=None):
    "where the solid things really are at 2.3 to 9 m (insides of closed houses too), and how far every place is from them"
    if V is None: V,T,A=solids(n)
    x0,x1,z0,z1=BOX[n.split('_')[0]]; nx,nz=int((x1-x0)/CS),int((z1-z0)/CS); blk=np.zeros((nz,nx),np.uint8)
    _rast(V,T[A==0],x0,z0,CS,nx,nz,LOW,9.,blk); free=blk==0
    d=(nd.distance_transform_edt(free)*CS).astype(np.float32); op=d>.8; lab,k=nd.label(op); c=np.bincount(lab.ravel()); c[0]=0; big=np.isin(lab,np.flatnonzero(c>c.max()*.02)); reach=(nd.distance_transform_edt(~big)*CS<=.8)&free
    sol=~reach; return sol,(nd.distance_transform_edt(~sol)*CS).astype(np.float32),None
