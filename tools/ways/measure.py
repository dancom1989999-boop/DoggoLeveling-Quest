# How titans walk on a map: python3 measure.py <map> <how> [ways]. how: game (the ground baked by the game's makers), pc (ours, built again as the engine does it), quest (ours, the way of trails.c)
import sys,json,time; from nav import *; from bake import get,tri; import bake
n,how=sys.argv[1:3]; N=int(sys.argv[3]) if len(sys.argv)>3 else 2000; m=n.split('_')[0]; lim=dict(utg=(-150,300,-130,350),camp=(-250,350,-200,330),shig=(-400,400,-455,455),forest=(-880,880,-880,880) if n=='forest_big' and how!='game' else (-260,260,-260,260))[m]
sol,d,_=truth(n); d=d.astype(np.float32); x0,_,z0,_=BOX[m]
g=lambda A,p:A[np.clip(((p[:,1]-z0)/CS).astype(int),0,A.shape[0]-1),np.clip(((p[:,0]-x0)/CS).astype(int),0,A.shape[1]-1)]
if m=='shig':
    def inside(p,w=395. if n!='shig_old' else 285.,c=55. if n!='shig_old' else 5.,lo=-450. if n!='shig_old' else -315.): return (np.abs(p[:,0])<w)&(p[:,1]>lo)&((p[:,1]<c)|(np.hypot(p[:,0],p[:,1]-c)<w))
else: inside=lambda p:np.ones(len(p),bool)
rng=np.random.default_rng(7)
def rnd(ok,k):
    o=np.zeros((0,2))
    while len(o)<k: p=rng.uniform(lim[::2],lim[1::2],(k*4,2)); o=np.r_[o,p[ok(p)&inside(p)]]
    return o[:k]
lab,_=nd.label(d>2.5); c=np.bincount(lab.ravel()); c[0]=0; cen=rng_=np.random.default_rng(3).uniform(lim[::2],lim[1::2],(4000,2)); cen=g(lab,cen[inside(cen)]); cen=cen[cen>0]; main=lab==np.bincount(cen).argmax(); del lab      # where a titan of 2.5 m to each side can walk from the middle of the map
free=lambda p:g(main,p); A=rnd(free,N);B=rnd(free,N);R=rnd(lambda p:g(sol,p),300); size=rng.uniform(1.5,3,N); F=np.concatenate(pickle.load(open('follow.pkl','rb'))[m])[:,[0,2]]; F=F[inside(F)]
if how=='quest':
    import core; core.read(n); big=lambda s:1 if s>2 else 3; way=lambda a,b,s:core.way(a,b,big(s)); near=lambda p:core.find(p,60,3)[1]; isl='-'
else:
    if how=='game':
        V,T=polys(m); bx=(-300,300,-300,300) if m=='forest' else BOX[m]; ar=np.full(len(T),63,np.uint8); k=(np.abs(V[T][:,:,0]).max(1)<1100)&(np.abs(V[T][:,:,2]).max(1)<1100); M=Mesh(V,T[k],ar[k],(bx[0],-1,bx[2]),(bx[1],5,bx[3]),cs=.7 if m=='forest' else .4,ch=.2,height=2,climb=1,minreg=3,most=2000 if m=='forest' else 0)
    else:
        V,S,K=get(n); T,kk=tri(S,K); ar=np.array([63,3,63],np.uint8)[kk]; w=V.max(0)[0]-V.min(0)[0]; cs=.7 if w>1500 else .5; M=Mesh(V,T,ar,V.min(0)-2,V.max(0)+[2,12,2],cs=cs,ch=cs/2,height=2,climb=1,radius=cs,minreg=3,simp=1.3)
    big=lambda s:1 if how=='pc' and s>2 else 3; way=lambda a,b,s:M.path(a,b,60,big(s),2.5 if how=='pc' else 1.); near=lambda p:M.sample(p,60)
    k,of=M.islands(); ar=np.zeros(k); ctr=[]
    for i,(v,_) in enumerate(M.polys()): ar[of[i]]+=bake.polyarea(v) if inside(v.mean(0)[None,[0,2]])[0] else 0
    isl=int((ar>100).sum())
p3=lambda q:np.array([q[0],0,q[1]])
through=rub=miss=0; lost=0.; km=0.; t0=time.time()
for a,b,s in zip(A,B,size):
    w,full=way(p3(a),p3(b),s)
    if len(w)==0: miss+=1; continue
    w=np.r_[p3(a)[None],w][:,[0,2]] if how=='quest' else w[:,[0,2]]; miss+=np.hypot(*(w[-1]-b))>6; l=np.hypot(*np.diff(w,axis=0).T); q=np.concatenate([x+(y-x)*np.linspace(0,1,int(e/.5)+2)[:,None] for x,y,e in zip(w[:-1],w[1:],l)]) if len(w)>1 else w; km+=l.sum()/1000
    i=g(sol,q); through+=i.any(); lost+=i.sum()*.5; rub+=(g(d,q)<1.2*s-.5).any()
ms=(time.time()-t0)/N*1000
f=[near(p3(p)) for p in F[::3]]; bad=np.mean([x is None or bool(g(sol,np.array([x[[0,2]]]))[0]) for x in f]); ro=[near(p3(p)) for p in R]; rd=[np.hypot(x[0]-p[0],x[2]-p[1]) for x,p in zip(ro,R) if x is not None]; rs=np.mean([x is None or bool(g(sol,np.array([x[[0,2]]]))[0]) for x in ro])
o=dict(map=n,how=how,ways=N,through=round(through/N*100,1),rub=round(rub/N*100,1),m_per_km=round(lost/km,1),miss=round(miss/N*100,1),pieces=isl,begin_in_wall=round(bad*100,1),roof_end_in_wall=round(rs*100,1),roof_far=round(float(np.median(rd)),1)); print(json.dumps(o)); open('measured.jsonl','a').write(json.dumps(o)+'\n')
