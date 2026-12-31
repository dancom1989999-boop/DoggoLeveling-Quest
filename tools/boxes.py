# The touch shapes ("caps") of the bosses against their skin, in every move: how much of the skin sticks out of them, and how far they stick out of the skin. And better ones.
#   boxes.py look [-v] [names]       numbers (names: ape eren porco falco bert, frost, or a model of beasts.txt)
#   boxes.py fit names               looks for better shapes: as many as before, on the same bones. Writes them to /tmp/box_<name>.json
#   boxes.py put names               writes those into the packs of the PC and the Quest version (ape eren porco falco bert)
import sys,os,struct,json,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
from erenpak import ErenPak; from apepak import Pak,rot
from scipy.spatial import cKDTree
QS=HERE+'/../src/'; ART=HERE+'/../../DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'
PACKS='ape eren porco falco bert'.split(); BUILT='frost monkey roc wyrmhead wyrmseg wyrmtail spider wyvern golem samurai kraken ripper jack'.split()
unit=lambda v:v/np.maximum(1e-9,np.linalg.norm(v,axis=-1,keepdims=True))
def spread(v,T,n,r):
    """n places spread evenly over triangles: which one, and how much of each corner."""
    c=np.linalg.norm(np.cross(v[T[:,1]]-v[T[:,0]],v[T[:,2]]-v[T[:,0]]),axis=1); i=r.choice(len(T),n,p=c/c.sum()); u,w=r.random(n),r.random(n); f=u+w>1; u[f]=1-u[f]; w[f]=1-w[f]; return i,np.c_[1-u-w,u,w]
class Boss: pass                                             # X places on the skin [frame, place], N which way is out, own its bone, P Q where the bones are, move of each frame, caps (bone, a, b, r, limb), H his height
def pack(name,n=2500,frames=3,moves=None):
    k=(Pak if name=='ape' else ErenPak)(QS+name+'.pak'); s=Boss(); s.k=k; r=np.random.default_rng(1); looks=[(k.V,np.concatenate([t for t in k.T if len(t)]))]
    if name=='ape': looks.append(better(k))                  # his better body too: that is the one most players see
    S=[]
    for V,T in looks:
        keep,k.V,k.nv=(k.V,k.nv),V,len(V); v,_=k.skin(k.moves[0]['q'][0],k.moves[0]['hip'][0]); i,w=spread(v,T,n,r); used,at=np.unique(T[i],return_inverse=True); S.append((V[used],at.reshape(-1,3),w)); k.V,k.nv=keep
    s.H=np.ptp(v[:,1]); X,N,P,Q,M,own=[],[],[],[],[],[]
    for m,o in enumerate(k.moves):
        if moves is not None and m not in moves: continue
        for f in np.unique(np.linspace(0,len(o['q'])-1,frames).astype(int)):
            x,g=[],[]
            for V,at,w in S:
                keep,k.V,k.nv=(k.V,k.nv),V,len(V); v,nn=k.skin(o['q'][f],o['hip'][f]); k.V,k.nv=keep; a=v[at]; c=np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]); c*=np.sign((c*(nn[at]*w[:,:,None]).sum(1)).sum(1))[:,None]; x.append((a*w[:,:,None]).sum(1)); g.append(unit(c))
            X.append(np.concatenate(x)); N.append(np.concatenate(g)); p,q=k.fk(o['q'][f],o['hip'][f]); P.append(p); Q.append(q); M.append(m)
    s.own=np.concatenate([V['b'][at[:,0]][np.arange(len(at)),V['w'][at[:,0]].argmax(1)] for V,at,w in S]).astype(int)
    s.X,s.N,s.P,s.Q,s.move=np.array(X),np.array(N),np.array(P),np.array(Q),np.array(M); s.caps=[(c[0],np.array(c[1:4]),np.array(c[4:7]),c[7],c[8]) for c in k.caps]; s.bones=[str(i) for i in range(k.nb)]; return s
