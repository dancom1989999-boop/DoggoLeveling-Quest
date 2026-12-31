# The buildings of the new Shiganshina were made without undersides: from the street you looked through every ledge, tower and jutting floor. This closes them, in what you see and in what stops you.
#   python3 undersides.py <map file> <out file> [names of nothing]        works on the finished files of both versions (lodpack.py)
import sys,struct,zlib,math,numpy as np,mapbox_earcut as ear
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
b=open(sys.argv[1],'rb').read(); raw=zlib.decompress(b[4:],-15); g,nf,npc,nu=struct.unpack_from('<4i',raw); p=16+g*8; head=raw[16:p]
F=[struct.unpack_from('<4f3i',raw,p+i*28) for i in range(nf)]; p+=nf*28; rest=raw[p:p+npc*28+nu*24]; PC=[struct.unpack_from('<4f3i',rest,i*28) for i in range(npc)]; PU=[struct.unpack_from('<i5f',rest,npc*28+i*24) for i in range(nu)]; p+=npc*28+nu*24
def rows(a,n,r): h=np.frombuffer(a,np.uint8,n*r*2).astype(int).reshape(2,r,n); return (h[0]|h[1]<<8).astype(np.uint16).astype(np.int16).astype(int)
def lohi(a): h=(a.reshape(-1).astype(np.int16)).astype(int)&65535; return np.r_[h&255,h>>8].astype('u1').tobytes()
def back(ix): new=np.maximum.accumulate(np.r_[-1,ix])[:-1]+1; d=(new-ix).astype(int); assert d.min()>=0; return np.r_[d&255,d>>8].astype('u1').tobytes()
FORMS=[]
for f in F:
    n,t,s=f[4:]; q=rows(raw[p:p+n*10],n,5); l=np.frombuffer(raw,np.uint8,n,p+n*10).astype(int); p+=n*11; h=np.frombuffer(raw,np.uint8,t*2,p).astype(int).reshape(2,t); d=h[0]|h[1]<<8; p+=t*2; new=np.cumsum(d==0)-(d==0); S=rows(raw[p:p+s*6],s,3) if s else np.zeros((3,0),int); p+=s*6; FORMS.append([q,l,(new-d).reshape(-1,3),S])
tail=raw[p:]
where={}                                                 # how high the things made of a form stand
for q in PC:
    for k in range(q[5],q[5]+q[6]): u=PU[k]; where.setdefault(u[0],[]).append(u[2])
D=[]
for el in(-88,-60,-32,-12): D+=[Vector((math.cos(math.radians(el))*math.cos(a),math.sin(math.radians(el)),math.cos(math.radians(el))*math.sin(a))) for a in np.arange(1 if el<-80 else 8)*math.tau/(1 if el<-80 else 8)+el]
def loops(P,T,top=False):
    """the open rims whose lid would look down: lists of corners, and for each the triangle that ends there"""
    key=np.round(P*50).astype(np.int64); _,first,W=np.unique(key,axis=0,return_index=True,return_inverse=True); W=W.reshape(-1); have={}
    for i,t in enumerate(T):
        a=W[t]
        for j in range(3):
            e=(a[j],a[(j+1)%3])
            if e[0]!=e[1]: have.setdefault(e,[]).append((i,j))
    nxt={}
    for (x,y),l in have.items():
        m=len(l)-len(have.get((y,x),()))
        for i,j in l[:max(m,0)]:
            c=P[T[i][(j+2)%3]]; e0,e1=P[first[x]],P[first[y]]; w=c-e0; e=e1-e0; e=e/max(np.linalg.norm(e),1e-9); h=w-e*(w@e)
            if (h[1]<-.35*np.linalg.norm(h) if top else h[1]>.35*np.linalg.norm(h)): nxt.setdefault(y,[]).append((x,i,j))        # the side rises from this edge; the lid goes the other way along it
    out=[]
    while nxt:
        s=next(iter(nxt)); L=[]; at=s; ok=False
        for _ in range(4000):
            if at not in nxt: break
            c=nxt[at]; k=0
            if len(c)>1 and L:                            # where rims touch: the sharpest turn, so each keeps to itself
                d0=P[first[at]]-P[first[L[-1][0]]]; k=max(range(len(c)),key=lambda q:-math.atan2(*(lambda d1:(d0[0]*d1[2]-d0[2]*d1[0],d0[0]*d1[0]+d0[2]*d1[2]))(P[first[c[q][0]]]-P[first[at]]))*SIGN)
            to,i,j=c.pop(k)
            if not c: del nxt[at]
            L.append((at,i,j)); at=to
            hit=[n for n,x in enumerate(L) if x[0]==at]
            if hit:
                out.append([(first[x[0]],x[1],x[2]) for x in L[hit[0]:]]); L=L[:hit[0]]
                if not L: ok=True; break
                
    return out
