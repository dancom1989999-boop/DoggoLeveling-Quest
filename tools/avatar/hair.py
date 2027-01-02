# New hair styles for the players of Attack on Quest. Locks that grow on the head of the game and lie on it, each a closed lens that ends in a point, like those of the game.
import bpy,pickle,numpy as np,math
from scipy.spatial import cKDTree
D=pickle.load(open('/root/av/av.pkl','rb')); HV=D['AnimeHead']['v']; HN=D['AnimeHead']['n']; HT=np.concatenate(D['AnimeHead']['tris'])
C=np.array([0,.085,-.055]); rng=np.random.default_rng(5)
def nrm(a): a=np.asarray(a,float); return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-12)
from mathutils.bvhtree import BVHTree
from mathutils import Vector
B=BVHTree.FromPolygons(HV.tolist(),HT.tolist())
def onhead(d):
    """The point of the head in this direction, seen from its middle."""
    d=nrm(d); h=B.ray_cast(Vector(C+d*.5),Vector(-d)); return np.array(h[0]) if h[0] is not None else C+d*.1
SKN=None
def near(p):
    """Nearest point on the skin, the way out and how far outside."""
    q,n,i,_=B.find_nearest(Vector(p)); q=np.array(q); out=nrm(p-q); g=nrm(q-C)
    s=1 if np.dot(p-C,g)>=np.dot(q-C,g)-1e-5 else -1
    return q,(out*s if np.linalg.norm(p-q)>.004 else g),s*np.linalg.norm(p-q)
TV=D['Torso']['v']*1.25+np.array([0,-.53,-.1]); TT=np.concatenate(D['Torso']['tris']); BT=BVHTree.FromPolygons(TV.tolist(),TT.tolist())
def torso(p,r=.010,most=.006):      # the jacket, so that long hair lies on it
    if p[1]>-.03: return p
    q,n,i,d=BT.find_nearest(Vector(p)); q=np.array(q); a=TV[TT[i]]; n=nrm(np.cross(a[1]-a[0],a[2]-a[0])); n=n if np.dot(n,q-np.array([0,q[1],-.09]))>0 else -n
    h=np.dot(p-q,n) if d>.002 else 0
    h=d if h>0 else -d
    return p+n*min(most,r-h) if h<r else p