def better(k):
    """The Beast Titan's body in boss.pak: it hangs on his own bones."""
    b=open(QS+'boss.pak','rb').read(); p=4; n=struct.unpack_from('<i',b,p)[0]; p+=4; V,T=[],[]; at=0
    for _ in range(n):
        name=b[p:p+24].split(b'\0')[0]; points,bones,kind,subs,m,shapes=struct.unpack_from('<6i',b,p+24); p+=24+24+16; p+=48*bones if kind!=1 else 0; v=np.frombuffer(b,k.V.dtype,m,p); p+=56*m; t=[]
        for _ in range(subs): c=struct.unpack_from('<i',b,p)[0]; t.append(np.frombuffer(b,'<u2',c,p+4).reshape(-1,3).astype(int)); p+=4+2*(c+c%2)
        for _ in range(shapes): p+=20+16*struct.unpack_from('<i',b,p+16)[0]
        if kind==1: V.append(v); T+=[x+at for x in t]; at+=m
    return np.concatenate(V),np.concatenate(T)
# ---- those built from balls, cones and boxes ----
def euler(x,y,z):
    x,y,z=np.radians([x,y,z]); cx,sx,cy,sy,cz,sz=np.cos(x),np.sin(x),np.cos(y),np.sin(y),np.cos(z),np.sin(z); return np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])@np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
def simple(s,n=14,m=8):
    if s=='b': c=np.array([[x,y,z] for x in(-1,1) for y in(-1,1) for z in(-1,1)],float); f=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]; return c,np.array([t for q in f for t in(q[:3],(q[0],q[2],q[3]))])
    ring=[(0,-1),(1,-1),(0,1)] if s=='c' else [(1,-1),(1,1)] if s=='y' else [(np.sin(np.pi*i/m),-np.cos(np.pi*i/m)) for i in range(m+1)]; v=np.array([[r*np.cos(2*np.pi*j/n),y,r*np.sin(2*np.pi*j/n)] for r,y in ring for j in range(n)]); return v,np.array([t for i in range(len(ring)-1) for j in range(n) for t in((i*n+j,i*n+n+j,i*n+n+(j+1)%n),(i*n+j,i*n+n+(j+1)%n,i*n+(j+1)%n))])
SIMPLE={s:simple(s) for s in 'sbcy'}
def fleshy():
    """The Frost Titan's skin under his armour."""
    b=open(ART+'frost.mesh','rb').read(); p=4; out={}
    for _ in range(struct.unpack_from('<i',b)[0]):
        g,n,t=struct.unpack_from('<3i',b,p); p+=12; v=np.frombuffer(b,'<i2',n*3,p).reshape(-1,3)*(16/32767); p+=n*(6+3+4); f=np.frombuffer(b,'<u2',t*3,p).reshape(-1,3).astype(int); p+=t*6; g=chr(g); out[g]=(v,f)
        if g in 'uf13': out['vg24'['uf13'.index(g)]]=(v*[-1,1,1],f[:,::-1])
    return out
