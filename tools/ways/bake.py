import sys,time; from nav import *
R,WIDE=2.4,4.0
REG=dict(utg=(-360,500,-320,570),camp=(-380,540,-340,570),shig=(-590,590,-640,640),forest=(-985,985,-980,995))
SEED=dict(shig_old=(99.6,0,100),utg=(0,0,0),camp=(75,0,20),shig=(0,0,-20),forest=(100,0,10))
def bake(n,V=None,T=None,A=None,cs=None,box=None,seed=None,verbose=True):
    "the floor for titans: corners, triangles, kind (0 wide, 1 narrow)"
    if V is None: V,T,A=solids(n)
    m=n.split('_')[0]; cs=cs or (.7 if m=='forest' else .4); b=box or REG[m]; gv,gt=ground(b); G=(len(gt)); VV=np.concatenate([gv,V]);TT=np.concatenate([gt,T+4]);AA=np.r_[np.full(G,63,np.uint8),A]
    M=Mesh(VV,TT,AA,(b[0],-2,b[2]),(b[1],26,b[3]),cs=cs,ch=.2,height=9,climb=1.,radius=3.6 if m=='forest' else R,wide=0 if m=='forest' else WIDE,      # between the trees there is room for everybody
        minreg=3,simp=1.3 if m=='forest' else 1.,edge=0,most=int(20000/cs/cs))
    P=M.polys(); area=np.array([a for _,a in P])
    k,of=M.islands(3); s=np.array(seed or SEED.get(n,SEED[m]),float); main=lambda of,pick:max(set(of[pick])-{-1},key=lambda i:sum(polyarea(P[j][0]) for j in np.flatnonzero(of==i)))
    near=lambda of:None
    sz=np.bincount(of[of>=0],[polyarea(P[j][0]) for j in np.flatnonzero(of>=0)]); ok=of==home(P,of,s,sz)
    k2,w=M.islands(1); w=np.where(ok,w,-1); sz2=np.bincount(w[w>=0],[polyarea(P[j][0]) for j in np.flatnonzero(w>=0)]); wide=w>=0
    if verbose: print(n,'bake %.0f ms'%M.ms,'polys',M.np,'islands',[int(x) for x in np.sort(sz)[::-1][:5]],'wide parts',[int(x) for x in np.sort(sz2)[::-1][:6]])
    out=len(sz)>1 and m=='shig'      # the land outside of the wall: a piece of its own, reached through a hole in the wall
    bigs=[x for x in np.argsort(-sz) if x!=home(P,of,s,sz) and sz[x]>50000] if out else []
    polys=[];K=[]
    for i in np.flatnonzero(of>=0):
        if not ok[i] and of[i] not in bigs: continue
        k=(0 if wide[i] else 1) if ok[i] else 2
        p=P[i][0].copy(); p[:,1]=np.maximum(0,p[:,1]-.2); polys.append(p); K.append(k)      # the squares of the map lie one step over the floor
    V,S,K=weld(polys,K); N=neighbours(S); tot=0
    while True:                              # the wide pieces that hang together only through narrow ground: the big ones may use the shortest way between them, too
        kk,of2=hang(S,N,lambda i:K[i]==0); ar=np.bincount(of2[of2>=0],[polyarea(V[S[i]]) for i in np.flatnonzero(of2>=0)]); a=int(ar.argmax()); dist={};from_={}; import heapq; C=np.array([V[t].mean(0) for t in S]); q=[(0.,int(i)) for i in np.flatnonzero(of2==a)]; end=-1
        for _,i in q: dist[i]=0.
        heapq.heapify(q)
        while q:
            g,i=heapq.heappop(q)
            if g>dist[i]: continue
            if of2[i]>=0 and of2[i]!=a: end=i; break
            for j in N[i]:
                if j<0 or K[j]==2: continue
                e=g+float(np.hypot(*(C[i]-C[j])[[0,2]]))
                if e<dist.get(j,1e18): dist[j]=e;from_[j]=i;heapq.heappush(q,(e,j))
        if end<0: break
        L0=dist[end]; i=end
        while i in from_: K[i]=0; i=from_[i]
        tot+=1; print('   a passage for the big ones, %.0f m'%L0,C[end].round())
        if tot>60: break
    return V,S,K
