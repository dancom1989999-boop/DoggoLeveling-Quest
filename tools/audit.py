# geometry faults the preview can't show: python3 audit.py <camp.pkl|forest.pkl> [what: back,same,float,box,fit] [name..]   (gcc -O3 -o /tmp/back auditback.c -lm first)
import pickle,sys,struct,subprocess,numpy as np
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); from settle import facets,pairs
D=pickle.load(open(sys.argv[1],'rb')); MM=D['M'] if isinstance(D,dict) else D[6]
what=sys.argv[2].split(',') if len(sys.argv)>2 else ['back','same','float','box']; only=sys.argv[3:]
TILE='LOG,PLANK,DARK,SHINGLE,STONE,CANVAS,METAL,ROPE,THATCH,PAPER,BOOKS,GLOW,DIRT,RINGS,WINDOW,FLAG'.split(',')
def rots(q): x,y,z,w=q.T; return np.stack([np.stack([1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],1),np.stack([2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],1),np.stack([2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)],1)],1)
def dist(P,b,R):                                                # from each point to the nearest box, <0 inside
    o=np.full(len(P),1e9)
    for c,h,r in zip(b[:,:3],b[:,3:6],R):
        q=np.abs((P-c)@r)-h; o=np.minimum(o,np.linalg.norm(np.maximum(q,0),axis=1)+np.minimum(q.max(1),0))
    return o
def tiles(u): return (u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int)
def inside_mesh(P,V):                                           # points buried in the drawn thing: more back faces than front ones up, down and sideways
    a,b,c=V[:,0],V[:,1],V[:,2]; e1,e2=b-a,c-a; out=np.zeros(len(P),int)
    for d in(np.array([.013,1,.017]),np.array([1,.011,.019]),np.array([-1,.017,.013])):
        h=np.cross(d,e2); det=(e1*h).sum(1); ok=np.abs(det)>1e-9; f=1/np.where(ok,det,1)
        for i,p in enumerate(P):
            s=p-a; u=f*(s*h).sum(1); q=np.cross(s,e1); v=f*(q@d); t=f*(e2*q).sum(1); hit=ok&(u>=0)&(v>=0)&(u+v<=1)&(t>1e-4)
            if hit.any(): k=np.flatnonzero(hit)[t[hit].argmin()]; out[i]+=det[k]<0      # sees a back first
    return out