def built(name,n=3000,frames=5):
    s=Boss(); piv,parts,cur={},{},None
    for l in open(ART+('frost.txt' if name=='frost' else 'beasts.txt'),encoding='utf8'):
        a=l.split()
        if not a or a[0][0]=='#': continue
        if a[0]=='pet': cur=l[4:].split('|')[0]; continue
        if cur!=name: continue
        if a[0]=='p': piv[a[1]]=np.array([float(x) for x in a[2:5]])
        elif len(a[0])==1: parts.setdefault(a[1],[]).append((a[0],[float(x) for x in a[2:11]]))
    if name=='frost': up=dict(zip('huvfg34ABCDEFGNK','bbbuv12uvfg34bbb')); caps=[(b[0],*b[1:]) for b in FROST]
    else:
        up,caps={},[]
        for l in open(ART+'beasthits.txt'):
            a=l.split()
            if a[0]=='parent' and a[1]==name and len(a)>2: up=dict(zip(a[2][::2],a[2][1::2]))
            if a[0]=='hit' and a[1]==name: v=[float(x) for x in a[3:10]]; caps.append((a[2],np.array(v[:3]),np.array(v[3:6]),v[6],-1))
    names=sorted(parts,key=lambda g:(lambda d:(d,g))(depth(g,up))); s.bones=names; V,T,own=[],[],[]; at=0; fl=fleshy() if name=='frost' else {}
    for g in names:
        for sh,v in parts[g]: c,t=SIMPLE[sh]; V.append((euler(*v[6:9])@(c*v[3:6]).T).T+v[:3]-piv.get(g,0)); T.append(t+at); at+=len(c); own+=[names.index(g)]*len(t)
        if g in fl: V.append(fl[g][0]); T.append(fl[g][1]+at); at+=len(fl[g][0]); own+=[names.index(g)]*len(fl[g][1])
    V,T,own=np.concatenate(V),np.concatenate(T),np.array(own); r=np.random.default_rng(1); i,w=spread(V,T,n*4,r); x=(V[T[i]]*w[:,:,None]).sum(1); o=own[i]; a=V[T[i]]; g=unit(np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]))
    # which way is out, and what lies inside another ball or box can not be seen
    seen=np.ones(len(x),bool); z=np.zeros(3)
    for j,b in enumerate(names):
        for sh,v in parts[b]:
            R=euler(*v[6:9]); m=np.where(o==j)[0]; l=((x[m]-v[:3]+piv.get(b,z))@R)/v[3:6]; q=np.linalg.norm(l,axis=1) if sh=='s' else np.abs(l).max(1) if sh=='b' else np.where(np.abs(l[:,1])<1,np.hypot(l[:,0],l[:,2])/np.maximum(1e-6,(1-l[:,1])/2 if sh=='c' else 1),9); seen[m[q<.93]]=False
    if name=='samurai': seen&=~((o==names.index('v'))&(np.linalg.norm(x,axis=1)>.62))      # his sword is no part of his body: nobody should bump into it
    k=np.where(seen)[0][:n]; x,o,g=x[k],o[k],g[k]; s.own=o; T0=T[i][k]; s.rest=(names,piv,up)
    # out: away from the middle of the ball or box it is on
    mid=np.zeros((len(T),3)); q=0
    for b in names:
        for sh,v in parts[b]: t=len(SIMPLE[sh][1]); mid[q:q+t]=np.array(v[:3])-piv.get(b,z); q+=t
        if b in fl: t=len(fl[b][1]); mid[q:q+t]=np.nan; q+=t
    mm=mid[i][k]; fix=np.sign(((x-mm)*g).sum(1)); g=g*np.where(np.isnan(fix)|(fix==0),1,fix)[:,None]; r=np.random.default_rng(3); X,N,P,Q=[],[],[],[]
    for f in range(frames):                                  # standing, and with every part turned a little
        W={}; 
        for j,b in enumerate(names):
            h=up.get(b); R=euler(*(r.uniform(-28,28,3) if f and h else (0,0,0))); p=piv.get(b,z)
            if h in W: W[b]=(W[h][0]+W[h][1]@(p-piv.get(h,z)),W[h][1]@R)
            else: W[b]=(np.array(p,float),R)
        A=np.array([W[b][0] for b in names]); B=np.array([W[b][1] for b in names]); X.append(A[o]+np.einsum('nij,nj->ni',B[o],x)); N.append(np.einsum('nij,nj->ni',B[o],g)); P.append(A); Q.append(B)
    s.X,s.N,s.P,s.Q=map(np.array,(X,N,P,Q)); s.move=np.arange(frames); s.H=np.ptp(s.X[0][:,1]) if name not in('roc','wyrmhead','wyrmseg','wyrmtail') else np.ptp(s.X[0],axis=0).max(); s.caps=[(names.index(c[0]),*c[1:]) for c in caps if c[0] in names]; return s
def depth(g,up): return 0 if g not in up else 1+depth(up[g],up)
def blob(b,x,y,z,wide,high): h=max(0,high/2-wide); return (b,np.array([x,y-h,z]),np.array([x,y+h,z]),wide,-1)
FROST=[blob('b',0,4.6,0,2.6,7.5),blob('b',0,.8,0,1.8,4),blob('h',0,1.9,.3,1.3,3.6),blob('u',.7,-1.6,0,1,4.6),blob('v',-.7,-1.6,0,1,4.6),blob('f',.4,-2.4,0,.95,5),blob('g',-.4,-2.4,0,.95,5),blob('1',.1,-2.2,0,1.25,5),blob('2',-.1,-2.2,0,1.25,5),blob('3',0,-2.6,0,1,5.4),blob('4',0,-2.6,0,1,5.4)]
def load(name,**a): return pack(name,**a) if name in PACKS else built(name)
# ---- measuring ----
def world(s,bone,v):
    """A place on a bone, in every frame."""
    return s.P[:,bone]+(rot(s.Q[:,bone],v) if s.Q.ndim==3 else np.einsum('fij,j->fi',s.Q[:,bone],v))
