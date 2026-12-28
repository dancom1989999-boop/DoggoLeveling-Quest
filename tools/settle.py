# The last step for every drawn building (forest.py, camp.py, keep.py). The game draws only the front of a face, and where two faces lie in one plane it can't
# decide which is in front: they flicker. So here every face gets a place of its own: the biggest stays, what lies on it comes out a centimetre. After that
# everything that nobody can ever see goes: what is inside something solid, what lies flat on something, what is under the ground.
#   m.v, m.n, m.u, m.t as in forest.py; m.p: which part each corner belongs to; m.full: the solid parts: which part, middle, axes (as columns), half sizes
import numpy as np
from collections import defaultdict
STEP,NEAR=.011,.0065                                            # how far one is put before the other; closer than this is "the same place"
def cross2(o,a,b): return (a[...,0]-o[...,0])*(b[...,1]-o[...,1])-(a[...,1]-o[...,1])*(b[...,0]-o[...,0])
def lapped(S,T,eps=.004):                                       # triangles S (n,3,2) and T (m,3,2) in one plane: does any of S lie on any of T, by more than eps?
    S,T=np.repeat(S,len(T),0),np.tile(T,(len(S),1,1)); ok=np.ones(len(S),bool)
    for X in(S,T):
        for k in range(3):
            d=X[:,(k+1)%3]-X[:,k]; l=np.maximum(np.linalg.norm(d,axis=1),1e-9)[:,None]; n=np.stack([d[:,1],-d[:,0]],1)/l
            a,b=np.einsum('nij,nj->ni',S,n),np.einsum('nij,nj->ni',T,n); ok&=np.minimum(a.max(1),b.max(1))-np.maximum(a.min(1),b.min(1))>eps
    return bool(ok.any())
def facets(v,t,p):                                              # all triangles of one part that lie in one plane: normal, distance, area, triangles
    P=v[t]; c=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); l=np.linalg.norm(c,axis=1); g=c/np.maximum(l,1e-12)[:,None]; d=(g*P[:,0]).sum(1); D=defaultdict(list)
    for i,k in enumerate(zip(p[t[:,0]].tolist(),*np.round(g*500).astype(int).T.tolist(),np.round(d*2000).astype(int).tolist())):
        if l[i]>2e-5: D[k].append(i)
    F=[]
    for k,q in D.items(): j=q[int(np.argmax(l[q]))]; F.append((k[0],g[j],float(d[j]),float(l[q].sum()/2),q))
    return P,F
def pairs(P,F,reach):                                           # which of them lie over each other, looking the same way, no further apart than this
    N=defaultdict(list)
    for i,f in enumerate(F): N[tuple(np.round(f[1]*250).astype(int))].append(i)
    out=[]
    for l in N.values():
        if len(l)<2: continue
        n=F[l[0]][1]; a=np.cross(n,[0,1,0]) if abs(n[1])<.9 else np.array([1.,0,0]); a/=np.linalg.norm(a); B=np.stack([a,np.cross(n,a)],1); d=np.array([F[i][2] for i in l]); o=np.argsort(d); l=[l[i] for i in o]; d=d[o]
        T=[P[F[i][4]]@B for i in l]; lo=np.array([q.min((0,1)) for q in T]); hi=np.array([q.max((0,1)) for q in T]); part=np.array([F[i][0] for i in l])
        for i in range(len(l)):
            e=np.searchsorted(d,d[i]+reach,'right'); j=np.arange(i+1,e)
            if not len(j): continue
            j=j[(np.minimum(hi[j],hi[i])-np.maximum(lo[j],lo[i])>.004).all(1)&(part[j]!=part[i])]
            for q in j:
                s,t=T[i],T[q]; s=s[((s.max(1)>lo[q])&(s.min(1)<hi[q])).all(1)]; t=t[((t.max(1)>lo[i])&(t.min(1)<hi[i])).all(1)]
                if len(s) and len(t) and lapped(s,t): out.append((l[i],l[q]))
    return out