class Hair:
    def __init__(s): s.off=.004; s.v=[];s.n=[];s.t=[];s.k=0
    def add(s,v,n,t): s.v.append(v); s.n.append(n); s.t.append(np.asarray(t)+s.k); s.k+=len(v)
    def path(s,root,flow,length,lift=.010,grav=.0,steps=7,hug=.5,aim=None,curl=0,cf=2.,ph=0,body=True,rise=0):
        """A way for a lock: from the root along the head, drawn down by its weight or to a point, never into the skin."""
        p=onhead(root); q,n,_=near(p); f=nrm(flow); f=nrm(f-n*np.dot(f,n)); d=nrm(f+n*rise); P=[p+n*s.off]; fine=4; ds=length/(steps*fine); p=P[0].copy(); NN=[n]
        for i in range(steps*fine):
            t=(i+1)/(steps*fine); g=np.array([0,-grav,0.])
            if aim is not None: a=np.asarray(aim)-p; d=nrm(d+nrm(a)*.35*min(1,t*3))
            d=nrm(d+g*ds*40); p=p+d*ds; q,n,h=near(p); need=.003+lift*min(1,t*2.5)
            if h<need: p=p+n*(need-h); d=nrm(d-n*min(0,np.dot(d,n)))
            elif hug and h>need and t<.75 and rise==0: p=p-n*(h-need)*hug*.25; d=nrm(d-n*max(0,np.dot(d,n))*hug)
            if body: p=torso(p)
            if (i+1)%fine==0: P.append(p.copy()); NN.append(n)
        P=np.array(P); NN=np.array(NN)
        if curl:
            T=nrm(np.gradient(P,axis=0)); S_=nrm(np.cross(T,NN)); u=np.linspace(0,1,len(P))[:,None]; P=P+S_*np.sin(u*cf*2*math.pi+ph)*curl*u**.5+NN*(np.cos(u*cf*2*math.pi+ph)+1)*curl*.5*u**.5
        return P,NN
    def lock(s,P,N,w,th=.45,tip=.0,root=.55,belly=.45,prof=None,ring=5,roll=0.):
        """A lens along the way: widest at the belly, with a soft ridge on top."""
        m=len(P); T=nrm(np.gradient(P,axis=0)); S=nrm(np.cross(T,N)); N=nrm(np.cross(S,T))
        if roll: S,N=S*math.cos(roll)+N*math.sin(roll),N*math.cos(roll)-S*math.sin(roll)
        u=np.linspace(0,1,m)
        W=w*(prof(u) if prof else np.where(u<belly,root+(1-root)*np.sin(u/belly*math.pi/2),tip+(1-tip)*np.cos((u-belly)/(1-belly)*math.pi/2)**.8))
        a=np.array({6:[180,125,90,55,0,270],5:[180,118,62,0,270],8:[180,140,110,90,70,40,0,270]}[ring])*math.pi/180; r=len(a)
        V=[];NO=[]
        for i in range(m-1 if tip==0 else m):
            for k,x in enumerate(a):
                h=th*(1 if 0<x<math.pi+.01 and math.sin(x)>.01 else .35); V.append(P[i]+S[i]*W[i]*math.cos(x)+N[i]*W[i]*h*math.sin(x)); NO.append(nrm(S[i]*math.cos(x)*h+N[i]*math.sin(x)*(1 if h==th else .6)+(N[i]*.15 if k in(0,r-2) else 0)))
        q=m-1 if tip==0 else m; F=[]
        for i in range(q-1):
            for k in range(r): a0,b0=i*r+k,i*r+(k+1)%r; F+=[[a0,a0+r,b0],[b0,a0+r,b0+r]]
        if tip==0:
            V.append(P[-1]); NO.append(nrm(T[-1]+N[-1]*.4)); e=len(V)-1; F+=[[(q-1)*r+k,e,(q-1)*r+(k+1)%r] for k in range(r)]
        else: V.append(P[-1]+T[-1]*W[-1]*.3); NO.append(T[-1]); e=len(V)-1; F+=[[(q-1)*r+k,e,(q-1)*r+(k+1)%r] for k in range(r)]
        V=np.array(V);F=np.array(F); fn=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); mid=V[F].mean(1); near_=np.argmin(((mid[:,None]-P[None])**2).sum(2),1)
        if (np.einsum('ij,ij->i',fn,mid-P[near_])<0).mean()>.5: F=F[:,::-1]
        s.add(V,np.array(NO),F)
    def cap(s,line,off=.005,cut=None):
        """The hair close to the skin. line(direction) = how far inside the hair line, in metres."""
        # the triangles of the head are cut exactly along the line, and at the edge the hair goes into the skin
        V=[];N=[];F=[];K={}; f=np.array([line(p) for p in HV]); s.off=off-.001
        def put(p,n,g,key):
            if key not in K: e=min(1,max(0,g/.014)); e=e*e*(3-2*e); K[key]=len(V); V.append(p+n*(off*e-.0012*(1-e))); N.append(n)
            return K[key]
        KEY=[tuple(x) for x in HV.round(5)]; SN={}
        for k,n in zip(KEY,HN): SN[k]=SN.get(k,0)+n
        for t in HT:
            g=f[t]
            if (g<=0).all() or HV[t][:,1].mean()<-.09: continue
            poly=[]
            for i in range(3):
                a_,b_=t[i],t[(i+1)%3]; 
                if f[a_]>0: poly.append(put(HV[a_],nrm(SN[KEY[a_]]),f[a_],KEY[a_]))
                if (f[a_]>0)!=(f[b_]>0): x=f[a_]/(f[a_]-f[b_]); poly.append(put(HV[a_]+(HV[b_]-HV[a_])*x,nrm(SN[KEY[a_]]*(1-x)+SN[KEY[b_]]*x),0,tuple(sorted((KEY[a_],KEY[b_])))))
            for i in range(1,len(poly)-1): F.append([poly[0],poly[i],poly[i+1]])
        s.add(np.array(V),np.array(N),F)
    def done(s):
        v=np.concatenate(s.v);n=nrm(np.concatenate(s.n));t=np.concatenate(s.t); return dict(v=v,n=n,uv=np.zeros((len(v),2)),tris=[t])
def dr(az,el):
    """Direction from the middle of the head. az: 0 = front, 90 = left side of the picture (x+), 180 = back. el: 90 = top."""
    a,e=math.radians(az),math.radians(el); return np.array([math.sin(a)*math.cos(e),math.sin(e),math.cos(a)*math.cos(e)])
def line(front=.125,side=.055,back=-.02,ear=.03):
    """A hair line: height at the front, above the ears, at the neck."""
    def f(p):
        a=abs(math.atan2(p[0],p[2]-C[2]))/math.pi; h=np.interp(a,[0,.20,.32,.46,.56,.72,1],[front,front-.004,side+.035,side,side-.01,back+.01,back]); return p[1]-h
    return f
def J(a): return rng.uniform(-a,a)