def dist(s,c):
    """How far every place of the skin is outside this shape, in every frame."""
    a=world(s,c[0],c[1])[:,None]; l=world(s,c[0],c[2])[:,None]-a; d=s.X-a; t=np.clip((d*l).sum(-1)/np.maximum(1e-9,(l*l).sum(-1)),0,1); return np.linalg.norm(d-t[...,None]*l,axis=-1)-c[3]
_r=np.random.default_rng(2); DIR=unit(_r.normal(size=(70,3))); ALONG=_r.random(70); T2=_r.random(70)
def around(a,b,r):
    l=b-a; n=np.linalg.norm(l); u=l/max(1e-9,n); side=ALONG<n/(n+1.4*r); d=unit(DIR-np.outer(DIR@u,u)); return np.where(side[:,None],a+T2[:,None]*l+d*r,np.where((DIR@u>0)[:,None],b,a)+DIR*r)
def trees(s): s.tree=getattr(s,'tree',None) or [cKDTree(x) for x in s.X]; return s.tree
def out(s,c,frames=None):
    """How far places on this shape are outside the skin (less than 0: inside)."""
    A,B=world(s,c[0],c[1]),world(s,c[0],c[2]); o=[]
    for f in range(len(A)) if frames is None else frames:
        x=around(A[f],B[f],c[3]); d,i=trees(s)[f].query(x,k=5); side=np.sign(np.sign(((x[:,None]-s.X[f][i])*s.N[f][i]).sum(-1)).sum(1)); o.append(d[:,0]*side)
    return np.array(o)
def look(name,s=None,caps=None,v=0):
    s=s or load(name); caps=caps or s.caps; H=s.H; D=np.min([dist(s,c) for c in caps],0)/H; O=np.array([out(s,c) for c in caps])/H; r=dict(name=name,height=H,shapes=len(caps),skin6=(D>.06).mean(),skin3=(D>.03).mean(),skinmost=D.max(),out5=(O>.05).mean(),outmost=O.max())
    print('%-8s %6.1f, %2d shapes | skin outside: more than 6%%: %4.1f %% of it, more than 3%%: %4.1f %%, furthest %4.1f %% | shapes stick out: more than 5%%: %4.1f %%, furthest %4.1f %%'%(name,H,len(caps),100*r['skin6'],100*r['skin3'],100*r['skinmost'],100*r['out5'],100*r['outmost'])); sys.stdout.flush()
    if v:
        for m in sorted(set(s.move)): f=s.move==m; print('   move %2d: skin >6%% %4.1f, furthest %4.1f at %s | shapes furthest %4.1f (%d)'%(m,100*(D[f]>.06).mean(),100*D[f].max(),s.bones[s.own[D[f].max(0).argmax()]],100*O[:,f].max(),O[:,f].max((1,2)).argmax()))
        print('   skin (bone: part of it, mean, furthest):',' '.join('%s: %.1f %.1f %.1f;'%(s.bones[b],100*(s.own==b).mean(),100*D[:,s.own==b].mean(),100*D[:,s.own==b].max()) for b in sorted(set(s.own))))
        print('   shapes (bone limb, thick, mean, furthest):',' '.join('%d: %s %d %.1f %.1f %.1f;'%(i,s.bones[c[0]],c[4],100*c[3]/H,100*O[i].mean(),100*O[i].max()) for i,c in enumerate(caps)))
    return r
