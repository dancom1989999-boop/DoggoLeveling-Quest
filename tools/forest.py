# The better Titan Forest: the houses, towers and camps, where they stand, and where every new tree stands. Writes forest.pak, read by both versions.
#   python3 forest.py <the game's own trees.pkl> <out file>
# Everything is drawn with one picture: the atlas of foresttex.py, 16 materials that repeat.
import numpy as np, math, os, pickle, struct, sys, zlib
from settle import settle, hang
LOG,PLANK,DARK,SHINGLE,STONE,CANVAS,METAL,ROPE,THATCH,PAPER,BOOKS,GLOW,DIRT,RINGS,WINDOW,FLAG=range(16)
LEAVES=PAPER; PAPER=CANVAS                                       # where the paper was in the picture, there are leaves now (leafpatch.py); a sheet of paper is drawn with the cloth
def euler(x=0,y=0,z=0):
    x,y,z=(math.radians(a) for a in(x,y,z)); cx,sx,cy,sy,cz,sz=math.cos(x),math.sin(x),math.cos(y),math.sin(y),math.cos(z),math.sin(z)
    return np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])@np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
def quat(m):
    t=np.trace(m)
    if t>0: s=math.sqrt(t+1)*2; q=((m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,s/4)
    else:
        i=int(np.argmax(np.diag(m))); j,k=(i+1)%3,(i+2)%3; s=math.sqrt(1+m[i,i]-m[j,j]-m[k,k])*2; v=[0,0,0,0]; v[i]=s/4; v[j]=(m[j,i]+m[i,j])/s; v[k]=(m[k,i]+m[i,k])/s; v[3]=(m[k,j]-m[j,k])/s; q=v
    return q
A=lambda *a:np.array(a,float)
def clip(P,n,d):                                                # what is left of a flat shape where n*p <= d
    o=[]
    for a,b in zip(P,P[1:]+P[:1]):
        x,y=np.dot(n,a)-d,np.dot(n,b)-d
        if x<=1e-9: o.append(a)
        if (x<-1e-9)!=(y<-1e-9) and abs(x-y)>1e-12 and x*y<0: o.append(a+(b-a)*x/(x-y))
    return o
def back(Q): return Q[:1]+Q[:0:-1]                                  # the same face seen from behind, cut in triangles along the same line
KIT=pickle.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),os.environ.get('KIT','kit.pkl')),'rb'))      # the things modelled in Blender: kit.py
LITE=os.environ.get('KIT','kit.pkl')!='kit.pkl'                  # the light kit of the headset: fewer extras, and more of them only drawn when you are near
SMALL_ONES=set(('bed bunk shelf rack table bench chair stool mug plate chest sword pot panes chips candle bread bowl jug sack'+' shutter door box saw axe'*LITE).split())      # only drawn when you are near
USED={}
class Model:
    def __init__(s,name): s.few=set(); s.name=name; s.v=[]; s.n=[]; s.u=[]; s.t=[]; s.b=[]; s.o=A(0,0,0); s.r=np.eye(3); s.den=1.; s.marks=[]; s.p=[]; s.k=0; s.full=[]; s.lamps=[]
    def at(s,x=0,y=0,z=0,turn=0): s.o=A(x,y,z); s.r=euler(0,turn); return s
    def face(s,P,uv,tile,n=None):
        P=[s.r@A(*p)+s.o for p in P]; g=np.cross(P[1]-P[0],P[2]-P[0]); l=np.linalg.norm(g)
        if l<1e-9 and len(P)>3: g=np.cross(P[2]-P[0],P[3]-P[0]); l=np.linalg.norm(g)
        if l<1e-9: return
        g/=l; first=len(s.v)
        for i,(p,(a,b)) in enumerate(zip(P,uv)):
            s.v.append(p); s.p.append(s.k); s.n.append(g if n is None else s.r@n[i]); s.u.append((((tile%4)*512+32+min(max(a,0),1)*448)/2048,1-((tile//4)*512+32+(1-min(max(b,0),1))*448)/2048))
        for i in range(1,len(P)-1): s.t+=[first,first+i,first+i+1]
    def sheet(s,p,e,f,tile,m=2.,out=None,mv=None):            # p + a*e + b*f; the picture runs along e and stands along f; it repeats every m metres
        p,e,f=A(*p),A(*e),A(*f); le,lf=np.linalg.norm(e),np.linalg.norm(f); mv=(mv or m)/s.den; m=m/s.den
        if le<1e-6 or lf<1e-6: return
        flip=out is not None and np.dot(np.cross(f,e),out)<0
        fit=m==0; ue=1. if fit else le/m; uf=1. if fit else lf/mv
        ce=[0]+[k/ue for k in range(1,math.ceil(ue-1e-6))]+[1]; cf=[0]+[k/uf for k in range(1,math.ceil(uf-1e-6))]+[1]
        if tile==PLANK and not fit and ue*uf>2.5 and abs(np.cross(e,f)[1])>.97*le*lf and abs(e[1])<.01*le:      # a floor of boards: every single board is pushed along by its own amount, so the picture is not seen again and again. The joints are at these heights in the picture
            rows=globals().get('COURSES',{}).get(PLANK,(0.,.2489,.4989,.7489,1.))
            for j in range(math.ceil(uf-1e-6)):
                for r0,r1 in zip(rows[:-1],rows[1:]):
                    r1=min(r1,uf-j)
                    if r1-r0<1e-5: continue
                    push=math.sin((j+r0)*127.1+s.k*3.7)*43758.5453%1; cu=[0.]+[k-push for k in range(1,math.ceil(ue+push-1e-6)) if k-push>1e-5]+[ue]
                    for x0,x1 in zip(cu[:-1],cu[1:]):
                        i=math.floor(x0+push+1e-6); ua,ub=x0+push-i,x1+push-i; Q=[p+e*x0/ue+f*(j+r0)/uf,p+e*x0/ue+f*(j+r1)/uf,p+e*x1/ue+f*(j+r1)/uf,p+e*x1/ue+f*(j+r0)/uf]; U=[(ua,r0),(ua,r1),(ub,r1),(ub,r0)]
                        if flip: Q.reverse(); U.reverse()
                        s.face(Q,U,tile)
            return
        for i in range(len(ce)-1):
            for j in range(len(cf)-1):
                a0,a1,b0,b1=ce[i],ce[i+1],cf[j],cf[j+1]; ua,ub=a0*ue-i,a1*ue-i; va,vb=b0*uf-j,b1*uf-j
                Q=[p+e*a0+f*b0,p+e*a0+f*b1,p+e*a1+f*b1,p+e*a1+f*b0]; U=[(ua,va),(ua,vb),(ub,vb),(ub,va)]
                if flip: Q.reverse(); U.reverse()
                s.face(Q,U,tile)
    def room(s,x,y,z,walk=1,name=''): s.marks.append((*(s.r@A(x,y,z)+s.o),walk,name))      # somewhere people must be able to stand: tools/enter.cpp checks it
    def kit(s,name,x=0.,y=0.,z=0.,turn=0.,scale=1.,size=None,rot=None,tiles={},mat=None):      # one of the things from Blender. size: half its width, its height, half its depth: only the middle stretches; a negative scale is a mirror
        K=KIT[name]; USED[name]=USED.get(name,0)+1; q=np.ones(3)*np.array(scale,float); V=K['v']*q
        if size is not None:
            for a in range(3):
                if size[a] is not None: ref=np.abs(V[:,a]).max(); V[:,a]+=np.sign(V[:,a])*(size[a]-ref)*np.clip(np.abs(V[:,a])/(ref*.8),0,1)
        R=s.r@(mat if mat is not None else euler(0,turn)@(np.eye(3) if rot is None else euler(*rot))); P=V@R.T+s.r@A(x,y,z)+s.o; N=(K['n']/q)@R.T; N/=np.linalg.norm(N,axis=1)[:,None]; b=len(s.v); G=globals(); T=np.array([G[tiles.get(t,t)] for t in K['tile']]); u=np.clip(K['u'],0,1); t=K['t'] if q.prod()>0 else K['t'][:,::-1]
        s.v+=list(P); s.n+=list(N); s.u+=list(zip(((T%4)*512+32+u[:,0]*448)/2048,1-((T//4)*512+32+(1-u[:,1])*448)/2048)); s.p+=(K['p']+s.k+1).tolist(); s.few|=set((K['p']+s.k+1).tolist()) if name in SMALL_ONES else set(); s.t+=(t+b).ravel().tolist(); s.k+=int(K['p'].max())+2
    def solid(s,c,h,rot=(0,0,0)): m=s.r@euler(*rot); s.b.append((*(s.r@A(*c)+s.o),*(max(x,.03) for x in h),*quat(m)))
    def box(s,c,h,tile,rot=(0,0,0),hit=1,m=2.,up=0,top=None,skip=''):
        R=euler(*rot); c=A(*c); ax=[R[:,0]*h[0],R[:,1]*h[1],R[:,2]*h[2]]; s.k+=1
        if not skip: s.full.append((s.k,s.r@c+s.o,s.r@R,A(*h)))
        for i in range(3):
            for sg in(1,-1):
                if 'xyz'[i]+('+' if sg>0 else '-') in skip: continue
                j,k=[q for q in range(3) if q!=i]
                if up and i!=1: j,k=(2 if i==0 else 0),1
                elif h[k]>h[j]: j,k=k,j
                n=ax[i]*sg; s.sheet(c+n-ax[j]-ax[k],ax[j]*2,ax[k]*2,top if top is not None and i==1 else tile,m,n)
        s.k+=1
        if hit: s.solid(c,h,rot)
    def log(s,a,b,r,tile=LOG,seg=7,hit=1,m=3.,r2=None,ends=1,around=1.,turn=0.):
        a,b=A(*a),A(*b); d=b-a; L=np.linalg.norm(d)
        if L<1e-6: return
        s.k+=1; d/=L; q=A(0,1,0) if abs(d[1])<.9 else A(1,0,0); x=np.cross(d,q); x/=np.linalg.norm(x); y=np.cross(d,x); r2=r if r2 is None else r2
        if max(r,r2)<=.035: seg=min(seg,3)                      # ropes, chains and thin bars: nobody sees whether they have three sides or seven
        elif max(r,r2)<=.075: seg=min(seg,4)
        whole=not LITE and tile==LOG and ends and turn==0 and r2==r and .13<=r<.62 and seg>=6 and .8<L<9      # a whole trunk: the one from Blender
        if whole: k_=int(abs(a[0]*7+a[1]*3+a[2]*5)*9); s.kit('log%d'%(k_%3),*((a+b)/2),scale=(L/6.4,r/.26,r/.26),mat=np.stack([d,x,np.cross(d,x)],1)@euler(k_*40%360,0,0))
        n=max(1,round(L*s.den/m)) if not whole else 0; D=[x*math.cos(2*math.pi*i/seg+turn)+y*math.sin(2*math.pi*i/seg+turn) for i in range(seg+1)]
        for k in range(n):
            t0,t1=k/n,(k+1)/n; p0,p1=a+d*L*t0,a+d*L*t1; q0,q1=r+(r2-r)*t0,r+(r2-r)*t1
            for i in range(seg):
                v0,v1=i/seg*around%1,((i+1)/seg*around-1e-6)%1; Q=[p0+D[i]*q0,p1+D[i]*q1,p1+D[i+1]*q1,p0+D[i+1]*q0]; U=[(0,v0),(1,v0),(1,v1),(0,v1)]; N=[D[i],D[i],D[i+1],D[i+1]]
                if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),D[i])<0: Q.reverse(); U.reverse(); N.reverse()
                s.face(Q,U,tile,N)
        if ends and not whole:
            for c,g,z in((a,r,-1),(b,r2,1)):
                P=[c+D[i]*g for i in range(seg)]; U=[(.5+.46*math.cos(2*math.pi*i/seg),.5+.46*math.sin(2*math.pi*i/seg)) for i in range(seg)]
                if np.dot(np.cross(P[1]-P[0],P[2]-P[0]),d*z)<0: P.reverse(); U.reverse()
                s.face(P,U,RINGS if tile in(LOG,DARK) else tile)
        s.k+=1
        if hit:
            yaw=math.degrees(math.atan2(d[0],d[2])); pit=-math.degrees(math.asin(max(-1,min(1,d[1])))); k=1 if min(r,r2)>.6*max(r,r2) or max(r,r2)<.25 else 2      # a thin end gets a thin box
            for j in range(k):
                q=max(r+(r2-r)*j/k,r+(r2-r)*(j+1)/k) if k==1 else r+(r2-r)*(j+.5)/k; o=a+d*L*(j+.5)/k
                for x_,y_ in((.9,.9),) if q<1.2 else((.92,.4),(.4,.92),(.7,.7)): s.solid(o,(q*x_,q*y_,L/2/k),(pit,yaw,0))
    def wall(s,x0,z0,x1,z1,h,holes=(),r=.2,y=0,logs=1):        # logs one on the other; holes: from, to, bottom, top along it
        a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); d=(b-a)/L; rows=round(h/(2*r*.94)); st=h/rows
        for k in range(rows):
            c=y+st*(k+.5); cut=sorted((q[0],q[1]) for q in holes if q[2]<c<q[3]); p=-.35 if k%2 and k<rows-1 else -.12; end=L-p
            for u,v in cut+[(end,end)]:
                if u-p>.05: s.log(a+d*p+A(0,c,0),a+d*u+A(0,c,0),r,LOG if k%3 else DARK,6,0,turn=math.pi/2)      # corner up: no light between them
                p=max(p,v)
        yaw=math.degrees(math.atan2(d[0],d[2])); p=0
        for q in sorted(holes)+[(L,L,0,0)]:
            if q[0]-p>.02: s.solid(a+d*(p+q[0])/2+A(0,y+h/2,0),(r,h/2,(q[0]-p)/2),(0,yaw,0))
            if q[1]>q[0]:
                for lo,hi in((0,q[2]-y),(q[3]-y,h)):
                    if hi-lo>.05: s.solid(a+d*(q[0]+q[1])/2+A(0,y+(lo+hi)/2,0),(r,(hi-lo)/2,(q[1]-q[0])/2),(0,yaw,0))
                for e in(q[0],q[1]): s.box(a+d*e+A(0,(q[2]+q[3])/2,0),(r+.05,(q[3]-q[2])/2+.06,.07),PLANK,(0,yaw,0),0)
                s.box(a+d*(q[0]+q[1])/2+A(0,q[3]+.04,0),(r+.06,.08,(q[1]-q[0])/2+.14),PLANK,(0,yaw,0),0)
                if q[2]>y+.1: s.box(a+d*(q[0]+q[1])/2+A(0,q[2]-.03,0),(r+.14,.06,(q[1]-q[0])/2+.16),PLANK,(0,yaw,0),0); s.box(a+d*(q[0]+q[1])/2+A(0,(q[2]+q[3])/2,0),(.03,(q[3]-q[2])/2,(q[1]-q[0])/2),WINDOW,(0,yaw,0),1,0,1)
            p=q[1]
    def slab(s,p,e,f,th,top,under,m=2.):                        # a roof or a ramp: e along, f down or up the slope
        p,e,f=A(*p),A(*e),A(*f); n=np.cross(f,e); n/=np.linalg.norm(n); n=n if n[1]>0 else -n; s.k+=1
        s.sheet(p+n*th/2,e,f if f[1]>0 else f,top,m,n); s.sheet(p-n*th/2,e,f,under,m,-n)
        for a,b,o in((p,e,-f),(p+f,e,f),(p,f,-e),(p+e,f,e)): s.sheet(a-n*th/2,b,n*th,DARK,m,o)
        s.k+=1; x=e/np.linalg.norm(e); z=np.cross(x,n); s.b.append((*(s.r@(p+e/2+f/2)+s.o),np.linalg.norm(e)/2,th/2,np.linalg.norm(f)/2,*quat(s.r@np.stack([x,n,z],1))))
    def point(s,x,y,z,hz,rise,th=.07,tile=DARK,m=2.,hole=None):   # the pointed end of a house at x: as wide as hz to both sides at y, its tip at y+rise. hole: from, to (along z), bottom, top
        W=[A(0,z-hz,y),A(0,z+hz,y),A(0,z,y+rise)]; parts=[[]]
        if hole: a,b,lo,hi=hole; parts=[[(A(0,1,0),a)],[(A(0,-1,0),-b)],[(A(0,-1,0),-a),(A(0,1,0),b),(A(0,0,1),lo)],[(A(0,-1,0),-a),(A(0,1,0),b),(A(0,0,-1),-hi)]]
        M_=m/s.den
        for cut in parts:
            T=W
            for n,d in cut: T=clip(T,n,d) if len(T)>2 else []
            if len(T)<3: continue
            zs,ys=[p[1] for p in T],[p[2] for p in T]
            for i in range(int(math.floor((min(zs)-z)/M_)),int(math.ceil((max(zs)-z)/M_))):
                for j in range(int(math.floor((min(ys)-y)/M_+1e-6)),int(math.ceil((max(ys)-y)/M_-1e-6))):
                    Q=T
                    for n,d in((A(0,-1,0),-(z+i*M_)),(A(0,1,0),z+(i+1)*M_),(A(0,0,-1),-(y+j*M_)),(A(0,0,1),y+(j+1)*M_)): Q=clip(Q,n,d) if len(Q)>2 else []
                    if len(Q)<3: continue
                    U=[((p[1]-z)/M_-i,(p[2]-y)/M_-j) for p in Q]
                    for g in(1,-1):
                        V=[A(x+g*th,p[2],p[1]) for p in Q]; c=sum(np.cross(V[k]-V[0],V[k+1]-V[0]) for k in range(1,len(V)-1))
                        s.face(V if c[0]*g>0 else V[::-1],U if c[0]*g>0 else U[::-1],tile)
        s.sheet((x-th,y,z-hz),(2*th,0,0),(0,0,2*hz),tile,m,A(0,-1,0))
        if hole:
            for p,e,f_,o in(((x-th,lo,a),(2*th,0,0),(0,hi-lo,0),(0,0,1)),((x-th,lo,b),(2*th,0,0),(0,hi-lo,0),(0,0,-1)),((x-th,hi,a),(2*th,0,0),(0,0,b-a),(0,-1,0)),((x-th,lo,a),(2*th,0,0),(0,0,b-a),(0,1,0))): s.sheet(p,e,f_,tile,m,A(*o))
        s.k+=1
        for k in range(3):
            y0,y1=y+rise*k/3.2,y+rise*(k+1)/3.2; q=hz*(1-(k+.6)/3.2); l=[(z-q,z+q)]
            if hole and y1>lo+.1 and y0<hi-.1: l=[(z-q,a),(b,z+q)]
            for p,e in l:
                if e-p>.1: s.solid((x,(y0+y1)/2,(p+e)/2),(max(th,.05),(y1-y0)/2,(e-p)/2))
    def rail(s,a,b,h=1.1,step=1.6,y=0,hit=1):
        a,b=A(*a),A(*b); L=np.linalg.norm(b-a); n=max(1,round(L/step))
        for i in range(n+1): p=a+(b-a)*i/n; s.log(p,p+A(0,h+.05,0),.07,DARK,5,0)
        for q in(h,h*.55): s.log(a+A(0,q,0),b+A(0,q,0),.055,LOG,5,0)
        if hit: d=b-a; s.solid((a+b)/2+A(0,h/2,0),(.06,h/2,L/2),(-math.degrees(math.asin(d[1]/L)),math.degrees(math.atan2(d[0],d[2])),0))
    def lantern(s,x,y,z): s.kit('lantern',x,y,z); s.lamps.append((s.r@A(x,y,z)+s.o,s.r))
    def crate(s,x,y,z,h=.5,turn=0): s.kit('crate',x,y,z,turn,h); s.solid((x,y+h,z),(h*.94,h*.94,h*.94),(0,turn,0))
    def barrel(s,x,y,z,r=.38,h=1.): s.kit('barrel',x,y,z,(x*97+z*61)%360,(r/.44,h,r/.44)); s.solid((x,y+h/2,z),(r*.85,h/2,r*.85))
    def torch(s,x,y,z): s.kit('torch',x,y,z,(x*131+z*37)%360)
    def table(s,x,z,hx,hz,h=.8,tile=PLANK,y=0):
        s.solid((x,y+h,z),(hx,.05,hz)); a=hz>hx; s.kit('table',x,y,z,90 if a else 0,1.,(hz,h+.05,hx) if a else (hx,h+.05,hz),tiles={'PLANK':tilename(tile)})
    def bench(s,x,z,hx,hz,y=0): s.solid((x,y+.45,z),(hx,.04,hz)); a=hz>hx; s.kit('bench',x,y,z,90 if a else 0,1.,(hz,None,hx) if a else (hx,None,hz))
    def bed(s,x,z,y=0,two=1,side=1):                            # 2 m long along x; side: where its ladder is
        [s.solid((x,y+.35+k*1.25,z),(1.05,.07,.5)) for k in range(two+1)]; s.kit('bunk' if two else 'bed',x,y,z,0,(1,1,side))
    def shelf(s,x,z,turn=0,w=1.2,h=2.1,y=0,books=1): s.kit('shelf' if books else 'rack',x,y,z,turn,(w/1.2,h/2.1,1)); s.solid((x,y+h/2,z),(w,h/2,.2),(0,turn,0))
    def blades(s,x,y,z,turn=0,n=5):                             # a rack with sword blades
        R=euler(0,turn); P=lambda a,b,c:A(x,y,z)+R@A(a,b,c)
        for q in(.35,1.35): s.box(P(0,q,0),(n*.13+.1,.05,.06),DARK,(0,turn,0),0)
        for g in(1,-1): s.box(P(g*(n*.13+.05),.74,0),(.05,.74,.05),DARK,(0,turn,0),0); s.box(P(g*(n*.13+.05),.05,0),(.05,.05,.24),DARK,(0,turn,0),0)
        s.solid(P(0,.75,.03),(n*.13+.1,.75,.11),(0,turn,0))
        for i in range(n): u=(i-(n-1)/2)*.24; s.kit('sword',*P(u,0,.09),turn+(i*37%9-4))
    def banner(s,x,y,z,turn=0,w=.6,h=1.8): o=euler(0,turn)@A(0,0,.065); s.kit('banner',x+o[0],y,z+o[2],turn,(w/.6,h/1.8,1))
def tilename(t): return ([k for k in KITTILES if globals()[k]==t] or ['STONE'])[0]
KITTILES='LEAVES PLANK DARK LOG STONE CANVAS METAL ROPE GLOW FLAG SHINGLE THATCH'.split()
class Wide(Model):                                              # the same plan with more floor: walls and roofs grow, furniture keeps its size and only moves
    sc=1.
    def _do(s,f,*a,**k):
        c=s.sc; s.sc=1.
        try: return f(*a,**k)
        finally: s.sc=c
    def P(s,p): return (p[0]*s.sc,p[1],p[2]*s.sc)
    def box(s,c,h,*a,**k): return s._do(super().box,s.P(c),s.P(h),*a,**k)
    def kit(s,n,x=0.,y=0.,z=0.,*a,**k): c=s.sc; return s._do(super().kit,n,x*c,y,z*c,*a,**k)
    def solid(s,c,h,*a,**k): return s._do(super().solid,s.P(c),s.P(h),*a,**k)
    def sheet(s,p,e,f,*a,**k): return s._do(super().sheet,s.P(p),s.P(e),s.P(f),*a,**k)
    def log(s,a,b,*q,**k): return s._do(super().log,s.P(a),s.P(b),*q,**k)
    def slab(s,p,e,f,*a,**k): return s._do(super().slab,s.P(p),s.P(e),s.P(f),*a,**k)
    def point(s,x,y,z,hz,rise,th=.07,tile=DARK,m=2.,hole=None): c=s.sc; return s._do(super().point,x*c,y,z*c,hz*c,rise,th,tile,m,hole and (hole[0]*c,hole[1]*c,*hole[2:]))
    def rail(s,a,b,*q,**k): return s._do(super().rail,s.P(a),s.P(b),*q,**k)
    def wall(s,x0,z0,x1,z1,h,holes=(),**k): c=s.sc; return s._do(super().wall,x0*c,z0*c,x1*c,z1*c,h,tuple((q[0]*c,q[1]*c,q[2],q[3]) for q in holes),**k)
for _n in('lantern','crate','barrel','torch','blades','banner'):
    def _f(s,x,y,z,*a,_n=_n,**k): c=s.sc; return s._do(getattr(super(Wide,s),_n),x*c,y,z*c,*a,**k)
    setattr(Wide,_n,_f)
for _n in('table','bench','bed','shelf'):
    def _f(s,x,z,*a,_n=_n,**k): c=s.sc; return s._do(getattr(super(Wide,s),_n),x*c,z*c,*a,**k)
    setattr(Wide,_n,_f)
TC=A(-3.4,0,-2.0)          # where the trunk of the plainest tree is, seen from its foot
M=[]
def new(n,k=Model): m=k(n); M.append(m); return m

# ---- the refill station: two gas bottles and spare blades on a stand. The place you reach into is .8 m above its foot ----
m=new('refill')
m.box((0,.06,0),(.42,.06,.32),DARK,hit=0); m.box((0,1.55,-.2),(.5,.05,.06),DARK,hit=0)
for a in(1,-1):
    m.log((a*.46,0,-.2),(a*.46,1.6,-.2),.05,LOG,6,0)
    m.log((a*.17,.12,.05),(a*.17,1.0,.05),.13,METAL,10,0); m.log((a*.17,1.0,.05),(a*.17,1.12,.05),.13,METAL,10,0,r2=.05); m.log((a*.17,1.12,.05),(a*.17,1.22,.05),.045,ROPE,7,0)
    m.box((a*.17,.45,.05),(.14,.04,.14),FLAG,hit=0); m.box((a*.17,.8,.05),(.14,.03,.14),DARK,hit=0)
for i in range(6): m.box(((i-2.5)*.14,1.18,-.13),(.022,.4,.007),METAL,(4,0,0),0)
m.box((0,1.85,-.2),(.34,.2,.02),FLAG,hit=0,m=.8); m.log((0,1.55,-.2),(0,2.15,-.2),.025,DARK,5,0); m.lantern(.36,1.25,-.08)

exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cabin.py')).read())        # the lodge and its two wings

# ==== the buildings. Nothing is used twice: every kind is a function, and every place gets its own one, with its own plan ====
# m = the model to draw in, r = its own dice, i = the how many-th of its kind. Each gives back: how much room it needs, its refill stations, where titans can't walk
ALL=[]
def kind(count,inside=0):
    def deco(f): ALL.append((f.__name__,f,count,inside)); return f
    return deco
def U(r,a,b): return float(r.uniform(a,b))
def pick(r,*l): return l[int(r.integers(0,len(l)))]
def stairs(m,a,b,w,tile=PLANK):                                 # from a up to b, w wide: a slope to walk on under steps to look at
    a,b=A(*a),A(*b); d=b-a; f=A(d[0],0,d[2]); L=np.linalg.norm(f); f/=L; sd=np.cross(A(0,1,0),f); n=max(3,round(d[1]/.26)); yaw=math.degrees(math.atan2(f[0],f[2])); assert d[1]<L*.98,'too steep'
    for k in range(n): p=a+d*(k+.5)/n; q=a[1]+d[1]*(k+1)/n; m.box((p[0],q-.03,p[2]),(w,.035,L/n/2+.03),tile,(0,yaw,0),0); m.box((p[0]-f[0]*L/n/2,q-d[1]/n/2-.03,p[2]-f[2]*L/n/2),(w*.96,d[1]/n/2,.015),DARK,(0,yaw,0),0)
    l=np.linalg.norm(d); m.solid((a+b)/2-A(0,.06,0),(w,.05,l/2+.05),(-math.degrees(math.asin(d[1]/l)),yaw,0))
    for g in(1,-1): m.log(a+sd*g*w+A(0,.02,0),b+sd*g*w-A(0,.04,0),.08,LOG,6,0)
def shell(m,x,y,z,hx,hy,hz,turn=0,tile=PLANK,door=.65,high=2.35,floor=1,win=1,name='room',walk=0):      # a closed room of planks with a door in its +z side
    m0,r0=m.o,m.r; m.o=r0@A(x,y,z)+m0; m.r=r0@euler(0,turn)
    if floor: m.box((0,-.06,0),(hx,.06,hz),PLANK,m=2.)
    m.box((0,hy*2+.05,0),(hx+.05,.05,hz+.05),DARK,m=2.); m.box((0,hy,-hz),(hx,hy,.06),tile,m=2.,up=1)
    for g in(1,-1):
        m.box((g*hx,hy,0),(.06,hy,hz),tile,m=2.,up=1); m.box((g*(hx+door)/2,hy,hz),((hx-door)/2,hy,.06),tile,m=2.,up=1); m.box((g*door,high/2,hz),(.07,high/2,.1),DARK,hit=0)
        if win: m.box((g*(hx+.02),1.6,0),(.06,.4,.5),WINDOW,hit=0,m=0,up=1)
    if hy*2-high>.05: m.box((0,(hy*2+high)/2,hz),(door,(hy*2-high)/2,.06),tile,m=2.)
    m.lantern(0,hy*2-.55,0); m.room(0,.02,0,walk,name); m.o,m.r=m0,r0
def ladder(m,x,y0,y1,z0,z1,w=.45):
    n=int((y1-y0)/.54)
    for a in(1,-1): m.log((x+a*w,y0,z0),(x+a*w,y1,z1),.06,DARK,5,0,4.)
    for k in range(n): t=(k+.5)/n; m.log((x-w,y0+(y1-y0)*t,z0+(z1-z0)*t),(x+w,y0+(y1-y0)*t,z0+(z1-z0)*t),.035,ROPE,4,0,ends=0)
def facet(m,P,tile,e,rep=2.4):                                   # a flat piece of any shape, its picture as big as on every other roof: the picture runs along e
    P=[A(*p) for p in P]; g=np.cross(P[1]-P[0],P[2]-P[0]); g/=np.linalg.norm(g); e=A(*e); e/=np.linalg.norm(e); f=np.cross(g,e); f=f if f[1]>=0 else -f; o=P[0]; us=[np.dot(p-o,e)/rep for p in P]; vs=[np.dot(p-o,f)/rep for p in P]
    for i in range(math.floor(min(us)+1e-6),math.ceil(max(us)-1e-6)):
        for j in range(math.floor(min(vs)+1e-6),math.ceil(max(vs)-1e-6)):
            Q=P
            for n,d in((-e,-(np.dot(o,e)+i*rep)),(e,np.dot(o,e)+(i+1)*rep),(-f,-(np.dot(o,f)+j*rep)),(f,np.dot(o,f)+(j+1)*rep)): Q=clip(Q,n,d) if len(Q)>2 else []
            if len(Q)>2: m.face(Q,[(np.dot(p-o,e)/rep-i,np.dot(p-o,f)/rep-j) for p in Q],tile)
def cone(m,x,y,z,R,h,tile,n=10,under=DARK):
    if n==4 and R>1.2:                                          # a roof with four sides
        C=[A(x+a*R*.7071,y,z+b*R*.7071) for a,b in((1,1),(1,-1),(-1,-1),(-1,1))]; T=A(x,y+h,z)
        for k in range(4):
            p,q=C[k],C[(k+1)%4]; Q=[p,q,T]; g=np.cross(q-p,T-p); Q=Q if np.dot(g,(p+q)/2-A(x,y,z))>0 else [q,p,T]; facet(m,Q,tile,q-p,1.9); dn=A(0,-.09,0); facet(m,[v+dn for v in Q[::-1]],under,q-p,1.9)
            m.log(p+(p-T)*.02,T,.07,DARK,5,0); m.log(p,q,.085,DARK,6,0)
        m.log(T-A(0,.1,0),T+A(0,.55,0),.06,DARK,6,0,1.,.03)
        for j in range(3): t=(j+.5)*.3; q=R*(1-t)*.62; m.solid((x,y+h*t,z),(q,h*.15,q))
        return
    for k in range(n):
        a0,a1=2*math.pi*(k+.5*(n==4))/n,2*math.pi*(k+1+.5*(n==4))/n; b=A(x,y+h,z); p,q=A(x+math.cos(a0)*R,y,z+math.sin(a0)*R),A(x+math.cos(a1)*R,y,z+math.sin(a1)*R)
        for j in range(3):
            f=lambda c,t:c+(b-c)*t; Q=[f(p,j/3),f(p,(j+1)/3),f(q,(j+1)/3),f(q,j/3)] if j<2 else [f(p,j/3),b,f(q,j/3)]; T=[(0,0),(0,1),(1,1),(1,0)] if j<2 else [(0,0),(.5,1),(1,0)]
            m.face(Q,T,tile); m.face(back(Q),back(T),under)
    for j in range(3 if R>1 else 1):                             # what you bump into: steps, each with eight corners, so nothing sticks out where no roof is
        t=((j+.5)*.3 if R>1 else .3); q=R*(1-t)*.72
        for turn in(0,45) if R>1 and n!=4 else(0,): m.solid((x,y+h*t,z),(q*.92,h*.15,q*.92),(0,turn,0))
def gable(m,x0,x1,y,hz,rise,tile=SHINGLE,over=.8,z=0,ends=0,rep=2.4):
    if rise>.5 and over>.3 and not LITE:                                     # the ends of the beams under the eaves, and boards along the slanted edges
        g=math.degrees(math.atan2(rise,hz)); L=math.hypot(hz+over,rise*(1+over/hz)); c=math.cos(math.radians(g)); n=max(3,round((x1-x0)/1.15))
        for a in(1,-1):
            for k in range(n+1): m.box((x0+.05+(x1-x0-.1)*k/n,y-.13-(over*.55)*rise/hz,z+a*(hz+over*.55)),(.055,.07,over*.42/c),DARK,(a*g,0,0),0,1.6)
            for x in(x0-over-.03,x1+over+.03): m.box((x,y+.0+rise/2-over*rise/hz/2+rise*over/hz*0,z+a*(hz+over)/2),(.035,.15,L/2),DARK,(a*g,0,0),0,2.2)
    for a in(1,-1): m.slab((x0-over,y+.07-over*rise/hz,z+a*(hz+over)),(x1-x0+2*over,0,0),(0,rise*(1+over/hz),-a*(hz+over)),.15,tile,DARK,rep)
    m.log((x0-over-.2,y+rise+.12,z),(x1+over+.2,y+rise+.12,z),.13,DARK,6,0)
    if ends:
        for x in(x0,x1): m.point(x,y,z,hz,rise)
def rocks(m,r,n,R0,R1,s0=.4,s1=1.3,tile=STONE):
    for _ in range(n):
        a=U(r,0,2*math.pi); q=U(r,R0,R1); s_=U(r,s0,s1); h_=(s_,s_*U(r,.5,.8),s_*U(r,.6,1)); w_=(U(r,-25,25),U(r,0,360),U(r,-25,25)); m.kit('rock%d'%(_%3),math.cos(a)*q,s_*.4,math.sin(a)*q,0,A(*h_)*1.12,rot=w_,tiles={'STONE':tilename(tile)}); m.solid((math.cos(a)*q,s_*.4,math.sin(a)*q),h_,w_) if s_>.6 else None
def clutter(m,r,spots,y=0):                                     # crates, barrels and the like, never the same
    for x,z in spots:
        k=int(r.integers(0,6))
        if k==0: h=U(r,.35,.6); m.crate(x,y,z,h,U(r,0,90)); m.crate(x+U(r,-.1,.1),y+2*h,z,h*U(r,.55,.75),U(r,0,90))
        elif k==1: m.barrel(x,y,z,U(r,.3,.42),U(r,.8,1.1)); m.barrel(x+.85,y,z+U(r,-.3,.3),U(r,.28,.36),U(r,.7,.95))
        elif k==2: m.crate(x,y,z,U(r,.4,.65),U(r,0,90))
        elif k==3: m.blades(x,y,z,U(r,0,360),int(r.integers(4,8)))
        elif k==4:
            for j in range(3): m.kit('rock%d'%j,x+j*.55-.5,y+.27,z+U(r,-.15,.15),0,(.29,.33,.42),rot=(0,U(r,-25,25),6),tiles={'STONE':'CANVAS'})
            m.solid((x,y+.3,z),(.8,.3,.45))
        else:
            for q in range(3):
                for j in range(4-q): m.kit('log%d'%((j+q)%3),x,y+.15+q*.26,z+(j+q*.5)*.31-.5,180*(j%2),(.28,.6,.6))
            m.solid((x,y+.4,z),(.9,.4,.6))
def platform_ring(m,x,y,z,R0,R1,n,gaps=(),tile=PLANK,rail=1,open=()):      # open: pieces left out, for a ladder
    for k in range(n):
        if k in open: continue
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2; c=A(x,y,z); p=[c+A(math.cos(q)*g,0,math.sin(q)*g) for q,g in((a0,R0),(a0,R1),(a1,R1),(a1,R0))]
        for up in(1,-1):
            Q=[v+A(0,0 if up>0 else -.18,0) for v in p]; T=[(.35,0),(0,1),(1,1),(.65,0)]
            if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),A(0,up,0))<0: Q.reverse(); T.reverse()
            m.face(Q,T,tile)
        m.sheet(p[1]+A(0,-.18,0),p[2]-p[1],A(0,.18,0),DARK,2,A(math.cos(am),0,math.sin(am))); co=math.cos(math.pi/n)
        if R0>.7: m.sheet(p[0]+A(0,-.18,0),p[3]-p[0],A(0,.18,0),DARK,2,A(-math.cos(am),0,-math.sin(am)))
        m.solid(c+A(math.cos(am)*(R0+R1)/2*co,-.09,math.sin(am)*(R0+R1)/2*co),((R1-R0)/2*co,.09,R1*math.sin(math.pi/n)),(0,-math.degrees(am),0))
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2; c=A(x,y,z); p=[c+A(math.cos(q)*g,0,math.sin(q)*g) for q,g in((a0,R0),(a0,R1),(a1,R1),(a1,R0))]
        if rail and not any(abs((math.degrees(am)-g+180)%360-180)<17 for g in gaps): m.rail(p[1]+A(-math.cos(a0)*.15,0,-math.sin(a0)*.15),p[2]+A(-math.cos(a1)*.15,0,-math.sin(a1)*.15),1.1,2.2)
def bridge(m,a,b,sag=1.3,w=1.):
    a,b=A(*a),A(*b); d=b-a; L=np.linalg.norm(d); f=A(d[0],0,d[2]); f/=np.linalg.norm(f); sd=np.cross(A(0,1,0),f); n=round(L/.62); yaw=math.degrees(math.atan2(f[0],f[2])); at=lambda t:a+d*t+A(0,-sag*4*t*(1-t),0)
    for k in range(n): t=(k+.5)/n; e=at(min(1,t+.02))-at(max(0,t-.02)); m.box(at(t)-A(0,.04,0),(w*.95,.035,.25),PLANK if k%4 else DARK,(-math.degrees(math.asin(e[1]/np.linalg.norm(e))),yaw,(k*37%7-3)*.8),0,2.)
    q=max(5,round(L/3.5))
    for k in range(q):
        p0,p1=at(k/q),at((k+1)/q); e=p1-p0; l=np.linalg.norm(e); pit=-math.degrees(math.asin(e[1]/l)); m.solid((p0+p1)/2-A(0,.05,0),(w,.05,l/2+.05),(pit,yaw,0))
        if k==0: [(m.log(a+sd*s_*w-A(0,.1,0),a+sd*s_*w+A(0,1.25,0),.075,DARK,6,0),m.log(b+sd*s_*w-A(0,.1,0),b+sd*s_*w+A(0,1.25,0),.075,DARK,6,0)) for s_ in(1,-1)]      # a post at each end holds the ropes
        for s_ in(1,-1): o=sd*s_*w; m.log(p0+o+A(0,1.1,0),p1+o+A(0,1.1,0),.05,ROPE,5,0,1.); m.log(p0+o,p0+o+A(0,1.1,0),.03,ROPE,4,0,1.); m.log(p0+o,p1+o,.045,ROPE,4,0,1.); m.solid((p0+p1)/2+o+A(0,.55,0),(.04,.55,l/2),(pit,yaw,0))
def broken(m,r,x0,z0,x1,z1,h,low,th=.9,windows=0):              # a wall whose top is broken off
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); n=max(2,round(L/2.2)); yaw=math.degrees(math.atan2(x1-x0,z1-z0))
    for k in range(n):
        t=(k+.5)/n; g=h+(low-h)*t+U(r,-1,1)*h*.12; p=a+(b-a)*t
        if windows and k%3==1 and g>5: m.box(p+A(0,.85,0),(th,1.15,L/n/2),STONE,(0,yaw,0),1,2.6,1); m.box(p+A(0,(4.2+g)/2,0),(th,(g-4.2)/2,L/n/2),STONE,(0,yaw,0),1,2.6,1)
        else: m.box(p+A(0,g/2-.3,0),(th,g/2+.3,L/n/2),STONE,(0,yaw,0),1,2.6,1)
def roundwall(m,r,x,z,R,h,n=12,gone=(),jag=.8,top=1):
    for k in range(n):
        a=2*math.pi*k/n; g=(h if k not in gone else h*U(r,.3,.6))+U(r,-jag,jag); m.box((x+math.cos(a)*R,g/2-.3,z+math.sin(a)*R),(.75,g/2+.3,R*math.tan(math.pi/n)+.1),STONE,(0,-math.degrees(a),0),1,2.6,1)
        if top and k%2==0 and k not in gone: m.box((x+math.cos(a)*(R+.1),g+.5,z+math.sin(a)*(R+.1)),(.8,.6,.8),STONE,(0,-math.degrees(a),0),1,2.6,1)
def arch(m,x,y,z,R,rise,d,n=7,th=1.35,skip=(),turn=0,tile=STONE):
    for j in range(n):
        if j in skip: continue
        b=math.pi*(1-(j+.5)/n); c=euler(0,turn)@A(math.cos(b)*R,0,0); m.box((x+c[0],y+math.sin(b)*rise,z+c[2]),(th*.75,(math.pi*(R+rise)/2)/n*.62,d),tile,tuple([0,turn,math.degrees(b)]),1,3.)
def tent(m,x,z,turn,L=2.6,w=2.1,h=2.5,tile=CANVAS,inside=1):
    h=h*1.3+.35; w=w*1.18; m.at(x,0,z,turn); m.room(.6,.1,0,1,'tent')
    for a in(1,-1): m.slab((-L,0,a*w),(2*L,0,0),(0,h,-a*w),.05,tile,CANVAS,2.); m.log((a*L,0,0),(a*L,h+.35,0),.07,LOG,6,0); m.log((a*L,h,0),(a*(L+1.6),0,0),.02,ROPE,4,0)
    m.face([(-L,0,-w),(-L,h,0),(-L,0,w)],[(0,0),(.5,1),(1,0)],tile); m.face([(-L,0,w),(-L,h,0),(-L,0,-w)],[(0,0),(.5,1),(1,0)],tile); m.log((-L,h,0),(L,h,0),.06,DARK,6,0); m.solid((-L,h*.225,0),(.04,h*.225,w*.55))
    if inside: m.box((0,.1,-.8),(1,.1,.45),FLAG,hit=0,m=1.2); m.box((-.2,.1,.8),(1,.1,.45),CANVAS,hit=0); m.lantern(.6,h-.6,0)
    m.at()
def bell(m,x,z,R,h,stripes=1):                                   # a round tent
    n=10
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n
        if k==2: continue
        t=FLAG if stripes and k%3==0 else CANVAS; f=lambda a,q,y:A(x+math.cos(a)*q,y,z+math.sin(a)*q); Q=[f(a0,R,0),f(a0,R*.92,1.5),f(a1,R*.92,1.5),f(a1,R,0)]; V=[f(a0,R*.98,1.5),A(x,h,z),f(a1,R*.98,1.5)]; T=[(0,0),(0,1),(1,1),(1,0)]; W=[(0,0),(.5,1),(1,0)]
        for q,u in((Q,T),(V,W)): m.face(q,u,t); m.face(back(q),back(u),CANVAS)
        am=(a0+a1)/2; m.solid((x+math.cos(am)*R*.95,.9,z+math.sin(am)*R*.95),(.06,.9,R*.33),(0,-math.degrees(am),0))
    m.room(x+R*.4,.05,z+R*.3,1,'round tent'); m.log((x,0,z),(x,h+.6,z),.08,LOG,6); m.box((x,.05,z),(R*.6,.04,R*.6),FLAG,(0,20,0),0,1.6); m.lantern(x+.4,h-1.2,z)
def wagon(m,x,z,turn,cover=1,L=2.3,load=0):
    m.at(x,0,z,turn); m.box((0,1.05,0),(L,.08,1.05),PLANK,m=2)
    for a in(1,-1): m.box((0,1.4,a*1.05),(L,.3,.05),PLANK)
    for wx in(-L*.65,L*.65):
        m.log((wx,.62,-1.25),(wx,.62,1.25),.06,DARK,5,0); m.box((wx,.83,0),(.1,.17,.85),DARK,hit=0)
        for a in(1,-1):
            for k in range(10): p,q=2*math.pi*k/10,2*math.pi*(k+1)/10; m.log((wx+math.cos(p)*.6,.62+math.sin(p)*.6,a*1.25),(wx+math.cos(q)*.6,.62+math.sin(q)*.6,a*1.25),.06,DARK,4,0)
            for k in range(5): p=math.pi*k/5; m.log((wx-math.cos(p)*.58,.62-math.sin(p)*.58,a*1.25),(wx+math.cos(p)*.58,.62+math.sin(p)*.58,a*1.25),.035,LOG,4,0)
    if cover:
        for k in range(6): p,q=math.pi*k/6,math.pi*(k+1)/6; m.slab((-L+.1,1.6+math.sin(p)*1.35,math.cos(p)*1.1),(2*L-.2,0,0),(0,(math.sin(q)-math.sin(p))*1.35,(math.cos(q)-math.cos(p))*1.1),.04,CANVAS if cover==1 else FLAG,CANVAS)
    if load:
        for k in range(5): m.log((-L*.9,1.3+.38*(k//3),(k%3-1)*.6+.3*(k//3)),(L*1.1,1.3+.38*(k//3),(k%3-1)*.6+.3*(k//3)),.2,LOG,7,0)
        m.solid((L*.1,1.5,0),(L,.38,.8))
    for a in(1,-1): m.log((L,1,a*.4),(L+2.3,.4,a*.4),.06,LOG,5,0)
    m.at()
def campfire(m,x,z,pot=1,big=1.):
    m.kit('fire',x,0,z,(x*53+z*29)%360,big); m.solid((x,.3,z),(.8,.3,.8))
    if pot:
        for a in(1,-1): m.log((x+a*1.5,0,z),(x+a*1.5,1.9,z),.06,LOG,5,0)
        m.log((x-1.6,1.8,z),(x+1.6,1.8,z),.05,DARK,5,0); m.kit('pot',x,1.1,z)
def stakes(m,r,R,t0,t1,step=13,h=2.6):
    for t in range(t0,t1,step): a=math.radians(t); x,z=math.cos(a)*R,math.sin(a)*R; g=h*U(r,.8,1.2); m.log((x*.97,-.3,z*.97),(x*1.09,g,z*1.09),.17,LOG,6,1,3.,.03)
def well(m,x,z,roof=SHINGLE,n=10):
    m.at(x,0,z,(x*37+z*11)%360)
    for k in range(n): a=2*math.pi*k/n; m.box((math.cos(a)*1.25,.45,math.sin(a)*1.25),(.2,.5,1.25*math.tan(math.pi/n)+.03),STONE,(0,-math.degrees(a),0),1,1.4,1)
    m.box((0,.35,0),(1.1,.03,1.1),WINDOW,hit=0,m=0)
    for a in(1,-1): m.log((a*1.3,0,0),(a*1.3,3.12,0),.1,LOG,6); m.slab((-1.8,2.35,a*1.2),(3.6,0,0),(0,.85,-a*1.2),.1,roof,DARK,1.8)
    m.log((-1.4,2.2,0),(1.4,2.2,0),.1,DARK,6,0); m.log((0,2.2,0),(0,1.1,0),.025,ROPE,4,0); m.log((0,1.1,0),(0,.8,0),.17,PLANK,8,0); m.at()
class a_on:                                                      # everything drawn inside "with a_on(m,x,y,z,turn)" stands there, seen from where we are now
    def __init__(s,m,x=0,y=0,z=0,turn=0,tilt=0): s.m=m; s.p=(x,y,z); s.q=(tilt,turn,0)
    def __enter__(s): m=s.m; s.old=m.o,m.r; m.o=m.r@A(*s.p)+m.o; m.r=m.r@euler(*s.q); return m
    def __exit__(s,*_): s.m.o,s.m.r=s.old
def a_shutters(m,w,h,out=.2):                                    # both sides of a window that is w wide and h high; its middle is here, +z is outside
    k=m.k
    for g in(1,-1): m.box((g*(w/2+.09+w*.25),0,out),(w*.25,h/2,.025),PLANK,hit=0,m=1.6,up=1,skip='z-'); [m.box((g*(w/2+.09+w*.25),y*h,out+.035),(w*.22,.05,.015),DARK,hit=0,skip='z-') for y in(-.3,.3)]
    m.few|=set(range(k+1,m.k+1))                                # only drawn when you are near
def a_leaf(m,x,y,z,turn,w,h):                                    # the leaf of a door: from its hinge along +x
    k=m.k
    with a_on(m,x,y,z,turn):
        m.box((w/2,h/2,0),(w/2,h/2,.03),PLANK,hit=0,m=1.8,up=1)
        for q in(.16,.84): m.box((w*.44,h*q,0),(w*.46,.045,.048),METAL,hit=0,m=1.6)
        m.box((w*.5,h*.5,0),(math.hypot(w*.4,h*.28),.05,.042),DARK,(0,0,math.degrees(math.atan2(h*.56,w*.8))),0); m.box((w*.9,h*.46,0),(.025,.11,.085),METAL,hit=0,m=1.)
    m.few|=set(range(k+1,m.k+1))
def a_door(m,w=1.5,h=2.35,open_=-14): a_leaf(m,w/2+.04,0,.06,open_,w,h)      # an open door: its hinge is at +x, it lies against the wall beside the opening
def a_window(m,w,h,th=.16,tile=DARK,shut=1):                     # frame, glass, sill and shutters for a wall that has no hole here
    m.box((0,0,0),(w/2,h/2,th*.7),WINDOW,hit=0,m=0,up=1)
    for g in(1,-1): m.box((g*(w/2+.04),0,0),(.06,h/2+.1,th),tile,hit=0); m.box((0,g*(h/2+.05),0),(w/2+.12,.06,th+(.08 if g<0 else .02)),tile,hit=0)
    if shut: a_shutters(m,w,h,th-.02)
def a_porch(m,z,y=2.5,w=1.2,out=1.45,rise=.6,tile=SHINGLE,base=0.):      # a small roof on two posts over a door; the wall is at z
    for g in(1,-1): m.slab((g*w,y,z),(0,0,out),(-g*w,rise,0),.09,tile,DARK,1.8); m.log((g*(w-.18),base,z+out-.2),(g*(w-.18),y+.08,z+out-.2),.085,LOG,6); m.log((g*(w-.18),y+.06,z),(g*(w-.18),y+.06,z+out-.05),.06,DARK,4,0)
    m.log((-w+.1,y+.04,z+out-.2),(w-.1,y+.04,z+out-.2),.07,DARK,4,0); m.face([(-w+.1,y,z+out-.2),(w-.1,y,z+out-.2),(0,y+rise-.05,z+out-.2)],[(0,0),(1,0),(.5,.5)],PLANK); m.face([(w-.1,y,z+out-.2),(-w+.1,y,z+out-.2),(0,y+rise-.05,z+out-.2)],[(0,0),(1,0),(.5,.5)],PLANK)
def a_logs(m,L,n=6,rows=3,q=.13):                                # firewood: along x, the row along z, from 0 on
    for k in range(rows):
        for j in range(n-k): z=q+(j+k*.5)*2*q; m.log((-L/2+(j*7+k*3)%3*.03,q+k*q*1.73,z),(L/2+(j*5+k)%3*.03,q+k*q*1.73,z),q,LOG,5,0)
    m.solid((0,q*(1+(rows-1)*.8),n*q),(L/2,q*(1+(rows-1)*.8),n*q*.9))
def a_dirt(m,r,x,z,rx,rz,turn=0,n=9,y=.115,tile=DIRT):          # trodden ground: an uneven patch whose edge runs down into the grass; every patch lies differently
    a0=U(r,0,6.28); R=euler(0,turn); P=[]
    for k in range(n): a=-2*math.pi*k/n+a0; q=1+.13*(-1 if k%2 else 1)*U(r,.1,.75); P.append(R@A(math.cos(a)*rx*q,0,math.sin(a)*rz*q)+A(x,y,z))
    t=U(r,0,6.28); m.k+=1; facet(m,P,tile,(math.cos(t),0,math.sin(t)),3.4)
    for k in range(n):
        p,q=P[k],P[(k+1)%n]; o=lambda v:v+(v-A(x,y,z))/max(np.linalg.norm(v-A(x,y,z)),.1)*U(r,.3,.6)-A(0,y+.05,0)
        if k==0: first=last=o(p)
        nx=first if k==n-1 else o(q); m.face([p,last,nx,q],[(0,.25),(0,0),(.7,0),(.7,.25)],tile); last=nx
    m.k+=1
def a_garden(m,r,x,z,turn,hx,hz,rows=2):                         # a bed with planks around it and something green in it
    with a_on(m,x,0,z,turn):
        m.box((0,.1,0),(hx,.1,hz),DIRT,hit=0,m=3.)
        for g in(1,-1): m.box((0,.14,g*hz),(hx+.05,.16,.04),DARK,hit=0); m.box((g*hx,.14,0),(.04,.16,hz),DARK,hit=0)
        for k in range(rows):
            for j in range(int(hx*2/.62)): m.kit('twig%d'%((j+k)%3),-hx+.4+j*.62,.27,(k-(rows-1)/2)*(2*hz/rows),j*77%360,U(r,.13,.21))
def a_line(m,x,z,turn,L=4.,seed=0):                              # washing on a line
    with a_on(m,x,0,z,turn):
        for g in(1,-1): m.log((g*L/2,-.2,0),(g*L/2,2.1,0),.07,LOG,5); m.log((g*L/2,1.95,-.4),(g*L/2,1.95,.4),.045,DARK,4,0)
        for g in(.35,-.35): m.log((-L/2,1.95,g),(L/2,1.95,g),.02,ROPE,3,0)
        u=-L/2+.35
        for k in range(4):
            w,h=[(.7,1.1),(.45,.75),(.85,1.3),(.5,.6)][(k+seed)%4]; g=.35 if k%2 else -.35; y=1.95-h
            if u+w>L/2-.2: break
            for sg in(1,-1): m.sheet((u,y,g),(w,0,.05),(0,h,0),FLAG if (k+seed)%3==1 else CANVAS,1.4,A(0,0,sg))
            u+=w+.22
def a_gate(m,a,b,h=2.9):                                         # two posts and a beam where the way goes through a fence
    a,b=A(*a),A(*b); d=(b-a)/np.linalg.norm(b-a)
    for p in(a,b): m.log(p-A(0,.3,0),p+A(0,h,0),.17,LOG,7); m.box(p+A(0,.1,0),(.27,.2,.27),STONE,hit=0,m=1.4)
    m.log(a-d*.5+A(0,h-.1,0),b+d*.5+A(0,h-.1,0),.13,DARK,6,0); [m.log(p+A(0,h-.9,0),p+g*d*.75+A(0,h-.15,0),.07,DARK,4,0) for p,g in((a,1),(b,-1))]; m.lantern(*((a+b)/2+A(0,h-1.,0)))
def a_fence(m,R,t0,span,gate=1):                                 # a fence along a circle; the way goes through its middle
    n=round(span/14); st=span/n; f=lambda t:(math.cos(math.radians(t))*R,0,math.sin(math.radians(t))*R)
    for k in range(n):
        if gate and k==n//2: a_gate(m,f(t0+k*st),f(t0+(k+1)*st))
        else: m.rail(f(t0+k*st),f(t0+(k+1)*st),1.1,2.2)
def a_ringrail(m,x,y,z,R,n,gaps):                                # the rail around a round deck, open only where somebody comes: direction, half how wide (degrees)
    f=lambda t:(lambda k:A(x,y,z)+A(math.cos(math.radians(t)),0,math.sin(math.radians(t)))*(R-.14)*math.cos(math.pi/n)/math.cos(math.radians(t-(k+.5)*360/n)))(math.floor(t*n/360+1e-9) if t%(360/n)>1e-6 else round(t*n/360))
    cut=sorted({round(360*k/n,4) for k in range(n)}|{round((g+s*h)%360,4) for g,h in gaps for s in(1,-1)}); cut.append(cut[0]+360)
    for a,b in zip(cut,cut[1:]):
        c=(a+b)/2
        if b-a>1. and not any(abs((c-g+180)%360-180)<h for g,h in gaps): m.rail(f(a),f(b),1.1,2.2)
def cottage(m,x,z,turn,w=3.6,d=2.8,h=2.7,roof=THATCH,rise=2.6,wood=1,chimney=1,porch=0,two=0,stoop=1):
    m.at(x,.15,z,turn); h=max(h,2.75); H=h*(1.95 if two else 1); m.box((0,-.2,0),(w+.25,.3,d+.25),STONE,m=2.); m.box((0,.05,0),(w,.06,d),PLANK)
    door=(w-.75,w+.75,.1,2.5); q=(.8,1.7,1,1.9); up=((1.,2.,h+.8,h+1.7),(2*w-2,2*w-1,h+.8,h+1.7)) if two else ()
    if wood: W=lambda *a,holes=():m.wall(*a,H,holes,.15,y=.1)
    else:                                                       # planks and beams on stone
        def W(x0,z0,x1,z1,holes=()):
            yaw=math.degrees(math.atan2(x1-x0,z1-z0)); L=math.hypot(x1-x0,z1-z0); p=0; f=lambda t:A(x0+(x1-x0)*t/L,0,z0+(z1-z0)*t/L)
            low=[c for c in holes if c[2]<h]
            for c in sorted(low)+[(L,L,0,0)]:
                if c[0]-p>.02: m.box(f((p+c[0])/2)+A(0,.1+H/2,0),(.1,H/2,(c[0]-p)/2),PLANK,(0,yaw,0),1,1.8,1)
                if c[1]>c[0]:
                    for lo,hi in((.1,c[2]),(c[3],H+.1)):
                        if hi-lo>.05: m.box(f((c[0]+c[1])/2)+A(0,(lo+hi)/2,0),(.1,(hi-lo)/2,(c[1]-c[0])/2),PLANK,(0,yaw,0),1,1.8,1)
                    if c[2]>.3: m.box(f((c[0]+c[1])/2)+A(0,(c[2]+c[3])/2,0),(.03,(c[3]-c[2])/2,(c[1]-c[0])/2),WINDOW,(0,yaw,0),1,0,1)
                p=c[1]
            for t in np.linspace(0,L,max(2,round(L/1.8)+1)):
                y0=max([c[3] for c in holes if c[0]-.1<t<c[1]+.1],default=.1); m.box(f(t)+A(0,(y0+H+.1)/2,0),(.14,(H+.1-y0)/2,.1),DARK,(0,yaw,0),0,2.,1)
            for c in holes:
                if c[2]>=h: m.box(f((c[0]+c[1])/2)+A(0,(c[2]+c[3])/2,0),(.16,(c[3]-c[2])/2,(c[1]-c[0])/2),WINDOW,(0,yaw,0),0,0,1)
            for y in(.2,H): m.box(f(L/2)+A(0,y,0),(.15,.1,L/2),DARK,(0,yaw,0),0)
    W(-w,d,w,d,holes=(door,)+((q,) if w>2.6 else ())+up); W(-w,-d,w,-d,holes=((w+.1,w+1.1,1,1.9),)+up); W(-w,-d,-w,d,holes=((d-.6,d+.6,1,1.9),)); W(w,-d,w,d)
    if two: m.box((.75,h+.15,0),(w-.8,.07,d),PLANK,m=2.); m.box((-w+.75,h+.15,-d+.45),(.7,.07,.4),PLANK,m=2.); stairs(m,(-w+.75,.1,d-.7),(-w+.75,h+.2,-d+.85),.55); m.bed(w-1.6,-d+.9,h+.22,0); m.crate(w-.8,h+.22,d-.8,.35,20); m.rail((-w+1.45,h+.22,-d+1.),(-w+1.45,h+.22,d-.2))
    for a in(1,-1): m.slab((-w-.6,H-.15,a*(d+.6)),(2*w+1.2,0,0),(0,rise,-a*(d+.6)),.2,roof,DARK,1.8)
    for a in(1,-1): e=rise-.25; m.point(a*w,H+.1,0,(d+.6)*e/rise,e)      # up to the middle of the roof
    m.log((-w-.68,H+rise-.02,0),(w+.68,H+rise-.02,0),.12,DARK,6,0,6.); g=math.degrees(math.atan2(rise,d+.6)); L=math.hypot(rise,d+.6)      # the ridge, and boards along the slanted edges of the roof
    for a in(1,-1):
        for b in(1,-1): m.box((a*(w+.63),H-.17+rise/2,b*(d+.6)/2),(.035,.14,L/2),DARK,(b*g,0,0),0,3.)
    if chimney:                                                 # a fireplace against the wall and its chimney through the roof
        for a in(1,-1): m.box((w-.42,.7,-.6+a*.6),(.3,.6,.15),STONE,m=1.5,up=1)
        m.box((w-.42,1.48,-.6),(.36,.2,.8),STONE,m=1.5); T=H+rise*1.2+.3; m.box((w-.42,(1.6+T)/2,-.6),(.3,(T-1.6)/2,.42),STONE,m=1.5,up=1); m.box((w-.42,T+.02,-.6),(.42,.1,.54),STONE,hit=0,m=1.5); m.box((w-.42,T+.2,-.6),(.2,.1,.3),DARK,hit=0)
        m.box((w-.55,.13,-.6),(.5,.03,.75),STONE,hit=0,m=1.5); m.kit('hearth',w-.4,.15,-.6,90,.82)
    out=.2 if wood else .13                                     # planks are thinner than logs
    with a_on(m,-w,1.45,0,-90): a_shutters(m,1.2,.9,out)
    with a_on(m,.6,1.45,-d,180): a_shutters(m,1.,.9,out)
    if w>2.6:
        with a_on(m,-w+1.25,1.45,d): a_shutters(m,.9,.9,out); m.kit('box',0,-.62,out+(.1 if wood else .06),0,.8)
    if two:
        for x_ in(-w+1.5,w-1.5):
            with a_on(m,x_,h+1.25,d): a_shutters(m,1.,.9,out)
    if rise>=2.1:
        with a_on(m,-w-.07,H+.85,0,-90): a_window(m,.5,.5,.06,shut=0)
    with a_on(m,0,.1,d+.16): a_door(m)
    m.box((0,-.1,d+(2.4 if porch else .55)),(.85,.1,.36),STONE,m=1.3); m.bench(-w+1.25,d+.55,.7,.17,.05 if porch else -.15)
    if not porch and stoop: a_porch(m,d-.05,2.52,1.2,1.5,.62,roof,-.15)
    with a_on(m,w+.72,-.15,.3): a_logs(m,.9,6 if d>2.5 else 5,2 if two else 3)
    m.barrel(w+.75,-.15,-.35,.36,.95)
    if not two and w>3: m.shelf(w-1.3,-d+.4,0,.85,1.9,.1,0)
    m.kit('bread',-.35,.92,-.4,20)
    if porch:
        for a in(1,-1): m.rail((a*(w-.2),.05,d+1.8),(a*1.05,.05,d+1.8),.95,2.)
        m.slab((-w,h-.2,d+.1),(2*w,0,0),(0,-.22,1.9),.1,roof,DARK,1.8); m.box((0,-.05,d+1.1),(w,.1,1.),PLANK,m=2.)
        for a in(1,-1): m.log((a*(w-.2),0,d+1.8),(a*(w-.2),h-.42,d+1.8),.09,LOG,6)
    if not two: m.bed(-w+1.3,-d+.8,.1,0)
    m.table(.2,-.3,.9,.55,y=.1); m.bench(.2,.7,.8,.16,.1); m.lantern(.5,1.12,-.3); m.lantern(-.95,2.1,d+.25)
    if w>3: m.barrel(w-.6,.1,d-.7)
    m.room(-.2,.12,d-1,1,'cottage')
    if two: m.room(-1,h+.22,0,1,'upper floor')
    m.at()
def bone(m,pts,rs,seg=8):
    for (a,b),(q,w) in zip(zip(pts,pts[1:]),zip(rs,rs[1:])): m.log(a,b,q,CANVAS,seg,1,5.,w)
def skull(m,S,k=1.,rot=(0,0,0),jaw=1):
    R=euler(*rot); f=lambda x,y,z:S+R@A(x*k,y*k,z*k); g=lambda c,h,tile=CANVAS,t=(0,0,0),hit=1,mm=4.:m.box(f(*c),tuple(v*k for v in h),tile,rot if t==(0,0,0) else (rot[0]+t[0],rot[1]+t[1],rot[2]+t[2]),hit,mm)
    g((0,1.4,-.3),(3.2,2.3,3)); g((0,3.3,-.6),(2.5,.9,2.4)); g((0,-.9,2.5),(2.1,1.,1.2))
    for a in(1,-1): g((a*2.9,.8,1.6),(.5,1.2,1)); g((a*1.35,1.5,2.72),(.85,.75,.06),DARK,hit=0,mm=3.); g((a*1.35,1.5,2.75),(.28,.28,.05),DIRT,hit=0,mm=2.)
    g((0,.25,2.75),(.4,.6,.05),DARK,hit=0)
    if jaw: g((0,-3.1,1.6),(2.2,.5,1.9))
    for q in range(9): x=(q-4)*.45; g((x,-2,3.6),(.18,.42,.14),PAPER,hit=0,mm=2.); (g((x,-2.5,3.35),(.17,.32,.14),PAPER,hit=0,mm=2.) if jaw else None)
def ball(m,C,rx,ry,rz,rot=(0,0,0)):                              # what you bump into on something round
    for a,b,c in((.86,.36,.36),(.36,.86,.36),(.36,.36,.86),(.58,.58,.58)): m.solid(C,(rx*a,ry*b,rz*c),rot)
def hand(m,P,turn,k=1.,up=0):                                     # fingers that stick out of the ground, or lie on it
    R=euler(0,turn); f=lambda x,y,z:P+R@A(x*k,y*k,z*k)
    for q in range(4):
        x=(q-1.5)*.95
        if up: bone(m,[f(x*.6,-.4,0),f(x*.9,1.9,.1),f(x*1.1,3.4+(q in(1,2))*.6,.7),f(x*1.2,4.1+(q in(1,2))*.7,1.8)],[.36*k,.32*k,.26*k,.14*k],6)
        else: bone(m,[f(x*.6,.5,0),f(x*.95,1.2,2.2),f(x*1.3,.2,4)],[.26*k,.22*k,.13*k],6)
    bone(m,[f(-1.9,.1 if up else .5,-.2),f(-3.1,1.6 if up else .9,.9),f(-3.4,2.6 if up else .2,2.1)],[.36*k,.3*k,.16*k],6)

def frame(m,P,a,b,top=4.2,ox=0,oz=0,steps=5,rl=.36,stone=0,stop=None):      # four legs with braces: half as wide as a below, b above
    f=lambda y:a+(b-a)*(y+.6)/(P+.6+top)
    for i,(sx,sz) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        e=P+top if stop is None or i not in stop else P*stop[i]; m.log((ox+sx*a,-.6,oz+sz*a),(ox+sx*f(e),e,oz+sz*f(e)),rl,LOG,8,1,4.); m.box((ox+sx*a,.25,oz+sz*a),(rl*2.1,.45,rl*2.1),STONE,m=1.6,up=1)
    ys=[1.2+(P-3.6)*k/(steps-1) for k in range(steps)]
    for k,y in enumerate(ys):
        q=f(y)
        for n,((sx,sz),(tx,tz)) in enumerate((((1,1),(-1,1)),((-1,1),(-1,-1)),((-1,-1),(1,-1)),((1,-1),(1,1)))):
            if stop and y>P*min(stop.values())-1 and (n in stop or (n+1)%4 in stop): continue
            m.log((ox+sx*q,y,oz+sz*q),(ox+tx*q,y,oz+tz*q),rl*.47,DARK,6,k==0,6.5,ends=0)
            if k<steps-1 and not(stop and ys[k+1]>P*min(stop.values()) and (n in stop or (n+1)%4 in stop)): g=f(ys[k+1]); m.log((ox+sx*q,y,oz+sz*q),(ox+tx*g,ys[k+1],oz+tz*g),rl*.34,LOG,5,0,7.,ends=0); (m.log((ox+tx*q,y,oz+tz*q),(ox+sx*g,ys[k+1],oz+sz*g),rl*.34,LOG,5,0,7.,ends=0) if (k+n)%3 or steps<5 else None)
    if stone: 
        for sx,sz,yaw in((0,1,90),(0,-1,90),(1,0,0),(-1,0,0)): m.box((ox+sx*a,stone/2-.3,oz+sz*a),(.55,stone/2+.3,a+.55),STONE,(0,yaw,0),1,2.6,1)
    m.solid((ox,P*.48,oz),(.5,P*.45,.5)); m.log((ox,0,oz),(ox,P-.2,oz),rl*.8,DARK,7,0,4.)
def deck(m,P,w,d=None,ox=0,oz=0,gap=1):
    d=d or w; m.box((ox,P-.12,oz),(w,.12,d),PLANK,m=2.2)
    for i in range(5): m.log((ox-w,P-.35,oz+(i-2)*d*.44),(ox+w,P-.35,oz+(i-2)*d*.44),.15,DARK,6,0)
    if gap==2: return                                           # the rails are made by whoever asked
    for a,b in(((-w,-d),(w,-d)),((w,-d),(w,d)),((w,d),(1.2,d)),((-1.2,d),(-w,d)),((-w,d),(-w,-d))) if gap else (((-w,-d),(w,-d)),((w,-d),(w,d)),((w,d),(-w,d)),((-w,d),(-w,-d))): m.rail((ox+a[0],P,oz+a[1]),(ox+b[0],P,oz+b[1]))

# --- cut stone, roof timbers, railings and fire baskets for the towers, posts, beacons, gates and aqueducts
def b_to(m,x,y,z,turn=0): old=(m.o,m.r); m.o=m.r@A(x,y,z)+m.o; m.r=m.r@euler(0,turn); return old      # go to a place and look another way; put m.o,m.r back afterwards
def b_flat(m,P,tile,out,rep=3.,e=None):                           # a flat piece that looks to `out`: one picture if it is small enough; e: which way the picture runs
    P=[A(*p) for p in P]; out=A(*out); g=np.cross(P[1]-P[0],P[2]-P[0]); P=P if np.dot(g,out)>0 else P[::-1]; e=np.cross(A(0,1,0),out) if e is None else A(*e); e=A(1.,0,0) if np.linalg.norm(e)<.3*np.linalg.norm(out) else e; e/=np.linalg.norm(e); f=np.cross(out,e); f/=np.linalg.norm(f)
    us=[np.dot(p,e) for p in P]; vs=[np.dot(p,f) for p in P]; u0,v0=min(us),min(vs); w=max(max(us)-u0,max(vs)-v0)
    if w>rep*1.3: facet(m,P,tile,e,rep); return
    q=max(w,rep); o=(math.sin(u0*12.9+v0*78.2+out[0])*43758.5%1)*(1-(max(us)-u0)/q); o2=(math.sin(u0*39.3+v0*11.1+out[2])*43758.5%1)*(1-(max(vs)-v0)/q); m.face(P,[((a-u0)/q+o,(b-v0)/q+o2) for a,b in zip(us,vs)],tile)
def b_stone(m,Q,z0,z1,tile=STONE,rep=3.,skip=()):                # a cut stone: Q = its outline (x,y) seen from the front, from z0 to z1; skip: edges nobody sees
    m.k+=1; c=np.mean([A(*q,0) for q in Q],0); e=(A(*Q[1],0)+A(*Q[2],0)-A(*Q[0],0)-A(*Q[3],0))/2; b_flat(m,[(*q,z1) for q in Q],tile,(0,0,1),rep,e/np.linalg.norm(e)); b_flat(m,[(*q,z0) for q in Q],tile,(0,0,-1),rep,e/np.linalg.norm(e))      # the picture follows the stone: its lines run from the inside of the arch to the outside
    for i in range(len(Q)):
        if i in skip: continue
        p,q=A(*Q[i],z0),A(*Q[(i+1)%len(Q)],z0); d=q-p; o=A(d[1],-d[0],0); o=o if np.dot(o,(p+q)/2-A(c[0],c[1],z0))>0 else -o; m.sheet(p,A(0,0,z1-z0),d,tile,rep,o)
    m.k+=1
def b_ring(m,a,b,th,d,n,keep=None,key=1,tile=STONE,hit=1,rep=3.):      # an arch of wedge stones over (0,0): a = half the opening, b = its height, th thick, d to both sides; every other stone stands out a bit; the one in the middle is the largest
    keep=range(n) if keep is None else keep
    for j in keep:
        o=.1 if j%2 else 0.; mid=key and n%2 and j==n//2; o_=o+(.28 if mid else 0); i_=o+(.1 if mid else 0); t0,t1=math.pi*(1-j/n),math.pi*(1-(j+1)/n); f=lambda t,q:(math.cos(t)*(a+q),math.sin(t)*(b+q)); big=j%2 or mid
        if mid: t0+=.012; t1-=.012
        Q=[f(t0,-i_),f(t0,th+o_),f(t1,th+o_),f(t1,-i_)]; sk=[] if big else [x for x,g in((0,j-1),(2,j+1)) if g in keep]; D=d+o+(.09 if mid else 0); b_stone(m,Q,-D,D,tile,rep,sk)
        if hit: p0,p1=(A(*Q[0],0)+A(*Q[3],0))/2,(A(*Q[1],0)+A(*Q[2],0))/2; x=p1-p0; w=np.linalg.norm(A(*Q[0],0)+A(*Q[1],0)-A(*Q[2],0)-A(*Q[3],0))/4; m.solid((p0+p1)/2,(np.linalg.norm(x)/2,w*1.02,D),(0,0,math.degrees(math.atan2(x[1],x[0]))))
def b_span(m,a,b,th,top,d,n,keep=None,rep=3.):                    # that arch with the wall over it, up to `top`
    keep=list(range(n) if keep is None else keep); b_ring(m,a,b,th,d+.1,n,keep,1,STONE,1,rep); m.k+=1; X=lambda j:A(max(-a,min(a,math.cos(math.pi*(1-j/n))*(a+th))),math.sin(math.pi*(1-j/n))*(b+th),0)
    for j in keep:
        p,q=X(j),X(j+1)
        if q[0]-p[0]<.05: continue
        for P in(p,q):
            if abs(abs(P[0])-a)<1e-6: P[1]=(b+th)*math.sqrt(1-(a/(a+th))**2)
        for g in(1,-1): b_flat(m,[(p[0],p[1],g*d),(q[0],q[1],g*d),(q[0],top,g*d),(p[0],top,g*d)],STONE,(0,0,g),rep)
        for P,g,o in((p,j-1,-1),(q,j+1,1)):
            if g not in keep and 0<=g<n: m.sheet((P[0],P[1],-d),(0,0,2*d),(0,top-P[1],0),STONE,rep,A(o,0,0))
        y=min(p[1],q[1]); m.solid(((p[0]+q[0])/2,(y+top)/2,0),((q[0]-p[0])/2,max(.05,(top-y)/2),d))
    m.k+=1
def b_pier(m,h,hx,hz,taper=0.,base=.55,cap=.35,course=1.75,rep=3.):      # a pier of cut stones, two in each layer, laid crosswise, with a foot of two steps and a head
    m.box((0,.1,0),(hx+base+.25,.75,hz+base+.25),STONE,m=rep); m.box((0,1.1,0),(hx+base*.45,.3,hz+base*.45),STONE,m=rep,skip='y-'); y0=1.4; n=max(2,round((h-y0-.75)/course)); st=(h-y0-.75)/n
    for k in range(n):
        q=1-taper*(k+.5)/n; X,Z=hx*q+(.06 if k%2 else 0),hz*q+(.06 if k%2 else 0); g=.035; y=y0+st*(k+.5)
        for s in(1,-1):
            u=.12*math.sin(k*2.4)*X
            if k%2: x0,x1=(u+g,X) if s>0 else (-X,u-g); m.box(((x0+x1)/2,y,0),((x1-x0)/2,st/2,Z),STONE,hit=0,m=rep,up=0,skip='y+y-')
            else: z0,z1=(u+g,Z) if s>0 else (-Z,u-g); m.box((0,y,(z0+z1)/2),(X,st/2,(z1-z0)/2),STONE,hit=0,m=rep,up=0,skip='y+y-')
    m.box((0,y0+st*n/2,0),(hx*(1-taper)-.12,st*n/2,hz*(1-taper)-.12),STONE,hit=0,m=rep*2,up=1); m.solid((0,y0+st*n/2,0),(hx*(1-taper/2),st*n/2,hz*(1-taper/2)))
    q=1-taper; m.box((0,h-.6,0),(hx*q+cap*.5,.16,hz*q+cap*.5),STONE,m=rep); m.box((0,h-.22,0),(hx*q+cap,.24,hz*q+cap),STONE,m=rep)
def b_rough(m,c,h,rot=(0,0,0),seed=1,rep=3.6,cut=.3,tile=STONE):      # a huge stone nobody has cut: its corners are gone, no side is flat
    c=A(*c); h=A(*h); ax=int(np.argmax(h)); j,k=[q for q in range(3) if q!=ax]; R=euler(*rot); N=lambda *q:1+.09*math.sin(sum((x+1)*w for x,w in zip(q,(12.9,78.2,37.7)))*seed); sg=1 if (ax,j,k) in((0,1,2),(1,2,0),(2,0,1)) else -1; L=[]
    for w,(t,s) in enumerate(((-1,1-cut*.75),(-.72,1),(.1,1.03),(.76,1),(1,1-cut*.85))):
        ring=[]
        for q,(x,y) in enumerate(((1,1-cut*1.3),(1-cut,1),(-(1-cut*1.2),1),(-1,1-cut),(-1,-(1-cut)),(-(1-cut),-1),(1-cut*1.4,-1),(1,-(1-cut)))): p=A(0,0,0); p[ax]=t*h[ax]*(1+.05*math.sin(q*2.1+w*seed)); p[j]=x*h[j]*s*N(w,q); p[k]=y*h[k]*s*N(q,w); ring.append(c+R@p)
        L.append(ring)
    m.k+=1
    for a,b in zip(L,L[1:]):
        for q in range(8):
            z=(q+1)%8; mid=(a[q]+a[z]+b[q]+b[z])/4; o=mid-(sum(a)+sum(b))/16
            for T in((a[q],a[z],b[z]),(a[q],b[z],b[q])): g=np.cross(T[1]-T[0],T[2]-T[0]); b_flat(m,T,tile,g if np.dot(g,o)>0 else -g,rep)
    for ring,o in((L[0],L[0][0]-L[1][0]),(L[-1],L[-1][0]-L[-2][0])):
        mid=sum(ring)/8
        for q in range(8): T=(mid,ring[q],ring[(q+1)%8]); g=np.cross(T[1]-T[0],T[2]-T[0]); b_flat(m,T,tile,g if np.dot(g,R[:,ax]*(1 if ring is L[-1] else -1))>0 else -g,rep)
    m.k+=1; m.solid(c,h*A(*[1. if q==ax else 1.05 for q in range(3)]),rot)
def b_turned(m,x,y,z,prof,n=12,tile=THATCH,under=None):           # turned like on a lathe: prof = how wide, how high, from the rim to the tip
    m.k+=1
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; o=A(math.cos((a0+a1)/2),0,math.sin((a0+a1)/2)); f=lambda a,q:A(x+math.cos(a)*q[0],y+q[1],z+math.sin(a)*q[0])
        for p,q in zip(prof,prof[1:]):
            Q=[f(a0,p),f(a0,q),f(a1,q),f(a1,p)] if q[0]>.02 else [f(a0,p),f(a0,q),f(a1,p)]; T=[(0,0),(0,1),(1,1),(1,0)] if q[0]>.02 else [(0,0),(.5,1),(1,0)]; m.face(Q,T,tile)
            if under is not None: m.face(back(Q),back(T),under)
    m.k+=1
def b_gab(m,x0,x1,y,hz,rise,over=.8,z=0,n=4,plates=(),ties=(),r=.07,boards=1):      # the timbers under a gable(): rafters, the beams they lie on (plates: how far from the middle), beams across with a post under the ridge (ties: where along x), boards along the slanted edges
    c=hz/math.hypot(hz,rise); u=lambda d:y+.07+rise*(1-d/hz)-.075/c
    for k in range(n):
        x=x0-over*.55+(x1-x0+1.1*over)*k/(n-1)
        for a in(1,-1): d=hz+over*.93; m.log((x,u(d)-r/c,z+a*d),(x,u(.03)-r/c,z+a*.03),r,DARK,4,0,7.,ends=0,turn=math.pi/4)
    for p in plates:
        for a in(1,-1): m.log((x0-over*.6,u(p)-1.7*r/c-.1,z+a*p),(x1+over*.6,u(p)-1.7*r/c-.1,z+a*p),.11,LOG,6,0,3.)
        for x in ties: q=u(p)-1.7*r/c-.1; m.log((x,q,z-p-.25),(x,q,z+p+.25),.1,DARK,6,0); m.log((x,q,z),(x,u(0)-r,z),.08,DARK,5,0)
    if boards:
        g=math.degrees(math.atan2(rise,hz)); L=math.hypot(hz+over,rise*(1+over/hz))
        for x in(x0-over-.04,x1+over+.04):
            for a in(1,-1): m.box((x,y+.06+rise/2-over*rise/hz/2,z+a*(hz+over)/2),(.035,.15,L/2),DARK,(a*g,0,0),0,2.2)
def b_hips(m,x,y,z,R,h,n=8,r=.07,skip=0.):                        # the timbers under a cone(): along its rim and under every edge up to the tip
    for k in range(n):
        a,b=2*math.pi*k/n,2*math.pi*(k+1)/n; f=lambda q,w:A(x+math.cos(q)*w,y,z+math.sin(q)*w); m.log(f(a,R-.03),f(b,R-.03),r,DARK,4,0,3.,ends=0); m.log(f(a,R*.97)+A(0,-.09+h*.03,0),A(x,y+h*(1-skip)-.12,z)+(f(a,R)-A(x,y,z))*skip,r,DARK,4,0,4.,ends=0)
def b_plates(m,b,y,knee=1.1,ox=0,oz=0,r=.12):                     # four beams on four posts, with short braces under them
    for sx,sz,tx,tz in((1,1,-1,1),(-1,1,-1,-1),(-1,-1,1,-1),(1,-1,1,1)):
        p,q=A(ox+sx*b,y,oz+sz*b),A(ox+tx*b,y,oz+tz*b); e=(q-p)/np.linalg.norm(q-p); m.log(p-e*.35,q+e*.35,r,DARK,6,0)
        if knee: m.log(p-A(0,knee,0),p+e*knee,.07,DARK,4,0,ends=0); m.log(q-A(0,knee,0),q-e*knee,.07,DARK,4,0,ends=0)
def b_rails(m,P,w,gaps=(),ox=0,oz=0):                             # a railing around a square deck; gaps: side (f b l r), where along it, half how wide
    for s in'fblr':
        t=-w
        for c,h in sorted((g[1],g[2]) for g in gaps if g[0]==s)+[(w,0)]:
            if c-h-t>.25: a,b=(t,c-h); f=lambda q:(ox+q,P,oz+(w if s=='f' else -w)) if s in'fb' else (ox+(w if s=='r' else -w),P,oz+q); m.rail(f(a),f(b),1.1,2.)
            t=c+h
def b_ladder(m,x,y0,P,z0,z1,hold=()):                              # up to a deck, its sides a bit higher as something to hold on to; hold: height and how far in the thing is that keeps it upright
    H=P+1.05; ladder(m,x,y0,H,z0,z1,.42)
    for y,z in hold: t=(y-y0)/(H-y0); [m.log((x+a*.42,y,z0+(z1-z0)*t),(x+a*.42,y,z),.05,DARK,4,0,ends=0) for a in(1,-1)]
def b_fire(m,x,y,z,s=1.,stand=.5):                                # a fire in an iron basket on three legs
    f=lambda a,q,h:A(x+math.cos(a)*q*s,y+h,z+math.sin(a)*q*s); y1=stand; m.log((x,y+y1-.04,z),(x,y+y1+.03,z),.46*s,METAL,8,0)
    for k in range(3): a=.4+k*2.094; m.log(f(a,.62,0),f(a,.36,y1),.055,METAL,4,0)
    for q,h in((.47,.02),(.58,.34*s),(.69,.68*s)): [m.log(f(k*math.pi/4,q,y1+h),f((k+1)*math.pi/4,q,y1+h),.034,METAL,3,0,ends=0) for k in range(8)]
    for k in range(8): m.log(f(k*math.pi/4,.47,y1),f(k*math.pi/4,.71,y1+.74*s),.03,METAL,3,0,ends=0)
    m.kit('hearth',x,y+y1+.03,z,(x*37+z*59)%180,(1.1*s,1.15*s,1.35*s)); m.solid((x,y+(y1+.7*s)/2,z),(.55*s,(y1+.7*s)/2,.55*s))
def b_wall(m,a,q,y=0): return b_to(m,math.cos(a)*q,y,math.sin(a)*q,90-math.degrees(a))      # on the outside of something round: x along the wall, z away from it
def b_door(m,step=1):                                             # a closed door in a wall, between cut stones under a flat arch; the wall is at z=0
    m.box((0,1.3,.0),(.8,1.32,.06),DARK,hit=0,m=2.,up=1); m.kit('door',-.74,.02,.1); m.solid((0,1.2,.1),(1.1,1.3,.12)); [m.box((a*.95,.36+k*.72,.07),(.2+.07*(k%2),.36,.19),STONE,hit=0,m=1.6,skip='z-') for a in(1,-1) for k in range(3)]
    o=b_to(m,0,2.16,.07); b_ring(m,.78,.42,.42,.17,7,None,1,STONE,0,1.6); m.o,m.r=o
    if step: m.box((0,-.02,.55),(1.05,.12,.45),STONE,m=1.6)
def b_slit(m,y,h=.62):                                            # a narrow window in a thick wall
    m.box((0,y,.0),(.15,h,.05),WINDOW,hit=0,m=0,up=1,skip='z-'); [m.box((a*.27,y,.03),(.12,h,.1),STONE,hit=0,m=1.6,up=1,skip='z-') for a in(1,-1)]; m.box((0,y+h+.13,.05),(.5,.14,.13),STONE,hit=0,m=1.6,skip='z-'); m.box((0,y-h-.09,.07),(.46,.09,.16),STONE,hit=0,m=1.6,skip='z-')
def b_feet(m,x,z,y=.05): [m.box((a*x,y,b*z),(.2,.16,.2),STONE,hit=0,m=1.6,skip='y-') for a in(1,-1) for b in(1,-1)]      # a flat stone under every post
def b_lamp(m,x,z,s=1,y=0):                                        # a lantern on a post; s: to which side its arm goes
    m.log((x,y-.2,z),(x,y+3.2,z),.12,DARK,6); m.box((x,y+.05,z),(.25,.2,.25),STONE,hit=0,m=1.6); m.log((x-s*.2,y+3.02,z),(x+s*.75,y+3.02,z),.06,DARK,4,0); m.log((x,y+2.5,z),(x+s*.5,y+3.,z),.05,DARK,4,0); m.lantern(x+s*.6,y+2.5,z)
def b_lean(m,x0,x1,z0,y0,z1,y1,n=4,at=(),r=.055,th=.06):          # the timbers under a slab() that slopes along z: rafters, and beams across at the places `at`
    u=lambda z:y0+(y1-y0)*(z-z0)/(z1-z0)-th
    for k in range(n): x=x0+(x1-x0)*k/(n-1); m.log((x,u(z0)-r,z0),(x,u(z1)-r,z1),r,DARK,4,0,3.,turn=math.pi/4)
    for z in at: m.log((x0-.1,u(z)-2*r-.06,z),(x1+.1,u(z)-2*r-.06,z),.08,DARK,6,0)

@kind(12,3)
def tower(m,r,i):
    P=[26,31,17.5,22,28,20,24,15.5,34,19,25,12][i]; a=[4.2,4.6,5.2,3.8,3.4,5,3,4.4,0,4.4,4,5.6][i]; b=a*[.62,.5,.86,.8,.55,.9,.95,.7,0,.75,.6,.95][i]; w=b+2.1; ref=[(-w+1.4,P,-w+1.4,45)]
    if i==8:                                                     # one great mast with round nests
        m.log((0,-.6,0),(0,P+6,0),.75,LOG,12,1,4.,.35)
        for k in range(6): q=k*math.pi/3; m.log((math.cos(q)*5,-.4,math.sin(q)*5),(math.cos(q)*.5,9,math.sin(q)*.5),.2,DARK,6,1,4.); m.log((math.cos(q)*11,-.2,math.sin(q)*11),(0,P-8,0),.05,ROPE,5,0)
        for y,R in((14,4),(24,3.4),(P,2.8)):
            platform_ring(m,0,y,0,.6,R,10,open=(2,)); [m.log((math.cos(q)*.6,y-2.2,math.sin(q)*.6),(math.cos(q)*R*.88,y-.27,math.sin(q)*R*.88),.1,DARK,5,0) for q in np.linspace(0,2*math.pi,7)[:-1]]
            for q in np.arange(10)*math.pi/5: m.log((math.cos(q)*.55,y-.24,math.sin(q)*.55),(math.cos(q)*(R+.1),y-.24,math.sin(q)*(R+.1)),.075,DARK,4,0)      # beams under the floor; the ladder comes up through an opening
            [m.log((math.cos(q)*.5,y+h,math.sin(q)*.5),(math.cos(q+.785)*.5,y+h,math.sin(q+.785)*.5),.045,METAL,4,0,ends=0) for h in(-2.2,) for q in np.arange(8)*.785]
        b_ladder(m,0,0,P,1.35,1.15,[(y,.4) for y in(5,10,17,20.5,27,30.5)]); m.box((0,.15,0),(1.3,.35,1.3),STONE,m=1.6); m.box((0,.15,0),(1.3,.35,1.3),STONE,(0,45,0),0,1.6); m.banner(0,P+5.6,.3,0,1.6,4); m.lantern(1,P+2,0); return 12,[(1.9,14,-2,40),(-1.6,P,1.2,200)],[(0,0,6)]
    up=[4.2,4.2,2.2,4.2,1.1,4.2,4.2,1.1,0,1.1,1.1,4.2][i]; St=max(3,round(P/5.4)); f=lambda y:a+(b-a)*(y+.6)/(P+.6+up)
    frame(m,P,a,b,up,steps=St,rl=.3+.03*(i%4),stone=[0,0,0,0,0,0,0,3,0,6,0,0][i],stop={0:.55} if i==7 else None); deck(m,P,w,gap=2)
    b_rails(m,P,w,[('f',0,.62)]+{0:[('b',0,.75)],3:[('r',1.4,1.05)],6:[('r',-1,.95)]}.get(i,[]))
    Y=[y for y in(1.2+(P-3.6)*k/(St-1) for k in range(St)) if y>(7.5 if i==9 else 3.5)]      # the ladder stands before the edge of the deck, where the railing is open, tied to the beams of the tower
    if i==1: d1=a*.76+1.6; b_ladder(m,0,0,P*.52,d1+.16,d1+.16,[(y,f(y)) for y in Y if y<P*.52]); b_ladder(m,0,P*.52,P,w+.16,w+.16,[(y,f(y)) for y in Y if y>P*.52+1])
    else: b_ladder(m,0,0,P,w+(1.45 if i==9 else .16),w+.16,[(y,f(y)) for y in Y])
    for s in(1,-1): m.box((s*(w+.04),P-.17,0),(.04,.2,w+.08),DARK,hit=0,m=2.2); m.box((0,P-.17,s*(w+.04)),(w,.2,.04),DARK,hit=0,m=2.2)      # boards around the edge of the deck
    for sx,sz in((1,1),(-1,1),(-1,-1),(1,-1)):
        if i!=7 or sx+sz<2: m.log((sx*f(P-2.4),P-2.4,sz*f(P-2.4)),(sx*(w-.35),P-.45,sz*(w-.35)),.1,DARK,5,0)      # a brace out to every corner of the deck
    def prop(top):                                              # the four legs go on up to the roof: it lay on nothing
        for sx in(1,-1):
            for sz in(1,-1): m.log((sx*b,P+4.05,sz*b),(sx*b,top,sz*b),.2,LOG,6,0)
        if i in(1,3): b_plates(m,b,P+4.05); b_hips(m,0,P+(4 if i==1 else 3.9),0,w*(1.45 if i==1 else 1.4),4.5 if i==1 else 3.6)
    if i in(0,6,11): b_gab(m,-w,w,P+4.1,w,[3,2.2,1.6][[0,6,11].index(i)],n=6,plates=(b,),ties=(-b,b)); [m.log((x*b,P+2.9,z*b),(x*(b-1.1),P+4.1,z*b),.075,DARK,4,0) for x in(1,-1) for z in(1,-1)]
    if i==0: gable(m,-w,w,P+4.1,w,3); prop(P+4.1+3*(1-b/w)); m.box((0,P-.1,-w-1.6),(.7,.07,1.7),PLANK,m=2.2); [m.log((x,P-2.4,-f(P-2.4)),(x,P-.2,-w-1.9),.09,DARK,5,0) for x in(.5,-.5)]      # a board to jump from
    if i==1: deck(m,P*.52,d1,gap=2); b_rails(m,P*.52,d1,[('f',0,.62)]); cone(m,0,P+4,0,w*1.45,4.5,SHINGLE,8); prop(P+4+4.5*(1-b*1.414/(w*1.45))-.05); ref.append((2.6,P*.52,-3,120)); clutter(m,r,[(-2.5,-3)],P*.52)
    if i==2:                                                     # a whole house on legs
        m.at(0,P,0,0); m.wall(-4.2,-3.6,4.2,-3.6,3,((3,5.4,1,2.1),),.16); m.wall(-4.2,3.4,4.2,3.4,3,((1,2.4,1,2.1),(5.6,7.2,0,2.2)),.16); m.wall(-4.2,-3.6,-4.2,3.4,3,((2.5,4.5,1,2.1),),.16); m.wall(4.2,-3.6,4.2,3.4,3,((2.5,4.5,1,2.1),),.16); m.at(); gable(m,-4.2,4.2,P+3,3.6,2.6,THATCH,1.1,ends=1,rep=1.8); b_gab(m,-4.2,4.2,P+3,3.6,2.6,1.1,n=6,ties=()); b_plates(m,b,P+2.12,0); [m.log((x,P+3.05,-3.7),(x,P+3.05,3.5),.11,DARK,6,0) for x in(-1.4,1.4)]; m.kit('door',2.98,P,3.6,55); m.bed(-2.8,P*0-2.6,P,1); m.table(1.5,-1,.9,.6,y=P); m.lantern(1.5,P+1.02,-1); ref=[(3.2,P,-2.6,-30)]; m.room(0,P,1.5,0,'house on legs')
    if i==3:                                                     # one that leans on a second, lower one
        cone(m,0,P+3.9,0,w*1.4,3.6,THATCH,8); prop(P+3.9+3.6*(1-b*1.414/(w*1.4))-.05); frame(m,13,2.6,2.2,1.1,13,3,3,.28); deck(m,13,3.6,ox=13,oz=3,gap=2); b_rails(m,13,3.6,[('l',-.4,1.1),('f',0,.62)],13,3); b_ladder(m,13,0,13,6.76,6.76,[(5.9,5.4),(10.6,5.25)]); [m.log((13+x*2.3,10.8,3+z*2.3),(13+x*3.3,12.6,3+z*3.3),.09,DARK,5,0) for x in(1,-1) for z in(1,-1)]; bridge(m,(9.6,13,2.6),(w-.2,P-.2,1.4),.6,.8); clutter(m,r,[(14,2)],13); ref.append((13.8,13,5,200)); m.banner(13,12.7,6.63,0,1,3.5)
    if i==4: m.log((0,P,0),(0,P+11,0),.2,LOG,8); [m.log((x*1.3,P,z*1.3),(0,P+1.9,0),.09,DARK,5,0) for x in(1,-1) for z in(1,-1)]; [m.log((x*(w-.1),P+1.,z*(w-.1)),(0,P+8.4,0),.03,ROPE,3,0) for x in(1,-1) for z in(1,-1)]; m.log((0,P+10.95,0),(0,P+11.1,0),.32,DARK,8,0); m.banner(1.9,P+10.4,.1,0,1.8,5.5); m.banner(0,P-.1,-w-.03,180,1.6,7)
    if i==5:                                                     # a big bow on it
        m.log((0,P,0),(0,P+1.55,0),.3,DARK,8); m.log((0,P+1.4,-2.2),(0,P+1.9,2.4),.16,LOG,7); m.log((-2.6,P+1.9,1.1),(0,P+1.85,2.2),.11,PLANK,6); m.log((2.6,P+1.9,1.1),(0,P+1.85,2.2),.11,PLANK,6); m.log((-2.6,P+1.9,1.1),(0,P+1.45,-1.6),.03,ROPE,4,0); m.log((2.6,P+1.9,1.1),(0,P+1.45,-1.6),.03,ROPE,4,0); m.log((0,P+1.62,-1.6),(0,P+2.15,3.4),.05,METAL,6,0)
        for x in(-1,1): m.slab((-w-.6,P+3.38,x*(w+.6)),(2*w+1.2,0,0),(0,.95,-x*(w+.7-b)),.12,CANVAS,CANVAS); b_lean(m,-w-.5,w+.5,x*(w+.55),P+3.4,x*(b+.1),P+4.28,5,(x*b,x*(w+.2)),.06); [m.log((s*b,P+2.2,x*b),(s*b,P+3.35,x*(w+.1)),.08,DARK,5,0) for s in(1,-1)]; [m.log((s*b,P+2.9,x*b),(s*(b-1.2),P+4.,x*b),.075,DARK,4,0) for s in(1,-1)]
        clutter(m,r,[(3,-3),(-3.6,3)],P)
    if i==6:                                                     # two of them with a bridge between
        gable(m,-w,w,P+4.1,w,2.2,THATCH,rep=1.8); prop(P+4.1+2.2*(1-b/w)); frame(m,P+4,3,2.7,1.1,19,-4,5,.33); deck(m,P+4,4.4,ox=19,oz=-4,gap=2); b_rails(m,P+4,4.4,[('l',.8,1.)],19,-4); [m.log((19+x*2.75,P+1.6,-4+z*2.75),(19+x*4.05,P+3.55,-4+z*4.05),.1,DARK,5,0) for x in(1,-1) for z in(1,-1)]; [m.log((19+x*1.3,P+4,-4+z*1.3),(19,P+5.9,-4),.08,DARK,5,0) for x in(1,-1) for z in(1,-1)]; bridge(m,(w-.2,P,-1),(14.7,P+4,-3.2),1.1,.9); ref.append((21,P+4,-6,150)); m.log((19,P+4,-4),(19,P+11,-4),.14,LOG,7); m.banner(20.2,P+10.6,-4,0,1.1,3.4)
    if i==7: m.box((-6,1,5),(3,.12,1.4),PLANK,(0,30,24)); m.log((2,.4,6.5),(9,.6,9),.33,LOG,8); rocks(m,r,8,5.5,9,.4,.9); q=P*.55; m.log((f(q)-.15,q-2.2,f(q)-.15),(b+.1,P-.4,b+.1),.2,LOG,7); [m.log((f(y)-.14,y-.18,f(y)-.14),(f(y)-.14,y+.18,f(y)-.14),.42,ROPE,8,0,1.) for y in(q-1.6,q-.7)]; m.log((b+.1,P-2,b+.1),(w-.35,P-.45,w-.35),.1,DARK,5,0)      # the broken leg got a new piece, tied on with rope
    if i==9:                                                     # the mast holds the tent up at its tip, poles hold its rim
        roundwall(m,r,0,0,w+.4,P*0+7,14,(2,3,4),1.2,0); m.log((0,P,0),(0,P+4.36,0),.14,LOG,7); cone(m,0,P+2.6,0,w*1.15,1.8,CANVAS,8,CANVAS); b_hips(m,0,P+2.6,0,w*1.15,1.8,8,.06); q=w*1.15*.7071-.03; [m.log((x*q,P,z*q),(x*q,P+2.66,z*q),.09,LOG,6) for x in(1,-1) for z in(1,-1)]
        for x,z in((1,0),(-1,0),(0,1),(0,-1)): [m.log((x*w+z*s*1.5,P+1.1,z*w+x*s*1.5),(x*(w*1.15-.05),P+2.58,z*(w*1.15-.05)),.05,DARK,4,0) for s in(1,-1)]
    if i==10:                                                    # a lamp house: a low wall of boards, iron bars, a strip of glass on top, and the fire behind them
        for q in range(8):
            g=q*math.pi/4; h=g+math.pi/8; T=lambda a,R,y:(math.cos(a)*R,P+y,math.sin(a)*R); m.log(T(g,2.1,0),T(g,2.1,3.7),.09,METAL,6); t=-math.degrees(h); L=2.1*math.sin(math.pi/8)
            m.box(T(h,1.94,.45),(.05,.42,L),PLANK,(0,t,0),0,1.6,1); m.box(T(h,1.94,.92),(.12,.05,L+.05),DARK,(0,t,0),0,1.6); m.box(T(h,1.94,2.95),(.03,.36,L-.05),WINDOW,(0,t,0),0,0,1); m.box(T(h,1.94,3.42),(.1,.12,L+.05),DARK,(0,t,0),0,1.6)
            m.log(T(h,1.94,.95),T(h,1.94,3.4),.034,METAL,4,0); [m.log(T(g,1.0*2.08,y),T(g+math.pi/4,2.08,y),.034,METAL,4,0,ends=0) for y in(1.75,2.58)]
        b_fire(m,0,P,0,1.35,.75); m.solid((0,P+1.7,0),(1.9,1.7,1.9)); cone(m,0,P+3.4,0,2.9,2.2,METAL,8); b_hips(m,0,P+3.4,0,2.9,2.2,8,.05); m.log((0,P+5.5,0),(0,P+6.6,0),.07,METAL,5,0,r2=.02); m.log((0,P+5.7,0),(0,P+5.85,0),.17,METAL,8,0)
    if i==11: deck(m,P*.5,w*.9,gap=2); b_rails(m,P*.5,w*.9,[('f',0,.62),('b',-3,.62)]); [m.log((x*f(P*.5-2),P*.5-2,z*f(P*.5-2)),(x*(w*.9-.2),P*.5-.4,z*(w*.9-.2)),.1,DARK,5,0) for x in(1,-1) for z in(1,-1)]; gable(m,-w,w,P+4.1,w,1.6,DARK); prop(P+4.1+1.6*(1-b/w)); m.box((0,P*.5-3.2,-w*.8),(w*.8,2.6,.08),PLANK,m=2.,up=1); clutter(m,r,[(-3,-2),(3,1),(-2,3)],P*.5); ref.append((3.4,P*.5,-3.2,-40)); b_ladder(m,-3,0,P*.5,-w*.9-1.1,-w*.9-.16)
    if i not in(2,8): clutter(m,r,[(w-1.5,w-1.6)],P); m.lantern(0,P+(1.9 if i in(4,9,5) else 3.2),.7) if i!=7 else m.torch(-w+.5,P,w-.5)
    for t in range(4):
        if (i+t)%3==0 and i!=2: R=euler(0,t*90); q=U(r,-1.5,1.5); q=q if t else (1.75 if q>0 else -1.75); p=R@A(q,P-.2,w-.02); m.banner(p[0],p[1],p[2],t*90,U(r,.6,1.1),U(r,2.4,4.6))
    return (24 if i in(3,6) else 11),ref,[(0,0,a+3)]+([(13,3,5)] if i==3 else [(19,-4,6)] if i==6 else [])

@kind(4)
def village(m,r,i):
    T=[[(0,0),(34,8),(12,37)],[(0,0),(30,-12)],[(0,0),(29,14),(56,2),(30,45)],[(0,0),(-20,28),(16,30)]][i]; Y=[[24,24,24],[19,27],[22,26,21,30],[30,24,18]][i]; n=[12,10,14,9][i]; R1=[8.2,9.2,7.4,8.6][i]; ref=[]; roofs=[THATCH,SHINGLE,DARK,CANVAS]
    J=[[(0,1),(1,2),(2,0)],[(0,1)],[(0,1),(1,2),(1,3)],[(0,1),(0,2),(1,2)]][i]
    for k,(x,z) in enumerate(T):
        y=Y[k]; gaps=[math.degrees(math.atan2(T[b if a==k else a][1]-z,T[b if a==k else a][0]-x)) for a,b in J if k in(a,b)]; free=next(g for g in range(200,560,20) if all(abs((g-h+180)%360-180)>50 for h in gaps)); s_=[4.2,3.8,4.6][(k+i)%3]
        R0=(np.interp(y,[14,40],[3.34,2.68])+.1)/math.cos(math.pi/n); bw=[1,1.3,.8,1][i]; platform_ring(m,x,y,z,R0,R1,n,(),PLANK,0)      # the floor goes right up to the trunk
        a_ringrail(m,x,y,z,R1,n,[(g,math.degrees(math.asin((bw+.12)/R1))) for g in gaps]+[(free,math.degrees(math.asin(s_/R1)))]+([(46,4.5)] if i==1 and k==1 else []))
        for q in range(n): a=2*math.pi*q/n; m.log((x+math.cos(a)*2.4,y-4.2-(i%2),z+math.sin(a)*2.4),(x+math.cos(a)*R1*.9,y-.25,z+math.sin(a)*R1*.9),.15,LOG,6,0,4.)
        for q in range(n): a0,a1=2*math.pi*q/n,2*math.pi*(q+1)/n; m.log((x+math.cos(a0)*(R0+.02),y+.06,z+math.sin(a0)*(R0+.02)),(x+math.cos(a1)*(R0+.02),y+.06,z+math.sin(a1)*(R0+.02)),.12,ROPE,6,0,ends=0)
        d=euler(0,-free)@A(1,0,0); D_=R1+s_-.6; c=A(x,y,z)+d*D_; yaw=-free-90; m.at(*c,yaw)      # its own deck with a hut; its door looks at the tree
        w,h=[(2.4,1.9),(3,2.1),(1.9,2.4),(2.7,1.6)][(k+i)%4]; m.box((0,-.09,.45),(s_,.09,s_+.45),PLANK,m=2.2); hh=2.75+.25*(k%2); e_=min(D_-math.sqrt(R1*R1-s_*s_),s_+.9)
        for e in((-s_,-s_,s_,-s_),(s_,-s_,s_,e_),(-s_,e_,-s_,-s_)): m.rail((e[0],0,e[1]),(e[2],0,e[3]))
        for u in(-.85,-.1,.65): m.log((-s_-.2,-.3,u*s_),(s_+.2,-.3,u*s_),.13,DARK,6,0,4.)
        for a in(1,-1): m.log((a*s_*.75,-.3,-s_*.55),(a*1.5,-9.5,D_-2.9),.22,LOG,7,1,5.); m.log((a*s_*.75,-.3,s_*.5),(a*1.7,-5.,D_-2.9),.16,DARK,6,0,5.)      # held up from the trunk
        m.at(*c,yaw); B=(-.3,-.3)
        for x0,z0,x1,z1,holes in((-w,-h,w,-h,((w-.6,w+.6,.9,1.8),)),(-w,h,w,h,((w-.75,w+.75,0,2.45),)),(-w,-h,-w,h,()),(w,-h,w,h,((h-.5,h+.5,.9,1.7),) if k%2 else ())): m.wall(x0+B[0],z0+B[1],x1+B[0],z1+B[1],hh,holes,.13)
        if (k+i)%3==1: cone(m,B[0],hh-2.2*(1-math.hypot(w,h)/(w*1.55))+.04,B[1],w*1.55,2.2,roofs[(k+i)%4],8)      # so low that it lies on the four corners of the walls: it hung over them
        else: gable(m,B[0]-w,B[0]+w,hh,h,1.5,roofs[(k+i)%4],.5,B[1],1,1.8)
        m.room(B[0]+.6,0,B[1]+h*.4,0,'hut in the trees'); m.lantern(B[0],2,B[1]+.3); m.box((B[0]-w+1.2,.3,B[1]-h+.7),(1.,.06,.46),PLANK,hit=0); m.box((B[0]-w+1.2,.4,B[1]-h+.7),(.96,.08,.42),FLAG,m=1.2); m.box((B[0]-w+.5,.52,B[1]-h+.7),(.2,.06,.34),CANVAS,hit=0); [m.box((B[0]-w+1.2+a*.94,.24,B[1]-h+.7),(.05,.26+.1*(a<0),.47),DARK,hit=0) for a in(1,-1)]; m.box((B[0]+.3,.012,B[1]+h*.35),(.7,.012,.45),FLAG,hit=0,m=1.2)
        with a_on(m,B[0],1.35,B[1]-h,180): a_shutters(m,1.2,.9,.17)
        if k%2:
            with a_on(m,B[0]+w,1.3,B[1],90): a_shutters(m,1.,.8,.17)
        with a_on(m,B[0],0,B[1]+h+.13): a_door(m,1.5,2.35,-100 if w<2.3 else -14)
        if k%2: m.barrel(-s_+.6,0,s_-1.2,.36,.95)
        else: m.crate(-s_+.7,0,s_-1.2,.42,12)
        q=euler(0,yaw)@A(s_-.9,0,s_-1.9)+c; ref.append((q[0],q[1],q[2],yaw+20)); m.at()
        a=math.radians(free+130); clutter(m,r,[(x+math.cos(a)*6.3,z+math.sin(a)*6.3)],y); a=math.radians(free-75); m.torch(x+math.cos(a)*(R1-1),y,z+math.sin(a)*(R1-1))
    for a,b in J: p,q=A(T[a][0],Y[a],T[a][1]),A(T[b][0],Y[b],T[b][1]); d=q-p; d[1]=0; d/=np.linalg.norm(d); e=R1*math.cos(math.pi/n)-.12; w=[1,1.3,.8,1][i]; bridge(m,p+d*e,q-d*e,[1.3,.9,1.6,1.1][i],w); s_=np.cross(A(0,1,0),d)*w; [(m.box(u+A(0,1.27,0),(.13,.03,.13),DARK,hit=0),m.lantern(*(u+A(0,1.49,0)))) for u in(p+d*e+s_,q-d*e-s_)]
    if i==1:                                                     # up from the ground: it goes past the edge and leans on it
        with a_on(m,T[1][0],0,T[1][1],44): ladder(m,0,.1,28.1,R1+1.6,R1*math.cos(math.pi/n)+.2)
    cx,cz=np.mean(T,0); return 34+6*(i==2),ref,[],T,(cx,cz)

@kind(6,1)
def ruin(m,r,i):
    if i==0:                                                     # the keep
        c_wall(m,r,-13,-12,-13,12,11,7,windows=1,side=-1); c_wall(m,r,13,-12,13,3,10,2.2); c_wall(m,r,-13,-12,13,-12,11.5,9.5,windows=1,side=-1); c_wall(m,r,-13,12,-4,12,7,8.5); c_wall(m,r,4,12,13,12,8.5,1.8); [m.box((a*4.2,2.35,12),(.75,2.65,1.08),STONE,m=2.6,up=1) for a in(1,-1)]; m.box((0,8.9,12),(4.6,.6,1),STONE,m=2.6,up=1); [c_block(m,r,(x,9.45+u,12),(.75,u,.95),(0,x*3,0),1,.12,1) for x,u in((-3.6,.6),(-2,.35),(-.4,.75),(1.3,.5),(3.1,.3))]; [m.box((a*3.9,7.2,12),(.7,1.3,.9),STONE,m=2.6,up=1) for a in(1,-1)]; c_arch(m,0,5,12,3.5,2.9,.98,7,1); c_tower(m,r,-13,-12,5.4,21,12,(1,2,3)); c_paving(m,r,2,1,9,9)
        for y in(6.5,13.5): m.box((-13,y,-12),(4.4,.14,4.4),PLANK,(0,45 if y>10 else 0,0),1,2.2)
        m.box((5,5.6,-9.4),(7,.14,1.8),PLANK,m=2.2)
        for x in(-1,4,9): m.log((x,-.3,-7.8),(x,5.4,-7.8),.2,LOG,7)
        for x in(-1,4,9): m.log((x,4.2,-7.8),(x,5.4,-9.2),.1,DARK,6,0); m.box((x,5.36,-9.4),(.14,.12,1.75),DARK,hit=0)
        c_column(m,r,2,3,7,0,.85); c_drums(m,r,(5,.72,-1),(11.2,.72,2.4),.82); c_rubble(m,r,11.5,6.5,3.2,2.6,9); c_rubble(m,r,-8.6,-6.6,2.2,1.8,5,.4,.8); m.banner(-6.4,6.6,12.93,0,.9,4); return 23,[(4.5,5.74,-10.4,0),(-6,0,-10,30)],[(0,0,19),(-13,-12,8)]
    if i==1:                                                     # a chapel without a roof
        c_wall(m,r,-6.5,-16,-6.5,14,9.5,8,.8,1,-1); c_wall(m,r,6.5,-16,6.5,8,9,5,.8,1); c_rubble(m,r,6.4,10.6,1.3,2.4,7,.35,.75); c_paving(m,r,0,-1.5,5.6,14.5)
        for k in range(5): a=math.pi*(k+.5)/5; m.box((math.cos(a)*6.5,5,-16-math.sin(a)*6.5),(.8,5.3,2.2),STONE,(0,math.degrees(a),0),1,2.6,1)
        for a in(1,-1): m.box((a*4.6,6,14),(2,6.3,.9),STONE,m=2.6,up=1)
        c_arch(m,0,6.5,14,2.9,2.6,.98,7,1); m.box((0,12.2,14),(6.6,1,.9),STONE,m=2.6,up=1); m.box((0,14.2,14),(3.4,1.,.8),STONE,m=2.6,up=1); m.box((-.3,16.1,14),(1.4,.9,.7),STONE,m=2.6,up=1); [m.box((a*2.75,10.35,14),(.8,.95,.88),STONE,m=2.6,up=1) for a in(1,-1)]
        for x,y,u,w in((-5.9,13.15,.5,.65),(-4.3,13.15,.8,.85),(4.2,13.15,.65,.75),(5.8,13.15,.3,.7),(-2.7,15.15,.6,.6),(1.9,15.15,.45,.7),(3.,15.15,.25,.4),(-1.1,16.95,.7,.55),(.3,16.95,.35,.6)): c_block(m,r,(x,y+u,14),(w,u,.8 if y<14 else .7),(0,x*2,0),1,.12,1)      # the gable ends in single stones
        for a in(1,-1): m.box((a*4.6,9.4,14),(2.12,.16,1.05),STONE,hit=0,m=5.); m.box((a*4.6,.35,14),(2.14,.65,1.06),STONE,hit=0,m=5.)
        for k in range(4):
            if k<2: c_arch(m,0,9,-11+k*6.4,6.5,4.2,.55,11,.9)
            if k<2: [m.box((a*5.75,4.3,-11+k*6.4),(.34,4.3,.5),STONE,m=2.6,up=1) or m.box((a*5.75,8.78,-11+k*6.4),(.62,.27,.66),STONE,hit=0,m=5.) for a in(1,-1)]
        m.box((0,.78,-13),(2.1,.85,.75),STONE,m=2.6); m.box((0,1.72,-13),(2.45,.13,1.),STONE,m=4.); [m.kit('candle',x,1.84,z,0,1.8) for x,z in((-1.9,-12.8),(-1.5,-13.2),(1.7,-13.))]; c_bowl(m,(0,1.84,-13),.8); [c_step(m,.18*k+.02,3.3-k*.6,0,0,-13.4,10,.18) for k in(1,)]
        for k in range(5):
            for a in(1,-1): m.bench(a*2.9,-7+k*3,1.7,.2)
        m.torch(-2.6,0,16.5); m.torch(2.6,0,16.5); return 20,[(3.6,0,-14.5,-20)],[(0,-4,9),(0,8,9),(0,-14,9)]
    if i==2:                                                     # what is left of a big round tower
        c_tower(m,r,0,0,9,26,16,(1,2,3,4,5),1.6); c_paving(m,r,0,0,5.6,5.6,2.8)
        for y,t in((7.5,0),(15,25),(22,50)): platform_ring(m,0,y,0,4.5 if y<20 else 6,8.4,14,[],PLANK,0)
        for k in range(40): a=k*.32+1.2; y=(k+1)*.55; m.box((math.cos(a)*7.,y,math.sin(a)*7.),(1.4,.16,.75),STONE,(0,-math.degrees(a),0),1,2.6)
        for p,w,h_,t in(((13.6,-.4,-2.4),(1.,2.3),3.6,(14,35,68)),((17.6,-.3,.4),(.95,1.9),3.,(6,-20,80)),((9.5,-.4,13.5),(1.,2.2),3.4,(-8,-50,74)),((-1.,-.4,14.6),(.95,1.7),2.6,(10,80,70))): c_stone(m,r,p,w,h_,t,7,2,.84)      # whole pieces of the wall lie where it came down
        c_rubble(m,r,3.,12.8,5.,2.8,11,.5,1.4); c_rubble(m,r,10.6,8.6,2.6,3.,8,.45,1.1); c_rubble(m,r,15.8,-1.4,3.2,1.8,6,.4,.9); m.banner(0,23.6,-9.72,180,1.4,8); [m.log((math.cos(k*.32+1.2)*5.75,(k+1)*.55-.1,math.sin(k*.32+1.2)*5.75),(math.cos(k*.32+1.52)*5.75,(k+2)*.55-.1,math.sin(k*.32+1.52)*5.75),.13,DARK,5,0) for k in range(39)]; return 24,[(-5.5,7.5,-3,60),(3,22,-6.4,200)],[(0,0,12),(17,-1,5)]      # a beam under the inner ends of the steps: where the wall has fallen, they hung in the air
    if i==3:                                                     # a yard with rows of pillars
        for k in range(7):
            for a in(1,-1):
                h=[7.5,7.5,3.4,7.5,7.5,5,7.5][k if a>0 else 6-k]; x,z=a*8,-15+k*5; c_column(m,r,x,z,h,h>7)
                if h<7: c_rubble(m,r,x-a*1.9,z+.6,1.2,1.2,3,.3,.6)
        for a,z0,z1 in((1,-15,-10),(1,0,5),(-1,-15,-5),(-1,5,10)): m.box((a*8,8.5,(z0+z1)/2),(.9,.4,(z1-z0)/2+1.1),STONE,m=2.6); m.box((a*8,9.08,(z0+z1)/2),(1.12,.2,(z1-z0)/2+1.25),STONE,m=4.); [c_block(m,r,(a*8,9.26+u,z),(.7,u,.6),(0,z*7,0),1,.15,1) for z,u in((z0+.3,.3),(z1-.6,.2))]
        for k in range(4): m.box((0,.15+k*.35,-19-k*1.1),(7-k*.6,.25,1.4),STONE,m=2.6)
        m.box((0,4.4,-23.6),(5,3.4,.8),STONE,m=2.6,up=1); [m.box((a*4.7,4.4,-23.),(.55,3.4,.4),STONE,m=2.6,up=1) for a in(1,-1)]; m.box((0,7.95,-23.5),(5.35,.2,1.1),STONE,m=4.); [c_block(m,r,(x,8.12+u,-23.6),(w,u,.85),(0,x*2,0),1,.12,1) for x,u,w in((-4.1,.35,.9),(-2.3,.65,.9),(-.5,.8,.85),(1.2,.5,.8),(2.8,.7,.75),(4.3,.25,.7))]; c_drums(m,r,(-3,.66,3),(4,.66,6.5),.7,4); c_paving(m,r,0,-1,6.3,15.5,2.7)
        m.box((0,1.6,-20.7),(1.35,.45,1.2),STONE,m=3.4); c_stone(m,r,(0,1.9,-20.7),(1.05,.8),2.9,(0,0,0),8,2,.72,top=.05,jag=.04,box=2.6); c_stone(m,r,(0,4.35,-20.7),(1.2,.62),1.,(0,0,0),8,1,.72,top=.3,jag=.05,box=2.6); m.log((0,5.2,-20.7),(0,5.7,-20.65),.3,STONE,7,0,5.); c_orb(m,(0,6.1,-20.6),(.48,.62,.55),(8,14,0),8,5,STONE,1); [c_tube(m,[A(a*1.05,5.,-20.7),A(a*1.25,4.,-20.5),A(a*.35,3.6,-19.95)],[.28,.24,.17],6,4,STONE,0,5.) for a in(1,-1)]; m.box((0,2.95,-19.86),(.09,1.05,.05),STONE,hit=0,m=5.,up=1); m.box((0,3.75,-19.86),(.38,.07,.07),STONE,hit=0,m=5.); return 27,[(4,1.5,-21.5,-20)],[(0,-20,8),(9,-8,5),(-9,-8,5),(9,8,5),(-9,8,5)]
    if i==4:                                                     # a corner of a wall with two square towers
        for x,z,h,w in((-14,-6,19,4.2),(12,10,14,3.6)):
            for sx,sz,y in((0,1,90),(0,-1,90),(1,0,0),(-1,0,0)): m.box((x+sx*w,h/2-.3,z+sz*w),(.7,h/2+.3,w+.7),STONE,(0,y,0),1,2.6,1) if sz!=1 else [m.box((x+q*w*.65,h/2-.3,z+w),(w*.33,h/2+.3,.7),STONE,m=2.6,up=1) for q in(1,-1)]
            for q in range(4):
                for p in(1,-1): m.box((x+(q-1.5)*w*.62,h+.6,z+p*(w+.1)),(.7,.7,.7),STONE,m=2.); m.box((x+p*(w+.1),h+.6,z+(q-1.5)*w*.62),(.7,.7,.7),STONE,m=2.)
            m.box((x,h-1.2,z),(w,.15,w),PLANK,m=2.2); m.room(x,0,z,1,'square tower')
            m.box((x,3.55,z+w+.05),(w*.4,.3,.8),STONE,hit=0,m=4.); [m.box((x+q*w*.33,1.6,z+w+.05),(.16,1.7,.8),STONE,hit=0,m=4.,up=1) for q in(1,-1)]      # the frame of the way in
            for y in(6.5,11.5): [(m.box((x+sx*(w+.71),y,z+sz*(w+.71)),(.04 if sx else .17,.8,.17 if sx else .04),DIRT,hit=0,m=2.,up=1),[m.box((x+sx*(w+.7),y+q,z+sz*(w+.7)),(.13 if sx else .4,.13,.4 if sx else .13),STONE,hit=0,m=4.) for q in(.9,-.9)]) for sx,sz in((1,0),(-1,0)) if y<h-3]
        c_wall(m,r,-10,-6,12,-6,9,7.5,1.3); c_wall(m,r,12,-6,12,6,8,9,1.3,side=-1); c_paving(m,r,2.5,2.5,6.5,5.5); m.box((1,6.4,-3.9),(10,.14,1.2),PLANK,m=2.2)
        for x in(-7,-1,5): m.log((x,0,-3),(x,6.3,-3),.18,LOG,7)
        gable(m,-18,-10,18.9,4.3,3.4,SHINGLE,.7,-6); c_tent(m,1,3,25); c_fire(m,5.5,5,1,seats=(20,130)); c_rubble(m,r,9.4,-2.6,1.6,1.4,5,.35,.7); c_rubble(m,r,-6.,-8.8,3.,1.4,7,.4,.9); ladder(m,8.8,0,6.6,-3,-2.6); return 22,[(-12,17.95,-8,40),(4,6.54,-4,0)],[(-13,-6,8),(0,-6,6),(12,2,7)]
    c_wall(m,r,-9,-8,-9,9,5,2,side=-1); c_wall(m,r,-9,-8,9,-8,6.5,3.6,.9,1,side=-1); c_arch(m,0,3.5,9,4.6,4.3,1,9,1.2,(6,7,8)); [m.box((a*4.6,1.5-.4*(a>0),9),(.95,2.-.4*(a>0),1.05),STONE,m=2.6,up=1) for a in(1,-1)]; c_stone(m,r,(4.6,2.6,9),(.85,.9),1.5,(0,0,5),7,1,.75,top=.5); [m.box((a*4.6,.2,9),(1.1,.5,1.2),STONE,hit=0,m=4.) for a in(1,-1)]; c_drums(m,r,(6.2,.68,1.6),(6.2,.68,8),.68); c_rubble(m,r,3.4,10.8,1.8,1.2,6,.35,.75); c_paving(m,r,0,0,7,7)    # a small house of stone with a tree house in it
    for x,z in((-5,-4),(5,-4),(-5,4),(5,4)): m.log((x,-.3,z),(x*.8,10.7,z*.8),.28,LOG,8)
    m.box((0,8,0),(5.4,.14,4.6),PLANK,m=2.2); gable(m,-5.4,5.4,10.85,4.6,2.3,THATCH,.7,0,1,1.8); [m.log((a*5.2,8.1,b*4.4),(a*5.2,10.97,b*4.4),.14,LOG,6,0) for a in(1,-1) for b in(1,-1)]; [m.rail(a,b) for a,b in(((-5.3,8.1,-4.5),(5.3,8.1,-4.5)),((5.3,8.1,-4.5),(5.3,8.1,4.5)),((-5.3,8.1,4.5),(-5.3,8.1,-4.5)))]; ladder(m,0,0,8.2,5.6,4.8); clutter(m,r,[(-3.4,-3)],8.14); return 17,[(3.6,8.14,-3.2,-30)],[(0,0,13)]      # four posts carry the roof

@kind(9,3)
def camp(m,r,i):
    R=[13.5,10,16,11,14.5,9,17,12,13][i]; ref=[(4.8,0,.2,-60)]
    if i==0: c_tent(m,-7,2,20); c_tent(m,-4.5,-7,75); c_tent(m,5.5,-7.5,120); wagon(m,8,4,-30); c_fire(m,0,0,seats=(50,140,250)); stakes(m,r,R,-60,60); stakes(m,r,R,95,200)
    if i==1: bell(m,-4,-3,3.6,4.6); c_fire(m,3,2,0,1.3,(30,120,250)); m.log((6,-.3,-5),(6,8,-5),.13,LOG,7,r2=.09); m.log((5.8,7.75,-5),(8.2,7.75,-5),.07,DARK,5,0); m.log((6,6.7,-5),(6.95,7.7,-5),.05,DARK,4,0); c_stone(m,r,(6.35,-.2,-4.7),(.4,.35),.6,(0,20,0),6,1,.8,hit=0); c_stone(m,r,(5.7,-.2,-5.35),(.45,.35),.55,(0,70,0),6,1,.8,hit=0); [m.log((6,7.2,-5),(x,0,z),.025,ROPE,3,0) for x,z in((4.6,-6.4),(5.2,-3.2))]; m.banner(7.1,7.6,-5,0,1,4); [c_pegs(m,-4,-3,3.6,10)]
    if i==2:                                                     # a big one: a round tent in the middle, four around it
        bell(m,0,-1,5.2,6.8); c_pegs(m,0,-1,5.2,10); [c_tent(m,math.cos(a)*11.5,math.sin(a)*11.5,-math.degrees(a),U(r,2,3),U(r,1.6,2.2),U(r,2,2.7),pick(r,CANVAS,FLAG)) for a in(.5,2.2,3.6,5.2)]; c_fire(m,8,-1,seats=(-40,40)); stakes(m,r,R,0,360,17); ref=[(-7,0,1,60),(4,0,10,200)]
    if i==3:                                                     # hunters: hides on racks, a smoke house
        c_tent(m,5,-4,140,3.2,1.6,1.9); c_fire(m,0,1,seats=(20,160)); cottage(m,-6,-4,30,1.9,1.6,2.1,DARK,1.4,0,0)
        for k in range(3): x,z=-5+k*4.2,7; [m.log((x+a*1.2,0,z),(x+a*1.1,2.4,z),.07,LOG,5) for a in(1,-1)]; m.log((x-1.3,2.3,z),(x+1.3,2.3,z),.05,DARK,5,0); c_hide(m,x,1.4,z,[CANVAS,DIRT,CANVAS][k],k)
        ref=[(3.5,0,4,200)]
    if i==4: [wagon(m,math.cos(a)*10,math.sin(a)*10,-math.degrees(a)+90,k%3,U(r,2,2.7),k%3==0) for k,a in enumerate((.2,1.4,2.5,3.7,5))]; c_fire(m,0,0,1,1.5,(20,100,170)); c_tent(m,-3.5,-4,60); ref=[(4,0,-3.4,-30)]      # wagons in a ring
    if i==5:                                                     # beds under a cloth between four poles
        for x,z,h in((-5,-4,4.2),(5,-4,3),(5,4,4.2),(-5,4,3)): m.log((x,-.3,z),(x,h,z),.13,LOG,7); m.log((x,h,z),(x*1.5,0,z*1.5),.025,ROPE,4,0); m.log((x*1.52,-.1,z*1.52),(x*1.46,.35,z*1.46),.05,DARK,4,0); m.log((x,h-.12,z),(x,h+.06,z),.17,ROPE,7,0,1.)
        def cloth(u,v): return A(-5+10*u,(4.2*(1-u)*(1-v)+3*u*(1-v)+3*(1-u)*v+4.2*u*v)-.75*math.sin(math.pi*u)*math.sin(math.pi*v)-.12*(u*(1-u)+v*(1-v)),-4+8*v)+A((.5-u)*1.9*math.sin(math.pi*v),0,(.5-v)*1.5*math.sin(math.pi*u))      # hung by its four corners: it sags, and its edges are bows
        for a in range(6):
            for b in range(5):
                Q=[cloth((a+p)/6,(b+q)/5) for p,q in((0,0),(1,0),(1,1),(0,1))]; [m.face([Q[k] for k in o][::s_],[[((a+p)/6*.999,(b+q)/5*.999) for p,q in((0,0),(1,0),(1,1),(0,1))][k] for k in o][::s_],CANVAS) for o in((0,1,2),(0,2,3)) for s_ in(1,-1)]
        [m.solid(tuple(cloth(u,v)),(2.2,.05,1.8),(0,0,0)) for u in(.27,.73) for v in(.27,.73)]; [c_tube(m,[cloth(*p) for p in P],[.04,.04],3,6,ROPE,0,2.,0) for P in([(k/3,0) for k in range(4)],[(k/3,1) for k in range(4)],[(0,k/3) for k in range(4)],[(1,k/3) for k in range(4)])]; m.lantern(*(cloth(.5,.5)-A(0,.6,0)))
        m.box((-3.1,.02,-1.2),(1.5,.03,2.2),ROPE,hit=0,skip='y-'); [m.log((x,.17,z-.35),(x,.17,z+.35),.15,[FLAG,CANVAS][k%2],7,0,1.6) for k,(x,z) in enumerate(((3.7,.6),(3.75,1.5)))]
        [m.bed(x,z,0,0) for x,z in((-3.2,-2.4),(-3.2,0),(3,-1.2))]; c_fire(m,1,6,seats=(-20,200),far=2.2); ref=[(3.4,0,2.4,-120)]
    if i==6:                                                     # a yard to train: straw titans and targets
        [c_tent(m,-11,z,0,U(r,2,2.8),1.9,2.3,t) for z,t in((-7,CANVAS),(-1,FLAG),(5,CANVAS))]
        for k in range(4):
            x,z,h=3+k*3.2,-9+(k%2)*3,U(r,5,9); m.log((x,-.4,z),(x,h,z),.2,LOG,7); T_=[A(x,h*.4,z),A(x,h*.5,z),A(x,h*.76,z),A(x,h*.85,z)]; c_tube(m,T_,[.55,.85,1.05,.4],8,4,THATCH,1,2.4); c_orb(m,(x,h*.94,z),(.62,.72,.62),(0,0,0),7,3,THATCH,1); [m.log((x,h*q-.06,z),(x,h*q+.06,z),w,ROPE,8,0,1.5,ends=0) for q,w in((.52,.93),(.64,1.02),(.86,.45))]
            [c_tube(m,[A(x+a*.7,h*.75,z),A(x+a*1.5,h*.72,z),A(x+a*2.1,h*.6,z+.1)],[.27,.22,.16],6,3,THATCH,1,2.,1) for a in(1,-1)]; [m.log((x+a*.3,h*.42,z),(x+a*.45,h*.2,z),.24,THATCH,6,0,2.,r2=.2) for a in(1,-1)]; m.box((x,h*.9,z-.55),(.3,.13,.08),FLAG,hit=0,m=1.6)      # a man of straw with a red mark on his neck
        for k in range(3):                                       # round targets of straw on three legs
            x=2+k*4; n_=A(0,math.sin(.21),-math.cos(.21)); c=A(x,1.3,9); [m.log(c+n_*a,c+n_*b,w,t,10,hit,1.8) for a,b,w,t,hit in((-.12,.12,.92,THATCH,0),(.12,.14,.66,CANVAS,0),(.14,.16,.42,FLAG,0),(.16,.18,.17,CANVAS,0))]; m.solid(c,(.75,.75,.13),(12,0,0)); [m.log((x+a*.75,-.05,8.75),(x+a*.12,2.35,9.3),.055,DARK,5,0) for a in(1,-1)]; m.log((x,-.05,10.2),(x,2.35,9.3),.055,DARK,5,0); m.log((x-.62,.42,8.95),(x+.62,.42,8.95),.05,DARK,4,0)
        c_fire(m,-4,1,seats=(100,250)); m.rail((-1,0,-12),(16,0,-12),1.1,2.2); ref=[(-3,0,-7,30),(9,0,4,180)]
    if i==7:                                                     # a kitchen under a roof with long tables
        for x in(-5,0,5): [m.log((x,-.3,z),(x,3,z),.15,LOG,7) for z in(-3.4,3.4)]
        gable(m,-5,5,3,3.4,1.9,CANVAS,.8,rep=2.); m.table(-1,-1.2,3.2,.6); m.table(-1,1.4,3.2,.6); [m.bench(-1,z,3,.17) for z in(-2.2,-.1,.6,2.4)]; m.box((4.2,.5,0),(.5,.5,1.4),STONE,m=1.4,up=1); m.box((3.7,.42,0),(.03,.28,.5),DIRT,hit=0,m=2.); m.kit('embers',3.42,.02,0,0,(.9,.9,.9)); m.box((3.4,.02,0),(.5,.04,.75),STONE,hit=0,m=3.); m.box((4.2,1.03,0),(.6,.05,1.5),STONE,hit=0,m=4.); m.kit('pot',4.2,1.08,-.6); m.log((4.3,1,.6),(4.3,1.45,.6),.3,METAL,10); m.lantern(-2,2.5,0); m.lantern(2,2.5,0); [m.kit(q,x,.85,z,x*50) for q,x,z in(('jug',-3.2,-1.2),('bowl',-2.,1.5),('bread',.4,-1.3),('mug',-.4,1.3),('plate',1.2,1.4))]; c_tent(m,-3,9,80); c_tent(m,5,9,95,2,1.6,2,FLAG); ref=[(-8,0,2,60)]
    if i==8:                                                     # a camp of the wounded that was left behind
        c_tent(m,-6,-2,10); c_tent(m,4,-6,100,2.8,2.4,2.8); V=lambda u,v:A(3.9+4.2*u,.05+1.35*max(0,1-abs(v-.5)*2.6)*u**.8+.09*abs(math.sin(u*9+v*7)),5.6-3.9*v+1.1*u)      # a tent that has come down: one pole still holds up an end
        for a in range(4):
            for b in range(5): Q=[V((a+p)/4,(b+q)/5) for p,q in((0,0),(1,0),(1,1),(0,1))]; [c_face(m,T,CANVAS,(1,0,0),2.6,(0,s_,0)) for T in(Q[:3],[Q[0],Q[2],Q[3]]) for s_ in(1,-1)]
        m.solid((6.3,.3,4.4),(1.6,.3,.9),(0,-15,14)); m.solid((7.3,.5,4.65),(.75,.5,.6),(0,-15,0)); m.log((8.1,-.2,4.75),(8.05,1.5,4.75),.07,LOG,6,0); m.log((3.7,.12,4.1),(8.3,1.38,4.85),.06,LOG,6,0); m.log((8.05,1.45,4.75),(9.3,0,5.),.02,ROPE,3,0); wagon(m,0,7,160,0,2,1); [m.box((x,.1,z),(1,.1,.45),CANVAS,(0,t,0)) for x,z,t in((-1,-1,20),(1.6,0,40),(-2,2.6,5))]; rocks(m,r,6,9,13,.3,.8); m.log((-9,0,5),(-8.2,6.5,5.6),.13,LOG,7); m.banner(-7.6,6,5.7,0,.8,2.6); ref=[(2,0,2.8,-60)]
    for t in range(int(r.integers(2,5))): a=U(r,0,6.28); q=R*U(r,.72,.88); m.torch(math.cos(a)*q,0,math.sin(a)*q)
    a0=U(r,0,6.28); clutter(m,r,[(math.cos(a0+k*1.9)*R*.62,math.sin(a0+k*1.9)*R*.62) for k in range(2)])
    return R+2,ref,[(0,0,R-1)]

@kind(7,2)
def gate(m,r,i):
    W=[11,8,14,10,9,12,7][i]; H=[21,15,17,24,13,11,18][i]
    if i in(0,2,3):
        for a in(1,-1):
            o=b_to(m,a*W,0,0); b_pier(m,H-2*(i==3),3,3.2,.15); m.o,m.r=o; b_lamp(m,a*(W-4.3),4,-a); m.banner(a*W,H*.8,3.,0,1.3,H*.36); [m.log((a*W+x,H*.8,2.3),(a*W+x,H*.8,3.1),.06,DARK,5,0) for x in(-1,1)]
        o=b_to(m,0,H-2*(i==3),0)
        if i==0: b_ring(m,W-2.55,4.6,2.2,2.3,13); m.box((0,7.2,0),(3.1,.26,2.75),STONE,m=3.); m.box((0,7.66,0),(2.3,.22,2.35),STONE,m=3.)
        if i==2:                                                 # its middle fell down: the stones lie under it
            b_ring(m,W-2.55,6,2.,2.3,15,(0,1,2,3,4,13,14),0); m.o,m.r=o
            for q,(x,y,z,w) in enumerate(((-6.2,.85,3.6,(4,24,82)),(-1.6,.8,5.4,(8,-35,3)),(2.6,.6,-5.6,(-6,60,174)),(6.6,.8,4.2,(80,20,0)))): o_=b_to(m,x,y,z); m.r=m.r@euler(*w); b_stone(m,[(-.75,-.95),(-.98,1.),(.98,1.),(.75,-.95)],-2.1+q%2*.8,2.1); m.solid((0,0,.2*(q%2)),(.88,.98,2.1-q%2*.4)); m.o,m.r=o_
            for x,z,h in((1,1,.7),(-1,1,.35),(-1,-1,.9)): m.box((W+x*1.2,H+h/2,z*1.2),(1.15,h/2+.02,1.2),STONE,(0,x*z*3,0),1,3.); m.box((-W-x*1.2,H+h*.4,z*1.2),(1.1,h*.4+.02,1.15),STONE,(0,x*4,0),1,3.)      # what is left of the wall over it
        if i==3: b_span(m,W-2.55,4.4,1.75,6.5,2.35,13); [m.box((a*W,3.25,0),(2.55,3.25,2.35),STONE,m=3.,up=1) for a in(1,-1)]
        m.o,m.r=o
        if i==3: [m.box((0,H+6.45,s*2.55),(W+2.4,.22,.4),STONE,m=3.) for s in(1,-1)]; [m.box((0,H+4.62,s*3.05),(W+2.3,.18,.14),STONE,hit=0,m=3.) for s in(1,-1)]; m.box((0,H+5.4,0),(W+2.6,.9,3),STONE,m=3.); [m.box((x,H+7.1,z),(.8,.8,.7),STONE,m=2.) for x in range(-10,11,4) for z in(2.4,-2.4)]; m.log((0,H+6,0),(0,H+15,0),.18,LOG,7); m.banner(1.5,H+14.6,0,0,1.4,4)
        rocks(m,r,8,5,15)
    if i==1:                                                     # a gate of the scouts, made of logs
        for a in(1,-1):
            for z in(-1.6,1.6): m.log((a*W,-.5,z),(a*W,H,z),.55,LOG,10,1,4.)
            for y in range(2,int(H)-1,3): m.log((a*W,y,-1.6),(a*W,y+2.6,1.6),.14,DARK,5,0)
            for z in(-1.6,1.6): m.box((a*W,.2,z),(.8,.45,.8),STONE,m=1.6); m.log((a*W,H-5.2,z),(a*(W-2.7),H-2.4,z),.16,DARK,6,0)
            for k in range(6): x=a*(W+1.05+k*.95); h=U(r,5.2,6.6); m.log((x,-.4,0),(x,h,0),.47,LOG,7,1,5.,ends=0); m.log((x,h-.02,0),(x,h+1.15,0),.47,DARK,7,0,4.,.04,ends=0)      # stakes side by side, sharpened
            for y in(1.5,4.4): m.log((a*(W-.2),y,-.56),(a*(W+6.2),y,-.56),.13,DARK,6,0)
            o=b_to(m,a*(W-2.95),0,3.5,a*38)                              # a door of upright boards on iron hinges
            for k in range(6): m.box(((k-2.5)*1.02,4.2+.07*math.sin(k*4.1),.03*(k%2)),(.49,3.95,.08),PLANK,hit=0,m=2.4,up=1)
            for y in(1.15,4.2,7.25): m.box((0,y,-.17),(3.02,.2,.09),DARK,hit=0,m=2.4); m.box((a*1.15,y,.14),(1.95,.075,.03),METAL,hit=0,m=1.6); m.log((a*3.08,y-.2,.05),(a*3.08,y+.2,.05),.09,METAL,6,0); m.log((a*3.05,y,.05),(a*3.45,y,-.1),.06,METAL,4,0)
            for y in(1.15,4.2): m.log((a*2.8,y+.15,-.17),(-a*2.8,y+2.9,-.17),.1,DARK,4,0)
            m.box((-a*2.6,4.2,.16),(.1,.3,.04),METAL,hit=0,m=1.); m.log((-a*2.6,4.1,.2),(-a*2.6,3.75,.24),.05,METAL,4,0); m.solid((0,4.25,0),(3.1,4.1,.18)); m.o,m.r=o; m.banner(a*(W-2.3),H-2.6,1.9,0,1,4.4)
        m.box((0,H-2.2,0),(W+1.2,.14,2.1),PLANK,m=2.2); m.rail((-W,H-2.1,2),(W,H-2.1,2)); m.rail((-W,H-2.1,-2),(W-2.25,H-2.1,-2)); m.rail((W-.95,H-2.1,-2),(W,H-2.1,-2)); gable(m,-W,W,H+.2,1.9,1.7,SHINGLE,.7); b_gab(m,-W,W,H+.2,1.9,1.7,.7,0,8,(1.55,),(-W,0,W)); b_ladder(m,W-1.6,0,H-2.06,-2.9,-2.2,[(H-2.7,-1.7)])
        for z in(-1.6,1.6): m.log((-W-1.1,H-2.52,z),(W+1.1,H-2.52,z),.2,DARK,7,0); m.log((0,H-2.1,z),(0,H+.1,z),.13,LOG,6)      # beams from post to post carry the walk; one more post under the roof
        for x in np.linspace(-W+1.3,W-1.3,6): m.log((x,H-2.42,-2),(x,H-2.42,2),.1,DARK,5,0)
        clutter(m,r,[(-4,0)],H-2.06)
    if i==4:                                                     # a stone that lies on two others, much too big for people
        b_rough(m,(-W,H/2-.5,0),(3.4,H/2+.6,3),(3,12,2),1); b_rough(m,(W,H/2-1,1),(3,H/2+.8,3.4),(-4,-20,-3),2); b_rough(m,(0,H+1,.4),(W+5,1.9,4),(1,4,-3),3); b_rough(m,(W+7,1.2,-5),(3,1.6,2.2),(12,30,8),4)
        for a,h in((1,H-1.35),(-1,H-.6)): b_rough(m,(a*(W-1.2),h,1.8),(1.4,.55,1.),(0,a*25,0),5+a,3.6)      # smaller stones wedged in under the big one
        rocks(m,r,7,6,14,.5,1.6)
    if i==5:                                                     # a tunnel under a heap of stone
        for z in(-6,-3,0,3,6): e=abs(z)==6; o=b_to(m,0,3.2,z); b_ring(m,4.3,3.95,2.3 if e else 1.9,1.6 if e else 1.5,11 if e else 9,None,e); m.o,m.r=o      # the ends stand out, with a keystone
        for a in(1,-1):
            m.box((a*5.5,1.4,0),(1.3,1.8,7.4),STONE,m=3.,up=1); m.box((a*4.25,3.12,0),(.22,.16,7.5),STONE,hit=0,m=3.); b_rough(m,(a*8.4,3.2,0),(2.3,3.6,6.8),(0,a*3,a*16),6+a,3.4)
            for z in(-6,6): m.box((a*5.45,1.5,z),(1.6,1.72,1.62),STONE,m=3.); m.box((a*5.45,.25,z),(1.8,.55,1.85),STONE,m=3.)
            b_rough(m,(a*4.6,7.7,a*2.4),(1.5,1.2,2.3),(8,a*20,a*-30),9+a,3.4)
        m.box((0,.02,0),(4.2,.06,7),DIRT,m=3.); [m.torch(a*3.8,0,z) for a in(1,-1) for z in(-5,5)]; rocks(m,r,14,9.5,14,.7,1.9)
    if i==6:                                                     # two towers, an arch with a portcullis that is up, and a walk over it from tower to tower
        for a in(1,-1):
            roundwall(m,r,a*W,0,2.9,H+1.25,10,(),0); cone(m,a*W,H+1.05,0,4.3,5,SHINGLE,10); b_hips(m,a*W,H+1.05,0,4.3,5,10); m.log((a*W,H+5.8,0),(a*W,H+7,0),.08,METAL,5,0,r2=.02); m.banner(a*W,H-3,3.75,0,.9,6)
            for k in range(10): q=k*math.pi/5; w=lambda R,y:(a*W+math.cos(q)*R,y,math.sin(q)*R); m.box(w(3.05,.35),(.8,.75,1.25),STONE,(0,-math.degrees(q),0),0,2.6,skip='y-'); m.box(w(3.02,H*.62+.05),(.75,.16,1.23),STONE,(0,-math.degrees(q),0),0,2.6)      # a foot of larger stones, a band at the height of the walk
            for k,y,d in((3 if a>0 else 2,0,1),(5 if a>0 else 0,H*.62+.3,0),(1,6.4,2),(4,8,2),(2 if a>0 else 3,14.2,2),(7,5.5,2),(8,13.8,2)):
                q=k*math.pi/5; o=b_to(m,a*W+math.cos(q)*3.65,y,math.sin(q)*3.65,90-math.degrees(q)); b_door(m,d) if d<2 else b_slit(m,0); m.o,m.r=o
            m.box((a*3.42,H*.31-.15,0),(.47,H*.31-.15,1.7),STONE,m=2.6,up=1); m.box((a*3.35,.35,0),(.68,.7,1.95),STONE,m=2.6); m.box((a*3.3,5.85,0),(.6,.17,1.9),STONE,hit=0,m=2.6)
            [m.box((x,H*.62+2.55,s*1.7),(.5,.38,.27),STONE,m=2.) for x in(a*.95,a*2.85) for s in(1,-1)]
        o=b_to(m,0,6.,0); b_span(m,2.95,2.4,.9,H*.62-6.25,1.7,9,rep=2.6); m.o,m.r=o
        for x in np.linspace(-2.6,2.6,7): m.log((x,5.95,0),(x,8.7,0),.09,DARK,4,0,ends=0); m.log((x,6,0),(x,5.6,0),.09,METAL,4,0,r2=.01,ends=0)
        [m.box((0,y,.0),(2.95,.09,.13),DARK,hit=0,m=2.) for y in(6.4,7.3,8.2)]; m.solid((0,7.2,0),(2.9,1.4,.1))
        m.box((0,H*.62,0),(W-3,.3,1.8),STONE,m=2.6); m.box((0,H*.62+1.2,1.7),(W-3,1,.25),STONE,m=2.6,up=1); m.box((0,H*.62+1.2,-1.7),(W-3,1,.25),STONE,m=2.6,up=1)
    ref=[(3.2,H-2.06,.9,180)] if i==1 else [(-3,0,2,90)] if i==5 else [(-2,H*.62+.3,-.9,0)] if i==6 else [(W-4.6,0,-2.6,-60)] if i in(2,4) else []
    return W+8,ref,[(W,0,5.4),(-W,0,5.4)]+([(0,0,9)] if i==5 else [])

@kind(5)
def hollow(m,r,i):
    n=[14,12,16,10,14][i]; L=[46,30,62,24,38][i]; R=[6.4,8.2,5.2,5.6,7.2][i]; seg=round(L/5); bend=[0,.012,-.007,0,.011][i]; tilt=[0,0,0,.42,0][i]; holes=[(2,3,3,4),(1,2,1,2),(3,5,6,7),(0,0,9,9),(9,10,2,3)][i]; th=R*.17
    g=lambda z,T:T*(1+.13*math.sin(z*.13+1+i))*(1-.14*(z+L/2)/L)
    C=lambda z:A(bend*z*z,R*.77+(z+L/2)*tilt if tilt else g(z,R-th)*.985-.1,z)      # its floor lies on the ground
    away=lambda k,q:holes[0]<=k<=holes[1] and holes[2]<=q<=holes[3] or i==1 and q==seg-1 and k%3==0 or i==4 and q==0 and k%4<2      # holes and torn ends
    gg=lambda T,k,z:g(z,T)*(1+(T==R)*(.035 if k%2 else -.02)*(1+.5*math.sin(k*2.3+z*.35)))      # the bark stands up in ridges
    def rim(Q,out):
        T_=[(.2,.2),(.2,.8),(.8,.8),(.8,.2)]
        if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),out)<0: Q.reverse(); T_.reverse()
        m.face(Q,T_,DARK)
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2
        for q in range(seg):
            z0,z1=-L/2+L*q/seg,-L/2+L*(q+1)/seg
            if away(k,q): continue
            for b,k2,o,kk in((a0,k-1,1,k),(a1,k+1,-1,k+1)):      # an edge at the side
                if away(k2%n,q): z2=(z0+z1)/2; e=[C(z)+A(math.cos(b)*gg(T,kk,z),math.sin(b)*gg(T,kk,z),0) for T,z in((R-th,z0),(R,z0),(R,z1),(R-th,z1))]; rim(e,A(math.sin(b),-math.cos(b),0)*o)
            for z,q2,o in((z0,q-1,-1),(z1,q+1,1)):               # an edge along the way
                if q2 in(-1,seg) or away(k,q2): rim([C(z)+A(math.cos(b)*gg(T,kk,z),math.sin(b)*gg(T,kk,z),0) for b,T,kk in((a0,R-th,k),(a0,R,k),(a1,R,k+1),(a1,R-th,k+1))],A(0,0,o))
            for T,sg,t in((R,1,LOG),(R-th,-1,DARK)):
                Q=[C(z)+A(math.cos(b)*gg(T,kk,z),math.sin(b)*gg(T,kk,z),0) for b,z,kk in((a0,z0,k),(a0,z1,k),(a1,z1,k+1),(a1,z0,k+1))]; T_=[(0,(k%3)/3),(1,(k%3)/3),(1,(k%3+1)/3),(0,(k%3+1)/3)]; N=[A(math.cos(b)*sg,math.sin(b)*sg,0) for b in(a0,a0,a1,a1)]
                if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),A(math.cos(am),math.sin(am),0)*sg)<0: Q.reverse(); T_.reverse(); N.reverse()
                m.face(Q,T_,t,None if sg>0 else N)
            zc=(z0+z1)/2; Rm=(g(zc,R)-th/2)*math.cos(math.pi/n); c=C(zc); d=C(z1)-C(z0); m.solid(c+A(math.cos(am)*Rm,math.sin(am)*Rm,0),(th/2,Rm*math.tan(math.pi/n)+.05,np.linalg.norm(d)/2),(-math.degrees(math.atan2(d[1],math.hypot(d[0],d[2]))),math.degrees(math.atan2(d[0],d[2])),math.degrees(am)))
    if not tilt:
        for q in range(4): z=-L/2+L*(q+.5)/4; c=C(z); m.box((c[0],-.1,z),(R*.5,.25,L/8+.1),DIRT,m=3.)
    c=C(0); rr=np.random.default_rng(77+i)
    for j,(a,z) in enumerate([(1,-L*.13),(-1,L*.2),(1,L*.33)][:2+(i%2)]):      # a broken branch begins in the trunk where the trunk is, also when it leans
        p,e=C(z)+A(a*g(z,R)*.72,g(z,R)*.52,0),C(z)+A(a*R*1.62,R*(1.2+.25*j)+c[1]-C(z)[1],z*.35); L_=c_tube(m,[p,(p+e)/2+A(a*R*.14,-R*.1,z*.02),e],[R*.2,R*.13,R*.1],7,4,LOG,1,4.); [m.log(e-(e-p)*.06,e+(e-p)*q+A(0,w*R*.1,v*R*.12),R*.045,DARK,4,0,3.,r2=.03) for q,w,v in((.16,1,.4),(.1,-.4,-.5))]; d=A(rr.uniform(-.6,.6),.8,rr.uniform(-.7,.7))*R*.42; c_tube(m,[L_[2],L_[2]+d*.6+(e-p)*.1,L_[2]+d+(e-p)*.32],[R*.06,R*.04,.03],4,2,LOG,0,3.,0)
    for q0,z,s_ in((0,-L/2,-1),(seg-1,L/2,1)):                   # splinters where the trunk has broken off
        for k in range(n):
            if away(k,q0): continue
            a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; f=lambda b,T,z:C(z)+A(math.cos(b)*T,math.sin(b)*T,0); P=[f(a0,g(z,R-th),z),f(a0,gg(R,k,z),z),f(a1,gg(R,k+1,z),z),f(a1,g(z,R-th),z)]; w=z+s_*float(rr.uniform(.2,.95)); t=f(a0+(a1-a0)*float(rr.uniform(.25,.75)),g(z,R-th*float(rr.uniform(.15,.6))),w); o=A(math.cos((a0+a1)/2),math.sin((a0+a1)/2),0)
            for Q,x,u in(([P[1],P[2]],LOG,o),([P[0],P[3]],DARK,-o),([P[0],P[1]],DARK,A(math.sin(a0),-math.cos(a0),0)),([P[2],P[3]],DARK,A(-math.sin(a1),math.cos(a1),0))): c_face(m,Q+[t],x,(0,0,1),3.,u+A(0,0,s_*.15))
    for k in range(5+i%2):                                       # moss on its back, and the scars of old branches
        z=-L/2+L*(k+.6)/(6+i%2)+float(rr.uniform(-1.5,1.5)); b=math.pi/2+float(rr.uniform(-.75,.75)); q=min(seg-1,int((z+L/2)/L*seg)); kk=int(b/2/math.pi*n)%n
        if not away(kk,q): s_=float(rr.uniform(1.,1.9)); m.kit('crown%d'%(k%3),*(C(z)+A(math.cos(b)*g(z,R)*1.0,math.sin(b)*g(z,R)*1.0,0)),0,(s_*.9,.22+s_*.06,s_*1.3),rot=(-22.8 if tilt else 0,0,math.degrees(b)-90))
        b=float(rr.uniform(-.3,3.4)); kk=int(b/2/math.pi*n)%n; d=A(math.cos(b),math.sin(b),.12)
        if not away(kk,q): o=C(z)+A(d[0],d[1],0)*g(z,R)*.96; w=float(rr.uniform(.35,.7)); m.log(o-d*.2,o+d*w*.75,w*1.25,LOG,7,0,3.,r2=w)
    if i==0: m.torch(-2.6,.1,-14); m.torch(2.6,.1,14); m.crate(2.6,.1,7,.5,15)
    if i==1: m.box((0,R*.8,2),(R*.75,.12,5),PLANK,m=2.2); m.table(0,-8,1,.5,y=.15); m.lantern(0,1.17,-8); ladder(m,2,0,R*.8+.1,-3.6,-3)
    if i==2: [m.box((C(z)[0],max(C(z_)[1]+g(z_,R) for z_ in np.linspace(z-3,z+3,7))-.04,z),(1.1,.1,3),PLANK) for z in(-20,-8,16)]; [m.torch(C(z)[0]+2,.1,z) for z in(-24,0,24)]      # each plank lies on the back of the trunk where it is highest there
    if i==3: m.log((0,-.5,-L/2-5),(0,4.6,-L/2-5),R*1.05,LOG,14,1,3.,R*.85); [c_tube(m,[A(math.cos(a)*R*.85,2.1,-L/2-5+math.sin(a)*R*.85),A(math.cos(a+.08)*R*1.18,.75,-L/2-5+math.sin(a+.08)*R*1.18),A(math.cos(a+.2)*R*1.45,.35,-L/2-5+math.sin(a+.2)*R*1.45),A(math.cos(a+.1)*R*1.72,-.35,-L/2-5+math.sin(a+.1)*R*1.72)],[1.05,.8,.5,.15],7,6,LOG,1,3.,0) for a in(.4,1.75,2.8,4,5.2)]; [c_stone(m,rr,(math.cos(a)*R*.72,4.2,-L/2-5+math.sin(a)*R*.72),(.55,.95),h_,(math.sin(a)*8,-math.degrees(a),-math.cos(a)*8),4,1,.35,3.,LOG,h_>1.4,top=.3) for a,h_ in((3.1,1.),(3.7,1.9),(4.3,2.4),(4.9,1.5),(5.5,1.1))]; [m.solid((0,2.05,-L/2-5),(R*.87,2.5,R*.34),(0,a,0)) for a in(0,45,90,135)]; c_moss(m,(1.6,4.65,-L/2-6),1.6); [m.log((a*3,-.4,L*.36),(a*2.2,C(L*.36)[1]-R*.7,L*.36),.45,LOG,8,1,4.) for a in(1,-1)]
    if i==4: clutter(m,r,[(C(-10)[0]+2,-10),(C(8)[0]-2,8)],.15); [m.log((C(z)[0]-R*.5,R*1.35,z),(C(z)[0]+R*.5,R*1.35,z),.07,ROPE,5,0) for z in(-6,0,6)]; m.lantern(C(0)[0],R*1.1,0)
    ref=[(C(2)[0]-R*.42,.15,2,90)] if not tilt else [(7.5,0,-L/2-3,-70)]
    return L/2+4,ref,[(C(z)[0],z,R+1.6) for z in np.linspace(-L/2+3,L/2-3,max(3,round(L/8)))]+([(0,-L/2-5,9)] if tilt else [])

@kind(18,7)
def post(m,r,i):
    ref=(0,.1,-.3,0); lamp=(0,2.1,.4)                            # every floor is at least .1 high: settle() lifts lower ones off their sides
    if i==0: [m.log((a*1.5,-.3,b*1.2),(a*1.5,2.5+(b<0)*.5,b*1.2),.1,LOG,6) for a in(1,-1) for b in(1,-1)]; m.slab((-2,2.4,1.8),(4,0,0),(0,.75,-3.4),.12,SHINGLE,DARK,2.); m.box((0,-.02,0),(1.9,.12,1.6),PLANK,m=2.); m.box((0,1.2,-1.2),(1.5,1,.05),DARK,m=2.); b_lean(m,-1.85,1.85,1.74,2.41,-1.55,3.14,4,(1.2,-1.2),th=.07); b_feet(m,1.5,1.2); [m.log((a*1.5,1.05,-1.2),(a*1.5,1.05,1.2),.06,LOG,5) for a in(1,-1)]; [m.log((a*1.5,1.75,1.2),(a*.95,2.27,1.2),.05,DARK,4,0) for a in(1,-1)]; [m.box((0,y,-1.13),(1.6,.07,.04),DARK,hit=0) for y in(.35,2.05)]
    if i==1: b_feet(m,2,1.7,.08); b_gab(m,-2,2,2.7,1.7,1.3,.6,0,5,(1.7,),(-2,2),.055); [m.log((a*2,1.85,b*1.7),(a*2,2.45,b*1.1),.06,DARK,4,0) for a in(1,-1) for b in(1,-1)]; [m.log((a*2,1.85,b*1.7),(a*1.4,2.45,b*1.7),.06,DARK,4,0) for a in(1,-1) for b in(1,-1)]; [m.log((a*2,.95,-1.7),(a*2,.95,1.7),.07,LOG,5) for a in(1,-1)]
    if i==1: [m.log((a*2,-.3,b*1.7),(a*2,2.7,b*1.7),.13,LOG,7) for a in(1,-1) for b in(1,-1)]; gable(m,-2,2,2.7,1.7,1.3,THATCH,.6,rep=1.8); m.box((0,-.02,0),(2.4,.12,2.1),STONE,m=2.); lamp=(0,2.7,0)
    if i==2: [m.log((a*2.2,-.3,-1.6),(a*2.2,3.2,-1.6),.09,LOG,6) for a in(1,-1)]; [m.log((a*2.4,-.3,2),(a*2.4,2.1,2),.09,LOG,6) for a in(1,-1)]; m.slab((-2.6,2.1,2.1),(5.2,0,0),(0,1.1,-3.8),.05,FLAG,CANVAS,1.8); b_lean(m,-2.45,2.45,2.05,2.11,-1.65,3.19,4,(1.98,-1.6),.045,.04); [m.box((-2.27+k*.65,1.99-.03*(k%2),2.12),(.31,.15,.012),CANVAS if k%2 else FLAG,hit=0,m=1.8) for k in range(8)]; m.box((0,0,0),(2.1,.1,1.4),PLANK,m=2.); m.log((-2.2,1.,-1.6),(2.2,1.,-1.6),.06,LOG,5); [m.log((a*2.4,2.1,2),(a*3.6,0,3.4),.02,ROPE,4,0) for a in(1,-1)]
    if i==3: m.box((0,1.5,-1.3),(1.9,1.9,.45),STONE,m=1.8,up=1); [m.box((a*1.6,1.3,-.2),(.35,1.6,.9),STONE,m=1.8,up=1) for a in(1,-1)]; gable(m,-1.9,1.9,3,1.6,1.1,STONE,.3,-.3); b_gab(m,-1.9,1.9,3,1.6,1.1,.3,-.3,5,(1.15,),(),.055); [m.point(a*1.6,2.9,-.3,1.5,1.0,.1,STONE,1.8) for a in(1,-1)]; [m.box((a*(1.6-.06*(k%2)),.3+k*.52,.62-.08*(k%2)),(.42+.05*(k%2),.255,.2+.1*(k%2)),STONE,hit=0,m=1.4,skip='z-') for a in(1,-1) for k in range(5)]; m.box((0,2.75,.62),(1.98,.14,.16),DARK,m=2.); m.box((0,.95,-.72),(1.25,.05,.17),PLANK,m=2.); m.box((0,-.02,.2),(2.2,.12,1.7),STONE,m=2.); lamp=(0,2.7,-.2)
    if i==4: wagon(m,0,-1.9,0,2); ref=(.4,0,.3,0); lamp=(-2.6,1.9,-1); m.crate(-2,0,.2,.4,20)
    if i==5:                                                     # inside a huge stump
        N=14; an=lambda k:math.pi/2+.36+(2*math.pi-.72)*k/N; h=lambda k:3.45+.8*math.sin(k*2.3)+.35*math.sin(k*5.1); p_=lambda k,R,y:A(math.cos(an(k))*R,y,math.sin(an(k))*R); rb=lambda k:3.05+.28*math.sin(k*2.6); rm=lambda k:2.62+.12*math.sin(k*2.6); m.k+=1
        def q4(P,U_,tile,out): f=np.dot(np.cross(P[1]-P[0],P[2]-P[0]),out)>0; m.face(P if f else P[::-1],U_ if f else U_[::-1],tile)
        for k in range(N):                                       # bark outside, wide at the foot; bare wood inside; the top broken off
            o=p_(k+.5,1,0); v=k%3/3; W=lambda y0,y1,y2,y3:[(y0/4.8,v),(y1/4.8,v),(y2/4.8,v+.33),(y3/4.8,v+.33)]; a,b=k,k+1
            q4([p_(a,rb(a),-.3),p_(a,rm(a),1.),p_(b,rm(b),1.),p_(b,rb(b),-.3)],W(0,1.3,1.3,0),LOG,o); q4([p_(a,rm(a),1.),p_(a,2.5,h(a)),p_(b,2.5,h(b)),p_(b,rm(b),1.)],W(1.3,h(a),h(b),1.3),LOG,o)
            q4([p_(a,2.12,-.2),p_(a,2.2,h(a)-.12),p_(b,2.2,h(b)-.12),p_(b,2.12,-.2)],W(0,h(a),h(b),0),DARK,-o); q4([p_(a,2.2,h(a)-.12),p_(a,2.5,h(a)),p_(b,2.5,h(b)),p_(b,2.2,h(b)-.12)],[(0,0),(.2,0),(.2,.6),(0,.6)],PLANK,A(0,1,0))
            y=min(h(a),h(b)); w=an(k+.5); m.solid((math.cos(w)*2.38,y/2-.1,math.sin(w)*2.38),(.26,y/2+.1,.6),(0,-math.degrees(w),0))
        for k,s in((0,-1),(N,1)): a=k; t=A(-math.sin(an(k)),0,math.cos(an(k)))*s; q4([p_(a,2.12,-.3),p_(a,2.2,h(a)-.12),p_(a,2.5,h(a)),p_(a,rm(a),1.)],[(0,.1),(.8,.1),(.8,.4),(.2,.5)],PLANK,t); q4([p_(a,2.12,-.3),p_(a,rm(a),1.),p_(a,rb(a),-.3)],[(0,.1),(.3,.5),(0,.7)],PLANK,t)
        m.k+=1
        for k in range(1,N,2): w=an(k+.2*math.sin(k)); f=lambda R,y,d=0.:(math.cos(w+d)*R,y,math.sin(w+d)*R); d=.12*math.sin(k*3.); m.log(f(2.45,.62),f(3.7,.12,d),.46,LOG,7,1,3.,.3,ends=0); m.log(f(3.66,.14,d),f(4.75,-.3,d*2.5),.3,LOG,6,0,3.,.08,ends=0)      # roots
        m.log((0,-.25,0),(0,.04,0),2.2,LOG,14,0); m.log((-2.35,2.62,.3),(2.35,2.62,.3),.1,DARK,6,0)
        lamp=(0,2.12,.3); ref=(0,.04,-.9,0)
    if i==6: m.wall(-2,-1.8,2,-1.8,2.8,(),.13); m.wall(-2,-1.8,-2,1.8,2.8,((1.2,2.4,.9,1.8),),.13); m.wall(2,-1.8,2,1.8,2.8,(),.13); m.wall(-2,1.8,2,1.8,2.8,((1.1,2.9,0,2.45),),.13); gable(m,-2,2,2.85,1.8,1.4,SHINGLE,.4,0,1,1.8); b_gab(m,-2,2,2.85,1.8,1.4,.4,0,5,(),(),.05); m.log((-2.1,2.72,.4),(2.1,2.72,.4),.09,DARK,6,0); m.kit('door',-.84,.05,1.98,-105,(1.12,1.04,1)); m.solid((-1.06,1.2,2.79),(.05,1.15,.82),(0,-15,0)); m.box((.05,-.05,2.35),(1.,.12,.4),STONE,m=1.6); m.box((0,.02,0),(2,.08,1.8),PLANK,m=2.); m.room(0,.06,.9,1,'hut'); lamp=(0,2.4,.4)
    if i==7:                                                     # like a big mushroom: a round roof on one thick stem, with ribs under it
        m.log((0,-.3,-1),(0,.7,-1),.44,LOG,9,1,3.,.27,ends=0); m.log((0,.7,-1),(0,2.5,-1),.27,LOG,9,1,3.,.24,ends=0); m.log((0,2.5,-1),(0,3.1,-1),.24,LOG,9,0,3.,.55,ends=0)
        b_turned(m,0,2.6,-1,[(2.7,0),(2.66,.4),(2.12,.98),(1.15,1.38),(0,1.52)],12,THATCH); b_turned(m,0,2.6,-1,[(.3,.42),(2.7,0)],12,CANVAS); [m.solid((0,y,-1),(q,h_,q),(0,t,0)) for t in(0,45) for y,q,h_ in((2.85,1.85,.22),(3.45,1.35,.35))]
        for k in range(12): q=k*math.pi/6; m.log((math.cos(q)*.22,2.6,math.sin(q)*.22-1),(math.cos(q)*2.62,2.57,math.sin(q)*2.62-1),.05,DARK,4,0,4.,ends=0); q+=math.pi/12; m.log((math.cos(q-.26)*2.68,2.6,math.sin(q-.26)*2.68-1),(math.cos(q+.26)*2.68,2.6,math.sin(q+.26)*2.68-1),.07,DARK,4,0,ends=0)
        platform_ring(m,0,.1,-1,.2,2.4,10,(),PLANK,0); ref=(.9,.1,-.3,20); lamp=(-.6,2.2,-.4)
    if i==8: b_rough(m,(-2.2,1.55,-1),(1.25,2.1,1.6),(4,20,6),1,2.8,.34); b_rough(m,(2.2,1.4,-1.2),(1.1,2.,1.5),(-5,-15,-8),2,2.8,.34); b_rough(m,(0,3.6,-1),(3.6,.75,2.2),(6,8,3),3,2.8,.36); b_rough(m,(0,1.2,-2.5),(1.5,1.5,.45),(-8,3,4),5,2.8,.34); b_rough(m,(0,-.1,-.6),(1.7,.16,1.5),(0,4,0),4,2.8,.3); ref=(0,.05,-.6,0); lamp=(0,2.7,-.4); rocks(m,r,5,3.4,5,.3,.7)
    if i==9:                                                     # a stall
        m.box((0,.5,.9),(2.2,.5,.35),PLANK,m=1.6,up=1); m.box((0,.98,.92),(2.35,.045,.5),DARK,m=2.); b_lean(m,-2.42,2.42,1.62,2.565,-1.62,3.185,5,(1.2,-1.4),.045,.03); [m.box((-2.19+k*.625,2.42-.03*(k%2),1.72),(.3,.14,.012),FLAG if k%2 else CANVAS,hit=0,m=1.4) for k in range(8)]; m.box((0,.01,-.3),(2.3,.09,1.3),PLANK,m=2.); m.log((-2.2,1.1,-1.4),(2.2,1.1,-1.4),.06,LOG,5); [m.log((a*2.2,-.3,z),(a*2.2,2.6+(z<0)*.4,z),.08,LOG,6) for a in(1,-1) for z in(1.2,-1.4)]; [m.slab((x,2.55,1.7),(.62,0,0),(0,.65,-3.4),.04,FLAG if k%2 else CANVAS,CANVAS,1.4) for k,x in enumerate(np.linspace(-2.5,1.88,8))]; [m.crate(-1.6+k*.8,1.0,.9,.2,k*15) for k in range(3)]; ref=(1.1,.1,-.7,20); m.barrel(-1.6,0,-.8)
    if i==10:                                                    # up on legs
        frame(m,6,2.4,1.9,2.6,steps=3,rl=.2); m.box((0,5.9,0),(2.7,.1,2.7),PLANK,m=2.2); [m.rail(a,b) for a,b in(((-2.7,6,-2.7),(2.7,6,-2.7)),((2.7,6,-2.7),(2.7,6,2.7)),((-2.7,6,2.7),(-2.7,6,-2.7)),((-2.7,6,2.7),(-.6,6,2.7)),((.6,6,2.7),(2.7,6,2.7)))]; gable(m,-2.2,2.2,8.4,2.2,1.4,DARK,.7); b_gab(m,-2.2,2.2,8.4,2.2,1.4,.7,0,5,(1.9,),(-1.9,1.9),.055); b_ladder(m,0,0,6,3.4,2.86); [m.log((-2.7,5.72,z),(2.7,5.72,z),.09,DARK,5,0) for z in(-2.3,-.8,.8,2.3)]; [m.log((a*2.,4.7,b*2.),(a*2.6,5.7,b*2.6),.07,DARK,4,0) for a in(1,-1) for b in(1,-1)]; ref=(1.2,6,-1.6,-20); lamp=(0,8.2,.5)
    if i==11:                                                    # a barrel as big as a room, on its side
        for k in range(14):
            q=2*math.pi*(k+.5)/14; m.box((math.cos(q)*1.9,1.75+math.sin(q)*1.9,-.6),(.07,1.9*math.tan(math.pi/14)+.03,1.9),PLANK,(0,0,math.degrees(q)),1,2.)
            for z in(-2.2,-.6,1.): m.box((math.cos(q)*1.99,1.75+math.sin(q)*1.99,z),(.04,2.*math.tan(math.pi/14)+.03,.12),METAL,(0,0,math.degrees(q)),0)
        m.box((0,1.75,-2.35),(1.75,1.75,.07),DARK,m=2.); m.box((0,.12,-.6),(1.1,.1,1.8),PLANK,m=2.); [m.box((a*1.5,.15,z),(.6,.35,.2),DARK) for a in(1,-1) for z in(-1.9,.7)]; ref=(0,.22,-1.5,0); lamp=(0,2.9,-.2); m.box((0,-.02,1.75),(.8,.14,.35),STONE,m=1.6)
        for s in(1,-1): m.box((s*.85,1.75,-2.2),(.07,1.5,.06),DARK,hit=0,m=2.,up=1)                                      # laths across the bottom of the barrel
        for k in range(14): q=2*math.pi*(k+.5)/14; m.box((math.cos(q)*1.88,1.75+math.sin(q)*1.88,1.31),(.14,1.9*math.tan(math.pi/14)+.03,.05),DARK,(0,0,math.degrees(q)),0,1.6)      # its rim
    if i==12: [m.log((a*2.6,-.4,z),(-a*.5,4.4,z),.22,LOG,8) for a in(1,-1) for z in(1.6,-1.8)]; [m.slab((0,3.9,-2.1),(0,0,4),(a*2.1,-3.5,0),.08,DARK if a>0 else THATCH,DARK,2.) for a in(1,-1)]; lamp=(0,3.1,.6); ref=(0,.1,-.8,0); m.log((0,3.74,-2.3),(0,3.74,2.1),.11,LOG,6); m.box((0,0,-.1),(1.75,.1,1.8),PLANK,m=2.); [m.log((-1.15,2.25,z),(1.15,2.25,z),.08,DARK,6) for z in(1.6,-1.8)]
    if i==12:
        for a in(1,-1): [m.log((a*(2.1*t-.13),3.9-3.5*t-.1,-2),(a*(2.1*t-.13),3.9-3.5*t-.1,1.8),.055,DARK,4,0) for t in(.3,.62,.92)]
        m.k+=1; [b_flat(m,[(-1.95,.02,-1.72+g*.03),(1.95,.02,-1.72+g*.03),(0,3.5,-1.72+g*.03)],PLANK,(0,0,g),2.) for g in(1,-1)]; m.k+=1; [m.solid((0,.4+k*.75,-1.72),(1.7-k*.42,.38,.05)) for k in range(4)]      # closed at the back
    if i==13: well(m,-1.9,-.6,THATCH); m.log((2.3,2.2,-1.2),(1.7,2.78,-.87),.05,DARK,4,0); [m.box((1.2+x,.0,-.2+z),(hx,.12,hz),STONE,m=1.4) for x,z,hx,hz in((1.4,0,.12,1.5),(-1.4,0,.12,1.5),(0,1.4,1.4,.12),(0,-1.4,1.4,.12))]; m.box((2.3,.1,-1.2),(.2,.2,.2),STONE,m=1.6); m.box((1.2,0,-.2),(1.4,.1,1.4),STONE,m=2.); m.log((2.3,0,-1.2),(2.3,2.9,-1.2),.09,LOG,6); m.log((2.3,2.8,-1.2),(1.2,2.8,-.6),.06,DARK,5,0); ref=(1.2,.08,-.4,0); lamp=(1.2,2.25,-.6)
    if i==14:                                                    # a boat, upside down on trestles
        for k in range(8):
            z0,z1=-3+k*.75,-3+(k+1)*.75; f=lambda z:1.5*(1-(z/3.2)**2)**.6 if abs(z)<3.2 else .05
            for a in(1,-1):
                for (u0,y0),(u1,y1) in(((1,2.1),(.75,2.75)),((.75,2.75),(0,3.1))): Q=[(a*f(z0)*u0,y0,z0),(a*f(z0)*u1,y1,z0),(a*f(z1)*u1,y1,z1),(a*f(z1)*u0,y0,z1)]; T=[(0,0),(0,1),(.4,1),(.4,0)]; m.face(Q,T,PLANK); m.face(back(Q),back(T),DARK)
        for a in(1,-1):
            for z in np.arange(-2.25,2.5,.9): g=f(z)-.05; m.log((a*g,2.06,z),(a*g*.75,2.71,z),.045,DARK,4,0); m.log((a*g*.75,2.71,z),(0,3.05,z),.045,DARK,4,0)      # ribs
            for k in range(8): z0,z1=-3+k*.75,-3+(k+1)*.75; m.log((a*f(z0),2.1,z0),(a*f(z1),2.1,z1),.065,DARK,4,0,ends=0); m.log((a*f(z0)*.755,2.76,z0),(a*f(z1)*.755,2.76,z1),.035,DARK,3,0,ends=0)      # the edge of the boat and the seam of its boards
        for s in(1,-1): m.log((0,3.2,s*2.95),(0,2.0,s*3.12),.09,DARK,6,0); m.box((0,2.2,s*1.1),(1.28,.035,.16),PLANK,hit=0,m=2.)      # stem and stern, two seats
        for z in(-1.7,1.7): m.log((-1.45,2.03,z),(1.45,2.03,z),.085,LOG,6,0); [m.log((a*1.27,.35+(a>0)*1.2,z),(-a*1.2,.35+(a<0)*1.2,z),.05,DARK,4) for a in(1,)] if z<0 else None; [m.log((a*1.17,1.4,z),(a*.6,1.98,z),.05,DARK,4,0) for a in(1,-1)]
        b_feet(m,1.27,1.7); m.box((0,0,0),(1.1,.1,1.6),PLANK,m=2.); m.log((0,3.12,-3),(0,3.12,3),.08,DARK,6,0); m.solid((0,2.7,0),(1.1,.35,2.6)); [m.log((a*1.3,-.3,z),(a*1.1,2.2,z),.09,LOG,6) for a in(1,-1) for z in(-1.7,1.7)]; lamp=(0,2.3,.8); ref=(0,.1,-.4,0)
    if i==15:                                                    # between two walls of firewood
        for a in(1,-1): [m.log((a*2-.5,.18+q*.33,-1.6+j*.36+(q%2)*.18),(a*2+.5,.18+q*.33,-1.6+j*.36+(q%2)*.18),.195,LOG,6,0) for q in range(6) for j in range(8)]; m.solid((a*2,1,-.3),(.5,1.05,1.5))
        m.slab((-2.8,2.15,1.5),(5.6,0,0),(0,.5,-3.6),.1,PLANK,DARK,2.); [m.log((a*2.65,-.3,z),(a*2.65,y,z),.08,DARK,6) for a in(1,-1) for z,y in((1.35,2.15),(-1.95,2.6))]; lamp=(0,1.95,.4); b_lean(m,-2.7,2.7,1.44,2.16,-2.04,2.65,5,(1.35,-1.95),.05,.06); b_feet(m,2.65,1.35,.06); m.box((0,.01,-.3),(1.4,.09,1.6),PLANK,m=2.)
    if i==16:                                                    # an arch of cut stones with a low wall behind it
        for a in(1,-1): m.box((a*2.4,.55,-.6),(.45,.75,.8),STONE,m=2.,up=1); m.box((a*2.45,.12,-.6),(.68,.3,1.),STONE,m=2.); m.box((a*2.4,1.38,-.6),(.58,.12,.94),STONE,m=2.)
        o=b_to(m,0,1.48,-.6); b_ring(m,1.95,1.85,.72,.72,9,None,1,STONE,1,2.); m.o,m.r=o; m.box((0,.5,-1.2),(1.98,.55,.16),STONE,m=2.); m.box((0,1.1,-1.2),(1.98,.07,.24),STONE,m=2.); m.box((0,-.02,0),(1.9,.12,1.5),STONE,m=2.); lamp=(0,2.7,-.5); rocks(m,r,4,3.6,5,.3,.6)
    if i==17:                                                    # a sign where the paths meet
        m.log((-1.3,-.3,-.4),(-1.3,4.2,-.4),.14,LOG,8); cone(m,-1.3,4.12,-.4,.42,.4,SHINGLE,8); m.log((-1.3,2.05,-.4),(-.75,2.56,-.4),.05,DARK,4,0); m.box((-1.3,.2,-.4),(.27,.18,.27),STONE,m=1.6)
        for k in range(9): q=2*math.pi*(k+.5)/9; m.box((math.cos(q)*2.52,.05,math.sin(q)*2.52),(.16,.13,.92),STONE,(0,-math.degrees(q),0),1,1.6)
        for k,(b,t) in enumerate(((1,10),(-1,-20),(1,35))): e=euler(0,t); g=lambda x,y,z:A(-1.3,3.7-k*.5,-.23)+e@A(x,y,z); m.k+=1; [b_flat(m,[g(b*1.55,.17,s*.05),g(b*1.55,-.17,s*.05),g(b*1.82,0,s*.05)],PLANK,e@A(0,0,s),1.6) for s in(1,-1)]; [b_flat(m,[g(b*1.55,s*.17,-.05),g(b*1.55,s*.17,.05),g(b*1.82,0,.05),g(b*1.82,0,-.05)],DARK,e@A(b*.17,s*.27,0),1.6) for s in(1,-1)]; m.k+=1      # every board ends in a point
        [m.box(A(-1.3,3.7-k*.5,-.23)+euler(0,t)@A(b*.75,0,0),(.8,.17,.05),PLANK,(0,t,0),0) for k,(b,t) in enumerate(((1,10),(-1,-20),(1,35)))]; m.log((-1.3,2.6,-.4),(.2,2.6,-.4),.06,DARK,5,0); lamp=(.1,2.05,-.4); platform_ring(m,0,.1,0,0.05,2.6,9,(),STONE,0); ref=(.5,.1,-.2,15); m.bench(-1,1.6,.9,.17,.1)      # each board turns around the post it is nailed to
    m.lantern(*lamp); clutter(m,r,[(2.9 if i in(0,3,6,10,13) else -2.9 if i in(1,9,16,8) else 3.4,.8)] if i not in(4,17,14) else []); return 5+(i in(5,8,10,16)),[ref],[(0,0,4+(i==10))]

@kind(4)
def hamlet(m,r,i):
    if i==0: cottage(m,-8,-3,35); cottage(m,8,-4,-40,3.2,2.6,2.6,SHINGLE,2.2,0); cottage(m,0,10,180,4,2.6,2.7,THATCH,3,1,1,1); well(m,0,0); wagon(m,5,3,60); R=16.5
    if i==1:                                                     # one street
        for k,(x,z,t) in enumerate(((-7,-11,90),(-7,-1,90),(-7.5,10,90),(7,-8,-90),(7.5,3,-90))): cottage(m,x,z,t,[3.4,2.8,3.8,4,3][k],[2.4,2.6,2.7,2.8,2.4][k],[2.6,2.5,2.7,2.6,2.8][k],[SHINGLE,THATCH,DARK,THATCH,SHINGLE][k],[2.2,3,1.8,2.6,2.1][k],k%2,k!=1,k==3,k==2)
        m.table(0,13,1.4,.6); m.bench(0,12.1,1.2,.17); m.bench(0,13.9,1.2,.17); wagon(m,.5,-14,80,2); [m.torch(a*2.4,0,z) for a,z in((1,-5),(-1,4),(1,11))]; R=19
    if i==2:                                                     # a farm: a big barn, a house, a field
        m.at(-8,0,-5,20); m.box((0,.05,0),(5,.1,7),PLANK,m=2.2); m.wall(-5,-7,-5,7,4,(),.2,y=.1); m.wall(5,-7,5,7,4,((3,4.4,1.4,2.6),(9,10.4,1.4,2.6)),.2,y=.1); m.wall(-5,-7,5,-7,4,(),.2,y=.1); m.wall(-5,7,5,7,4,((2.8,7.2,.1,3.8),),.2,y=.1); m.at(-8,0,-5,110); gable(m,-7,7,4,5,3.6,SHINGLE,.7,0,1); m.at(-8,0,-5,20); [m.box((x,.75,z),(.9,.65,.65),THATCH,(0,t,0),1,1.4) for x,z,t in((-3,-5,5),(-1,-5.2,-8),(-2.2,-3.6,20))]; m.box((-2,2,-5),(.9,.6,.65),THATCH,(0,12,0),1,1.4); m.box((-2.5,3.4,-3.5),(2.4,.1,3.3),PLANK); m.room(1,.15,1,1,'barn'); m.log((-.2,.1,-.3),(-.2,3.4,-.3),.12,LOG,6); ladder(m,-1.6,.1,3.5,.55,-.15)
        for a in(1,-1): m.box((a*3.36,1.98,7.3),(1.08,1.84,.05),PLANK,(0,-a*3,0),up=1); [m.box((a*3.36,y,7.37),(1.05,.09,.03),DARK,(0,-a*3,0),0) for y in(.5,1.98,3.45)]; m.box((a*3.36,1.98,7.38),(.08,1.72,.025),DARK,(0,-a*3,a*33),0)      # the two leaves of its door
        for z_ in(-3.3,2.7):
            with a_on(m,5.05,2,z_,90): a_shutters(m,1.4,1.2)
        m.log((0,6.3,6.6),(0,6.3,8.4),.13,DARK,6,0); m.log((0,6.2,8.2),(0,4.4,8.2),.025,ROPE,3,0); m.box((0,4.2,8.2),(.32,.24,.24),THATCH,hit=0,m=1.4); m.at()      # hay goes up here
        cottage(m,8,-9,-15,3.8,2.9,2.7,THATCH,2.8,1,1,1)
        for k in range(7): m.box((8,.12,1+k*1.9),(6,.16,.45),DIRT,(0,0,0),0,2.); [m.box((3+j*1.5,.5,1+k*1.9),(.1,.35,.1),THATCH,(0,j*30,0),0,1.) for j in range(7)]
        m.log((8,0,7),(8,2.6,7),.08,LOG,6); m.log((6.8,1.9,7),(9.2,1.9,7),.06,LOG,5,0); m.box((8,1.6,7),(.4,.5,.18),FLAG,hit=0,m=1.); m.box((8,2.55,7),(.25,.28,.25),THATCH,hit=0,m=.8); [m.rail(a,b,1.1,2.2) for a,b in(((1.4,0,0),(14.8,0,0)),((14.8,0,0),(14.8,0,14)),((14.8,0,14),(1.4,0,14)))]; well(m,-1,6,DARK); R=19
    if i==3:                                                     # an inn of two floors, a smith, a stable
        cottage(m,-5,-6,0,5.4,3.4,2.8,SHINGLE,3.2,0,1,1,1); m.log((1.4,0,-1),(1.4,3.6,-1),.1,LOG,6); m.box((2.1,3,-1),(.6,.4,.05),PLANK,hit=0); m.log((1.4,3.45,-1),(2.8,3.45,-1),.05,DARK,5,0)
        [m.log((x,-.3,z),(x,2.8,z),.14,LOG,7) for x in(6,11) for z in(-8,-3)]; m.slab((5.4,2.7,-2.4),(6.2,0,0),(0,1.3,-6.2),.14,DARK,DARK,2.); m.box((10.4,.4,-7),(.7,.5,.9),STONE,m=1.4,up=1); m.kit('embers',10.3,.88,-7,90,1.1); m.box((11.15,2.6,-7),(.2,2.7,.6),STONE,m=1.4,up=1); m.box((10.65,2.25,-7),(.5,.12,.75),METAL,(0,0,14),1,1.6); m.box((10.8,2.55,-7),(.28,.25,.5),METAL,hit=0,m=1.6)      # the forge: coals on stone, a hood, a chimney behind it
        for x in(6,11): m.log((x,2,-3.1),(x,2.98,-4),.07,DARK,4,0); m.log((x,2.6,-7.9),(x,3.62,-7),.07,DARK,4,0)
        m.log((5.6,2.72,-3),(11.4,2.72,-3),.12,DARK,6,0); m.log((5.6,3.72,-8),(11.4,3.72,-8),.12,DARK,6,0); [m.log((x,2.6,-8),(x,3.8,-8),.13,LOG,6,0) for x in(6,11)]; m.barrel(9.2,0,-7.7,.36,.9); m.table(6.8,-6.2,.45,.9)
        m.log((8,0,-5),(8,.62,-5),.28,DARK,9); m.box((8,.7,-5),(.2,.1,.14),METAL,hit=0,m=1.); m.box((8,.88,-5),(.42,.09,.17),METAL,m=1.); m.box((8.5,.9,-5),(.16,.05,.07),METAL,hit=0,m=1.); m.blades(6.4,0,-7.6,20,7)
        [m.log((x,-.3,z),(x,2.6,z),.14,LOG,7) for x in(-9,-3,3) for z in(7,11)]; gable(m,-9,3,2.6,2,1.4,THATCH,.7,9,rep=1.8); [m.box((x,.6,9),(.08,.6,1.9),PLANK) for x in(-6,0)]; [m.box((x,.4,10.3),(1.2,.35,.5),THATCH,(0,k*12,0),1,1.4) for k,x in enumerate((-7.5,-3,1.5))]; well(m,6,5); wagon(m,11,7,100,0,2,1); R=17
    if i!=1: a_fence(m,R,*[(102,336),0,(55,154),(-119,238)][i])
    q=np.random.default_rng(i+70)                               # trodden ground between the doors, the well and the gate; gardens and washing
    for x,z,rx,rz,t in [[(0,.5,5.4,4.2,0),(0,-7,4.8,1.8,90),(0,-13.6,4,1.6,90),(-5.2,.2,2.5,1.7,-55),(5,-1.2,2.6,1.6,40),(0,6,2,2.2,0)],
        [(0,-12.6,5.4,2.3,90),(.3,-4.6,5.2,2.5,90),(-.2,3.6,5.2,2.4,90),(.1,11.4,4.6,2.6,90),(-3,-11,1.7,1.4,0),(-3,-1,1.7,1.4,0),(3,-8,1.7,1.5,0),(3.6,3,1.9,1.4,0),(-3.4,10,1.8,1.5,0)],
        [(-4.6,3.6,4,2.6,20),(-1,6,2.8,2.6,0),(1.6,-2,5.2,1.7,14),(6.4,-3.9,2.2,1.4,-15),(-8.6,9.4,5.6,1.8,-132)],
        [(1,2.6,6,3.9,0),(8,-1.4,3.4,2.4,15),(12.6,0,4.6,1.7,0),(5.6,5.4,2.7,2.5,0),(-4.6,.6,2.8,1.8,0)]][i]: a_dirt(m,q,x,z,rx,rz,t)
    for x,z,t,hx,hz in [[(-10.6,6.4,20,1.7,1.)],[(8.2,10.2,0,1.8,1.1)],[(.6,-10.4,75,1.9,1.1)],[(-12.7,-3,90,2.,1.)]][i]: a_garden(m,q,x,z,t,hx,hz)
    a_line(m,*[(10.8,6.6,60,4.2),(8.2,13.4,5,4.),(-1.6,-14,10,4.4),(-12.2,5.4,70,3.6)][i],i)
    a=U(r,0,6); clutter(m,r,[(math.cos(a+k)*4.6,math.sin(a+k)*4.6) for k in(0,2.6)]); m.torch(3,0,1.6); return R+2,[[(-3.6,0,-8,15)],[(2.6,0,8,-90)],[(1.5,0,-6,20)],[(3.4,0,1.6,-60)]][i],[(0,0,R)]

def sails(m,y,z,n,L,w,t0,tile=CANVAS):
    m.log((0,y,z-3.8),(0,y,z+.4),.34,DARK,8); m.log((0,y,z-.28),(0,y,z+.3),.5,METAL,8,0); m.log((0,y,z+.4),(0,y,z+1.5),.14,DARK,6,0,3.,.08)
    for k in range(n):
        t=t0+360*k/n; R=euler(0,0,t); f=lambda a,b,c=0.:R@A(a,b,0)+A(0,y,z+c); m.log(f(0,-.3),f(0,L),.17,LOG,6,1,4.,.1); m.log(f(0,0,1.4),f(0,L*.72,.1),.025,ROPE,3,0,6.); m.log(f(w,L*.18,-.04),f(0,L*.5,-.04),.05,DARK,4,0); m.log(f(w,L*.94,-.04),f(0,L*.6,-.04),.05,DARK,4,0)      # a rope from the tip of the axle to each sail, braces behind the cloth
        for a in(-.12*w,.43*w,w): m.log(f(a,L*.16),f(a,L*.96),.05,DARK,4,0)
        for b in np.linspace(L*.16,L*.96,6): m.log(f(-.12*w,b),f(w,b),.05,DARK,4,0)
        for c,sg in((0.,1),(0.,-1)): m.sheet(f(0,L*.18,c),f(w,L*.18,c)-f(0,L*.18,c),f(0,L*.94,c)-f(0,L*.18,c),tile if k%2==0 or tile==CANVAS else CANVAS,2.4,A(0,0,sg))
        m.solid(f(w*.48,L*.56),(w*.52,L*.4,.06),(0,0,t))
def drum(m,rings,n=12,door=(),out=()):                          # a round building: rings = height, how wide, tile up to the next; door: open at the bottom, out: open at the second ring
    for w,((y0,q0,t),(y1,q1,_)) in enumerate(zip(rings,rings[1:])):
        cut=[y0]; gate=door if w==0 else out if w==1 else ()
        if gate: cut.append(min(y0+(3.2 if y0<0 else 2.7),y1-.2))
        cut.append(y1)
        for g0,g1 in zip(cut,cut[1:]):
            c0,c1=q0+(q1-q0)*(g0-y0)/(y1-y0),q0+(q1-q0)*(g1-y0)/(y1-y0)
            for k in range(n):
                if g0==y0 and k in gate: continue
                a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2; j_=max(1,round((g1-g0)/2.6))
                for j in range(j_):
                    u0,u1=j/j_,(j+1)/j_; p=[A(math.cos(a)*(c0+(c1-c0)*u),g0+(g1-g0)*u,math.sin(a)*(c0+(c1-c0)*u)) for a,u in((a0,u0),(a0,u1),(a1,u1),(a1,u0))]
                    for sg in(1,-1): T=[(0,0),(0,1),(1,1),(1,0)]; m.face(p if sg>0 else back(p),T if sg>0 else back(T),t)
                q=(c0+c1)/2*math.cos(math.pi/n); m.solid((math.cos(am)*q,(g0+g1)/2,math.sin(am)*q),(.15,(g1-g0)/2,q*math.tan(math.pi/n)+.05),(0,-math.degrees(am),0))
def climb(m,y0,y1,R,a0,way=1,n=16):                             # stairs around the inside of a wall, and the floor over them
    N=math.ceil((y1-y0)/.27); st=.5/(R-.6); last=a0+way*N*st
    for k in range(N): a=a0+way*(k+.5)*st; m.box((math.cos(a)*(R-.6),y0+(y1-y0)*(k+1)/N-.06,math.sin(a)*(R-.6)),(.6,.06,.34),PLANK if k%2 else DARK,(0,-math.degrees(a),0),1,2.)
    sp=lambda k:A(math.cos(a0+way*(k+.5)*st)*(R-1.05),y0+(y1-y0)*min(max(k+1,0),N)/N-.08,math.sin(a0+way*(k+.5)*st)*(R-1.05))      # a beam under the inner ends of the steps, from the floor up to the floor above: the steps did not reach the wall
    for k in range(-1,N): m.log(sp(k),sp(k+1),.07,DARK,5,0)
    H_=[]; free=2.5/(y1-y0)*N*st                                        # over this much of them the floor stays open
    for k in range(n):
        g0,g1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(g0+g1)/2; hole=((last-am)*way+math.pi/n*.6)%(2*math.pi)<free+math.pi/n; Ri=R-1.25 if hole else R+.12; f=lambda a,q:A(math.cos(a)*q,y1,math.sin(a)*q); Q=[f(g0,.05),f(g0,Ri),f(g1,Ri),f(g1,.05)]; T=[(.45,0),(0,1),(1,1),(.55,0)]
        if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),A(0,1,0))<0: Q.reverse(); T.reverse()
        m.face(Q,T,PLANK); D=[q-A(0,.16,0) for q in Q]; m.face(back(D),back(T),DARK); m.sheet(f(g0,Ri)-A(0,.16,0),f(g1,Ri)-f(g0,Ri),A(0,.16,0),DARK,2.,A(math.cos(am),0,math.sin(am))); H_.append(hole); m.solid((math.cos(am)*Ri/2,y1-.08,math.sin(am)*Ri/2),(Ri/2,.08,Ri*math.tan(math.pi/n)*.8),(0,-math.degrees(am),0))
    for k in range(n):                                           # the edges at both ends of the opening
        if H_[k]!=H_[k-1]: a=2*math.pi*k/n; f=lambda q:A(math.cos(a)*q,y1-.16,math.sin(a)*q); m.sheet(f(R-1.25),f(R+.12)-f(R-1.25),A(0,.16,0),DARK,2.,A(-math.sin(a),0,math.cos(a))*(1 if H_[k] else -1))
    for k in range(n):
        g0,g1=2*math.pi*k/n,2*math.pi*(k+1)/n; f=lambda a,q:A(math.cos(a)*q,y1,math.sin(a)*q)
        if H_[k]: m.log(f(g0,R-1.25)+A(0,.9,0),f(g1,R-1.25)+A(0,.9,0),.05,LOG,5,0); m.log(f(g0,R-1.25),f(g0,R-1.25)+A(0,.9,0),.05,DARK,5,0)
    return last
def a_rounddoor(m,R,n,k0,k1,y0,y1):                              # the opening in a round wall from its side k0 to k1: posts, a beam, two leaves that stand open. R(y): how wide the wall is
    g0,g1=2*math.pi*k0/n,2*math.pi*(k1+1)/n; p=lambda a,y,o=.05:A(math.cos(a)*(R(y)+o),y,math.sin(a)*(R(y)+o)); w=np.linalg.norm(p(g0,y0)-p(g1,y0))/2-.1
    m.log(p(g0,y1),p(g1,y1),.15,DARK,6,0)
    for a,sg in((g0,-1),(g1,1)): e=p(a+sg*2*math.pi/n,y0,.14)-p(a,y0,.14); m.log(p(a,y0-.1),p(a,y1),.15,DARK,6); a_leaf(m,*p(a,y0+.02,.16),math.degrees(math.atan2(-e[2],e[0]))-sg*8,w,min(2.6,y1-y0-.15))
def a_roundwin(m,R,n,k,y,w=.9,h=1.,tile=DARK):                   # a window in side k of a round wall
    a=2*math.pi*(k+.5)/n; q=(R(y)+.02)*math.cos(math.pi/n)
    with a_on(m,math.cos(a)*q,y,math.sin(a)*q,90-math.degrees(a),-math.degrees(math.atan(R(y)-R(y+1)))): a_window(m,w,h,.14,tile)
def a_waterwheel(m,x,z,turn,R=3.1,y=3.3,axle=2.7):               # it turns between a wall behind it (-z) and a trestle; the water runs in a trough under it
    with a_on(m,x,0,z,turn):
        m.log((0,y,-axle),(0,y,1.55),.17,DARK,7,0); m.log((0,y,-.7),(0,y,.7),.32,DARK,8,0); n=14; f=lambda a,q,g:A(math.cos(a)*q,y+math.sin(a)*q,g)
        for g in(.55,-.55):
            for k in range(n): m.log(f(2*math.pi*k/n,R-.12,g),f(2*math.pi*(k+1)/n,R-.12,g),.1,DARK,4,0,3.,ends=0)
            for k in range(3): m.log(f(math.pi*k/3+.1,R-.1,g),f(math.pi*k/3+.1+math.pi,R-.1,g),.075,LOG,4,0,4.)
        for k in range(n): a=2*math.pi*(k+.5)/n; m.box(f(a,R-.12,0),(.34,.035,.5),PLANK,(0,0,math.degrees(a)),0)
        for t in(0,45): m.solid((0,y,0),(R*.7,R*.7,.62),(0,0,t))
        for a in(1,-1): m.log((a*1.5,-.3,1.3),(a*.06,y-.12,1.3),.13,LOG,6); m.box((0,.12,a*.95),(5.,.38,.07),PLANK); [m.box((q,.1,a*1.06),(.07,.46,.07),DARK,hit=0) for q in(-4.4,-1.6,1.6,4.4)]
        m.box((0,1.4,1.3),(1.,.08,.08),DARK,hit=0); m.box((0,.08,0),(4.95,.06,.9),METAL,hit=0,m=3.); [m.box((a*2.6,.46,0),(.09,.05,1.08),DARK,hit=0) for a in(1,-1)]
@kind(5,1)
def mill(m,r,i):
    if i==4:                                                     # on one leg, all of wood, the whole house can turn
        m.log((0,-.4,0),(0,7,0),.6,LOG,10); [m.log((math.cos(a)*4.4,-.3,math.sin(a)*4.4),(0,6,0),.3,LOG,8,1,4.) for a in(.8,2.36,3.93,5.5)]; shell(m,0,7.05,0,2.7,1.6,3,180,PLANK,.7,name='mill on a leg'); m.box((0,13.1,0),(2.7,2.75,3),PLANK,m=2.2,up=1); m.box((0,6.9,0),(2.9,.15,3.2),DARK); m.at(0,0,0,90); gable(m,-3,3,15.6,2.7,2.2,SHINGLE,.5,0,1); m.at(); sails(m,12.6,5,4,9.6,1.9,20); m.box((0,6.8,-4.6),(2,.1,1.6),PLANK); ladder(m,0,0,6.9,-9,-6.2); [(m.rail((a*2,6.9,-6.1),(a*.8,6.9,-6.1)),m.rail((a*2,6.9,-6.1),(a*2,6.9,-3.3)),m.log((a*1.7,6.75,-5.8),(a*.3,3.6,-.4),.13,DARK,6,0,4.)) for a in(1,-1)]
        for a in(1,-1):
            for z_ in(3,-3): m.box((a*2.7,11.3,z_),(.15,4.5,.15),DARK,hit=0,m=3.,up=1)
            for y_ in(10.35,15.5): m.box((a*2.72,y_,0),(.12,.14,3.1),DARK,hit=0,m=3.); m.box((0,y_,a*3.02),(2.8,.14,.12),DARK,hit=0,m=3.)
            for y_,z_ in((8.65,0),(12.9,.9)):
                with a_on(m,a*2.78,y_,z_,a*90): a_window(m,1.,.9,.12)
            m.log((a*1.7,2.6,2.),(a*1.7,2.6,-2.),.13,DARK,6,0,4.); m.log((2.,2.6,a*1.7),(-2.,2.6,a*1.7),.13,DARK,6,0,4.)
        with a_on(m,0,12.9,-3.08,180): a_window(m,1.2,1.1,.12)
        with a_on(m,0,7.05,-3.08,180): a_door(m,1.35,2.3,-10)
        a_dirt(m,np.random.default_rng(4),0,-7.6,1.9,1.5); [m.kit('sack',1.4+k*.5,0,-7.4+k*.35,k*50) for k in(0,1)]; m.barrel(-1.6,0,-8.4); return 13,[(1.2,6.9,-4.2,20)],[(0,0,6)]
    H=[17,13,21,15][i]; b=[5.6,6.4,5,5.8][i]; m.room(.6,.1,1.8,1,'mill'); m.room(.9,[5,3,9,5][i],.3,1,'mill, upper floor')
    n=[12,8,14,10][i]; w=[(5,STONE,PLANK),(3,STONE,STONE),(9,STONE,DARK),(5,PLANK,PLANK)][i]; top=b*.62; f=lambda y:b+(top-b)*max(y,0)/H
    drum(m,[(-.4,b,w[1]),(w[0],f(w[0]),w[2]),(H*.68,f(H*.68),w[2]),(H,top,w[2])],n,(round(n/4),) if n!=14 else (3,4),() if i==1 else (round(n/4),))
    climb(m,.12,w[0],f(w[0])*math.cos(math.pi/n)-.2,math.pi*1.05,1,24); y=H*.64; q=f(y)*.72; m.box((0,y,0),(q,.1,q),PLANK,m=2.); m.box((0,y,0),(q,.1,q),PLANK,(0,45,0),1,2.)
    platform_ring(m,0,.12,0,.05,f(0)*math.cos(math.pi/n)-.05,24,(),PLANK,0); cone(m,0,H-[4.7,3.4,5.6,3][i]/6+.03,0,top*1.2,[4.7,3.4,5.6,3][i],[SHINGLE,THATCH,METAL,CANVAS][i],n); sails(m,H*.9,top+2,[4,6,5,4][i],[8.9,8.6,8.9,7.4][i],[2.1,1.7,2.2,2.2][i],[12,5,30,40][i],[CANVAS,FLAG,CANVAS,PLANK][i])
    if i!=1: platform_ring(m,0,w[0],0,f(w[0])-.1,f(w[0])+2.1,n,(),PLANK); [m.log((math.cos(a)*f(2),w[0]-2.4,math.sin(a)*f(2)),(math.cos(a)*(f(w[0])+1.9),w[0]-.15,math.sin(a)*(f(w[0])+1.9)),.1,DARK,5,0) for a in np.linspace(0,2*math.pi,n+1)[:-1]]
    if i==1: [m.box((math.cos(a)*b*1.9,1.3,math.sin(a)*b*1.9),(1.1,1.2,.9),THATCH,(0,math.degrees(a),0),1,1.6) for a in(3.4,3.9)]; cottage(m,-10.5,-2,60,2.6,2.2,2.5,THATCH,2.1,1,0,stoop=0)
    if i==2: a_waterwheel(m,-5.78,-4.12,-125.5)
    lo=lambda y:b+(f(w[0])-b)*(y+.4)/(w[0]+.4); k0,k1=(round(n/4),)*2 if n!=14 else (3,4); a_rounddoor(m,lo,n,k0,k1,0.,min(2.8,w[0]-.2))      # doors, windows, a base of stones, beams on the corners
    if i!=1: a_rounddoor(m,f,n,round(n/4),round(n/4),w[0],w[0]+2.7)
    for k in range(n):
        a=2*math.pi*(k+.5)/n; q=b*math.cos(math.pi/n)+.16
        if not k0<=k<=k1: m.box((math.cos(a)*q,.12,math.sin(a)*q),(.22,.42,q*math.tan(math.pi/n)+.08),STONE,(0,-math.degrees(a),0),1,1.8)
        if i!=1: a=2*math.pi*k/n; c=lambda y:A(math.cos(a)*(f(y)+.02),y,math.sin(a)*(f(y)+.02)); m.log(c(w[0]),c(H-.1),.09,DARK,4,0,6.,ends=0); a1=a+2*math.pi/n; q=f(H*.68)+.03; m.log((math.cos(a)*q,H*.68,math.sin(a)*q),(math.cos(a1)*q,H*.68,math.sin(a1)*q),.11,DARK,5,0,ends=0)
    for k,y in [[(0,3),(6,3),(6,7.6),(0,9),(9,9)],[(0,2),(4,2),(3,6),(6,6.4),(0,6.8)],[(1,3),(6,5.5),(7,12.6),(0,11.4),(10,12.6)],[(0,3),(5,3),(5,8),(0,7.6),(7,8)]][i]: a_roundwin(m,f if y>w[0] else lo,n,k,y,1.,1.05,STONE if y<w[0] and w[1]==STONE or i==1 else DARK)
    y=H+[4.7,3.4,5.6,3][i]*5/6; m.log((0,y-.3,0),(0,y+1.1,0),.06,DARK,4,0); m.box((.34,y+.9,0),(.32,.14,.015),METAL,hit=0,m=1.)
    a_dirt(m,np.random.default_rng(i),.2,b+1.5,2.7,2.1); [(m.kit('sack',a_*.9,.12,-1.9,a_*60),m.solid((a_*.9,.5,-1.9),(.24,.38,.24))) for a_ in(1,-1)]; q=(b+.62)*.7071; m.log((q,.7,q),(q-.17,.76,q-.17),.72,STONE,10)     # sacks of flour, an old stone against the wall
    if i==3: cottage(m,9,-4,-30,3,2.3,2.5,SHINGLE,2,0,1,stoop=0); m.rail((3,0,8),(12,0,8),1.1,2.2)
    m.box((0,.75,-.4),(.9,.6,.9),STONE,(0,20,0),1,1.4); m.log((0,1.35,-.4),(0,1.75,-.4),.85,STONE,12); m.log((0,1.7,-.4),(0,w[0],-.4),.12,DARK,6,0); clutter(m,r,[(-b-2,3)]); m.lantern(.6,min(4,w[0]-.6),1); m.lantern(0,w[0]+2.6,0)
    return (16 if i in(1,3) else 12),[(3,w[0]+.1,f(w[0])+.4,30)] if i!=1 else [(3.4,0,b+1.6,20)],[(0,0,b+3)]+([(-10.5,-2,5)] if i==1 else [(9,-4,5)] if i==3 else [])

def saw(m,x,y,z,R,turn=0):
    q=euler(0,turn); f=lambda a,g,s_:A(x,y,z)+q@A(math.cos(a)*g,math.sin(a)*g,s_)
    for k in range(20):
        p,e=2*math.pi*k/20,2*math.pi*(k+1)/20; g=(p+e)/2
        for sg in(1,-1):
            for a,b,ra,rb in((p,g,R,R*.86),(g,e,R*.86,R)): Q=[f(0,0,0.),f(a,ra,0.),f(b,rb,0.)]; T=[(.5,.5),(.9,.5),(.5,.9)]; Q,T=(Q,T) if sg>0 else (Q[::-1],T[::-1]); m.face(Q,T,METAL)
def pile(m,x,z,turn,L,q,rows,n):
    m.at(x,0,z,turn); [m.kit('log%d'%((j+k*2)%3),0,q+k*q*1.73,(j+k*.5-(n-1)/2)*2*q,180*((j+k)%2),(L/3.2,q/.26,q/.26)) for k in range(rows) for j in range(n-k)]; h=q*(1+rows*.86); m.solid((0,q*1.4,0),(L,q*1.4,q*(n-.6))); m.solid((0,h*.95,0),(L,h*.95,q*max(1,n-rows*.75))); m.at()
@kind(4)
def sawmill(m,r,i):
    if i==3:                                                     # a big wheel over a pit, no house
        [m.log((a*2.5,-.4,z),(a*.4,9,z),.3,LOG,8) for a in(1,-1) for z in(-3,3)]; m.log((0,8.6,-3.6),(0,8.6,3.6),.3,DARK,8); saw(m,0,5,0,3.2,90); m.log((0,5,-1),(0,5,1),.18,METAL,8); m.solid((0,5,0),(.05,2.3,2.8))
        for a in(1,-1):                                          # the saw hangs in a frame of its own
            m.log((0,8.6,a*.85),(0,4.8,a*.85),.13,DARK,6,0);
            m.log((a*1.29,5,-3.4),(a*1.29,5,3.4),.15,DARK,6,0); m.log((-1.95,3,a*3),(1.95,3,a*3),.15,DARK,6,0); m.log((a*1.7,3,-3),(a*.75,7.5,3),.09,DARK,5,0,4.); m.box((a*2.45,.1,-3),(.5,.25,.5),STONE,hit=0,m=1.4); m.box((a*2.45,.1,3),(.5,.25,.5),STONE,hit=0,m=1.4)
            m.log((a*1.29,5,.85),(0,5,.85),.09,DARK,5,0); m.log((a*1.29,5,-.85),(0,5,-.85),.09,DARK,5,0); m.box((a*6,1.5,0),(.08,.09,.9),DARK,hit=0)
        a_dirt(m,np.random.default_rng(3),0,0,8.6,2.8); m.kit('chips',.8,.13,.9,20,2.)
        for z in(-.6,.6): [m.log((x*.35,1.5,z),(x*9,1.5,z),.22,DARK,7) for x in(1,-1)]; [m.log((x,-.3,z),(x,1.4,z),.18,LOG,6,0) for x in(-8,-4,-.7,.7,4,8)]
        m.log((-8,2.12,0),(-.5,2.12,0),.65,LOG,10); pile(m,3,9,10,4.5,.5,4,5); pile(m,-8,-9,75,3.6,.36,3,6); tent(m,9,-7,40); campfire(m,5.5,-4); clutter(m,r,[(-5,7)]); return 17,[(6,0,3.6,200)],[(0,0,10),(3,9,6),(-8,-9,6)]
    w=[9,6,12][i]; d=[4.5,5.5,4][i]; h=[4.6,3.8,5.4][i]; n=[4,3,5][i]
    for x in np.linspace(-w,w,n):
        for z in(-d,d): m.log((x,-.4,z),(x,h-.3,z),.24,LOG,8)
        m.log((x,h-.36,-d-.12),(x,h-.36,d+.12),.17,DARK,6,0); m.log((x,h-.3,0),(x,h+[2.5,3.4,1.9][i]-.1,0),.15,DARK,6,0)
    gable(m,-w,w,h,d,[2.5,3.4,1.9][i],[SHINGLE,THATCH,DARK][i],1.1); m.box((0,.05,0),(w+.5,.15,d+.5),PLANK,m=2.2); m.wall(-w,-d,w,-d,2.6,((2,4,1,2.1),(w+2,w+4,1,2.1)),.18,y=.2)
    if i==1: m.wall(-w,-d,-w,d,3.4,((4,7,.2,2.8),),.18,y=.2)
    for z in(-d,d):                                             # beams along the eaves and braces on every post
        m.log((-w-.5,h-.3,z),(w+.5,h-.3,z),.15,DARK,6,0,6.)
        for x in np.linspace(-w,w,n):
            for s_ in(1,-1):
                if abs(x+s_)<w: m.log((x,h-1.4,z),(x+s_,h-.4,z),.075,DARK,4,0,ends=0)
    for x in(-w+3,3):
        with a_on(m,x,1.55,-d,180): a_shutters(m,2.,1.1,.22)
    y=h-.58; m.log((1.2,1.25,-.6),(1.2,1.25,1.15),.06,METAL,6,0); m.log((-w*.3,y,1.05),(w*.7,y,1.05),.06,METAL,4,0,6.); m.log((1.2,1.25,.98),(1.2,1.25,1.12),.32,PLANK,9,0); m.log((1.2,y,1.05-.07),(1.2,y,1.12),.32,PLANK,9,0)      # what turns the saw: a shaft under the roof, a belt
    for a in(1,-1): m.box((1.2+a*.31,(y+1.25)/2,1.05),(.015,(y-1.25)/2,.055),ROPE,hit=0,m=1.6); m.box((1.2,1.17,a*.5),(.22,.16,.13),DARK,hit=0,m=1.)
    m.solid((1.2,1.3,0),(1.1,1.,.06)); m.box(((2.65+w*.64)/2,1.2,0),((w*.64-2.65)/2,.11,.38),PLANK,m=2.); m.kit('chips',1.3,.22,.2,35,1.5)
    X=[-5.2,-3.6,-9.6][i]; g=np.random.default_rng(i+5); a_dirt(m,g,X,d+2.6,2.6,2.3); a_dirt(m,g,1.5,d+1.9,w*.55,1.5)      # the way of the logs into the house: two trunks as a ramp, a log on its way up
    for a in(1,-1): m.log((X+a*.9,-.1,d+3.6),(X+a*.9,.95,d-.3),.13,LOG,6); m.log((X+a*.9,.1,d-.25),(X+a*.9,.9,d-.25),.12,DARK,6,0); m.box((X+a*.9,.5,d+2.25),(.09,.13,.14),DARK,hit=0)
    m.log((X-1.5,.86,d+1.86),(X+1.5,.86,d+1.86),.33,LOG,8)
    [m.box((0,1,z),(w*.66,.09,.1),DARK) for z in(-.5,.5)]; [m.box((x*w,.55,0),(.12,.4,.6),DARK,hit=0) for x in(-.55,-.2,.2,.55)]; m.log((-w*.6,1.5,0),(.4,1.5,0),.44,LOG,9); saw(m,1.2,1.25,0,1.3)
    if i==2:
        m.log((7,1.6,-2.2),(7,1.6,-1.),.07,METAL,6,0); m.solid((7,1.5,-1.6),(1.4,1.3,.06)); m.box((7,.3,-1.6),(.9,.1,.75),DARK,hit=0)
        for z in(-2.1,-1.1): m.log((7,.2,z),(7,1.75,z),.1,DARK,6,0); [m.log((7+a*.75,.3,z),(7,1.3,z),.06,DARK,4,0) for a in(1,-1)]
    if i==2: saw(m,7,1.6,-1.6,1.7); pile(m,-1,8.5,4,6,.42,4,6); [m.log((x,-.2,-9),(x,.8,-9),U(r,.7,1.2),LOG,10,1,2.) for x in(-8,-4.6,0,3,7)]
    else: pile(m,[17,-11][i],[-1.8,-2][i],[0,80][i],[4,3.4][i],[.45,.6][i],[4,3][i],[6,4][i]); [m.log((x,-.2,z),(x,.8,z),q,LOG,9,1,2.) for x,z,q in[((-8,9,.9),(-2,11,1.1),(-12,6,.8),(1,-9,1)),((5,9.5,1.2),(9,-7,.8),(10,2,1))][i]]
    for q in range(6): [m.box(([-13.5,4,16][i]+k*.05,.3+q*.34,[-3,8,-3][i]+k*1.5),([2.6,3.4,2.2][i],.07,.62),PLANK,hit=0) for k in range(3)]; [m.box(([-13.5,4,16][i]+x,.13+q*.34,[-1.5,9.5,-1.5][i]),(.07,.12,2.1),DARK,hit=0) for x in(-1.6,1.6)]
    m.solid(([-13.5,4,16][i],1.1,[-1.5,9.5,-1.5][i]),([2.6,3.4,2.2][i],1.1,2.2))
    if i==0: m.log((13,-.3,6),(13,11,6),.38,LOG,8); m.log((13,10.4,6),(5,12.6,10),.22,DARK,7,1,4.); m.log((5.3,12.5,9.8),(5.3,5.6,9.8),.05,ROPE,5,0); m.log((3,5.2,9),(7.6,5.4,10.6),.4,LOG,8)
    if i==0:                                                     # the crane: braces, a winch, a rope that holds it back
        m.log((13,6.2,6),(9.2,11.2,7.9),.14,DARK,6,0,4.); m.log((13,10.9,6),(17.4,-.1,3.4),.03,ROPE,3,0,4.); m.log((5.3,12.5,9.8),(13,10.75,6.42),.03,ROPE,3,0,4.); m.log((13,10.75,6.42),(13,1.2,6.75),.03,ROPE,3,0,4.)
        for a in(0,120,240): c=euler(0,a)@A(0,0,1.); m.log((13+c[0]*1.5,-.2,6+c[2]*1.5),(13+c[0]*.2,2.4,6+c[2]*.2),.12,DARK,6)
        m.box((13,.1,6),(.7,.3,.7),STONE,m=1.4); m.log((12.4,1.15,6.72),(13.6,1.15,6.72),.17,LOG,8); [m.box((13+a*.62,1.15,6.4),(.05,.12,.45),DARK,hit=0) for a in(1,-1)]; m.log((13.6,1.15,6.72),(13.95,1.15,6.72),.04,METAL,4,0); m.log((13.92,1.15,6.72),(13.92,.75,6.72),.035,METAL,3,0)
        for a in(1,-1): m.log((5.3,6.5,9.8),(5.3+a*1.5,5.3+a*.06,9.8+a*.52),.03,ROPE,3,0)
    if i==1: wagon(m,-10,7,20,0,2.6,1)
    clutter(m,r,[(-w+1.6,d-1.4)],.2); m.lantern(0,h-.8,2); m.torch(w+.8,0,d+.9); return [21,16,20][i],[[(7.5,.2,-2.6,-20)],[(4,.2,3.4,200)],[(-10.5,.2,-2.4,30)]][i],[(-w*.5,0,8),(w*.5,0,8)]+[[(17,-1,8)],[(-11,-2,5)],[(-1,8.5,7),(16,-1,5)]][i]

@kind(6,1)
def beacon(m,r,i):
    H=[24,30,18,22,14,27][i]; R=[4.4,3.6,5.4,4,6,4.6][i]; n=[12,10,14,4,16,6][i]; turns=[2.05,3,-1.2,0,.9,-2.3][i]; tp=[.75,.7,.8,.9,.85,.72][i]; f=lambda y:R*(1+(tp-1)*y/H)
    for k in range(n):
        a=2*math.pi*(k+.5*(i!=3))/n; J=max(2,round(H/4))
        for j in range(J): q=f((j+.5)*H/J); m.box((math.cos(a)*q,(j+.5)*H/J,math.sin(a)*q),(.5,H/J/2+.02,q*math.tan(math.pi/n)+.16),STONE if not(i==4 and j) else PLANK,(0,-math.degrees(a),0),1,2.6,1)
    t=f(H); T=t*1.2; J=max(2,round(H/4)); face=lambda k:2*math.pi*(k+.5*(i!=3))/n; at=lambda y:f((min(J-1,int(y/H*J))+.5)*H/J)+.5; half=lambda q:q*math.tan(math.pi/n); top=STONE if i!=4 else DARK; dk={0:10,1:8,2:1,3:3,4:14,5:1}[i]      # dk: the side with the door, away from the foot of the stairs
    if i==3: m.box((0,H-.02,0),(T+.45,.12,T+.45),STONE,m=2.6)
    else: platform_ring(m,0,H+.1,0,.05,(T+.45)/math.cos(math.pi/n),n,(),STONE if i!=4 else PLANK,0)
    end=(2*math.pi*turns)%(2*math.pi) if i!=3 else math.pi/2; hole=int(end/(2*math.pi/n)) if i!=3 else 1
    for k in range(n):
        a=face(k); e=half(T); c=max(2 if n<9 else 1,round(2*e/(2.2 if n<9 else 9)))
        if k!=dk: o=b_wall(m,a,at(.5)); m.box((0,.35,-.1),(half(at(.5))+.1,.75,.32),STONE,m=2.6,skip='z-'); m.o,m.r=o      # a foot of larger stones
        o=b_wall(m,a,T); [m.box((x,H-.42,-(T-at(H-1))/2),(.2,.3,(T-at(H-1))/2+.28),top,hit=0,m=1.6,skip='y+z-') for x in((-e*.5,e*.5) if n<17 else (0,))]      # stones that carry the floor
        if k==hole and i!=3: [m.box((s*(e-.14),H+.75,0),(.2,.66,.3),top,m=1.6,up=1) for s in(1,-1)]                          # here the stairs come up
        else:
            for x0,x1 in(((-e,-.6),(.6,e)) if i==3 and k==1 else ((-e,e),)): m.box(((x0+x1)/2,H+.36,0),((x1-x0)/2+.12,.28,.26),top,m=2.6)
            for s in range(c+(i==3)):
                x=(s+.5)*2*e/c-e if i!=3 else s*2*e/c-e
                if not(i==3 and (k==1 and abs(x)<1 or s==c)): m.box((x,H+.95,0),(e/c*.52 if i!=3 else .55,.34,.3),top,m=1.6,skip='y-'); m.box((x,H+1.33,0),(e/c*.52+.07 if i!=3 else .62,.05,.37),top,hit=0,m=1.6)
        m.o,m.r=o
    o=b_wall(m,face(dk),at(1)); b_door(m); m.o,m.r=o
    for y in np.arange(5 if i!=4 else 7,H-2.5,5.2):              # narrow windows, on the side where the stairs are not
        a=2*math.pi*turns*y/H+math.pi if i!=3 else math.pi*(y//5%2); k=int(round(a/(2*math.pi/n)-.5*(i!=3)))%n; o=b_wall(m,face(k),at(y)); b_slit(m,(math.floor(y/H*J)+.5)*H/J); m.o,m.r=o
    if i==3:                                                     # long and short stones at the corners
        for sx in(1,-1):
            for sz in(1,-1):
                for k in range(1,round(H/1.5)): y=k*1.5; q=f((min(J-1,int(y/H*J))+.5)*H/J)+.5; u,v=(.75,.42) if k%2 else (.42,.75); m.box((sx*(q-u+.045),y,sz*(q-v+.045)),(u,.7,v),STONE,hit=0,m=2.2,skip='y-y+x'+'-+'[sx<0]+'z'+'-+'[sz<0])
    if i!=3:
        N=round(H*3.8)
        for k in range(N):
            a=2*math.pi*turns*k/N; y=(k+1)*H/N; q=max(f(y),R*.92)+1.35; m.box((math.cos(a)*q,y-.12,math.sin(a)*q),(1.15,.13,.42),[PLANK,STONE,DARK,PLANK,DARK,STONE][i] if k%3 else DARK,(0,-math.degrees(a),0),1,2.4)
            if k%6==0 and y>1.7: m.log((math.cos(a)*(q-1.4),y-1.6,math.sin(a)*(q-1.4)),(math.cos(a)*(q+.9),y-.2,math.sin(a)*(q+.9)),.1,LOG,5,0); m.log((math.cos(a)*(q-1.4),y-.33,math.sin(a)*(q-1.4)),(math.cos(a)*(q+1.1),y-.33,math.sin(a)*(q+1.1)),.09,DARK,4,0)
            if k%3==0 and k<N-1:                                 # a beam under the outer ends, a second rail, and something that keeps people on the stairs
                g=min(k+3,N-1); b=2*math.pi*turns*g/N; y2=(g+1)*H/N; q2=max(f(y2),R*.92)+1.35; P0,P1=A(math.cos(a)*(q+1.05),y,math.sin(a)*(q+1.05)),A(math.cos(b)*(q2+1.05),y2,math.sin(b)*(q2+1.05)); d=P1-P0; l=np.linalg.norm(d)
                m.log(P0-A(0,.28,0),P1-A(0,.28,0),.1,DARK,4,0,ends=0); m.log(P0+A(0,.55,0),P1+A(0,.55,0),.04,LOG,4,0,ends=0); m.solid((P0+P1)/2+A(0,.55,0),(.04,.5,l/2),(-math.degrees(math.asin(d[1]/l)),math.degrees(math.atan2(d[0],d[2])),0))
            if k%3==0: g=min(k+3,N-1); b=2*math.pi*turns*g/N; y2=(g+1)*H/N; q2=max(f(y2),R*.92)+1.35; m.log((math.cos(a)*(q+1.05),y,math.sin(a)*(q+1.05)),(math.cos(a)*(q+1.05),y+1.1,math.sin(a)*(q+1.05)),.06,DARK,5,0); m.log((math.cos(a)*(q+1.05),y+1.05,math.sin(a)*(q+1.05)),(math.cos(b)*(q2+1.05),y2+1.05,math.sin(b)*(q2+1.05)),.06,LOG,5,0)
    else:                                                        # up the wall, with two places to rest beside the ladder
        L=T+.65; b_ladder(m,0,0,H+.1,L,L,[(y,at(y)-.05) for y in(3,6,9,12,15,18,20.4)])
        for y in(7.5,15): z=at(y); m.box((1.35,y,(z+L)/2+.1),(.8,.07,(L-z)/2+.2),PLANK,m=2.); [m.log((x,y-1.1,z-.05),(x,y-.1,L+.1),.08,DARK,5,0) for x in(.75,1.95)]; m.rail((.6,y,L+.25),(2.1,y,L+.25)); m.rail((2.1,y,z),(2.1,y,L+.25))
    if i in(1,4): b_plates(m,t*.85*.7071,H+3.3,0) if 0 else b_hips(m,0,H+3.5,0,t*1.45,[0,5,0,0,2.6,0][i]); [m.log((math.cos(a)*t*.85,H+2.4,math.sin(a)*t*.85),(math.cos(a)*t*1.4,H+3.5,math.sin(a)*t*1.4),.08,DARK,5,0) for a in np.arange(4)*math.pi/2]; [m.log((math.cos(a)*t*.85,H,math.sin(a)*t*.85),(math.cos(a)*t*.85,H+3.45+[0,5,0,0,2.6,0][i]*(1-.85/1.45),math.sin(a)*t*.85),.16,LOG,7) for a in np.arange(4)*math.pi/2]; cone(m,0,H+3.5,0,t*1.45,[0,5,0,0,2.6,0][i],[0,SHINGLE,0,0,THATCH,0][i],8)      # the posts reach the roof
    if i==5:                                                     # the fire high up on an iron post, with three lanterns around it
        m.log((0,H,0),(0,H+3.6,0),.16,METAL,7); m.log((0,H+.1,0),(0,H+.55,0),.55,STONE,8); [m.log((0,H+3.3,0),(math.cos(a)*2.1,H+3.1,math.sin(a)*2.1),.06,METAL,5,0) for a in(0,2.1,4.2)]; [m.log((0,H+2.1,0),(math.cos(a)*1.3,H+3.15,math.sin(a)*1.3),.05,METAL,4,0) for a in(0,2.1,4.2)]; [m.lantern(math.cos(a)*2.05,H+2.55,math.sin(a)*2.05) for a in(0,2.1,4.2)]; b_fire(m,0,H+3.35,0,1.25,.25)
    else: k_=[1.45,1.15,1.7,1.45,1.25][i]; m.log((0,H+.05,0),(0,H+.4,0),.8*k_,STONE,10); b_fire(m,0,H+.38,0,k_,.55)
    [m.banner(math.sin(math.radians(g))*(f(H-1)+(.75 if i!=3 else .6)),H-2.3,math.cos(math.radians(g))*(f(H-1)+(.75 if i!=3 else .6)),g,U(r,.8,1.3),U(r,4,7)) for g in([0,180],[90],[45,165,285],[90,270],[0],[30])[i]]
    if i==2: rocks(m,r,9,8,11,.5,1.2)
    if i==3:                                                     # the house of the guard
        m.at(6.4,0,-3,0); m.box((0,2,0),(2.6,2.2,3),STONE,m=2.4,up=1); m.box((0,.2,0),(2.75,.5,3.15),STONE,m=2.4); m.at(); gable(m,3.8,9,4.2,3,1.7,SHINGLE,.4,-3); m.point(8.95,4.2,-3,3,1.7); b_gab(m,4.6,9,4.2,3,1.7,.4,-3,5); [m.box((6.4,4.12,-3+s*3.03),(2.65,.12,.1),DARK,hit=0) for s in(1,-1)]
        o=b_to(m,6.7,0,.02); b_door(m); m.o,m.r=o
        for y,z,t_ in((2.3,-3,90),): o=b_to(m,9.02,0,z,t_); m.box((0,y,0),(.5,.5,.05),WINDOW,hit=0,m=0,up=1,skip='z-'); [m.box((s*.6,y,.03),(.1,.62,.1),DARK,hit=0) for s in(1,-1)]; [m.box((0,y+s*.6,.04),(.75,.1,.13),DARK,hit=0) for s in(1,-1)]; m.box((0,y,.05),(.03,.5,.03),DARK,hit=0); m.o,m.r=o
    q=t*.62; return R+[6,6,7,7,6,6][i],[(q*.8,H+.1,-q*.95,40)],[(0,0,R+4)]

# ---- shapes for the camps, ruins, stones, logs, bones and balloons ----
def c_face(m,P,tile,e=(1,0,0),rep=2.8,out=None,seed=0.):         # a flat piece of any shape; its picture runs along e and is rep metres wide. out: which way it looks
    P=[A(*p) for p in P]; P=[p for k,p in enumerate(P) if np.linalg.norm(p-P[k-1])>1e-4]
    if len(P)<3: return
    g=sum(np.cross(P[k]-P[0],P[k+1]-P[0]) for k in range(1,len(P)-1)); l=np.linalg.norm(g)
    if l<1e-7: return
    if out is not None and np.dot(g,A(*out))<0: P.reverse(); g=-g
    g/=l; e=A(*e)-g*np.dot(g,A(*e)); l=np.linalg.norm(e)
    if l<.05: e=P[1]-P[0]; l=np.linalg.norm(e)
    e/=l; f=np.cross(g,e); f=f if f[1]>=-1e-6 else -f; o=P[0]; us=[np.dot(p-o,e) for p in P]; vs=[np.dot(p-o,f) for p in P]; C_=[]
    for w in(us,vs): lo,q=min(w),max(w)-min(w); n=max(1,math.ceil(q/rep-.25)); s_=max(rep,q) if n==1 else q/n; C_.append((lo-(((seed+lo*.37+q*.61)*7.13)%1)*max(0,s_-q) if n==1 else lo,s_,n))      # small pieces show any part of the picture
    (u0,su,nu),(v0,sv,nv)=C_
    for i in range(nu):
        for j in range(nv):
            Q=P
            if nu>1: Q=clip(clip(Q,-e,-(np.dot(o,e)+u0+i*su)),e,np.dot(o,e)+u0+(i+1)*su)
            if nv>1 and len(Q)>2: Q=clip(clip(Q,-f,-(np.dot(o,f)+v0+j*sv)),f,np.dot(o,f)+v0+(j+1)*sv)
            if len(Q)>2: m.face(Q,[((np.dot(p-o,e)-u0)/su-i,(np.dot(p-o,f)-v0)/sv-j) for p in Q],tile)
def c_line(pts,n):                                               # n+1 points on a smooth line through pts
    P=[A(*p) for p in pts]; P=[P[0]*2-P[1]]+P+[P[-1]*2-P[-2]]; o=[]
    for k in range(n+1):
        t=k/n*(len(pts)-1); i=min(int(t),len(pts)-2); t-=i; a,b,c,d=P[i:i+4]; o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return o
def c_tube(m,pts,rs,seg=6,n=None,tile=CANVAS,hit=1,rep=4.,ends=1,flat=1.,side=None):      # a round thing that bends and gets thinner. flat: its other side is that much thinner
    n=n or 2*(len(pts)-1); L=c_line(pts,n); q=np.interp(np.linspace(0,len(rs)-1,n+1),range(len(rs)),rs); per=max(1,round(rep/max(.05,np.linalg.norm(L[1]-L[0])))); x=None; K=[]; m.k+=1
    for k in range(n+1):
        d=L[min(k+1,n)]-L[max(k-1,0)]; d/=np.linalg.norm(d); x=(A(*side) if side is not None else np.cross(d,A(0,1,0) if abs(d[1])<.9 else A(1,0,0))) if x is None else x; x=x-d*np.dot(d,x); x/=np.linalg.norm(x); y=np.cross(d,x); K.append([(L[k]+(x*math.cos(a)+y*math.sin(a)*flat)*q[k],x*math.cos(a)*flat+y*math.sin(a)) for a in 2*math.pi*np.arange(seg+1)/seg])
    for k in range(n):
        for i in range(seg):
            Q=[K[k][i],K[k+1][i],K[k+1][i+1],K[k][i+1]]; u0,u1=(k%per)/per,(k%per+1)/per; T=[(u0,i/seg),(u1,i/seg),(u1,(i+1)/seg),(u0,(i+1)/seg)]
            if np.dot(np.cross(Q[1][0]-Q[0][0],Q[2][0]-Q[0][0]),Q[0][1]+Q[2][1])<0: Q.reverse(); T.reverse()
            if q[k+1]<.02: Q=[p for p,t in zip(Q,T) if t[0]!=u1]+[p for p,t in zip(Q,T) if t[0]==u1][:1]; T=[t for t in T if t[0]!=u1]+[t for t in T if t[0]==u1][:1]
            m.face([p[0] for p in Q],T,tile,[p[1] for p in Q])
    if ends:
        for k,z in((0,-1),(n,1)):
            if q[k]>.03: c_face(m,[p[0] for p in K[k][:-1]],RINGS if tile in(LOG,DARK) else tile,rep=max(.1,q[k]*2.1),out=(L[k]-L[k-1] if k else L[0]-L[1]))
    m.k+=1
    if hit:
        for a,b,u,v in [(L[k],L[min(k+2,n)],q[k],q[min(k+2,n)]) for k in range(0,n,2)]:
            d=b-a; l=np.linalg.norm(d); d/=l; w=max(.05,(u+v)*.44); m.solid((a+b)/2,(w,w,l/2),(-math.degrees(math.asin(max(-1,min(1,d[1])))),math.degrees(math.atan2(d[0],d[2])),0))
    return L
def c_orb(m,C,h,rot=(0,0,0),nu=6,nv=3,tile=CANVAS,hit=0,jag=0.,r=None):      # something round
    C=A(*C); E=euler(*rot); h=A(*h); m.k+=1; G_={}
    for j in range(nv+1):
        for k in range(nu):
            t,a=math.pi*j/nv,2*math.pi*(k+.5*(j%2))/nu; d=A(math.sin(t)*math.cos(a),math.cos(t),math.sin(t)*math.sin(a)); G_[j,k]=(C+E@(d*h*(1+(U(r,-jag,jag) if r is not None and 0<j<nv else 0))),E@(d/h/np.linalg.norm(d/h)))
    for j in range(nv):
        for k in range(nu):
            Q=[G_[j,k],G_[j,(k+1)%nu],G_[j+1,(k+1)%nu],G_[j+1,k]]; T=[(k/nu,1-j/nv),((k+1)/nu,1-j/nv),((k+1)/nu,1-(j+1)/nv),(k/nu,1-(j+1)/nv)]
            if j==0: Q=Q[1:]; T=T[1:]
            if j==nv-1: Q=Q[:-1]; T=T[:-1]
            if np.dot(np.cross(Q[1][0]-Q[0][0],Q[2][0]-Q[0][0]),Q[0][0]+Q[1][0]+Q[2][0]-3*C)<0: Q.reverse(); T.reverse()
            m.face([q[0] for q in Q],T,tile,[q[1] for q in Q])
    m.k+=1
    if hit: ball(m,C,*h,rot)
def c_limb(m,a,b,q,hit=1,bow=(0,0,0)):                           # a long bone: thin in the middle, two knuckles at each end
    a,b=A(*a),A(*b); d=(b-a)/np.linalg.norm(b-a); x=np.cross(d,A(0,1,0) if abs(d[1])<.9 else A(1,0,0)); x/=np.linalg.norm(x)
    c_tube(m,[a,(a+b)/2+A(*bow),b],[q*1.25,q*.8,q*.7,q*.8,q*1.2],6 if hit else 4,4,hit=hit,ends=0)
    for p,s_ in((a,1.),(b,.92)): [c_orb(m,p+x*g*q*.62*s_,(q*.95*s_,q*1.02*s_,q*1.02*s_),nu=5) for g in((1,-1) if hit else(0,))]
def c_spine(m,pts,n,s0,s1,core=.42):                              # n vertebrae on a line, each with its three horns
    L=c_line(pts,n); m.k+=1; c_tube(m,L,[core*s0,core*s1],3,n,hit=0,ends=0)
    for k in range(n):
        p=(L[k]+L[k+1])/2; z=L[k+1]-L[k]; l=np.linalg.norm(z); z/=l; x=np.cross(A(0,1,0) if abs(z[1])<.8 else A(0,0,-1 if z[1]>0 else 1),z); x/=np.linalg.norm(x); y=np.cross(z,x); s_=s0+(s1-s0)*k/(n-1)
        m.log(p-z*l*.37,p+z*l*.37,.72*s_,CANVAS,6,0,5.); m.log(p+y*.45*s_,p+y*1.75*s_-z*.55*s_,.3*s_,CANVAS,4,0,5.,r2=.13*s_); m.log(p-x*1.35*s_-z*.2*s_,p+x*1.35*s_-z*.2*s_,.2*s_,CANVAS,4,0,5.)
        m.solid(p+y*.3*s_,(.8*s_,.9*s_,l/2),(-math.degrees(math.asin(z[1])),math.degrees(math.atan2(z[0],z[2])),0))
    return L
def c_hand(m,P,turn,k=1.,up=0):                                  # an open hand: it sticks out of the ground, or lies on it
    R=euler(0,turn); f=lambda x,y,z:P+R@A(x*k,y*k,z*k); Q=[.34,.24,.22,.3,.2,.18,.25,.15,.12,.1]
    for q in range(4):
        x=(q-1.5)*.95; l=(0,.6,.7,.1)[q]
        c_tube(m,[f(x*.6,-.4,0),f(x*.85,1.6,0),f(x*1.08,3.1+l,.65),f(x*1.2,3.9+l,1.75)] if up else [f(x*.45,.55,-.6),f(x*.8,1.15,1.1),f(x*1.1,.85,2.7+l*.6),f(x*1.3,.14,3.7+l*.8)],[v*k*(1.15 if up else .85) for v in Q],5 if k>1 else 4,9 if k>1 else 6,hit=up or k>1)
    c_tube(m,[f(-1.7,-.3,-.2),f(-2.7,1.3,.5),f(-3.3,2.7,1.9)] if up else [f(-.9,.5,-.7),f(-2.3,.85,.5),f(-3.2,.16,1.9)],[v*k*(1.15 if up else .85) for v in Q],5 if k>1 else 4,6 if k>1 else 5,hit=up or k>1)
    if not up: c_orb(m,f(0,.45,-1.),(1.15*k,.4*k,.6*k),(0,turn,0))
def c_skull(m,S,k=1.,rot=(0,0,0),jaw=1,nu=22,nv=14):               # the skull of a titan, our own: a round head, brows, eye holes, cheek bones, a nose hole, teeth. It looks along +z, 6 m wide
    E=euler(*rot); f=lambda x,y,z:S+E@A(x*k,y*k,z*k); O=A(0,.75,.1)
    def ell(p,c,h): q=(p-A(*c))/A(*h); l=np.linalg.norm(q,axis=-1); return (l-1)*min(h)*np.clip(l,.6,1.6)
    def cap(p,a,b,w): a,b=A(*a),A(*b); t=np.clip(((p-a)@(b-a))/((b-a)@(b-a)),0,1); return np.linalg.norm(p-a-t[...,None]*(b-a),axis=-1)-w
    def low(*d): h=.33; return -h*np.log(sum(np.exp(-q/h) for q in d))
    def full(p):
        p=p*A(1,1,1); p[...,0]=np.abs(p[...,0])
        return low(ell(p,(0,1.95,-.85),(2.9,2.55,3.15)),ell(p,(0,2.15,.75),(2.2,1.6,1.75)),cap(p,(.35,1.95,2.45),(1.75,2.05,2.15),.33),cap(p,(1.75,2.05,2.15),(2.45,1.2,1.45),.33),cap(p,(1.25,.05,2.5),(2.35,.35,1.75),.52),ell(p,(0,-.7,1.65),(1.4,1.25,1.4)),ell(p,(0,-1.75,1.7),(1.3,.75,1.3)),ell(p,(0,.45,-1.3),(2.2,1.6,2.4)),cap(p,(0,1.75,2.5),(0,.85,2.5),.3))
    s=np.linspace(-1,1,nu+1); t=np.linspace(0,1,nv+1); I_=nu//2; ang=np.stack([np.repeat((math.pi*(.45*s+.55*s**3))[None],nv+1,0),np.repeat((math.pi*(t-.04*np.sin(2*math.pi*t)))[:,None],nu+1,1)],-1); fix=np.zeros((nv+1,nu+1),bool); fix[[0,-1]]=1; fix[:,[0,-1,I_]]=1; deep=np.zeros((nv+1,nu+1)); inn=np.zeros((nv,nu),bool)
    def rim(j0,i0,nj,ni,P):                                      # the edge of a hole follows the net, so it is round; what is inside goes back into the head
        for j in range(nj+1):
            for i in range(ni+1):
                u,v=2*i/ni-1,2*j/nj-1; e=max(abs(u),abs(v)); c=math.hypot(u,v) or 1.; x,y=P(u/c*e,v/c*e); d=A(x,y,2.35)-O; d/=np.linalg.norm(d); ang[j0+j,i0+i]=(math.atan2(d[0],d[2]),math.acos(d[1])); fix[j0+j,i0+i]=1; deep[j0+j,i0+i]=0 if e>.99 else(1.05 if ni>2 else .7)+(.3 if e<.1 and ni>2 else 0)
        inn[j0:j0+nj,i0:i0+ni]=1
    for g in(1,-1): rim(5,I_+(1 if g>0 else -5),4,4,lambda u,v:(g*1.16+u*.72,1.13-v*.62-g*u*.13-(.1*u*v*g)))
    rim(10,I_-1,2,2,lambda u,v:(u*(.2+.13*(v+1)),.08-v*.5+(.1 if v>.9 and abs(u)<.1 else 0)))
    for _ in range(60): q=ang.copy(); q[1:-1,1:-1]=(ang[:-2,1:-1]+ang[2:,1:-1]+ang[1:-1,:-2]+ang[1:-1,2:])/4; ang=np.where(fix[...,None],ang,q)
    D=np.stack([np.sin(ang[...,1])*np.sin(ang[...,0]),np.cos(ang[...,1]),np.sin(ang[...,1])*np.cos(ang[...,0])],-1); dist=np.full(D.shape[:2],.6); done=np.zeros(D.shape[:2],bool)
    for q in np.linspace(6.5,.6,240): v=full(O+D*q)<0; dist=np.where(v&~done,q,dist); done|=v
    V=O+D*(dist-deep)[...,None]; V[:,-1]=V[:,0]; V[...,1]=np.maximum(V[...,1],-1.95); h=.05; N=np.stack([full(V+A(*o)*h)-full(V-A(*o)*h) for o in np.eye(3)],-1); N/=np.maximum(np.linalg.norm(N,axis=-1),1e-6)[...,None]; m.k+=1
    for j in range(nv):
        for i in range(nu):
            c=[(j,i),(j+1,i),(j+1,i+1),(j,i+1)]; c=c[1:] if j==0 else c[:-1] if j==nv-1 else c; q=nu/2; dark=inn[j,i]; W=[(b/q-(i>=q),1-a/nv) for a,b in c]; P=[f(*V[a]) for a in c]; M_=[E@N[a] for a in c]
            if np.dot(np.cross(P[1]-P[0],P[2]-P[0]),sum(P)/len(P)-f(*O))<0: P.reverse(); W.reverse(); M_.reverse()
            m.face(P,W,DIRT if dark else CANVAS,None if dark else M_)
    for a in(1,-1): c_tube(m,[f(a*2.2,.3,1.9),f(a*3.02,.35,.9),f(a*2.95,.45,-.2),f(a*2.55,.6,-1.1)],[.5*k,.34*k,.28*k,.36*k],6,5,hit=0,ends=0,side=E@A(0,1,0))      # from the cheek to the ear
    def tooth(x,y0,y1,z,yaw,w):
        R_=E@euler(0,yaw); c0,c1=f(x,y0,z),f(x,y1,z); X,Z=R_[:,0]*k,R_[:,2]*k; a=[c0+X*q*w+Z*g*.17 for q,g in((-1,1),(1,1),(1,-1),(-1,-1))]; b=[c1+X*q*w*.8+Z*g*.07 for q,g in((-1,1),(1,1),(1,-1),(-1,-1))]; mid=(c0+c1)/2
        for q in range(4): Q=[a[q],a[(q+1)%4],b[(q+1)%4],b[q]]; c_face(m,Q,CANVAS,X,4.*k,sum(Q)/4-mid,.3)
        c_face(m,b,CANVAS,X,4.*k,c1-c0)
    n=10
    for q in range(n):                                           # two rows of teeth on a round jaw
        a=(q-(n-1)/2)/(n-1)*2.35; x,z=math.sin(a)*1.2,1.7+math.cos(a)*1.17; big=1.12 if abs(q-4.5)<1 else 1.
        tooth(x,-1.7,-2.42*(1.05 if q in(2,7) else 1.),z,math.degrees(a),.2*big)
        if jaw and 0<q<n-1: tooth(x*.94,-3.3,-2.52,z-.12,math.degrees(a),.185)
    if jaw:                                                      # the lower jaw: a bow from ear to ear
        W=[(2.42,-.1,-.75,.3,.55),(2.4,-1.5,-.5,.28,.62),(2.25,-2.95,.1,.3,.55),(1.85,-3.35,1.35,.33,.5),(1.15,-3.55,2.6,.36,.5),(0,-3.62,3.05,.4,.56)]; W=[(-x,*q) for x,*q in W[:-1]]+W[::-1]; K=[]
        for i,(x,y,z,w,h) in enumerate(W):
            u,v=A(*W[max(i-1,0)][:3]),A(*W[min(i+1,len(W)-1)][:3]); d=v-u; d/=np.linalg.norm(d); o=A(x,0,z-.6); o=o-d*np.dot(o,d); o/=max(np.linalg.norm(o),1e-6); y_=np.cross(d,o); K.append([A(x,y,z)+o*a*w+y_*b*h for a,b in((1,.6),(1,-.6),(.3,-1),(-.8,-.7),(-.8,.8),(.2,1))])
        for i in range(len(K)-1):
            mid=sum(K[i]+K[i+1])/12
            for a in range(6): Q=[K[i][a],K[i][(a+1)%6],K[i+1][(a+1)%6],K[i+1][a]]; c=sum(Q)/4-mid; c_face(m,[f(*q) for q in Q[:3]],CANVAS,E@(K[i+1][a]-K[i][a]),4.*k,E@c,.1); c_face(m,[f(*q) for q in(Q[0],Q[2],Q[3])],CANVAS,E@(K[i+1][a]-K[i][a]),4.*k,E@c,.1)
        [c_face(m,[f(*q) for q in K[i]],CANVAS,E@A(1,0,0),4.*k,E@(K[i][0]-K[j][0])) for i,j in((0,1),(-1,-2))]
        m.solid(f(0,-3.4,2.3),(1.4*k,.55*k,.95*k),rot); [m.solid(f(a*2.15,-2.4,.3),(.35*k,1.1*k,1.*k),rot) for a in(1,-1)]
    m.k+=1; ball(m,f(0,1.95,-.75),2.95*k,2.6*k,3.2*k,rot); m.solid(f(0,.6,1.5),(2.25*k,1.4*k,.9*k),rot); m.solid(f(0,-1.1,2.),(1.3*k,1.25*k,1.05*k),rot)
def c_stone(m,r,C,w,h,rot=(0,0,0),n=6,lv=2,taper=.8,rep=7.,tile=STONE,hit=1,jag=.07,top=.12,box=4.):      # one single stone, as it was found: it stands on C, w = half its width and depth, h high along its own axis
    E=euler(*rot); C=A(*C); f=lambda x,y,z:C+E@A(x,y,z); p0=U(r,0,1); K=[]; m.k+=1
    for j in range(lv+2):
        t=min(j/lv,1); s_=(1+(taper-1)*t)*(1 if j<=lv else .72)*(1+U(r,-.4,.4)*jag*(j>0)); y=h*t*(1-top) if j<=lv else h; ox,oz=(U(r,-jag,jag)*w[0]*.6,U(r,-jag,jag)*w[1]*.6) if j else (0,0); R_=[]
        for k in range(n):
            a=2*math.pi*(k+p0)/n; c,s=math.cos(a),math.sin(a); q=(abs(c)**box+abs(s)**box)**(-1/box)*(1+U(r,-jag,jag)); R_.append((ox+c*q*w[0]*s_,y+(U(r,-.5,.5)*top*h*.55 if j>=lv else U(r,-.12,.12)*h/lv if j else 0),oz+s*q*w[1]*s_))
        K.append(R_)
    W=[0.]; [W.append(W[-1]+math.hypot(K[0][k][0]-K[0][(k+1)%n][0],K[0][k][2]-K[0][(k+1)%n][2])) for k in range(n)]; rep=max(rep,W[-1]*.5,h/lv*1.05); half=next((k for k in range(1,n+1) if W[k]>rep),n+1)-1      # the picture lies on its side and goes round without a break: cracks along the stone, not a wall of small ones
    for j in range(lv+1):
        u0=(p0+h*j/lv/rep)%1; u1=u0+(h/lv if j<lv else h*top*1.6+w[0]*.35)/rep; u0,u1=(u0,u1) if u1<=1 else (1-u1+u0,1)
        for k in range(n):
            b=W[half] if k>=half else 0; v0,v1=(W[k]-b)/rep,min(1,(W[k+1]-b)/rep); Q=[(K[j][k],(u0,v0)),(K[j][(k+1)%n],(u0,v1)),(K[j+1][(k+1)%n],(u1,v1)),(K[j+1][k],(u1,v0))]; o=A(0,K[j][k][1]-(w[0] if j==lv else 0),0)
            for T in((Q[0],Q[1],Q[2]),(Q[0],Q[2],Q[3])):
                P=[A(*q[0]) for q in T]; g=np.cross(P[1]-P[0],P[2]-P[0]); T=T if np.dot(g,sum(P)/3-o)>0 else T[::-1]; m.face([f(*q[0]) for q in T],[q[1] for q in T],tile)
    T=[A(*q) for q in K[-1]]; c=sum(T)/n; c_face(m,[f(*q) for q in T],tile,E@A(0,0,1),rep,E@A(0,1,0),p0)
    if C[1]>-.15 or abs(rot[0])>30 or abs(rot[2])>30: c_face(m,[f(*q) for q in K[0]],tile,E@A(0,0,1),rep,E@A(0,-1,0),p0)      # its other end, where one can see it
    m.k+=1
    if hit:
        for j in range(lv): t=(j+.5)/lv; s_=(1+(taper-1)*t)*.9; m.solid(f(0,h*t*(1-top/2),0),(w[0]*s_,h/lv/2*(1-top/2),w[1]*s_),rot)
    return f(*c)
def c_block(m,r,c,h,rot=(0,0,0),hit=1,jag=.13,skip=0,rep=3.4):     # one cut stone with worn corners
    E=euler(*rot); c=A(*c); h=A(*h); V={(a,b,d):c+E@(h*A(a*(1-U(r,0,jag)),b*(1-U(r,0,jag)),d*(1-U(r,0,jag)))) for a in(1,-1) for b in(1,-1) for d in(1,-1)}; s_=U(r,0,9); m.k+=1
    for i in range(3):
        for g in(1,-1):
            if skip and i==1 and g<0: continue
            j,k=[q for q in range(3) if q!=i]; P=[]
            for a,b in((-1,-1),(1,-1),(1,1),(-1,1)): t=[0,0,0]; t[i]=g; t[j]=a; t[k]=b; P.append(V[tuple(t)])
            c_face(m,P,STONE,E[:,2 if i!=2 else 0],rep,E[:,i]*g,s_+i)
    m.k+=1
    if hit: m.solid(c,h*(1-jag*.4),rot)
def c_rubble(m,r,x,z,sx,sz,n,s0=.35,s1=.9):                       # what has fallen from a wall: a heap, thickest in the middle
    for k in range(n): a=U(r,0,6.28); q=U(r,0,1)**.7; s_=U(r,s0,s1)*(1.15-.5*q); c_block(m,r,(x+math.cos(a)*q*sx,s_*(.35+.45*(1-q)),z+math.sin(a)*q*sz),(s_,s_*.6,s_*.72),(U(r,-22,22),U(r,0,360),U(r,-22,22)),s_>.42,.22,1)
def c_wall(m,r,x0,z0,x1,z1,h,low,th=.9,windows=0,side=1):         # a wall whose top is broken off in single stones. side: where they have fallen
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); n=max(2,round(L/2.2)); yaw=math.degrees(math.atan2(x1-x0,z1-z0)); d=(b-a)/L; w=L/n/2; o=np.cross(d,A(0,1,0))*side; G_=[]
    for k in range(n):
        t=(k+.5)/n; g=h+(low-h)*t+U(r,-1,1)*h*.12; p=a+(b-a)*t; G_.append(g); y=g-.75
        if windows and k%3==1 and g>5:
            m.box(p+A(0,.85,0),(th,1.15,w),STONE,(0,yaw,0),1,2.6,1); m.box(p+A(0,(4.2+y)/2,0),(th,(y-4.2)/2,w),STONE,(0,yaw,0),1,2.6,1); m.box(p+A(0,2.06,0),(th+.16,.1,w+.1),STONE,(0,yaw,0),0,5.); m.box(p+A(0,4.12,0),(th+.1,.2,w+.12),STONE,(0,yaw,0),0,5.); [m.box(p+d*q*(w-.12)+A(0,3.05,0),(th+.07,.95,.13),STONE,(0,yaw,0),0,5.,1) for q in(1,-1)]
        else: m.box(p+A(0,y/2-.3,0),(th,y/2+.3,w),STONE,(0,yaw,0),1,2.6,1)
        q=U(r,-.25,.25)*w
        for lo,hi in((-w,q),(q,w)):                              # the last stones: two side by side, now and then one more on top
            u=U(r,.35,.85); c_block(m,r,p+d*(lo+hi)/2+A(0,y+u-.05,0),(th*U(r,.82,1.),u,(hi-lo)/2),(0,yaw+U(r,-4,4),0),1,.1,1)
    for k in range(n):
        f=(max(G_)+.6-G_[k])/max(G_)*2.2; c=int(f+U(r,0,.6)); p=a+(b-a)*(k+.5)/n
        for _ in range(min(c,3)): s_=U(r,.3,.75); e=p+o*(th+U(r,.4,1.9))+d*U(r,-w,w); c_block(m,r,(e[0],s_*.4,e[2]),(s_,s_*.6,s_*.75),(U(r,-15,15),U(r,0,360),U(r,-15,15)),s_>.45,.2,1)
def c_tower(m,r,x,z,R,h,n=12,gone=(),jag=.8,top=1):               # what is left of a round tower
    for k in range(n):
        a=2*math.pi*k/n; g=(h if k not in gone else h*U(r,.3,.6))+U(r,-jag,jag); w=R*math.tan(math.pi/n)+.1; yaw=-math.degrees(a); f=lambda q,y,t:A(x+math.cos(a)*q-math.sin(a)*t,y,z+math.sin(a)*q+math.cos(a)*t); m.box(f(R,g/2-.3,0),(.75,g/2+.3,w),STONE,(0,yaw,0),1,2.6,1)
        if top and k%2==0 and k not in gone: m.box(f(R+.1,g+.5,0),(.8,.6,.8),STONE,(0,yaw,0),1,2.6,1)
        elif k in gone or not top: [c_block(m,r,f(R+U(r,-.05,.05),g+u-.05,t*w*.5),(.72*U(r,.85,1),u,w*.5),(0,yaw+U(r,-5,5),0),1,.12,1) for t,u in((1,U(r,.3,1.1)),(-1,U(r,.3,1.1)))]
        if k%3==1 and g>9: [m.box(f(R+.76,y,0),(.04,.75,.16),DIRT,(0,yaw,0),0,2.,1) or m.box(f(R+.74,y-.85,0),(.14,.1,.34),STONE,(0,yaw,0),0,5.) for y in np.arange(5.5+(k%2)*2,g-2,7.)]      # slits to shoot through
def c_arch(m,x,y,z,R,rise,d,n=7,th=1.35,skip=(),turn=0):          # an arch of wedge stones, the one in the middle bigger
    E=euler(0,turn); t=th*.75; f=lambda b,q,g:A(x,y,z)+E@A(math.cos(b)*(R+q),math.sin(b)*(rise+q),g)
    for j in range(n):
        if j in skip: continue
        b0,b1=[math.pi*(1-(j+q)/n) for q in(.015,.985)]; key=n%2 and j==n//2; u,g=(t+.28,d+.12) if key else (t+(.1 if j%2 else 0),d); m.k+=1; b=(b0+b1)/2; O=f(b,0,0); C=[[f(q,w,s_*g) for q,w in((b0,-t),(b0,u),(b1,u),(b1,-t))] for s_ in(1,-1)]
        for P in(C[0],C[1],*[[C[0][k],C[0][(k+1)%4],C[1][(k+1)%4],C[1][k]] for k in range(4)]): c_face(m,P,STONE,E@A(math.cos(b),math.sin(b),0),3.6,sum(P)/4-O,j*.7)
        m.k+=1; c=E@A(math.cos(b)*R,0,0); m.solid((x+c[0],y+math.sin(b)*rise,z+c[2]),(t,(math.pi*(R+rise)/2)/n*.55,d),(0,turn,math.degrees(b)))
def c_column(m,r,x,z,h,whole=1,q=.75):                           # foot, shaft of drums, head
    m.box((x,.25,z),(1.3,.35,1.3),STONE,m=3.4,skip='y-'); m.log((x,.6,z),(x,.95,z),1.12,STONE,8,1,3.4,r2=q*1.12); n=max(1,round((h-.95)/2.3)); H=(h-.95-(.75 if whole else 0))/n; e=lambda k:q*(1.02-.16*k/n)
    for k in range(n): m.log((x+U(r,-.03,.03),.95+k*H,z+U(r,-.03,.03)),(x,.95+(k+1)*H,z),e(k)*(1.03 if k%2 else 1.),STONE,8,1,3.2,r2=e(k+1),turn=U(r,0,.6),ends=0)
    if whole: m.log((x,h-.76,z),(x,h-.6,z),q*1.02,STONE,10,0,3.4); m.log((x,h-.62,z),(x,h,z),q*.86,STONE,8,1,3.4,r2=1.08); m.box((x,h+.3,z),(1.18,.32,1.18),STONE,m=3.4)
    else: c_stone(m,r,(x,h-.35,z),(q*.86,q*.86),1.15,(U(r,-4,4),U(r,0,90),U(r,-4,4)),8,1,.95,top=.4,box=2.2)
def c_drums(m,r,a,b,q,n=3):                                      # a pillar that has fallen over and come apart
    a,b=A(*a),A(*b); d=b-a; sd=np.cross(d/np.linalg.norm(d),A(0,1,0))
    for k in range(n): o=sd*U(r,-.35,.35); m.log(a+d*(k+.06)/n+o,a+d*(k+.94)/n+o*.4,q*(1-.05*k),STONE,10,1,3.2,r2=q*(.96-.05*k),turn=U(r,0,1))
def c_paving(m,r,x,z,hx,hz,step=2.6,holes=.16,y=.05):             # flat stones in the grass, fewer at the edge
    nx,nz=max(1,round(2*hx/step)),max(1,round(2*hz/step))
    for i in range(nx):
        for j in range(nz):
            e=max(abs(2*(i+.5)/nx-1),abs(2*(j+.5)/nz-1))
            if U(r,0,1)<holes+(e>.8)*.25: continue
            cx,cz,u,v=x-hx+(i+.5)*2*hx/nx,z-hz+(j+.5)*2*hz/nz,hx/nx*.985,hz/nz*.985; P=[A(cx+a*u*(1-U(r,0,.09)),y+U(r,-.015,.02),cz+b*v*(1-U(r,0,.09))) for a,b in((1,1),(1,-1),(-1,-1),(-1,1))]; c_face(m,P,STONE,(1,0,0) if (i+j)%2 else (0,0,1),3.,(0,1,0),i*.7+j*1.3)
def c_pelvis(m,P,rot=(0,0,0),k=1.):                            # two wings, and the piece between them
    E=euler(*rot); f=lambda x,y,z:P+E@A(x*k,y*k,z*k)
    for a in(1,-1):
        q=euler(*rot)@euler(0,a*28,a*-24); v=lambda x,y,z:f(a*1.75,.3,0)+q@A(x*k,y*k,z*k); m.k+=1; rim=[v(math.cos(t)*1.85,math.sin(t)*1.75,.25*math.sin(3*t)) for t in 2*math.pi*np.arange(9)/9]
        for g in(1,-1): c=v(0,-.1,g*.32); [c_face(m,[rim[j],rim[(j+1)%9],c],CANVAS,q[:,0],4.*k,q[:,2]*g,.2) for j in range(9)]
        c_tube(m,[v(-1.6,-.8,0),v(-1.5,.7,0),v(-.2,1.75,.1),v(1.3,1.2,.1),v(1.8,0,0)],[.3*k,.36*k,.4*k,.36*k,.3*k],5,6,hit=0); c_orb(m,f(a*2.7,-.9,.1),(.85*k,.85*k,.85*k),rot); c_tube(m,[f(a*2.4,-1.,.2),f(a*1.3,-1.75,.6),f(a*.1,-1.45,.9)],[.42*k,.32*k,.3*k],5,3,hit=0)
    m.solid(f(0,0,0),(3.2*k,1.6*k,.8*k),rot)

@kind(4)
def bones(m,r,i):
    if i==0:                                                     # on its belly, one arm stretched out
        sp=c_spine(m,[A(0,2.9,-16),A(0,4.4,-10),A(0,5.3,-2),A(0,5.,6),A(0,4.,12),A(0,3.7,17.2)],15,1.05,.8); at=lambda z:min(sp,key=lambda p:abs(p[2]-z))[1]
        for k in range(9):                                       # each rib begins at the backbone and comes round to the ground
            z=-7+k*1.9; w=6.4-abs(k-4)*.45-(k==8)*.9; y=at(z)
            for a in(1,-1): c_tube(m,[A(a*.5,y,z),A(a*w*.55,y+1.55,z+.1),A(a*w*.97,y-.1,z+.45),A(a*w,2.1,z+.9),A(a*w*.74,-.4,z+1.25)],[.4,.42,.36,.32,.16],4,6,flat=.62,side=(0,0,1),ends=0)
        for a in(1,-1): c_tube(m,[A(a*.4,3.9,12.6),A(a*2.8,4.9,12.7),A(a*5.6,4.7,11.6)],[.34,.27,.4],6,4,hit=0); m.k+=1; T=[A(a*5.7,4.9,11.4),A(a*2.,5.9,10.8),A(a*2.5,5.6,6.6)]; [c_face(m,[q+A(0,g*.13,0) for q in T],CANVAS,(0,0,1),4.,(0,g,0)) for g in(1,-1)]; [m.log(T[q],T[(q+1)%3],.2,CANVAS,5,0,5.) for q in range(3)]      # collar bone and shoulder blade
        c_limb(m,A(6,4.4,11.5),A(12.4,1.5,14.2),.66); c_limb(m,A(12.7,1.2,14.6),A(17.8,.6,19.4),.42); c_limb(m,A(12.4,.9,15.1),A(17.4,.5,19.9),.3,0); c_hand(m,A(18.6,-.1,20.6),40); c_limb(m,A(-6,4.4,11.5),A(-9.4,1.1,8.4),.66); c_limb(m,A(-9.6,.9,7.9),A(-10.2,.5,1.4),.42); c_pelvis(m,A(0,2.9,-16.3),(62,0,0))
        for a in(1,-1): c_limb(m,A(a*3.,2.1,-17.2),A(a*5.9,1.,-25.4),.85); c_orb(m,A(a*5.9,1.95,-25.9),(.5,.35,.55)); c_limb(m,A(a*5.9,.85,-26.3),A(a*5.1,.55,-33.2),.6); c_limb(m,A(a*6.6,.6,-26.5),A(a*5.8,.4,-33.),.3,0); c_orb(m,A(a*5.1,.4,-34.),(.75,.5,1.)); [c_tube(m,[A(a*(5.1+q*.5),.5,-34.),A(a*(5.2+q*.62),.3,-35.1),A(a*(5.2+q*.7),.12,-35.8)],[.26,.2,.12],4,3,hit=0) for q in(-1,0,1)]
        c_skull(m,A(0,3.85,20.5)); m.torch(-4,0,24.5); clutter(m,r,[(-3,0)]); return 28,[(-3,0,4,70)],[(0,-28,6),(0,-15,7),(0,0,9),(0,13,9),(0,22,6)]
    if i==1:                                                     # only a skull, as big as a house, half in the ground
        c_skull(m,A(0,3.75,0),2.3,(-14,0,7),0,28,16); rocks(m,r,12,9,14,.5,1.3); [m.log((x,-.3,8.6),(x*1.1,2.2,9.2),.05,LOG,5,0) for x in(-3,3)]; m.torch(-6,0,10); m.torch(6,0,10); c_hand(m,A(15,0,5),200,1.5,1); return 20,[(9,0,8,-40)],[(0,0,11),(15,5,5)]
    if i==2:                                                     # sitting against a rock
        rr=np.random.default_rng(42); c_stone(m,rr,(0,-.8,-7.2),(7.2,3.3),14.2,(-9,5,2),9,3,.74,rep=9.); c_stone(m,rr,(-6.6,-.6,-6.2),(3.3,3.1),7.6,(6,30,-9),8,2,.7,rep=8.); c_stone(m,rr,(6.4,-.6,-7.4),(2.8,2.6),5.2,(-4,65,7),7,2,.66,rep=8.); c_stone(m,rr,(0,-.5,-1.6),(4.4,2.7),1.6,(0,3,0),8,1,.86,rep=8.)      # a tall rock with two smaller ones, and a flat one to sit on
        c_spine(m,[A(0,2.6,-1.4),A(0,5.4,-2.),A(0,9.,-3.2),A(0,12.6,-3.7),A(0,18.5,-2.7)],12,1.1,.85)
        for k in range(6):                                       # from the backbone round to the breast bone
            y=7+k*1.4; w=4.7-abs(k-2)*.4; z=-2.9-k*.13
            for a in(1,-1): c_tube(m,[A(a*.5,y,z),A(a*w*.8,y+.25,z-.1),A(a*w,y-.5,z+2.2),A(a*w*.62,y-1.2,z+4.3),A(a*(.45 if k>1 else 1.7),y-1.35+(k<2)*.5,z+5.)],[.36,.4,.34,.28,.2],4,6,flat=.6,side=(0,1,0),ends=0)
        c_tube(m,[A(0,7.9,2.2),A(0,10.6,2.),A(0,13.,1.6)],[.34,.62,.75],6,4,flat=.45,side=(1,0,0))
        c_pelvis(m,A(0,2.9,-1.3),(-14,0,0)); c_skull(m,A(0,19.4,-2.1),1,(16,14,-6))
        for a in(1,-1): c_tube(m,[A(a*.6,13.3,1.7),A(a*2.8,14.6,.5),A(a*5.2,15.,-2.4)],[.34,.27,.4],6,4,hit=0); T=[A(a*5.3,14.9,-3),A(a*1.9,14.4,-4.3),A(a*2.7,10.6,-4.)]; [c_face(m,[q+A(0,0,g*.13) for q in T],CANVAS,(1,0,0),4.,(0,0,g)) for g in(1,-1)]; [m.log(T[q],T[(q+1)%3],.2,CANVAS,5,0,5.) for q in range(3)]
        for a in(1,-1): c_limb(m,A(a*2.8,2.2,-.6),A(a*5.4,7.4,7.7),.85); c_orb(m,A(a*5.5,7.9,8.5),(.5,.55,.35)); c_limb(m,A(a*5.45,7.1,8.4),A(a*6.3,1.1,12.6),.6); c_limb(m,A(a*6.,6.7,8.2),A(a*6.9,1.,12.3),.3,0); c_orb(m,A(a*6.4,.45,13.),(.7,.55,.9)); [c_tube(m,[A(a*6.4+q*.45,.6,13.1),A(a*6.5+q*.6,.35,14.2),A(a*6.5+q*.7,.12,14.9)],[.26,.2,.12],4,3,hit=0) for q in(-1,0,1)]; c_limb(m,A(a*5.5,14.8,-3),A(a*8.3,8.1,-1.3),.62); c_limb(m,A(a*8.4,7.7,-1.),A(a*8,1.1,3.2),.42); c_limb(m,A(a*8.8,7.6,-.7),A(a*8.5,1.,3.3),.28,0); c_hand(m,A(a*8,-.1,4.4),a*10)
        return 19,[(0,0,7,180)],[(0,-4,10),(0,6,9)]
    c_spine(m,[A(-11.6,8.6,1.4),A(-6,9.9,1.5),A(0,10.2,1.6),A(6,9.7,1.6),A(12,8.3,1.7)],10,1.,1.15)      # a chest like a tunnel, the backbone on top; one rib is broken off
    for k in range(6):
        x=-9.6+k*3.75; y=9.15+.85*math.sin(math.pi*(k+.8)/6.6)
        for a in(1,-1): c_tube(m,[A(x,y,1.6+a*.4),A(x-.3,y-.5,1.8+a*3.),A(x-.5,y-3.6,1.8+a*4.75),A(x-.2,3.2,1.8+a*4.9),A(x+.3,-.5,1.8+a*4.1)] if (k,a)!=(4,-1) else [A(x,y,1.6+a*.4),A(x-.3,y-.5,1.8+a*3.),A(x-.45,y-3.1,1.8+a*4.55)],[.5,.52,.46,.4,.26] if (k,a)!=(4,-1) else [.5,.52,.3],6,8 if (k,a)!=(4,-1) else 4,flat=.62,side=(1,0,0),ends=(k,a)==(4,-1))
    c_tube(m,[A(6.6,-.1,-5.6),A(8.,.5,-4.6),A(10.,.25,-4.)],[.2,.42,.36],6,4,flat=.62,side=(0,1,0)); c_hand(m,A(-17,0,2),70,2.1,1); c_limb(m,A(15.2,.9,-3.6),A(23,.75,2.6),.95); m.bench(0,1.8,1.5,.2); m.lantern(0,4.6,1.7); m.log((0,9.9,1.6),(0,5.1,1.7),.02,ROPE,4,0); clutter(m,r,[(4,4)]); return 25,[(-4,0,0,30)],[(-8,2,6),(0,2,7),(8,2,6),(-17,2,6),(19,0,5)]

def c_skin(m,at,n,rows,tiles,tear=(),inner=1,rep=6.,cols=2,wide=1.):      # cloth sewn from n long panels, from the top to the mouth. at(a,j): where the skin is, a = round it (0..1), j = row; every panel bulges a little between its seams
    P=lambda k,j,s_=1.:at(k/(n*cols),j,s_*(1. if k%cols else .972)); m.k+=1; L=[0.]
    for j in range(rows): L.append(L[-1]+max(.1,np.linalg.norm(P(1,j+1)-P(1,j))))
    for k in range(n*cols):
        g=k//cols; t=tiles[g%len(tiles)]; v0,v1=k%cols/cols,(k%cols+1)/cols; v0,v1=(.18+.27*v0,.18+.27*v1) if t==FLAG else (v0,v1)      # red with a gold edge at each side
        for j in range(rows):
            if (g,j) in tear: continue
            u0=L[j]/rep%1; u1=u0+(L[j+1]-L[j])/rep; u0,u1=(u0,u1) if u1<=1 else (1-(u1-u0),1); Q=[(P(k,j),(u0,v0),0,0),(P(k,j+1),(u1,v0),0,1),(P(k+1,j+1),(u1,v1),1,1),(P(k+1,j),(u0,v1),1,0)]
            if np.linalg.norm(Q[0][0]-Q[3][0])<.02: Q=Q[:3]
            if np.linalg.norm(Q[1][0]-Q[2][0])<.02: Q=Q[:1]+Q[2:]
            N=[]
            for q in Q:
                a,b=(k+q[2])/(n*cols),j+q[3]; b=min(max(b,.05),rows-.05); x=np.cross(at(a+.01,b,1.)-at(a-.01,b,1.),at(a,min(b+.1,rows),1.)-at(a,b-.05,1.)); l=np.linalg.norm(x); N.append(x/l if l>1e-9 else A(0,1,0))
            c=np.cross(Q[1][0]-Q[0][0],Q[2][0]-Q[0][0]); s_=1 if np.dot(at(k/(n*cols),j+.5,1.05)-at(k/(n*cols),j+.5,1.),c)>0 else -1; N=[x if np.dot(x,c)*s_>0 else -x for x in N]; Q=Q[::s_]; N=N[::s_]
            m.face([q[0] for q in Q],[q[1] for q in Q],t,N)
            if inner and k%cols==0:                              # its inside: seen through the mouth and through tears
                q=[P(k,j),P(k,j+1),P(k+cols,j+1),P(k+cols,j)]; q=q if s_<0 else q[::-1]; c_face(m,q,CANVAS,q[1]-q[0],rep)
    m.k+=1; return P
def c_bag(C,E,prof,long=1.):                                     # the shape of a balloon: prof = how far along its axis, how wide, at every row
    Y,R_=np.array(prof,float).T
    def at(a,j,s_=1.):
        t=2*math.pi*a; q=float(np.interp(j,range(len(R_)),R_))*s_; return C+E@A(math.cos(t)*q,float(np.interp(j,range(len(Y)),Y)),math.sin(t)*q)
    return at
def c_basket(m,B,rot=(4,0,7),w=1.6,sacks=()):                     # woven, with a rolled rim, skids under it and bags of sand on its sides
    E=euler(*rot); f=lambda x,y,z:B+E@A(x,y,z); m.box(f(0,-.1,0),(w,.08,w),PLANK,rot); [m.log(f(-w*.95,-.24,z*w),f(w*.95,-.24,z*w),.09,DARK,6,0) for z in(-.6,.6)]
    for k in range(4):
        a=k*math.pi/2; x,z=round(math.cos(a)),round(math.sin(a)); m.box(f(x*w,.53,z*w),(.07 if x else w,.57,w if x else .07),ROPE,rot,1,1.25); p,q=(x-z)*w,(z+x)*w; m.log(f(p,1.12,q),f((x+z)*w,1.12,(z-x)*w),.11,THATCH,6,0,1.5); m.log(f(p,-.05,q),f(p,1.2,q),.085,DARK,5,0); m.log(f(p*1.03,.55,q*1.03),f((x+z)*w*1.03,.55,(z-x)*w*1.03),.05,THATCH,4,0,1.5)
    for x,y,z in sacks: m.kit('sack',*f(x,y,z),(x*90+z*50)%360,.62,mat=E); m.log(f(x,y+.45,z),f(x*.9,1.15,z*.9),.02,ROPE,3,0)
    return f
def c_burner(m,p,k=1.):                                          # a ring of iron with a real fire in it
    p=A(*p); m.log(p-A(0,.12,0),p+A(0,.1,0),.3*k,METAL,8,0,1.,r2=.42*k); m.log(p-A(0,.45,0),p-A(0,.1,0),.1*k,METAL,6,0,1.); m.kit('hearth',*(p+A(0,.06,0)),30,(.75*k,.95*k,.95*k))
def c_moss(m,p,k,rot=(0,0,0)): n=int(abs(p[0]*7+p[2]*3))%3; m.kit('twig%d'%n,*p,(p[0]*53+p[2]*31)%360,(k,k*.24,k*.85),rot=rot)      # a cushion of moss or low leaves
def c_bowl(m,p,k=1.,wall=None):                                  # a bowl of stone with embers in it. wall: it sits on a stone that sticks out of a wall that looks this way
    p=A(*p); m.log(p,p+A(0,.2*k,0),.24*k,STONE,7,0,7.,r2=.46*k); m.kit('embers',*(p+A(0,.13*k,0)),(p[0]*70+p[2]*30)%360,(.78*k,1.1*k,.78*k)); m.solid(p+A(0,.15*k,0),(.36*k,.15*k,.36*k))
    if wall is not None: m.box(p+euler(0,wall)@A(.25,-.16*k,0),(.75*k,.17*k,.42*k),STONE,(0,wall,0),1,6.); m.box(p+euler(0,wall)@A(.42*k,-.45*k,0),(.5*k,.15*k,.3*k),STONE,(0,wall,0),0,6.)
def c_step(m,y,R,R0=0.,x=0.,z=0.,n=12,h=.5,tile=STONE):           # a round step of stone, its top open where the next one stands
    m.k+=1
    for k in range(n):
        a,b=2*math.pi*k/n,2*math.pi*(k+1)/n; f=lambda t,q,g:A(x+math.cos(t)*q,g,z+math.sin(t)*q); d=f((a+b)/2,1,0)-A(x,0,z); c_face(m,[f(a,R,y),f(b,R,y),f(b,R0,y),f(a,R0,y)],tile,f(b,R,y)-f(a,R,y),4.6,(0,1,0),k*.37); c_face(m,[f(a,R,y),f(b,R,y),f(b,R+.12,y-h-.1),f(a,R+.12,y-h-.1)],tile,f(b,R,y)-f(a,R,y),4.6,d,k*.37)
    m.k+=1; [m.solid((x,y-h/2,z),(R*math.cos(math.pi/n),h/2,R*math.sin(math.pi/n)),(0,360/n*k,0)) for k in range(n//2)]
def c_fire(m,x,z,pot=1,big=1.,seats=(),far=2.5):                 # a fire with logs to sit on; seats: at which angles
    campfire(m,x,z,pot,big)
    for k,a in enumerate(seats):
        b=math.radians(a); p=(x+math.cos(b)*far*big**.5,.2,z+math.sin(b)*far*big**.5); t=A(math.sin(b),0,-math.cos(b))*.93; m.log(A(*p)-t,A(*p)+t,.23,LOG,7,0,3.,r2=.2); m.solid(p,(.9,.21,.21),(0,90-a,0)); m.solid((p[0],.1,p[2]),(.9,.1,.21),(0,90-a,0))
def c_pegs(m,x,z,R,n):                                           # the ropes round a round tent
    for k in range(n):
        if k in(2,3): continue
        d=A(math.cos(2*math.pi*k/n),0,math.sin(2*math.pi*k/n)); o=A(x,0,z); m.log(o+d*R*.93+A(0,1.5,0),o+d*(R+.95),.02,ROPE,3,0); m.log(o+d*(R+1.)-A(0,.1,0),o+d*(R+.88)+A(0,.3,0),.045,DARK,4,0)
def c_hide(m,x,y,z,tile,k):                                       # a skin laced into a frame
    P=[(-.55,.72),(-.2,.6),(.2,.62),(.6,.74),(.5,.3),(.6,-.1),(.78,-.6),(.35,-.52),(0,-.72),(-.35,-.5),(-.8,-.62),(-.58,-.05),(-.48,.32)]; P=[A(x+a*(1-.06*k),y+b,z) for a,b in P]
    for g in(1,-1):
        for j in range(len(P)): c_face(m,[P[j],P[(j+1)%len(P)],A(x,y,z+g*.02)],tile,(1,0,0),2.2,(0,0,g))
    for j in(0,3,5,6,8,10,11): q=P[j]; e=A(x+math.copysign(1.13,q[0]-x),q[1]+.1,z) if abs(q[0]-x)>.3 and j not in(0,3) else A(q[0]*1.,2.3,z) if j in(0,3) else A(q[0],.35,z); m.log(q,e,.015,ROPE,3,0)
    m.log((x-1.2,.35,z),(x+1.2,.35,z),.045,DARK,4,0); m.solid((x,y-.05,z),(1.2,1.3,.05))
def c_tent(m,x,z,turn,L=2.6,w=2.1,h=2.5,tile=CANVAS,inside=1):     # a tent of cloth over two pairs of poles, tied to pegs, open in front, with a mat and beds inside
    h=h*1.3+.35; w=w*1.18; m.at(x,0,z,turn); m.room(.6,.1,0,1,'tent'); q=lambda u,v,a:A(u*L*(1+.04*v),h*(1-v)-.1*(1-u*u)*(1-v)-.2*math.sin(math.pi*v)*(1-.45*u*u)+.03*v,a*(w*v-.02)); g=math.degrees(math.atan2(h,w)); m.k+=1
    for a in(1,-1):
        for i in range(4):
            for j in range(2):
                Q=[q(-1+i/2,j/2,a),q(-1+i/2,j/2+.5,a),q(-.5+i/2,j/2+.5,a),q(-.5+i/2,j/2,a)]; W=[(i%2/2,1-j/2),(i%2/2,.5-j/2),(i%2/2+.5,.5-j/2),(i%2/2+.5,1-j/2)]; [m.face([Q[k] for k in o][::s_*a],[W[k] for k in o][::s_*a],t) for t,s_ in((tile,1),(CANVAS,-1)) for o in((0,1,2),(0,2,3))]
        m.solid((0,h/2,a*w/2),(L,.04,math.hypot(h,w)/2),(a*g,0,0)); F=[q(1,1,a),q(1,0,a)-A(0,.04,0),A(L+.4,.05,a*w*.66)]; [c_face(m,F,t,(0,1,0),2.6,(s_,0,0)) for t,s_ in((tile,1),(CANVAS,-1))]      # half of the door, pulled aside
        for e in(1,-1): m.log((e*(L-.06*(e<0)+.05),-.1,a*w*1.02),(e*(L-.06*(e<0)+.05),h+.32,-a*w*.1),.065,DARK if e>0 else LOG,4,0,5.);
        m.log((a*(L+.05),h+.05,0),(a*(L+1.55),.1,0),.02,ROPE,3,0); m.log((a*(L+1.65),-.1,0),(a*(L+1.45),.32,0),.05,DARK,4,0,r2=.03); [m.log((u*L*1.04,-.1,a*(w+.12)),(u*L*1.04,.22,a*(w-.03)),.045,DARK,3,0,ends=0) for u in(-.94,0,.94)]
    B_=[A(-L,0,-w),A(-L,h,0),A(-L,0,w)]; [c_face(m,B_,tile if s_<0 else CANVAS,(0,0,1),2.6,(s_,0,0)) for s_ in(1,-1)]; m.k+=1; m.log((-L-.15,h+.02,0),(L+.15,h+.02,0),.06,DARK,6,0); m.solid((-L,h*.225,0),(.04,h*.225,w*.55)); m.box((0,.015,0),(L*.96,.025,w*.88),ROPE,hit=0,m=5.5,skip='y-')
    if inside:
        for s_,t in((-1,FLAG),(1,DIRT)): X=-.25 if s_>0 else 0; m.box((X,.1,s_*w*.44),(1.,.08,.4),CANVAS,hit=0,skip='y-'); m.box((X+.25,.13,s_*w*.44),(.78,.08,.43),t,hit=0,m=1.2,skip='y-') if t!=FLAG else m.box((X+.25,.13,s_*w*.44),(.78,.08,.43),FLAG,hit=0,m=1.6,skip='y-'); m.log((X-.82,.24,s_*w*.44-.34),(X-.82,.24,s_*w*.44+.34),.12,CANVAS,5,0)
        m.lantern(.6,h-.6,0)
    m.at()
@kind(4)
def balloon(m,r,i):
    if i==0:
        C=A(0,17,0); E=euler(12,0,8); at=c_bag(C,E,[(8.1,0),(7.55,3.),(6.2,5.3),(4.1,6.9),(1.5,7.5),(-1.2,7.3),(-3.8,6.15),(-6.1,4.4),(-7.9,2.6),(-9.,1.35)]); P=c_skin(m,at,12,9,(FLAG,CANVAS,CANVAS)); ball(m,C,7.5,8.1,7.5,(12,0,8)); B=A(2.,5.8,-1.7)
        f=c_basket(m,B,sacks=((1.9,-.05,.7),(-1.9,.0,-.6),(.6,-.1,-1.9))); m.solid(B+A(0,2.6,0),(.45,.5,.45))
        for k in range(0,24,4): c_tube(m,[at(k/24,j,.985) for j in range(10)],[.05,.05],3,9,ROPE,0,2.,0)       # the net: ropes along the seams, one round the middle, and on down to the basket
        c_tube(m,[at(k/12,4.4,1.035) for k in range(13)],[.06,.06],3,12,ROPE,0,2.,0); c_tube(m,[at(k/8,9,1.02) for k in range(9)],[.08,.08],4,8,DARK,0,2.,0)
        for k in range(8): a=2*math.pi*(k+.5)/8; m.log(at((k+.5)/8,9,1.02),f(max(-1.6,min(1.6,2.2*math.cos(a))),1.15,max(-1.6,min(1.6,2.2*math.sin(a)))),.03,ROPE,3,0)
        c_burner(m,(1.6,7.75,-1.8)); [m.log(f(a*1.5,1.15,b*1.5),A(1.6+a*.3,7.7,-1.8+b*.3),.04,METAL,4,0) for a in(1,-1) for b in(1,-1)]      # four rods hold the burner over the basket
        for x,z,h in((-9,-5,15),(9.5,-6,16),(1,11,14)): d=A(x*.93,h,z*.93); m.log((x,-.4,z),d,.4,LOG,8,1,4.,r2=.3); m.log(d-A(0,.7,0),d-A(0,.35,0),.36,ROPE,8,0,1.); m.log(d-A(0,.5,0),C+(d-C)*.7,.07,ROPE,5,0); [(m.log(d-A(0,.5,0),e,.05,ROPE,5,0),m.log(e-A(0,.4,0),e+A(0,.35,0),.1,DARK,5,0)) for e in(A(x*1.5,0,z*1.5),)]; c_stone(m,r,(x+.5,-.3,z+.3),(.55,.5),.9,(0,x*20,0),6,1,.7,hit=0); c_stone(m,r,(x-.4,-.3,z-.4),(.6,.45),.8,(0,z*20,0),6,1,.7,hit=0)
        ladder(m,2.,0,6.7,1.7,.25,.28); clutter(m,r,[(6,3)]); return 17,[(-2.5,0,2,-30)],[(0,0,12)]
    if i==1:                                                     # it lies on the ground, half empty
        S_=np.linspace(-9.6,10.2,13); wd=np.interp(S_,(-9.6,-9.,-6,-1,4,7.5,10.2),(.9,3.6,7.6,9.2,6.8,3.4,1.1)); hg=np.interp(S_,(-9.6,-8.4,-5.5,-2.6,.6,3.4,6,8,10.2),(.12,.75,2.9,4.9,3.1,1.7,1.5,.8,.55)); mid=np.interp(S_,(-9.6,-3,2,10.2),(-1.2,-.7,.9,0))
        def at(a,j,s_=1.):                                       # still some air under the cloth at one end; the rest has sunk down in folds that run to the mouth
            W=np.arange(13); t=(a*2-1)*1.0; x=math.sin(t*math.pi/2); z,w,h,c=(float(np.interp(j,W,q)) for q in(S_,wd,hg,mid)); y=h*max(0,1-abs(x)**2.4)**.62*(1-.17*(1-s_)/.028)+.05+.16*abs(math.sin(a*41+j*1.3))*min(1,h)*(abs(x)<.97)
            return A(c+x*w*(1+.05*math.sin(j*2.3+a*9)),y+(s_-1.)*max(0,20*(s_>1)),z+.35*math.sin(a*17)*(j in(0,12)))
        c_skin(m,at,9,12,(CANVAS,FLAG,CANVAS),inner=0,cols=2)
        for z,w,h,c in((-7.4,4.3,1.2,-1.),(-4.8,6.,2.7,-.9),(-2.4,6.4,4.,-.6),(0.,6.4,3.,.3),(2.6,5.8,1.8,.9),(5.,4.2,1.4,.7),(7.4,2.5,.8,.3)): m.solid((c,h*.45,z),(w,h*.45,1.3)); m.solid((c,h*.2,z),(w*1.3,h*.2,1.3))
        f=c_basket(m,A(0,1.75,13.4),(0,20,68),1.6); e=[f(p,1.15,q) for p,q in((-1.6,-1.5),(-1.6,1.5),(1.5,-1.6),(1.5,1.6))]; [m.log(A(x,.5,10.),q,.045,ROPE,4,0) for x,q in zip((-.8,-.3,.4,.9),sorted(e,key=lambda q:q[0]))]; m.solid((0,.7,11.3),(1.,.5,1.2)); m.log((-2.6,.2,13.1),(-2.2,.22,13.9),.45,METAL,8,1,1.); [m.kit('sack',x,0,z,x*70,.7) for x,z in((2.3,12.2),(2.9,12.7),(-2.7,11.9))]
        [m.crate(x,0,z,U(r,.3,.5),U(r,0,90)) for x,z in((4,14),(-3.6,15),(5.6,11.6))]; m.log((10,-.3,-4),(4.2,5.1,-2.2),.3,LOG,7,r2=.22); c_tent(m,-11,8,30,2,1.6,2,FLAG); return 18,[(-5,0,13,30)],[(0,0,11),(0,13,4)]
    if i==2:                                                     # a long airship at its mast
        C=A(0,20,0); at=c_bag(C,euler(0,0,-90),[(14.4,0),(13.9,1.5),(12.3,2.95),(9.4,4.4),(5.,5.4),(0,5.65),(-5,5.15),(-9.2,3.95),(-12.6,2.3),(-14.4,.7),(-14.8,0)]); c_skin(m,at,14,10,(FLAG,CANVAS,CANVAS,CANVAS,CANVAS,CANVAS,CANVAS),inner=0); ball(m,C,14.4,5.6,5.6)
        m.box((0,11.9,0),(5.4,.12,1.6),PLANK,m=2.2)
        for z in(1.55,-1.55):                                    # the gondola: a hull with a keel, a sharp end at the back, a rail and posts
            s_=1 if z>0 else -1; m.box((0,12.42,z),(5.4,.5,.06),PLANK); m.log((-5.4,12.98,z),(5.4,12.98,z),.08,DARK,6,0); [m.log((x,11.4,z*1.02),(x,13.,z*1.02),.07,DARK,5,0) for x in(-5.35,-1.6,1.6,5.35)]
            c_face(m,[(-5.4,11.95,z*1.03),(5.4,11.95,z*1.03),(5.0,10.75,0),(-5.2,10.75,0)],DARK,(1,0,0),2.2,(0,-1,s_)); [c_face(m,Q,PLANK,(1,0,0),2.,(-1,0,s_*q)) for q in(1,) for Q in([(-5.4,12.92,z*1.03),(-7.1,12.92,0),(-7.,11.95,0),(-5.4,11.95,z*1.03)],[(-5.4,11.95,z*1.03),(-7.,11.95,0),(-5.2,10.75,0)])]; m.log((-5.4,12.98,z),(-7.1,12.98,0),.07,DARK,5,0); c_face(m,[(5.4,11.95,z*1.03),(5.4,11.95,0),(5.,10.75,0)],DARK,(0,0,1),2.2,(1,0,0))
        c_face(m,[(-5.4,12.9,1.6),(-5.4,12.9,-1.6),(-7.1,12.9,0)],PLANK,(1,0,0),2.,(0,1,0)); m.solid((-6.1,12.2,0),(.7,.75,.8)); m.log((-7.05,10.95,0),(-7.1,13.2,0),.09,DARK,5,0); m.log((-7.4,12.4,0),(-6.6,12.4,0),.16,METAL,7,0,1.); [m.box((-7.42,12.4+math.cos(a)*.75,math.sin(a)*.75),(.03,.62,.17),PLANK,(math.degrees(a),0,0),0,1.4,1) for a in(.5,2.6,4.7)]      # and a screw that drives it
        shell(m,-3.4,12.04,0,1.45,1.35,1.9,90,PLANK,.6,floor=0,name='airship cabin'); hx=(-10.5,-5.2,-.4,4.6,9.2)
        for x in hx:                                             # hoops round the bag; from them the gondola hangs
            j=float(np.interp(-x,[-14.4,-13.9,-12.3,-9.4,-5,0,5,9.2,12.6],range(9))); c_tube(m,[at(k/12,j,1.032) for k in range(13)],[.06,.06],3,12,ROPE,0,2.,0)
            for z in(1.55,-1.55): R_=math.hypot(*(at(0,j)-C)[1:]); q=1 if z>0 else -1; e=C+A(x,-R_*.8,q*R_*.6); m.log(A(max(-5.35,min(5.35,x*.62)),12.98,z),e,.04,ROPE,4,0)
        for a in range(4):                                       # four fins with a frame
            u=A(0,*[(1,0),(0,1),(-1,0),(0,-1)][a]); n=np.cross(u,A(1,0,0)); F=[C+A(-10.3,0,0)+u*3.35,C+A(-13.2,0,0)+u*5.4,C+A(-15.1,0,0)+u*5.2,C+A(-14.5,0,0)+u*.6]; [c_face(m,F,FLAG,(1,0,0),2.4,n*g) for g in(1,-1)]; [m.log(F[k],F[k+1],.07,DARK,4,0) for k in range(3)]
        frame(m,16,3,1.4,4,18.5,0,4,.3); deck(m,16,2.6,ox=18.5,gap=0); m.log((14.3,20,0),(14.9,20,0),.3,METAL,8,0,1.,r2=.15); m.log((18.5,15.9,0),(18.5,20.4,0),.16,DARK,7,0); m.log((18.5,20.1,0),(14.8,20,0),.07,ROPE,5,0); [m.log((18.5,19.9,0),(18.5+a*1.8,16,b*1.8),.035,ROPE,3,0) for a,b in((1,1),(1,-1))]; bridge(m,(16.1,16,0),(5.3,12.1,0),.8,.7); ladder(m,18.5,0,16,3.6,2.7); return 25,[(2.6,12.05,-.7,0),(19.8,16,-1.6,20)],[(18.5,0,6)]
    C=A(-1.4,11,0); E=euler(0,0,24); at0=c_bag(C,E,[(6.6,0),(6.,2.6),(4.6,4.4),(2.4,5.3),(0,5.4),(-2.4,4.7),(-4.7,3.2),(-6.5,1.6)])
    def at(a,j,s_=1.): p=at0(a,j,s_); q=p-A(3.6,12.6,1.); l=np.linalg.norm(q*A(1,.6,1)); return p-A(1.3,.5,.1)*max(0,1-l/3.6)*1.5      # pushed in where the tree holds it
    c_skin(m,at,12,7,(FLAG,CANVAS),tear=((9,2),(9,3),(9,4),(10,3))); ball(m,C-A(.4,0,0),4.8,6.2,5.,(0,0,24)); [c_tube(m,[at(k/24,j,.985) for j in range(8)],[.05,.05],3,7,ROPE,0,2.,0) for k in range(0,24,6)]; c_tube(m,[at(k/8,7,1.02) for k in range(9)],[.07,.07],4,8,DARK,0,2.,0)
    T=c_tube(m,[A(5.1,-.4,1.1),A(4.9,4,1.),A(4.3,9,.9),A(3.9,13,.5),A(3.4,16.4,.8)],[.75,.55,.45,.32,.1],8,8,LOG,1,3.); [c_tube(m,[A(5.05,.9,1.1),A(5.05+math.cos(a)*1.,.35,1.1+math.sin(a)*1.),A(5.05+math.cos(a)*2.1,-.2,1.1+math.sin(a)*2.1)],[.4,.28,.1],5,3,LOG,0,3.,0) for a in(.3,1.7,3.3,4.9)]
    for p,q,e,w in((A(4.7,6.4,1.),A(6.2,7.4,2.4),A(7.6,9.4,3.1),.24),(A(4.3,9.3,.9),A(2.4,10.2,4.),A(.2,12.6,5.3),.28),(A(4.,12,.6),A(4.6,13.4,-1.8),A(3.4,15.1,-4.1),.2),(A(3.9,13,.5),A(5.3,14.2,1.6),A(7.2,15.2,1.8),.18),(A(4.5,8,.9),A(3.4,8.8,-2.6),A(1.,10.2,-5.2),.26)):      # branches that bend round the balloon
        c_tube(m,[p,q,e],[w,w*.7,.04],5,4,LOG,1,3.,0); d=(e-q)*.6; c_tube(m,[q,q+A(d[2]*.3,.7,-d[0]*.3)+d*.4,q+A(d[2]*.5,1.7,-d[0]*.5)+d*.7],[w*.5,w*.3,.03],4,2,LOG,0,3.,0)
    f=c_basket(m,A(1.8,3.2,-.6),(10,0,-22),1.3,sacks=((1.5,0,.4),)); [m.log(at((k+.5)/6,7,1.02),f(1.3*math.copysign(1,math.cos(a)),1.15,1.3*math.sin(a)),.035,ROPE,3,0) for k in range(6) for a in(2*math.pi*(k+.5)/6,)]; m.log((4.9,5.6,1.),f(1.3,1.1,1.2),.04,ROPE,4,0)
    c_fire(m,-6,5,seats=(60,200)); m.bed(-7,-2,0,0); m.log((-8.2,-.1,-3.2),(-8.2,2.3,-3.2),.06,DARK,5,0); m.log((-8.2,-.1,-.8),(-8.2,2.3,-.8),.06,DARK,5,0); K_=[A(-8.3,2.3,-3.3),A(-8.3,2.3,-.7),A(-5.4,1.4,-.7),A(-5.4,1.4,-3.3)]; [c_face(m,K_,t,(1,0,0),2.6,(0,g,0)) for t,g in((FLAG,1),(CANVAS,-1))]; [m.log((-5.45,-.1,z),(-5.45,1.45,z),.05,DARK,4,0) for z in(-3.2,-.8)]; m.solid((-6.85,1.85,-2.),(1.5,.04,1.3),(0,0,-17)); clutter(m,r,[(2.6,6)]); return 14,[(-3.4,0,-4.4,20)],[(0,0,9)]      # caught in a dead tree

@kind(5,1)
def circle(m,r,i):
    N=[14,9,20,11,7][i]; R=[14,10,17,12,13][i]
    for k in range(N):
        a=2*math.pi*k/N; h=[8,11,4.6,6.5,15][i]*U(r,.9,1.1)*(.4 if (k*7+i)%11==3 else 1); two=i==0 and k in(0,1,2,3,6,7,8,9,12,13); h=8. if two else h; q=R*(1 if i!=3 else .55+.6*k/N); yaw=-math.degrees(a); lit=i==2 and k in(1,6,11,16); lean=(U(r,-5,5),U(r,-4,4)) if not two and not lit else (0,0)
        T=c_stone(m,r,(math.cos(a)*q,-.8,math.sin(a)*q),([.95,1.2,.68,.9,1.6][i],[1.65,1.3,1.15,1.5,2.1][i]),h+.8+.1*two,(lean[0],yaw+(35 if i==3 else 0),lean[1]),6,2 if h<8.5 else 3,.86 if two or lit else U(r,.62,.86),top=.03 if two or lit else .13)
        if k%4==0: c_moss(m,(math.cos(a)*q+1.1,.05,math.sin(a)*q+.6),.8)
        if i==0 and k in(0,2,6,8,12): b=a+math.pi/14; c_stone(m,r,(math.cos(b)*13.7+math.sin(b)*4.15,8.42,math.sin(b)*13.7-math.cos(b)*4.15),(.95,.6),8.3,(90,-math.degrees(b),0),6,2,.95,top=.04,jag=.05)      # it lies on two stones
        if lit: c_bowl(m,T-A(0,.06,0),1.1)
        if i==4 and k in(1,3,5): c_bowl(m,(math.cos(a)*(q-1.95),h*.42,math.sin(a)*(q-1.95)),1.5,yaw)
    if i==0: [c_stone(m,r,(math.cos(a)*6,-.6,math.sin(a)*6),(1.,1.35),11.4+U(r,-.6,.4),(U(r,-2,2),-math.degrees(a),U(r,-2,2)),6,3,.74) for a in np.arange(5)*1.257+.3]; [c_stone(m,r,euler(0,18)@A(x,-.3,0),(.55,1.35),1.15,(0,18,0),6,1,.95,top=.03) for x in(-1.7,1.7)]; c_stone(m,r,(0,.78,0),(2.9,1.95),.45,(0,18,0),8,1,.95,top=.06,box=3.); c_bowl(m,(0,1.22,0),1.); [m.kit('candle',*(euler(0,18)@A(x,1.22,z)),0,1.7) for x,z in((-1.7,.5),(1.6,-.6),(2.,.4))]
    if i==1: c_stone(m,r,(0,-.6,0),(2.15,2.05),21.2,(0,20,0),7,5,.56,top=.07); [c_bowl(m,(math.cos(a)*(2.25-k*.17),5.4+k*2.9,math.sin(a)*(2.25-k*.17)),1.4,-math.degrees(a)) for k,a in enumerate((-.35,1.22,2.79))]; [c_moss(m,(math.cos(a)*2.4,.1,math.sin(a)*2.4),1.) for a in(.4,2.,4.3)]
    if i==2: [c_step(m,y,q,p) for y,q,p in((.5,8,5.9),(1.,6,3.9),(1.5,4,0))]; m.log((0,1.4,0),(0,3.05,0),.95,STONE,10,1,3.,r2=.62); m.log((0,3.,0),(0,3.75,0),.6,STONE,10,1,3.,r2=1.25); m.log((0,3.7,0),(0,3.78,0),1.02,DIRT,10,0); m.kit('hearth',0,3.76,0,25,(2.1,1.5,2.1)); [c_stone(m,r,(math.cos(a)*11+math.sin(a)*1.9,.45,math.sin(a)*11-math.cos(a)*1.9),(.8,.55),3.9,(90,-math.degrees(a),0),6,1,.93,top=.06,jag=.09) for a in np.arange(6)*1.047]      # each step is a drum of stone, not a sheet in the air
    if i==3: [c_stone(m,r,(x,-.3,z),(.8,.75),1.65,(0,x*40,0),6,1,.85,top=.05) for x,z in((-3,0),(1,-1),(0,3))]; c_stone(m,r,(-1,1.18,1),(3.7,2.5),.85,(2,40,-2),9,1,.94,top=.1,box=2.6); c_bowl(m,(-1,2.0,1),1.3); [m.kit('candle',x,2.02,z,0,1.8) for x,z in((-2.3,.9),(.1,1.9),(-.4,-.3))]; c_moss(m,(1.4,.05,2.6),1.1)
    if i==4:                                                     # a big stone head in the middle, sunk in to its chin, with fires for eyes
        t=(-5,25,2); R_=euler(*t); g=lambda x,y,z:R_@A(x,y,z)+A(0,4.2,0); c_stone(m,r,g(0,-4.9,0),(2.75,2.85),6.6,t,8,2,1.02,top=.03,jag=.04,box=3.2); c_stone(m,r,g(0,1.5,0),(2.8,2.9),3.2,t,8,2,.66,top=.16,jag=.05,box=3.); m.log(g(0,1.45,0),g(0,1.85,0),2.62,STONE,9,0,7.)
        c_stone(m,r,g(0,-1.6,2.75),(.75,.75),3.2,(-13,25,2),6,1,.5,top=.08,jag=.04); c_stone(m,r,g(-2.45,2.05,2.6),(.55,.42),4.9,(-5,25,-88),6,2,.96,top=.05,jag=.05); [c_stone(m,r,g(-1.35,y,2.62),(.27,.4),2.7,(-5,25,-88),5,1,.9,top=.05,jag=.05,hit=0) for y in(-2.35,-2.95)]; c_stone(m,r,g(0,-4.6,2.3),(1.4,.75),1.1,t,6,1,.8,jag=.05)
        for a in(1,-1): m.box(g(a*1.3,1.02,2.68),(.78,.6,.12),DIRT,t,0,2.); c_stone(m,r,g(a*1.3,-.35,2.6),(.95,.55),.75,t,6,1,.75,jag=.05,hit=0); m.kit('embers',*g(a*1.3,.42,2.92),a*40,.72); c_stone(m,r,g(a*2.8,-1.9,.1),(.4,.85),3.4,t,6,1,.8,jag=.06)
    a=U(r,0,6); clutter(m,r,[(math.cos(a)*R*.62,math.sin(a)*R*.62)]); [m.torch(math.cos(a+k*2.1)*R*.72,0,math.sin(a+k*2.1)*R*.72) for k in range(3)]; b=a+1; return R+4,[(math.cos(b)*R*.55,.0 if i!=2 else 0,math.sin(b)*R*.68,45)],[(0,0,R+2)]

@kind(5)
def aqueduct(m,r,i):
    n=[5,3,7,4,2][i]; S=[12,17,9,11,20][i]; H=[19,24,13,16,28][i]; fall=[(4,),(),(2,3),(),()][i]; two=i==3; bend=[0,0,8,0,0][i]; P=[]; turn=0; p=A(-(n*S)/2,0,-bend*n/3)
    for k in range(n+1):
        P.append((p.copy(),turn)); turn=k*bend; p=p+euler(0,turn)@A(S,0,0)
    for k,(q,t) in enumerate(P):
        gone=k-1 in fall and k in fall; last=bool(fall) and k==n and n-1 in fall; h=H*(.35 if gone else 1 if not last else .58); w=S*.155; T=H+S*.42; th=1. if S<15 else 1.25; b=S*.42-.85-th-.3; nw=9 if S<15 else 13
        o=b_to(m,q[0],0,q[2],t); m.box((0,h/2-.1,0),(w,h/2+.1,2.5),STONE,m=3.,up=1); m.box((0,.3,0),(S*.21,1.1,3.3),STONE,m=3.,up=1); m.box((0,1.55,0),(S*.183,.25,2.9),STONE,m=3.)      # the pier on its foot
        if gone or last:                                         # what is left of a pier: every corner broken off at its own height
            for x,z,g in((1,1,1.3),(-1,1,.45),(1,-1,.7),(-1,-1,2.1)): m.box((x*w*.5,h+g/2-.02,z*1.24),(w*.5+.03,g/2+.02,1.25),STONE,(0,x*z*2,0),1,3.,1)
        else:
            m.box((0,H-.1,0),(w+.38,.24,2.88),STONE,m=3.); m.box((0,H-.46,0),(w+.18,.14,2.68),STONE,hit=0,m=3.); m.box((0,(H+T-.6)/2,0),(w,(T-.6-H)/2,2.3),STONE,m=3.,up=1)      # its head, and the wall between the arches
            if two: m.box((0,H*.42-.1,0),(w+.3,.2,2.8),STONE,hit=0,m=3.)
            else: m.box((0,H*.52,0),(w+.1,.16,2.6),STONE,hit=0,m=3.)
            for sg,open_ in((-1,k==0 or k-1 in fall),(1,k==n or k in fall)):
                if not open_: continue                           # here the next arch broke off: its first stones still stand out from the pier, and the channel ends in broken stones
                e_=k in(0,n) and not(sg>0 and k in fall) and not(sg<0 and k-1 in fall); j_=(2 if S<15 else 3) if e_ else (3 if S<15 else 4); a_=S/2-w; x0=(1-math.cos(math.pi*j_/nw))*(a_+th*.3)
                u=b_to(m,sg*S/2,H+.12,0); b_span(m,a_,b,th,S*.42-.72,2.3,nw,range(j_) if sg>0 else range(nw-j_,nw)); m.o,m.r=u
                for z,x1 in((-1.8,x0+.35),(-.25,x0-.2),(1.45,x0+.7)): L=w+max(.3,x1); hz=.8 if z else .9; m.box((sg*L/2,T+.01*z,z),(L/2,.59,[.8,.85,1.05][0 if z<-1 else 1 if z<0 else 2]),STONE,(0,0,0),1,3.)
                for a in(1,-1): L=w+x0*(.75 if a>0 else .3); m.box((sg*L/2,T+1.05,a*2.3),(L/2,.5,.3),STONE,m=3.); m.box((sg*L*.3,T+1.72,a*2.3),(L*.3,.2,.3),STONE,m=3.)
        m.o,m.r=o
        if k<n:
            t1=P[k+1][1]; c=(q+P[k+1][0])/2; o=b_to(m,c[0],H+.12,c[2],t1); a_=S/2-w
            if k not in fall: b_span(m,a_,b,th,S*.42-.72,2.3,nw)
            if two: m.o,m.r=o; o=b_to(m,c[0],H*.42+.1,c[2],t1); b_span(m,a_,S*.3-.6-.95-.2,.95,S*.3-.6,2.1,9); m.box((0,S*.3-.1,0),(S/2,.5,2.35),STONE,m=3.)
            m.o,m.r=o
            if k not in fall:
                T=H+S*.42; R=euler(0,t1); m.box((c[0],T,c[2]),(S/2+.1,.6,2.6),STONE,(0,t1,0),1,3.)
                for a in(1,-1): o=R@A(0,0,a*2.35); m.box((c[0]+o[0],T+1.2,c[2]+o[2]),(S/2,.65,.28),STONE,(0,t1,0),1,3.,1); m.box((c[0]+o[0],T+1.94,c[2]+o[2]),(S/2+.02,.1,.38),STONE,(0,t1,0),1,3.)
                for z in(.2,1.2): o=R@A(0,0,z); m.box((c[0]+o[0],T+.7,c[2]+o[2]),(S/2,.14,.12),STONE,(0,t1,0),1,3.)      # the channel for the water: dry now, the leaves lie in it
                o=R@A(0,0,.7); m.box((c[0]+o[0],T+.62,c[2]+o[2]),(S/2,.03,.4),LEAVES,(0,t1,0),0,2.,skip='y-')
                if (k+i)%2==0: o=R@A(0,0,2.6); m.banner(c[0]+o[0],T-.4,c[2]+o[2],t1,U(r,.8,1.2),U(r,4,6.5))
    T=H+S*.42+.6; c=(P[0][0]+P[1][0])/2; e=(P[1][0]+P[2][0])/2 if n>1 else c; rocks(m,r,10 if fall else 5,n*S*.3 if not fall else 4,n*S*.42,.6,1.7)
    for k in fall[:1]:                                           # stones of the arch that fell, under the gap
        c_=(P[k][0]+P[k+1][0])/2
        for x,z,w_ in((-1.8,1.6,(5,30,85)),(1.9,-1.4,(-4,-50,20)),(3.2,3.4,(82,10,0))): o=b_to(m,c_[0]+x,.55,c_[2]+z); m.r=m.r@euler(*w_); b_stone(m,[(-.5,-.55),(-.72,.6),(.72,.6),(.5,-.55)],-1.3,1.3); m.solid((0,0,0),(.6,.57,1.3)); m.o,m.r=o
    if i==1: gable(m,-S*.5,S*.5,T+3,2.6,1.6,SHINGLE,.4); b_gab(m,-S*.5,S*.5,T+3,2.6,1.6,.4,0,8,(1.9,),(-S*.45,0,S*.45)); [m.log((0,T,z),(0,T+3.3,z),.15,LOG,7) for z in(-1.9,1.9)]; [m.log((x*S*.45,T+2.2,z),(x*(S*.45-1.2),T+3.15,z),.08,DARK,5,0) for x in(1,-1) for z in(-1.9,1.9)]; [m.log((x,T,z),(x,T+3.42,z),.15,LOG,7) for x in(-S*.45,S*.45) for z in(-1.9,1.9)]; m.table(0,0,1.3,.5,y=T); m.lantern(.5,T+1.02,0); ladder(m,P[1][0][0]+0,0,T+1.6,3.6,3) if 0 else None
    if i==4: m.log((e[0],T,0),(e[0],T+9,0),.2,LOG,8); m.banner(e[0]+1.6,T+8.6,0,0,1.5,4.4); [m.box((x,T+2.1,z),(.7,.7,.4),STONE,m=2.) for x in range(-18,19,5) for z in(2.35,-2.35)]
    m.crate(e[0]+1.4,T,e[2],.45,10); g=P[1][0]; return n*S/2+7,[(c[0],T,c[2]-1.2,0),(g[0]+S*.5,0,g[2]+(4 if bend==0 else 5),0)],[(q[0],q[2],4.6) for q,_ in P]
# ---- the house of the giant lumberjack. There is only one. Drawn as if a person lived there, then made 11 times as big ----
m=new('giant'); K=11.; m.den=K/2.6; gw,gd,gh=2.9,2.3,2.75
m.box((0,-.13,0),(gw+.12,.14,gd+.12),STONE,m=2.); m.box((0,.02,0),(gw,.03,gd),PLANK,m=2.2)
m.wall(-gw,gd,gw,gd,gh,((gw-.62,gw+.62,.03,2.2),(.45,1.55,.95,1.95),(2*gw-1.55,2*gw-.45,.95,1.95)),.15,y=.04); m.wall(-gw,-gd,gw,-gd,gh,((1.75,3.,.95,1.95),),.15,y=.04); m.wall(-gw,-gd,-gw,gd,gh,((1.3,2.6,.95,1.95),),.15,y=.04); m.wall(gw,-gd,gw,gd,gh,((3.15,4.2,.95,1.95),),.15,y=.04)
few_=set(m.few)
for x,z,t,w in((-gw+1.,gd,0,1.1),(gw-1.,gd,0,1.1),(-.525,-gd,180,1.25),(-gw,-.35,-90,1.3),(gw,1.375,90,1.05)):
    with a_on(m,x,1.45,z,t): a_shutters(m,w,1.,.19)
for a in(1,-1): m.box((a*.71,1.1,gd+.17),(.08,1.15,.07),DARK,hit=0)
m.box((0,2.3,gd+.17),(.95,.09,.08),DARK,hit=0); a_porch(m,gd+.06,2.42,1.2,1.05,.42,SHINGLE,-.13); a_leaf(m,.69,.04,gd+.24,-82,1.18,2.12); m.solid((.79,1.1,gd+.82),(.04,1.06,.58),(0,8,0)); m.few=few_      # big things are drawn from far away too
L=math.hypot(gd+.45,1.9)/2; g=math.degrees(math.atan2(1.9,gd+.45))
for a in(1,-1):
    for b in(1,-1): m.box((a*(gw+.42),gh+.8,b*(gd+.45)/2),(.035,.11,L),DARK,(b*g,0,0),0)
m.box((gw-.2,4.84,-.15),(.3,.08,.58),STONE,hit=0,m=1.4); m.box((gw-.2,4.98,-.15),(.13,.07,.3),DARK,hit=0)
for a in(1,-1): m.slab((-gw-.4,gh-.15,a*(gd+.45)),(2*gw+.8,0,0),(0,1.9,-a*(gd+.45)),.13,SHINGLE,DARK,1.6)
for a in(1,-1): m.point(a*gw,gh,0,(gd+.45)*1.75/1.9,1.75,.06)
for x in(-1.9,0,1.9): m.log((x,gh-.05,-gd),(x,gh-.05,gd),.09,DARK,7); m.log((x,gh-.05,0),(x,gh+1.45,0),.07,DARK,6)
m.log((-gw-.5,gh+1.77,0),(gw+.5,gh+1.77,0),.09,DARK,7,0)
m.box((gw-.3,.95,-.8),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,.95,.5),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,1.45,-.15),(.3,.3,.8),STONE,m=1.4,up=1); m.box((gw-.2,3,-.15),(.22,1.8,.5),STONE,m=1.4,up=1); m.kit('hearth',gw-.34,.05,-.15,90,.86)      # the fireplace
for x,y,z in((-.1,1.02,-.55),(-.95,1.9,2.55),(.95,1.9,2.55)): [m.box((x+a*.1,y,z+b*.1),(.012,.19,.012),METAL,hit=0) for a in(1,-1) for b in(1,-1)]      # so big one sees that the lid of a lantern needs something to stand on
for a in(1,-1): m.box((a*.95,2.35,2.5),(.025,.025,.12),METAL,hit=0)
m.log((gw-.56,1.2,-.15),(gw-.56,.55,-.15),.015,ROPE,5,0); m.log((gw-.56,.55,-.15),(gw-.56,.3,-.15),.17,METAL,10)
m.table(-.6,-.35,.8,.5,.78,y=.04); m.bench(-.6,.5,.7,.17,.04); m.bench(-.6,-1.2,.7,.17,.04)
m.log((-.9,.87,-.4),(-.9,.98,-.4),.1,PLANK,9); m.box((-.35,.89,-.25),(.2,.02,.14),METAL,(0,20,0)); m.lantern(-.1,1.02,-.55); m.box((-.62,.93,-.62),(.16,.07,.1),THATCH,(0,15,0))
m.bed(-1.75,-1.65,.04,0); m.box((.4,.04,1.3),(.9,.012,.5),FLAG,hit=0,m=1.); m.shelf(1.1,-2.05,0,.8,1.7,.04,0); m.crate(2.45,.04,1.75,.26,8); m.crate(2.45,.56,1.72,.2,25); m.barrel(-2.55,.04,1.75,.26,.7); m.barrel(-1.95,.04,1.85,.24,.62)
for i in range(4): m.box((.55+i*.36,.725+.567*(i%2),-2.02),(.09,.09,.08),[METAL,ROPE,CANVAS,THATCH][i],hit=0)
def axe(x,y,z,ry,rz,L=1.25):                                      # a big felling axe: its handle goes up from its place, the head at the end
    R=euler(0,ry)@euler(0,0,rz); f=lambda a,b,c=0:A(x,y,z)+R@A(a,b,c); m.log(f(0,0),f(0,L),.035,PLANK,7); m.box(f(.02,L-.1),(.1,.1,.045),METAL,(0,ry,rz))
    e=[(.1,.09,.045),(.3,.22,.004),(.3,-.24,.004),(.1,-.09,.045)]
    for sg in(1,-1): Q=[f(a,L-.1+b,c*sg) for a,b,c in e]; m.face(Q if sg<0 else Q[::-1],[(0,.6),(1,1),(1,0),(0,.4)],METAL)
    c=f(.2,L-.1); q=quat(m.r@R); m.b.append((*(m.r@c+m.o),.11,.17,.03,*q))
axe(-2.71,.5,.9,90,8); axe(-2.71,.5,1.35,90,-6,1.1)
# in front of it: the block with his axe in it, piles of wood, a saw horse, a bench, stumps
m.log((2.1,-.16,4.1),(2.1,.42,4.1),.36,LOG,11); axe(2.95,1.15,4.1,0,115+0,1.0) if 0 else None
R=euler(0,-20)@euler(0,0,128); p=A(2.15,.47,4.1); h=p-R@A(.28,.9,0); axe(h[0],h[1],h[2],-20,128,1.0)
for r0 in range(5):
    for i in range(7-r0): m.log((-2.6+(i+r0*.5)*.27,-.05+r0*.235,3.4),(-2.6+(i+r0*.5)*.27,-.05+r0*.235,4.25),.13,LOG,7,0)
m.solid((-1.8,.35,3.83),(.95,.5,.42))
for r0 in range(3):
    for i in range(4-r0): m.log((-5.4,.05+r0*.42,-1.4+(i+r0*.5)*.5),(-3.5,.05+r0*.42,-1.4+(i+r0*.5)*.5),.25,LOG,9)
for x in(3.7,4.7):
    for a in(1,-1): m.log((x,-.15,1+a*.35),(x,.75,1-a*.2),.05,DARK,6)
m.log((3.3,.62,1),(5.2,.62,1),.15,LOG,9); m.box((4.35,.95,1),(.02,.16,.6),METAL,(-10,0,0)); m.box((4.35,1.05,.38),(.035,.14,.06),DARK,(-10,0,0)); m.box((4.35,.84,1.62),(.035,.14,.06),DARK,(-10,0,0))
for x,z,q in((-4.6,3.2,.4),(4.3,-2.2,.45),(-3.9,-3.7,.5),(.6,-4.1,.42),(5.2,3.7,.38),(-1,5.4,.45),(-5.6,1,.36),(3.2,5.6,.4)): m.log((x,-.2,z),(x,.16,z),q,LOG,11,1,2.,q*.85)
for a in(1,-1): m.torch(a*.95,-.13,2.75)
m.lantern(-.95,1.9,2.55); m.lantern(.95,1.9,2.55); m.box((0,2.42,2.52),(.45,.13,.03),PLANK); m.box((0,2.42,2.56),(.07,.09,.02),METAL,hit=0)
m.v=[v*K+A(0,1.4,0) for v in m.v]; m.b=[(b[0]*K,b[1]*K+1.4,b[2]*K,b[3]*K,b[4]*K,b[5]*K,*b[6:]) for b in m.b]
for k in range(7): m.den=1.; m.box((0,1.73-.24*k-.6,gd*K+(1.7+k*.85 if k else .9)),(9,.6,.95 if k else 1.75),STONE,m=2.6)      # steps for small people
m.room(0,1.95,14,1,'giant hall'); m.room(-20,1.95,-3,1,'giant bed'); m.room(20,1.95,10,1,'giant hearth')
GIANT_REFILL=[(-13,0,gd*K+4,0),(13,0,gd*K+4,0)]

# ==== where everything stands ====
G=pickle.load(open(sys.argv[1],'rb'))                          # base: type,x,z of the game's trees; mids: trunks of its ring; foot: middle of each trunk near the ground
rng=np.random.default_rng(20261228); NAMES=['ThickTree1','ThickTree2','ThickTree3','ThickTree4','SkinnyTree1','SkinnyTree2','SkinnyTree3','SkinnyTree4']; R_IN,R_OUT=430,985
base=[(x,z) for _,x,z in G['base']]; hard=np.array(base+[tuple(p) for p in G['mids']]+[tuple(p) for p in G['small']]+[(-105,-29),(75,-16),(169,-15),(-74,111),(125,137),(7,-140),(-157,-123),(-147,134),(165,322),(-95,355),(-284,-134),(143,-368),(283,-323),(369,53),(295,276),(-348,264),(-359,43)]); places=[]; refills=[]; circles=[]; trees=[]
ID={q.name:i for i,q in enumerate(M)}
def top_of(name): return float(max(v[1] for v in M[ID[name]].v))
def put(name,x,y,z,yaw,ref=(),circ=()):
    places.append((ID[name],x,y,z,yaw)); R=euler(0,yaw)
    for rx,ry,rz,t in ref: p=R@A(rx,ry,rz); refills.append((x+p[0],y+p[1],z+p[2],yaw+t))
    for cx,cz,r in circ: p=R@A(cx,0,cz); circles.append((x+p[0],z+p[2],r,top_of(name)))
LX,LZ=-29.,-1.; put('lodge',LX,1.27,LZ,0,[(9.3,0,-5.3,0)],[(0,0,18)]); put('wings',LX,1.27,LZ,0,[(17.2,0,-5.7,0)])
refills.append((-31.54,1.27,.48,20))                            # where the game has its own
taken=[(LX,LZ,29)]
def spot(r0,r1,need,tries=6000):                               # the free place that is furthest from everything
    best=None
    for _ in range(tries):
        a=rng.uniform(0,2*math.pi); r=math.sqrt(rng.uniform(r0*r0,r1*r1)); x,z=r*math.cos(a),r*math.sin(a)
        d=np.hypot(hard[:,0]-x,hard[:,1]-z).min()-need; e=min((math.hypot(x-t[0],z-t[1])-t[2]-need-46*(r0>300) for t in taken),default=99)
        q=min(d,e*.6)
        if best is None or q>best[0]: best=(q,x,z)
        if q>14: break
    return best
KIND=dict(giant=(66,GIANT_REFILL,[(0,0,36),(-14,-18,20),(14,-18,20),(-14,18,20),(14,18,20),(-49,-9,12),(23,45,6)]))
foot=G['foot']; BUILT={}
for kn,(name,f,count,inside) in enumerate(ALL):                 # draw them all: each one once
    for i in range(count):
        m=new(name[:8]+str(i)); out=f(m,np.random.default_rng(1000*kn+i+7),i); [m.room(q[0]+math.sin(math.radians(q[3]))*.9,q[1],q[2]+math.cos(math.radians(q[3]))*.9,0,'refill') for q in out[1]]; assert len(out)>=3; BUILT[m.name]=out; KIND[m.name]=out[:3]
ID={q.name:i for i,q in enumerate(M)}; assert len(ID)==len(M)
WAY=np.array(G['path']); WAY=np.concatenate([WAY+(np.roll(WAY,-1,0)-WAY)*t for t in np.linspace(0,1,8,endpoint=False)])      # the round path of the map stays free
def off_path(x,z,need):
    for _ in range(80):
        d=np.array([x,z])-WAY; e=np.hypot(d[:,0],d[:,1]); k=e.argmin()
        if e[k]>=need+7: break
        x+=d[k,0]/max(e[k],.1)*1.; z+=d[k,1]/max(e[k],.1)*1.
    return x,z
def some(name,r0,r1):
    need,ref,circ=KIND[name]; q,x,z=spot(r0,r1,need); yaw=float(rng.uniform(0,360))
    if q<-3 and r1<430: return 0
    if r1<430:
        x,z=off_path(x,z,need); d=np.hypot(hard[:,0]-x,hard[:,1]-z).min()-need
        if d<-4: print(name,'moved off the path, tight: %.1f'%d)
    if q<0: print(name,'is tight: %.1f'%q)
    put(name,x,0,z,yaw,ref,circ); taken.append((x,z,need)); return 1
some('giant',640,800); GIANT=places[-1]
order=sorted(BUILT,key=lambda k:-KIND[k][0]); ins=[]
for name,f,count,inside in ALL: ins+=[name[:8]+str(i) for i in np.random.default_rng(5).permutation(count)[:inside]]
later=[k for k in order if k not in ins]+[k for k in ins if not some(k,70,395)]
later.sort(key=lambda k:-KIND[k][0])
for k in later:
    if k.startswith('village'):                                 # their trees belong to them
        need,ref,circ,VT,mid=BUILT[k]; q,x,z=spot(560,860,need); yaw=float(rng.uniform(0,360)); R=euler(0,yaw); o=R@A(mid[0],0,mid[1]); x-=o[0]; z-=o[2]; put(k,x,0,z,yaw,ref); taken.append((x+o[0],z+o[2],need))
        for tx,tz in VT: p=R@A(tx-TC[0],0,tz-TC[2]); trees.append((7,x+p[0],z+p[2],yaw))
    else: some(k,480,905)
T=np.array([(t[1],t[2]) for t in trees]+[tuple(p) for p in hard]); n0=len(trees)
for _ in range(60000):                                          # the new trees
    a=rng.uniform(0,2*math.pi); r=math.sqrt(rng.uniform(R_IN**2,R_OUT**2)); x,z=r*math.cos(a),r*math.sin(a)
    if max(abs(x),abs(z))<425 and np.hypot(*(np.array(base)-(x,z)).T).min()<60: continue
    if np.hypot(T[:,0]-x,T[:,1]-z).min()<(35 if rng.random()<.55 else 50): continue
    if any(math.hypot(x-t[0],z-t[1])<t[2]+12 for t in taken): continue
    trees.append((int(rng.integers(0,8)),x,z,float(rng.uniform(0,360)))); T=np.vstack([T,(x,z)])
    if len(trees)-n0>=640: break
for k,x,z,yaw in trees: p=euler(0,yaw)@A(foot[k][0],0,foot[k][1]); circles.append((x+p[0],z+p[2],foot[k][2],95.))
small=[]; TR=[(x+(euler(0,w)@A(foot[k][0],0,foot[k][1]))[0],z+(euler(0,w)@A(foot[k][0],0,foot[k][1]))[2],foot[k][2]+4) for k,x,z,w in trees]; TR=np.array(TR+[(t[0],t[1],t[2]) for t in taken]+[(h[0],h[1],8) for h in hard]); own=[]
for _ in range(90000):                                          # three small trees each, as the game has them
    a=rng.uniform(0,2*math.pi); r=math.sqrt(rng.uniform(470**2,930**2)); x,z,w=r*math.cos(a),r*math.sin(a),float(rng.uniform(0,360)); q=[euler(0,w)@A(cx,0,cz)+A(x,0,z) for cx,cz in G['clump']]
    if any(not 440<math.hypot(p[0],p[2])<970 or (np.hypot(TR[:,0]-p[0],TR[:,1]-p[2])-TR[:,2]).min()<3 for p in q): continue
    if any(math.hypot(p[0]-o[0],p[2]-o[1])<38 for p in q for o in own): continue
    small.append((x,z,w)); own+=[(p[0],p[2]) for p in q]
    if len(small)>=68: break
C=np.array([(c[0],c[1],c[2]) for c in circles]); walk=[]
for _ in range(90000):                                          # where titans begin: far from every trunk and house
    a=rng.uniform(0,2*math.pi); r=math.sqrt(rng.uniform(45**2,930**2)); x,z=r*math.cos(a),r*math.sin(a)
    if not 395<r<480 and (np.hypot(C[:,0]-x,C[:,1]-z)-C[:,2]).min()>11 and np.hypot(hard[:,0]-x,hard[:,1]-z).min()>16 and all(math.hypot(x-w[0],z-w[1])>78 for w in walk): walk.append((x,z))
    if len(walk)>=170: break
circles+=[(LX+g*18.5,LZ+q,r,top_of('wings')) for g in(1,-1) for q,r in((-2.,10.),(8.,9.))]      # the wings of the lodge
print(len(trees),'trees',len(places),'buildings',len(refills),'refills',len(small),'small groves',len(circles),'circles',len(walk),'places where titans begin')
def pack(raw): c=zlib.compressobj(9,zlib.DEFLATED,-15); return c.compress(raw)+c.flush()
o=struct.pack('<4si',b'DGF3',len(M)); total=0; seen=set(); f=open(os.environ.get('ROOMS','/tmp/rooms.bin'),'wb')
def wire(m,a,b,q): m.log(tuple(a),tuple(b),q,METAL if q<.02 else DARK,4,0,ends=q>.02)
for m in M:
    m.lamps=[] if m.name=='giant' else m.lamps; bad=hang(m,wire)
    if bad: print('!',m.name,'lanterns in the air at',bad)
    print('%-10s %5d faces moved apart, %5d never seen'%(m.name,*settle(m,(-1.26,-1.18) if m.name in('lodge','wings') else (.0,.095),4. if m.name=='giant' else 1.)))
for m in M:
    b=np.array(m.b,'<f4').reshape(-1,10); f.write(struct.pack('<12s2if',m.name.encode(),len(b),len(m.marks),-1.27 if m.name in('lodge','wings') else 0.)+b.tobytes()+b''.join(struct.pack('<3fi20s',*q[:4],q[4].encode()) for q in m.marks))
f.close()
BAKED=os.environ.get('BAKED','0')=='1'                      # 1: the light is worked out here and put into the normals (n.y = -1..1 is dark..bright). 0: the real normals
if BAKED:
    # ---- light: tools/light.cpp works it out. The game has only a very weak light here that comes from above, for new things. So the brightness of
    # every corner is put into its normal: one that looks up is bright, one that looks down is dark. The material makes it 11 times as strong.
    import subprocess
    YAW={q[0]:q[4] for q in places}; job=b''; SH=[np.array(q) for q in([.043,.040,.016,-.007,.004,.014,-.001,-.009,-.001],)][0]
    def tiles(m): u=np.array(m.u); return (u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int)
    for k,m in enumerate(M):
        v=np.array(m.v); nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; T=tiles(m); m.T=T; big=11. if m.name=='giant' else 1.; L=[]
        for p in v[T==GLOW]:
            if all(np.linalg.norm(p-q)>1.3*big for q in L): L.append(p)
        lamps=np.array([(*p,.85) for p in L],'<f4').reshape(-1,4); sun=euler(0,-YAW.get(k,0))@(A(.42,.8,.43)/np.linalg.norm(A(.42,.8,.43))); b=np.array(m.b,'<f4').reshape(-1,10)
        job+=struct.pack('<3i',len(v),len(b),len(lamps))+np.column_stack([v,nn,np.where(T==GLOW,1,np.where(T==WINDOW,2,0))]).astype('<f4').tobytes()+b.tobytes()+lamps.tobytes()+struct.pack('<4f',*sun,big)
    light=np.frombuffer(subprocess.run([os.environ.get('LIGHT','/tmp/light')],input=job,stdout=subprocess.PIPE,check=True).stdout,'<f4'); at=0
    for m in M:
        s_=light[at:at+len(m.v)]; at+=len(m.v); m.s=s_; nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; h=nn[:,[0,2]]; l=np.linalg.norm(h,axis=1); h=np.where(l[:,None]>.05,h/np.maximum(l,1e-6)[:,None],[[1,0]]); y=np.clip((s_*.090-.043)/.040,-.98,1); q=np.sqrt(np.maximum(0,1-y*y)); m.n=np.column_stack([h[:,0]*q,y,h[:,1]*q])
        t=np.array(m.t).reshape(-1,3); g=np.isin(m.T[t[:,0]],[GLOW,WINDOW]); f=(np.isin(np.array(m.p)[t[:,0]],list(m.few)) if m.few else np.zeros(len(t),bool))&~g; m.t=np.concatenate([t[~g&~f],t[f],t[g]]).ravel(); m.glow=int(g.sum()*3)|int(f.sum())<<16      # lamps and windows at the end: they shine at night
else:
    for m in M:                                                     # lamps and windows at the end: they shine at night. The normals are the real ones: the mod makes light and shade out of them
        t=np.array(m.t).reshape(-1,3); u=np.array(m.u); T=(u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int); g=np.isin(T[t[:,0]],[GLOW,WINDOW]); f=(np.isin(np.array(m.p)[t[:,0]],list(m.few)) if m.few else np.zeros(len(t),bool))&~g; m.t=np.concatenate([t[~g&~f],t[f],t[g]]).ravel(); m.glow=int(g.sum()*3)|int(f.sum())<<16
for m in M:                                                     # corners: x of all, y of all.. each as the step from the one before, low bytes and high bytes apart: that packs best
    v=np.array(m.v); nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; u=np.array(m.u); assert len(v)<65000 and np.isfinite(v).all(),(m.name,len(v)); step=max(np.abs(v).max()/32000,.0005)
    q=[np.round(v[:,k]/step).astype(int) for k in range(3)]+[np.round(np.clip(u[:,k],0,1)*65535).astype(int) for k in range(2)]+[np.array(m.t)]; raw=b''
    for c in q: d=(np.diff(np.concatenate([[0],c]))&65535).astype('<u2').tobytes(); raw+=d[0::2]+d[1::2]
    raw+=np.round(nn*127).astype('i1').T.tobytes(); b=np.array(m.b,'<f4').reshape(-1,10); raw+=b.tobytes(); z=pack(raw); key=(len(v),len(m.t),v.round(2).tobytes()); assert key not in seen; seen.add(key)
    o+=struct.pack('<12s4if2i',m.name.encode(),len(v),len(m.t),len(b),m.glow,step,len(raw),len(z))+z+b'\0'*(-len(z)%4); total+=len(v); print('%-10s %6d corners %4d boxes %6d KB'%(m.name,len(v),len(b),len(z)//1024),v.min(0).round(0),v.max(0).round(0))
print(len(M),'models, no two the same;',total,'corners'); print('kit:',sorted(((n*len(KIT[k]['t']),n,k) for k,n in USED.items()),reverse=True)[:16])
def table(rows,f): return struct.pack('<i',len(rows))+b''.join(struct.pack(f,*r) for r in rows)
o+=table(places,'<i4f')+table(refills,'<4f')+table(trees,'<i3f')+table(small,'<3f')+table(circles,'<4f')+table([(*q,95.) for q in G['solid']],'<4f')+table(walk,'<2f')+table(G['path'],'<2f')
o+=b''.join(struct.pack('<4f',*q) for row in G['prof'] for q in row)                # how thick each kind of trunk is, at six heights
open(sys.argv[2],'wb').write(o); print(len(o)//1024,'KB'); print('the giant house',GIANT); pickle.dump((places,refills,trees,small,circles,walk,[(m.name,np.array(m.v),np.array(m.u),np.array(m.t),np.array(m.n),np.array(m.b),np.array(m.p),m.marks) for m in M]),open(os.environ.get('FPLACES','/tmp/fplaces.pkl'),'wb'))