def settle(m,ground=None,big=1.):                               # ground: from, to: no face that looks up may stay between these heights
    v=np.array(m.v,float); t=np.array(m.t).reshape(-1,3); p=np.array(m.p); assert len(p)==len(v),m.name; moved=0
    for _ in range(3):                                          # moving one can bring it to another: look again
        P,F=facets(v,t,p); near=defaultdict(list)
        for a,b in pairs(P,F,.07*big): near[a].append(b); near[b].append(a)
        at={}; shift=np.zeros_like(v); keys=np.unique(np.round(v*2e3+.3137).astype(np.int64),axis=0,return_inverse=True)[1].ravel(); who=defaultdict(list); n_=0
        for i in range(len(v)): who[(int(p[i]),int(keys[i]))].append(i)
        for i in sorted(range(len(F)),key=lambda i:-F[i][3]):
            n,d=F[i][1],F[i][2]; put=0.
            floor=ground is not None and n[1]>.995
            if near[i] or floor:
                for k in(0,1,-1,2,-2,3,4,5,6,7,8):
                    e=d+k*STEP*big
                    if floor and ground[0]<e<ground[1]: continue
                    if all(q not in at or abs(at[q]-e)>=NEAR*big for q in near[i]): put=k*STEP*big; break
            at[i]=d+put
            if put:
                n_+=1
                for c in {(int(p[c]),int(keys[c])) for c in t[F[i][4]].ravel()}: shift[who[c]]+=n*put
        v+=shift; moved+=n_
        if not n_: break
    # what can't be seen
    P=v[t]; c=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); l=np.linalg.norm(c,axis=1); g=c/np.maximum(l,1e-12)[:,None]; gone=l<2e-6; mine=p[t[:,0]]; lo,hi=P.min(1),P.max(1)
    if ground is not None: gone|=(hi[:,1]<ground[0]-.01)|((g[:,1]<-.9)&(hi[:,1]<ground[1]+.03))
    for part,mid,R,h in m.full:
        w=np.abs(R)@h+.02*big; k=np.flatnonzero(~gone&(mine!=part)&(lo>mid-w).all(1)&(hi<mid+w).all(1))
        if not len(k): continue
        q=np.einsum('nij,jk->nik',P[k]-mid,R); a=np.abs(q)-h; inside=(a<-.001).all((1,2)); gn=g[k]@R; flat=np.zeros(len(k),bool)
        for x in range(3):                                      # lies on one of its sides and looks at it
            rest=[y for y in range(3) if y!=x]; s=np.sign(q[:,0,x]); flat|=(a[:,:,rest]<.004).all((1,2))&(np.sign(q[:,:,x])==s[:,None]).all(1)&(a[:,:,x]<.016*big).all(1)&(a[:,:,x]>-.03*big).all(1)&(gn[:,x]*s<-.999)
        gone[k[inside|flat]]=True
    t=t[~gone]; used,inv=np.unique(t.ravel(),return_inverse=True); m.v=list(v[used]); m.n=[m.n[i] for i in used]; m.u=[m.u[i] for i in used]; m.p=[m.p[i] for i in used]; m.t=inv.ravel().tolist()
    return moved,int(gone.sum())
def hang(m,log):                                                # no lantern floats: it stands on something, or it hangs from what is over it, or it gets an arm to what is beside it
    V=np.array(m.v)[np.array(m.t).reshape(-1,3)]; a,e1,e2=V[:,0],V[:,1]-V[:,0],V[:,2]-V[:,0]; bad=[]; add=[]
    def ray(p,d):
        d=np.array(d,float); h=np.cross(d,e2); det=(e1*h).sum(1); ok=np.abs(det)>1e-12; f=1/np.where(ok,det,1); s=p-a; u=f*(s*h).sum(1); q=np.cross(s,e1); v=f*(q@d); t=f*(e2*q).sum(1); t=t[ok&(u>=0)&(v>=0)&(u+v<=1)&(t>.02)]; return float(t.min()) if len(t) else 99.
    for p,r in m.lamps:
        if any(ray(p+[x,-.2,z],(0,-1,0))<.12 for x in(-.08,.08) for z in(-.08,.08)): continue      # stands
        up=[ray(p+[x,.43,z],(0,1,0)) for x,z in((.003,.004),(.02,.0),(-.01,.02))]; l=min(up)
        if l<6: add.append((p+[0,.4,0],p+[0,.45+l,0],.012)); continue
        side=[(ray(p+[0,.4,0],(np.cos(k*np.pi/8),0,np.sin(k*np.pi/8))),k) for k in range(16)]; l,k=min(side)
        if l<3.5: w=np.array([np.cos(k*np.pi/8),0,np.sin(k*np.pi/8)]); add.append((p+[0,.41,0]-w*.12,p+[0,.41,0]+w*(l+.03),.035)); continue
        bad.append(p.round(1).tolist())
    o,R=m.o,m.r; m.o,m.r=np.zeros(3),np.eye(3)
    for a_,b_,q in add: log(m,a_,b_,q)
    m.o,m.r=o,R; return bad
