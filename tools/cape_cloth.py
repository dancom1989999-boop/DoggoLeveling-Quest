# The cloth of the game's cloak: for every dot of its picture where on the real cloth it lies. Used by capes.py.
#   S  metres round the hem (0 = middle of the back), D metres up from the hem, E metres from any free edge (hem and front), A the angle round the body (0 = behind you), Y the height,
#   X,F the cloth laid flat: the back panel as it is in the picture (1024 wide, 2015 dots a metre, nothing is pulled), and all the rest unrolled around it, so a drawing goes on over the edge of the panel.
import numpy as np,numba as nb
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import lsqr
import cloaks_fit as K
M=1024; Q=4; V,U,T=K.OWNV,K.OWNU,K.T; PX=2015.
_w=np.unique(np.round(V,4),axis=0,return_inverse=True); W3,WI=_w[0],_w[1].reshape(-1); ISB=np.zeros(len(V),bool); ISB[K.BK]=True
# --- the free edge, in order: from the neck in front down, round the hem, and up again
ec={}
for a in T:
    for i,j in((0,1),(1,2),(2,0)): k=tuple(sorted((WI[a[i]],WI[a[j]]))); ec[k]=ec.get(k,0)+1
adj={}
for (a,b),n in ec.items():
    if n==1: adj.setdefault(a,[]).append(b); adj.setdefault(b,[]).append(a)
def walk():
    low=min(adj,key=lambda i:W3[i,1]); o=[]
    for d in adj[low]:                                       # both ways from the lowest point, up to the neck
        p=[low,d]
        while W3[p[-1],1]<.235: p.append([x for x in adj[p[-1]] if x!=p[-2]][0])
        o.append(p)
    a,b=o if W3[o[0][1],0]<0 else o[::-1]; return a[::-1]+b[1:]
EDGE=walk(); EP=W3[EDGE]; mid=EP[:,1].argmin(); LEN=np.r_[0,np.cumsum(np.linalg.norm(np.diff(EP,axis=0),axis=1))]; LEN-=LEN[mid]; EA=np.arctan2(EP[:,0],-(EP[:,2]+.03)); HEM=np.abs(EA)<2.62      # up to where the front edges begin
# --- laid flat: as rigid as possible, with the panel held where it is
def unroll():
    n=len(W3); P=np.zeros((n,2)); fix=np.zeros(n,bool)
    for i in K.BK: P[WI[i]]=U[i]*M*[1,-1]+[0,M]; fix[WI[i]]=True
    keep=[t for t in T if W3[WI[t],1].mean()<.245 or fix[WI[t]].any()]      # hood and collar are not laid flat with the rest
    tr=np.array([WI[t] for t in keep]); L=[]
    for t in tr: a,b,c=W3[t]; e=b-a; l=np.linalg.norm(e); x=(c-a)@e/l; L.append(np.array([[0,0],[l,0],[x,np.sqrt(max((c-a)@(c-a)-x*x,0))]])*PX)
    known=fix.copy()                                         # first guess: fold out one triangle after another
    while True:
        done=True
        for t,l in zip(tr,L):
            u=~known[t]
            if u.sum()==1:
                k=int(np.where(u)[0][0]); i,j=(k+1)%3,(k+2)%3; e0=l[j]-l[i]; e1=P[t[j]]-P[t[i]]; z0=complex(*e0); z1=complex(*e1); q=complex(*(l[k]-l[i]))*z1/z0; P[t[k]]=P[t[i]]+[q.real,q.imag]; known[t[k]]=True; done=False
        if done: break
    free=known&~fix; idx=-np.ones(n,int); idx[free]=np.arange(free.sum()); tr_=[k for k,t in enumerate(tr) if known[t].all()]
    for it in range(300):
        r=[];c=[];d=[];b=[];m=0
        for k in tr_:
            t=tr[k]; l=L[k]; S_=sum(np.outer(P[t[(i+1)%3]]-P[t[i]],l[(i+1)%3]-l[i]) for i in range(3)); u,_,v=np.linalg.svd(S_); R=u@np.diag([1,np.linalg.det(u@v)])@v; w=1.
            for i in range(3):
                g,h=t[i],t[(i+1)%3]; q=R@(l[(i+1)%3]-l[i]); rhs=q.copy(); any_=False
                for v_,s in((h,1),(g,-1)):
                    if idx[v_]>=0: r.append(m); c.append(idx[v_]); d.append(s*w); any_=True
                    else: rhs-=s*P[v_]
                if any_: b.append(rhs*w); m+=1
        A=coo_matrix((d,(r,c)),(m,free.sum())).tocsr(); b=np.array(b); N=(A.T@A).toarray()+1e-9*np.eye(free.sum()); new=np.linalg.solve(N,A.T@b); mv=np.abs(new-P[free]).max(); P[free]=new
        if mv<.05: break
    return P,known,tr[tr_],[L[k] for k in tr_]