# ---- better shapes ----
EXTRA=dict(ape=[(17,np.array([0,1.,.1]),np.array([0,2.2,.3]),.55,2),(44,np.array([0,1.,.1]),np.array([0,2.2,.3]),.55,3)])      # his fingers
W=[[(.5,.2,-.4),(1.5,0,-.7),.12],[(.9,.45,-.15),(2.,.3,-.25),.1]]                  # the Ember Dragon's wings are wide: two more for each
EXTRA['wyvern']=[(g,np.array(a)*[m,1,1],np.array(b)*[m,1,1],r,-1) for a,b,r in W for g,m in(('r',1),('l',-1))]
def fit(name,rounds=2,keep=(2,),s=None,more=(),n=900,frames=2,tries=260):
    """One shape after the other is moved, turned and made thicker or thinner until the least skin is outside and the least of it sticks out. keep: limbs whose shapes stay (2 = the nape). more: extra shapes to start with."""
    from scipy.optimize import minimize
    s=s or (pack(name,n,frames) if name in PACKS else load(name)); H=s.H; caps=[tuple(c) for c in s.caps]+[(s.bones.index(c[0]) if isinstance(c[0],str) else c[0],*c[1:]) for c in more]; first=np.array([dist(s,c)[0] for c in s.caps]); limb=np.array([c[4] for c in s.caps])[first.argmin(0)]
    count=np.bincount(s.own,minlength=s.own.max()+1); w=1/np.sqrt(count[s.own]); w/=w.sum(); D=np.array([np.where(limb==c[4],dist(s,c),9e9) for c in caps]); bad=lambda x:x*x+40*np.maximum(0,x-.03)**2
    thick=[c[3]/H for c in caps]; way={}; skin=sum(c[3]*(np.linalg.norm(c[2]-c[1])+2*c[3]) for c in caps)
    def cost(i,x,rest):
        c=(caps[i][0],x[:3]*H,x[3:6]*H,abs(x[6])*H,caps[i][4]); d=np.minimum(rest,np.where(limb==c[4],dist(s,c),9e9)); o=out(s,c); area=c[3]*(np.linalg.norm(c[2]-c[1])+2*c[3])/skin
        return (bad(np.clip(d/H,0,.3))@w).mean()+.6*area*bad(np.maximum(0,o/H)).mean()
    # left and right stay alike: which shape is the other one of a pair, or goes through his middle (1), or across it (2)
    M=np.array([-1,1,1]); near=lambda a,b:np.abs(np.asarray(a)-b).max()<.002*H; pair,mid={},{}
    for i,c in enumerate(caps):
        for j in range(i+1,len(caps)):
            o=caps[j]
            if o[0]!=c[0] and j not in pair.values() and i not in pair and abs(o[3]-c[3])<.004*H and near(c[1]*M,o[1]) and near(c[2]*M,o[2]): pair[i]=j
    for i,c in enumerate(caps):
        if i not in pair and i not in pair.values(): mid[i]=1 if abs(c[1][0])+abs(c[2][0])<1e-3*H else 2 if near(c[1]*M,c[2]) else 0
    def full(i,x):
        x=np.array(x); x[6]=max(abs(x[6]),.6*thick[i])      # one that others cover must not become a needle
        if mid.get(i)==1: x[0]=x[3]=0
        if mid.get(i)==2: x[3:6]=x[:3]*M
        return x
    turned=np.r_[M,M,1]; same=np.ones(7)
    def make(i,x): return (caps[i][0],x[:3]*H,x[3:6]*H,abs(x[6])*H,caps[i][4])
    for q in range(rounds):
        for i in range(len(caps)):
            if caps[i][4] in keep or i in pair.values(): continue
            j=pair.get(i); rest=[np.min(np.delete(D,k,0),0) if len(caps)>1 else np.full(D[0].shape,9e9) for k in([i] if j is None else [i,j])]; x=np.r_[caps[i][1],caps[i][2],caps[i][3]]/H; go=np.vstack([x,x+np.diag([.03]*6+[.012])]); best=None
            for flip in((same,) if j is None else (turned,same) if q==0 and abs(caps[i][1][0])+abs(caps[i][2][0])<1e-3*H else (way[i],)if q else (turned,)):      # a bone of the other side can count its sideways the other way
                a=minimize(lambda x:cost(i,full(i,x),rest[0])+(0 if j is None else cost(j,full(i,x)*flip,rest[1])),x,method='Nelder-Mead',options=dict(initial_simplex=go,maxfev=tries,xatol=2e-4,fatol=1e-9))
                if best is None or a.fun<best[0]: best=(a.fun,a.x,flip)
            way[i]=best[2]; caps[i]=make(i,full(i,best[1])); D[i]=np.where(limb==caps[i][4],dist(s,caps[i]),9e9)
            if j is not None: caps[j]=make(j,full(i,best[1])*best[2]); D[j]=np.where(limb==caps[j][4],dist(s,caps[j]),9e9)
        look(name,s,caps)
    json.dump([(int(c[0]) if name in PACKS else s.bones[c[0]],*[[round(float(x),3) for x in c[k]] for k in(1,2)],round(float(c[3]),3),int(c[4])) for c in caps],open('/tmp/box_%s.json'%name,'w')); return caps