def polyarea(v): x,z=v[:,0],v[:,2]; return abs(np.dot(x,np.roll(z,1))-np.dot(z,np.roll(x,1)))/2
def home(P,of,s,sz):      # the piece the seed lies in, or the biggest one near it
    best=(1e9,-1)
    for i in np.flatnonzero(of>=0):
        v=P[i][0]; 
        if np.abs(v-s)[:,[0,2]].min()>150 and not(v[:,0].min()<s[0]<v[:,0].max()): continue
        c=np.hypot(*(np.clip(s,v.min(0),v.max(0))-s)[[0,2]])+(0 if sz[of[i]]>.05*sz.max() else 1e3)
        if c<best[0]: best=(c,of[i])
    return best[1]
def weld(polys,K):
    "corners (5 cm steps), every shape as numbers of corners, its kind"
    V=np.concatenate(polys); q=np.c_[(V*20).round()].astype(np.int64); u,i=np.unique(q,axis=0,return_inverse=True); i=i.ravel(); S=[];k2=[];a=0
    for p,k in zip(polys,K):
        t=[int(x) for x in i[a:a+len(p)]]; a+=len(p); t=[x for n,x in enumerate(t) if x!=t[n-1]]
        if len(t)>2 and polyarea(u[t].astype(float))>0: S.append(t);k2.append(k)
    return u/20.,S,np.array(k2,np.uint8)
def neighbours(S):
    E={};N=[[-1]*len(t) for t in S]
    for i,t in enumerate(S):
        for e in range(len(t)):
            a,b=t[e],t[(e+1)%len(t)]; E.setdefault((min(a,b),max(a,b)),[]).append((i,e))
    for l in E.values():
        if len(l)==2: (i,e),(j,f)=l; N[i][e]=j;N[j][f]=i
    return N
def hang(S,N,ok):
    "how many pieces, and which one each shape is of"
    of=[-1]*len(S);k=0
    for i in range(len(S)):
        if of[i]>=0 or not ok(i): continue
        st=[i];of[i]=k
        while st:
            a=st.pop()
            for b in N[a]:
                if b>=0 and of[b]<0 and ok(b): of[b]=k;st.append(b)
        k+=1
    return k,np.array(of)
def tri(S,K): T=[];k=[]; [ (T.append((t[0],t[e-1],t[e])),k.append(c)) for t,c in zip(S,K) for e in range(2,len(t))]; return np.array(T),np.array(k,np.uint8)
def built(V,T,K,cs=.5,radius=0.,n=None):
    "what the game's own builder makes of it while it runs (recast again, coarser, nothing else in the way)"
    lo,hi=V.min(0)-2,V.max(0)+2; hi[1]+=12
    return Mesh(V,T,np.where(K==1,3,63).astype(np.uint8),lo,hi,cs=cs,ch=.25,height=2,climb=1.,radius=radius,minreg=3,simp=1.3,edge=0)
def save(n,V,S,K): pickle.dump((V,S,K),open('/root/nav/floor_%s.pkl'%n,'wb'))
def get(n): return pickle.load(open('/root/nav/floor_%s.pkl'%n,'rb'))
if __name__=='__main__':
    for n in sys.argv[1:] or ['utg_grey','utg_keep','camp_whole','shig_new','shig_old','forest_big']:
        V,S,K=bake(n); save(n,V,S,K); N=neighbours(S); k,of=hang(S,N,lambda i:True); k1,of1=hang(S,N,lambda i:K[i]==0); print('   floor %s: %d corners %d shapes (wide %d narrow %d outside %d), up to %.1f m high, pieces %d %s, wide pieces %d'%(n,len(V),len(S),*[(K==x).sum() for x in(0,1,2)],V[:,1].max(),k,np.bincount(of)[:5],k1),flush=True)