for m in MM:
    n,v,u,t,nn,b,p=m[:7]; marks=m[7]
    if n.startswith('leaves') or only and n not in only: continue
    t=t.reshape(-1,3); T=tiles(u)[t[:,0]]; V=v[t]; big=11 if n=='giant' else 1; b=np.array(b,float).reshape(-1,10); R=rots(b[:,6:]); g0=-1.27 if n=='lodge' else 0.
    if 'same' in what:
        P,F=facets(v,t,p); q=pairs(P,F,.004); a=[min(F[i][3],F[j][3]) for i,j in q]
        if q: i,j=q[int(np.argmax(a))]; print('%-10s SAME   %4d pairs in one plane, e.g. %s over %s at %s'%(n,len(q),TILE[T[F[i][4][0]]],TILE[T[F[j][4][0]]],V[F[i][4]].mean((0,1)).round(1)))
    if 'back' in what:
        lo,hi=v.min(0),v.max(0); S=max(1.1,(hi[0]-lo[0]+hi[2]-lo[2])/34); cams=[]; r=np.random.default_rng(3)
        for y in[1.6,.8,3,5,8,12,17,23,30,38,48]:
            if y>hi[1]+6 and y>3: continue
            X,Z=np.meshgrid(np.arange(lo[0]-4,hi[0]+4,S*(1 if y<6 else 2)),np.arange(lo[2]-4,hi[2]+4,S*(1 if y<6 else 2))); cams.append(np.column_stack([X.ravel(),np.full(X.size,y+g0),Z.ravel()])+r.uniform(-.3,.3,(X.size,3)))
        cams+= [np.array([(q[0]+x,q[1]+y,q[2]+z) for q in marks for x in(-.5,0,.5) for z in(-.5,0,.5) for y in(1.,1.6)])] if marks else []
        C=np.concatenate(cams); C=C[C[:,1]>g0+.3]
        if len(b): C=C[dist(C,b,R)>.2]
        C=C[inside_mesh(C,V)<3]
        if len(C)>1400: C=C[r.permutation(len(C))[:1400]]
        out=np.frombuffer(subprocess.run([__import__('os').environ.get('BACK','/tmp/back')],input=struct.pack('<2i',len(t)+1,len(C))+V.astype('<f4').tobytes()+np.array([-300,g0+.02,-300,0,g0+.02,500,300,g0+.02,-300],'<f4').tobytes()+C.astype('<f4').tobytes(),stdout=subprocess.PIPE,check=True).stdout,dtype=[('px','<i4'),('cams','<i4'),('at','<f4',3)])
        bad=np.flatnonzero((out['px'][:len(t)]>5)&(out['cams'][:len(t)]>=2)); by={}
        for k in bad: by.setdefault(int(p[t[k,0]]),[]).append(k)
        for part,k in sorted(by.items(),key=lambda q:-out['px'][q[1]].max())[:7]: w=k[int(out['px'][k].argmax())]; print('%-10s BACK   %-8s part %4d size %s at %s: %d px seen from %s, %d places'%(n,TILE[T[w]],part,(V[k].max((0,1))-V[k].min((0,1))).round(2),V[k].mean((0,1)).round(1),out['px'][w],out['at'][w].round(1),out['cams'][k].max()))
        if len(by)>7: print('%-10s BACK   ... %d parts in all'%(n,len(by)))
    if 'poke' in what:                                          # does something come out through the top of a roof?
        e=np.cross(V[:,1]-V[:,0],V[:,2]-V[:,0]); l=np.linalg.norm(e,axis=1); g=e/np.maximum(l,1e-9)[:,None]; pt=p[t[:,0]]; P_,F_=facets(v,t,p); rep={}
        for F1 in F_:
            tr=F1[4]
            if T[tr[0]] not in(1,2,3,5,6,8) or not .25<F1[1][1]<.97 or F1[3]<2*big**2: continue
            n1=F1[1]; a=np.cross(n1,[0,1,0]); a/=np.linalg.norm(a); B=np.stack([a,np.cross(n1,a)],1); W=V[tr]@B; h=v@n1-F1[2]; k=np.flatnonzero((h>.02*big**.5)&(h<.5*big)&(p!=F1[0])); 
            for i in k:
                q=v[i]@B; x=[(W[:,(j+1)%3,0]-W[:,j,0])*(q[1]-W[:,j,1])-(W[:,(j+1)%3,1]-W[:,j,1])*(q[0]-W[:,j,0]) for j in range(3)]; s_=np.array(x)
                if ((s_>1e-3).all(0)|(s_<-1e-3).all(0)).any() and h[p==p[i]].min()<-.12: rep[p[i]]=max(rep.get(p[i],(0,))[0],h[i]),v[i]
        for q,(hh,w) in rep.items():
            k=np.flatnonzero(pt==q)[0]
            if T[k]!=4: print('%-10s POKES  %-8s part %d comes %.2f m out of a roof at %s'%(n,TILE[T[k]],q,hh,w.round(1)))
    if 'float' in what:                                         # groups of parts that touch, by samples of their surface; the ones that touch neither ground nor anything else
        ids,inv=np.unique(p,return_inverse=True); lo=np.full((len(ids),3),1e9); hi=-lo; [np.minimum.at(lo[:,k],inv,v[:,k]) for k in range(3)]; [np.maximum.at(hi[:,k],inv,v[:,k]) for k in range(3)]
        G=list(range(len(ids)))
        def root(i):
            while G[i]!=i: G[i]=G[G[i]]; i=G[i]
            return i
        for i in range(len(ids)):
            j=np.flatnonzero(((lo[i+1:]<hi[i]+.03)&(hi[i+1:]>lo[i]-.03)).all(1))+i+1
            for k in j:
                if root(i)!=root(k): G[root(k)]=root(i)
        gr={}
        for i in range(len(ids)): gr.setdefault(root(i),[]).append(i)
        for l in gr.values():
            a,z=lo[l].min(0),hi[l].max(0)
            if a[1]>g0+.13: k=np.flatnonzero(p[t[:,0]]==ids[l[0]])[0]; print('%-10s FLOATS %-8s %d parts %s to %s'%(n,TILE[T[k]],len(l),a.round(1),z.round(1)))
    if 'box' in what and len(b):
        # boxes that stick out where nothing is drawn: samples on their surface that are far from any drawn face; and drawn faces low down that no box covers
        from scipy.spatial import cKDTree
        def sample(V,s):
            o=[]; e=np.cross(V[:,1]-V[:,0],V[:,2]-V[:,0]); A=np.linalg.norm(e,axis=1)/2; k=np.minimum(400,np.ceil(A/s/s*2)).astype(int)+1; r=np.random.default_rng(1); i=np.repeat(np.arange(len(V)),k); x=np.sqrt(r.random(len(i)))[:,None]; y=r.random(len(i))[:,None]; return V[i,0]*(1-x)+V[i,1]*x*(1-y)+V[i,2]*x*y,i
        Q,qi=sample(V,.25*big**.5); tree=cKDTree(Q); r=np.random.default_rng(2); res=[]
        for k,(c,h,rr) in enumerate(zip(b[:,:3],b[:,3:6],R)):
            m_=60; s=r.uniform(-1,1,(m_,3)); f=r.integers(0,3,m_); s[np.arange(m_),f]=np.sign(s[np.arange(m_),f]); W=c+(s*h)@rr.T; W=W[W[:,1]>g0+.1]
            if len(W): d=tree.query(W)[0]; res.append((np.quantile(d,.6),k))
        for d,k in sorted(res,reverse=True)[:4]:
            if d>.45*big**.5: print('%-10s BOX    unseen wall: middle %s half %s, %.2f m from anything'%(n,b[k,:3].round(1),b[k,3:6].round(2),d))
        low=(Q[:,1]>g0+.35)&(Q[:,1]<g0+1.9)|False; W=Q[low]; wi=qi[low]
        if len(W): d=dist(W,b,R); far=d>.35*big**.5; pp=p[t[wi[far],0]]; ids_,cn=np.unique(pp,return_counts=True)
        if len(W) and len(ids_):
            for i in np.argsort(-cn)[:4]:
                if cn[i]>25: q=W[far][pp==ids_[i]]; k=wi[far][pp==ids_[i]][0]; print('%-10s NOBOX  %-8s %s to %s can be walked through'%(n,TILE[T[k]],q.min(0).round(1),q.max(0).round(1)))