def saved(name,s=None): s=s or load(name); return [(c[0] if name in PACKS else s.bones.index(c[0]),np.array(c[1]),np.array(c[2]),c[3],c[4]) for c in json.load(open('/tmp/box_%s.json'%name))]
def put(name):
    """Into both packs. The shapes stand right before the nape (or the moves), so everything else keeps its place and only their number can change."""
    c=json.load(open('/tmp/box_%s.json'%name)); new=struct.pack('<i',len(c))+b''.join(struct.pack('<i7fi',o[0],*o[1],*o[2],o[3],o[4]) for o in c)
    for f in(QS,ART):
        f+=name+'.pak'; k=(Pak if name=='ape' else ErenPak)(f); at=k.at_moves-(0 if name=='ape' else 12)-36*len(k.caps)-4; assert struct.unpack_from('<i',k.b,at)[0]==len(k.caps)
        b=k.b[:at]+new+k.b[at+4+36*len(k.caps):]; open(f,'wb').write(b); q=type(k)(f); assert len(q.caps)==len(c) and q.nv==k.nv and len(q.moves)==len(k.moves); print(name,len(k.caps),'->',len(c),'shapes in',os.path.relpath(f,HERE+'/../..'))
def draw(name,file,frames=(0,),s=None,sets=None,W=430):
    """A picture: the skin (dots; red: more than 6 % outside) with the shapes, from the front and from the side. One row for each frame, two pictures for each set of shapes."""
    from PIL import Image,ImageDraw
    s=s or load(name); sets=sets or [s.caps]; im=Image.new('RGB',(W*2*len(sets),W*len(frames)),(20,24,32)); col=[(80,150,255),(80,220,160),(230,190,70),(200,110,230),(240,120,90),(120,220,240)]
    for y,f in enumerate(frames):
        x=s.X[f]; mid=(x.min(0)+x.max(0))/2; k=(W-30)/np.ptp(x,axis=0).max()
        for j,caps in enumerate(sets):
            D=np.min([dist(s,c)[f] for c in caps],0)/s.H
            for side in(0,1):
                at=lambda p:(W*(2*j+side)+W/2+k*((p[...,0]-mid[0]) if side==0 else (p[...,2]-mid[2])),W*y+W/2-k*(p[...,1]-mid[1])); o=Image.new('RGBA',im.size,(0,0,0,0)); d=ImageDraw.Draw(o)
                for i,c in enumerate(caps):
                    A,B=world(s,c[0],c[1])[f],world(s,c[0],c[2])[f]; (a,b),(e,g),r=at(A),at(B),c[3]*k; q=Image.new('RGBA',im.size,(0,0,0,0)); z=ImageDraw.Draw(q); C=(*col[(c[4] if c[4]>=0 else i%2+4)%6],95); z.line((a,b,e,g),fill=C,width=max(1,int(2*r))); z.ellipse((a-r,b-r,a+r,b+r),fill=C); z.ellipse((e-r,g-r,e+r,g+r),fill=C); o=Image.alpha_composite(o,q)
                im.paste(Image.alpha_composite(im.convert('RGBA'),o).convert('RGB')); d=ImageDraw.Draw(im); u,v=at(x)
                for a,b,h in zip(u,v,D): d.point((a,b),fill=(255,60,60) if h>.06 else (255,200,90) if h>.03 else (235,235,235))
        ImageDraw.Draw(im).text((4,W*y+4),'%s frame %d move %s'%(name,f,s.move[f]),fill=(255,255,0))
    im.save(file)
if __name__=='__main__':
    a=sys.argv[1:]; v='-v' in a; a=[x for x in a if x!='-v']; what=a.pop(0) if a else 'look'
    if what=='look':
        for n in a or PACKS+BUILT: look(n,v=v)
    if what=='fit':
        for n in a: s=load(n); look(n,s); fit(n,more=EXTRA.get(n,())); look(n,s,saved(n,s),v=v)
    if what=='saved':
        for n in a: s=load(n); look(n,s,saved(n,s),v=v)
    if what=='put': [put(n) for n in a]
    if what=='draw':                                          # draw name file frames
        s=load(a[0]); draw(a[0],a[1],[int(x) for x in a[2:]] or [0],s,[s.caps]+([saved(a[0],s)] if os.path.exists('/tmp/box_%s.json'%a[0]) else []))