FL,KNOWN,FT,FLL=unroll()
def stretch():
    o=[]
    for t,l in zip(FT,FLL): J=np.c_[FL[t[1]]-FL[t[0]],FL[t[2]]-FL[t[0]]]@np.linalg.inv(np.c_[l[1]-l[0],l[2]-l[0]]); o.append((np.linalg.svd(J)[1],W3[t].mean(0)))
    return o
@nb.njit(cache=True)
def _bake(N,uv,tri,order,att,out,own):
    for k in range(len(order)):
        t=order[k]; a,b,c=tri[t]; ax,ay=uv[a,0]*N,(1-uv[a,1])*N; bx,by=uv[b,0]*N,(1-uv[b,1])*N; cx,cy=uv[c,0]*N,(1-uv[c,1])*N; d=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(d)<1e-9: continue
        for y in range(max(0,int(min(ay,by,cy))-2),min(N-1,int(max(ay,by,cy))+2)+1):
            for x in range(max(0,int(min(ax,bx,cx))-2),min(N-1,int(max(ax,bx,cx))+2)+1):
                X=x+.5; Y=y+.5; w0=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/d; w1=((cy-ay)*(X-cx)+(ax-cx)*(Y-cy))/d; w2=1-w0-w1
                if w0<-1e-4 or w1<-1e-4 or w2<-1e-4: continue
                own[y,x]=t+1
                for q in range(att.shape[2]): out[y,x,q]=w0*att[t,0,q]+w1*att[t,1,q]+w2*att[t,2,q]
@nb.njit(cache=True,parallel=True)
def _far(p,seg):
    h,w=p.shape[:2]; o=np.zeros((h,w),np.float32)
    for y in nb.prange(h):
        for x in range(w):
            b=1e9
            for k in range(len(seg)-1):
                s=0.;l=0.
                for q in range(3): e=seg[k+1,q]-seg[k,q]; s+=(p[y,x,q]-seg[k,q])*e; l+=e*e
                s=min(1.,max(0.,s/l)); r=0.
                for q in range(3): r+=(p[y,x,q]-seg[k,q]-s*(seg[k+1,q]-seg[k,q]))**2
                b=min(b,r)
            o[y,x]=np.sqrt(b)
    return o
def fields(N):
    from scipy.ndimage import distance_transform_edt
    att=np.zeros((len(T),3,5)); att[...,:3]=V[T]; att[...,3:]=FL[WI[T]]; hood=np.array([not KNOWN[WI[t]].all() for t in T])
    # the hood is not laid flat: its spots are put where the neck is, above the panel
    for t in np.where(hood)[0]:
        for k in range(3): p=V[T[t,k]]; a=np.arctan2(p[0],-(p[2]+.03)); att[t,k,3:]=[512+np.sin(a)*150,180-(p[1]-.24)*900-60*(1-np.cos(a))]
    out=np.zeros((N,N,5),np.float32); own=np.zeros((N,N),np.int32); order=np.argsort(np.array([ISB[t[0]] for t in T]),kind='stable'); _bake(N,U,T.astype(np.int64),order,att,out,own)
    k=distance_transform_edt(own==0,return_distances=False,return_indices=True); own=own[k[0],k[1]]; out=out[k[0],k[1]]; del k
    p=out[...,:3]; A=np.arctan2(p[...,0],-(p[...,2]+.03)); S=np.interp(A,EA,LEN).astype(np.float32); D=_far(p,EP[HEM]); E=_far(p,EP); pan=np.array([ISB[t[0]] for t in T]); hd=hood
    return dict(S=S,D=D,E=E,A=A.astype(np.float32),Y=p[...,1].copy(),Z=p[...,2].copy(),PX=p[...,0].copy(),X=out[...,3].copy(),F=out[...,4].copy(),panel=pan[own-1],hood=hd[own-1])
if __name__=='__main__':
    print('hem',LEN.round(3),EA.round(2)); 
    for s,p in stretch():
        if abs(s-1).max()>.06: print(s.round(2),p.round(2))
    print(FL[KNOWN].min(0),FL[KNOWN].max(0),KNOWN.sum(),len(KNOWN))
    import cv2; im=np.full((1200,1800,3),255,np.uint8)
    for t in FT: cv2.polylines(im,[((FL[t]+[1100,200])*.55).astype(np.int32)],True,(0,0,255) if not all(ISB[[np.where(WI==i)[0][0] for i in t]]) else (0,120,0),1,cv2.LINE_AA)
    cv2.imwrite('tmp/flat.png',im)