stat=dict(caps=0,tris=0,solid=0,holes=0); names=[]; many={}
SIGN=1
for fi,(q,l,T,S) in enumerate(FORMS):
    f=F[fi]; P=q[:3].T/f[3]+np.array(f[:3]); 
    if len(T)<4: continue
    lowest=min(where.get(fi,[0.])); floor=P[:,1].min(); R=loops(P,T); tree=BVHTree.FromPolygons([Vector(x) for x in P],[tuple(map(int,t)) for t in T if len(set(map(tuple,np.round(P[t]*1000).astype(int))))==3])
    C=[]
    for r in R:
        c=P[[x[0] for x in r]]
        if len(c)<3: continue
        n=sum(np.cross(c[i]-c[0],c[(i+1)%len(c)]-c[0]) for i in range(1,len(c)))/2; a=np.linalg.norm(n)
        if a<.006: continue
        C.append((r,c,n/a,a))
    lids=[x for x in C if x[2][1]<-.5 and abs((x[1]-x[1].mean(0))@x[2]).max()<.05+.03*math.sqrt(x[3])]; holes=[x for x in C if x[2][1]>.5]
    nq,nl,nt,ns=[],[],[],[]; count=q.shape[1]; tops=[]
    if any(x[3]>4 for x in lids):                          # rooms that are open above: their stairs go through here
        for r in loops(P,T,True):
            c=P[[x[0] for x in r]]
            if len(c)<3: continue
            n=sum(np.cross(c[i]-c[0],c[(i+1)%len(c)]-c[0]) for i in range(1,len(c)))/2; a=np.linalg.norm(n)
            if a>3 and abs(n[1])>.9*a and np.ptp(c[:,1])<.3: tops.append((c,a))
        tops.sort(key=lambda x:-x[1])
    for r,c,n,a in lids:
        m=c.mean(0)
        if c[:,1].max()+lowest<.12 or c[:,1].max()<floor+.02: continue      # it stands on the ground
        ux=np.array([1.,0,0]); ux=ux-n*(ux@n); ux/=np.linalg.norm(ux); uy=np.cross(n,ux); two=lambda v:np.stack([(v-m)@ux,(v-m)@uy],-1); poly=two(c); rings=[poly]; pts=[c]
        def inside(pt,po): x,y=pt; k=False; j=len(po)-1; 
        from matplotlib.path import Path
        pa=Path(poly)
        for hr,hc,hn,ha in holes:
            if ha<a*.98 and abs((hc-m)@n).max()<.04 and pa.contains_points(two(hc)).mean()>.6: rings.append(two(hc)); pts.append(hc); stat['holes']+=1
        if a>4:
            took=[]
            for tc,ta in tops:
                t2=two(tc)
                if ta<a*1.02 and abs((tc-m)@n).max()<.45 and pa.contains_points(m2:=t2*.985+t2.mean(0)*.015).mean()>.95 and not any(q_.contains_points([t2.mean(0)])[0] for q_ in took): took.append(Path(t2)); rings.append(m2); pts.append(tc-((tc-m)@n)[:,None]*n); stat['holes']+=1; many.setdefault(fi,[]).append((round(a),round(ta)))
        allp=np.concatenate(rings); all3=np.concatenate(pts); tri=ear.triangulate_float64(allp,np.cumsum([len(x) for x in rings]).astype(np.uint32)).reshape(-1,3).astype(int)
        if not len(tri): continue
        tr=[]
        for t in tri:
            w=np.cross(all3[t[1]]-all3[t[0]],all3[t[2]]-all3[t[0]]); 
            if np.linalg.norm(w)>1e-6: tr.append(t if w@n>0 else t[[0,2,1]])
        see=False
        for t in tr:                                      # can anybody look at it from below?
            z=all3[t]
            for bc in((1/3,1/3,1/3),(.9,.05,.05),(.05,.9,.05),(.05,.05,.9)):
                o=Vector(np.array(bc)@z+n*.03)
                for d in D:
                    h=tree.ray_cast(o,d,60.)[3]; gr=(o.y+lowest)/-d.y; h=min(60. if h is None else h,gr)
                    if h>1.: see=True; break
                if see: break
            if see: break
        if not see: continue
        # the picture: what is on the side above it, laid over the lid
        big=max(r,key=lambda x: np.linalg.norm(np.cross(P[T[x[1]][1]]-P[T[x[1]][0]],P[T[x[1]][2]]-P[T[x[1]][0]]))); uv=q[3:5,T[big[1]]].T.astype(float); lo,hi=uv.min(0),uv.max(0); s3=P[T[big[1]]]; e=max(np.linalg.norm(s3[1]-s3[0]),np.linalg.norm(s3[2]-s3[1]),np.linalg.norm(s3[0]-s3[2])); w=np.ptp(allp,axis=0); k=np.linalg.norm(hi-lo)/max(e,1e-6); size=np.minimum(hi-lo,w*k); size=np.maximum(size,1.)
        U=lo+(allp-allp.min(0))/np.maximum(w,1e-6)*size; base=np.concatenate([[l[x[0]] for x in r]]).mean(); li=np.full(len(allp),max(18.,min(base*.62,105.)))
        pos=np.round((all3-n*.012-np.array(f[:3]))*f[3]).astype(int); order=[]; idx={}
        for t in tr:
            for v in t:
                if v not in idx: idx[v]=count+len(order); order.append(v)
        nq.append(np.c_[pos,np.round(U)][order].T.astype(int)); nl.append(li[order].astype(int)); nt+=[[idx[v] for v in t] for t in tr]; count+=len(order); stat['caps']+=1; stat['tris']+=len(tr)
        if S.shape[1] and a>.25:
            for t in tr: ns.append(pos[t]); stat['solid']+=1
    if nt:
        names.append((fi,len(nt),len(T),round(float(P[:,1].max()))))
        FORMS[fi]=[np.concatenate([q]+nq,1),np.concatenate([l]+nl),np.concatenate([T,np.array(nt)]),np.concatenate([S]+[x.T for x in ns],1) if ns else S]
print(many); print(stat,'triangles',sum(len(f[2]) for f in FORMS)); print(sorted(names,key=lambda x:-x[1])[:14])
body=b''; NF=b''
for f,(q,l,T,S) in zip(F,FORMS):
    n=q.shape[1]; assert n<65000 and abs(q).max()<=32767 and T.max()==n-1; ix=T.reshape(-1)
    body+=lohi(q)+l.astype('u1').tobytes()+back(ix)+(lohi(S) if S.shape[1] else b''); NF+=struct.pack('<4f3i',*f[:4],n,len(ix),S.shape[1])
o=raw[:16]+head+NF+rest+body+tail; z=zlib.compressobj(9,zlib.DEFLATED,-15); z=z.compress(o)+z.flush(); z+=b'\0'*(-len(z)%4); open(sys.argv[2],'wb').write(struct.pack('<i',len(o))+z); print('file',len(b)//1024,'->',(len(z)+4)//1024,'KB')
