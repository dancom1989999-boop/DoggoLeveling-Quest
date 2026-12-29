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

# ---- the lodge: floor at 0, the ground is 1.27 below. x: left and right, z: + is the front ----
m=new('lodge',Wide); m.sc=1.27; H=3.6; G=-1.35
for x0,x1,z0,z1 in((-12,12,-5,4),(-5,5,-9.5,-5),(-12,12,4,7.5)):
    cx,cz,hx,hz=(x0+x1)/2,(z0+z1)/2,(x1-x0)/2,(z1-z0)/2; m.box((cx,-.1,cz),(hx,.1,hz),PLANK,m=2.2)
for x0,z0,x1,z1 in((-12,-5,-5,-5),(5,-5,12,-5),(-5,-9.5,5,-9.5),(-5,-9.5,-5,-5),(5,-9.5,5,-5),(-12,-5,-12,7.5),(12,-5,12,7.5),(-12,7.5,-2.6,7.5),(2.6,7.5,12,7.5),(-2.6,7.5,2.6,7.5)):
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); m.box((a+b)/2+A(0,(G-.2)/2,0),(.24,(-G-.2)/2+.02,L/2+.24),STONE,(0,math.degrees(math.atan2(x1-x0,z1-z0)),0),1,2.2,1)
W=lambda c,w=.75:(c-w,c+w,1,2.2); D=lambda c,w=.8:(c-w,c+w,0,2.35)
m.wall(-12,4,12,4,H,(W(3,.9),W(8.4,.8),(10.3,13.7,0,2.6),W(15.6,.8),W(21,.9)))       # front; measured from x=-12
m.wall(-12,-5,-5,-5,H,(W(2),W(5))); m.wall(5,-5,12,-5,H,(W(3.5),)); m.wall(-5,-5,5,-5,H,(D(5,.9),))
m.wall(-12,-5,-12,4,H,(W(2.4),W(6.4))); m.wall(12,-5,12,4,H,(W(2.2),W(6.8)))
m.wall(-5,-5,-5,4,H,(D(1.4),)); m.wall(5,-5,5,4,H,(D(2.2),D(6.8))); m.wall(5,-.5,12,-.5,H)
m.wall(-5,-9.5,5,-9.5,H,(W(2.5),W(7.5))); m.wall(-5,-9.5,-5,-5,H,(W(2.2),)); m.wall(5,-9.5,5,-5,H,(W(2.2),))
for x0,x1 in((-12,-5),(5,12)): m.box(((x0+x1)/2,H+.08,-.5),(3.5,.08,4.5),PLANK,m=2.2)                          # upstairs, left and right
m.box((0,H+.08,-3.4),(5,.08,1.6),PLANK,m=2.2)                                                                     # the gallery between them
RZ,RY=-.5,H+5.6
for sg,z1 in((1,4.7),(-1,-5.7)):                                                                                 # the big roof
    y1=RY-(abs(z1-RZ))*(RY-H)/4.75
    if sg>0: m.slab((-12.8,RY,RZ),(25.6,0,0),(0,y1-RY,z1-RZ),.16,SHINGLE,DARK,2.4)
    else:                                                       # at the back the map room has a roof of its own: there the big one ends over the wall between them
        for xa in(-12.8,5.1): m.slab((xa,RY,RZ),(7.7,0,0),(0,y1-RY,z1-RZ),.16,SHINGLE,DARK,2.4)
        m.slab((-5.1,RY,RZ),(10.2,0,0),(0,-4.45*(RY-H)/4.75,-4.45),.16,SHINGLE,DARK,2.4); m.box((0,H+.2,-5),(5,.22,.12),DARK,m=2,hit=0)
    for x in(-12,-8.5,-5,-1.7,1.7,5,8.5,12):
        k=(4.4/5.2 if sg<0 and abs(x)<4 else 1); a,b=A(x,RY-.12,RZ),A(x,y1+.02,z1+(.2 if sg<0 else -.2)); m.log(tuple(a+(b-a)*k),(x,RY-.12,RZ),.1,LOG,6,0)
m.log((-13,RY+.05,RZ),(13,RY+.05,RZ),.17,DARK,7,0)
m.slab((-12.8,H+.35,4.3),(25.6,0,0),(0,-.95,3.8),.14,SHINGLE,DARK,2.4)                                               # the porch
PY=H+.35-.95*(7.2-4.3)/3.8                                       # the porch roof is this high over its posts
for x in(-11.6,-7,-2.9,2.9,7,11.6): m.log((x,0,7.2),(x,PY-.2,7.2),.15,LOG,8); m.log((x,PY-1.1,7.2),(x+(.8 if x<0 else -.8),PY-.35,7.2),.07,DARK,5,0); m.log((x,H-.1,4.2),(x,PY-.2,7.4),.09,DARK,6,0)
m.log((-12.4,PY-.22,7.2),(12.4,PY-.22,7.2),.13,DARK,7,0)
m.rail((-11.6,0,7.2),(-2.9,0,7.2)); m.rail((2.9,0,7.2),(11.6,0,7.2)); m.rail((-11.8,0,4.4),(-11.8,0,7.2)); m.rail((11.8,0,4.4),(11.8,0,7.2))
for k in range(6): m.box((0,-.1-(k+.5)*.21,7.7+k*.38),(2.5,.06,.26),PLANK,hit=0); 
m.slab((-2.5,-.02,7.5),(5,0,0),(0,-1.3,2.4),.1,DARK,DARK)
for a in(1,-1): m.log((a*2.6,-1.35,9.8),(a*2.6,-.1,9.8),.1,LOG,6,0); m.log((a*2.6,-.25,9.9),(a*2.6,1.05,7.3),.07,DARK,6,0)
# the pointed ends upstairs. Left: a door to the balcony
for sg in(1,-1):
    x=sg*12; m.point(x,H,RZ,4.75,RY-H,.09,DARK,2.,(RZ-.95,RZ+.95,H-.01,H+3.2) if sg<0 else (RZ-.7,RZ+.7,H+.9,H+2.3))
    if sg>0: m.box((x,H+1.6,RZ),(.03,.7,.7),WINDOW,m=0,up=1)
m.box((-14.2,H+.08,-.5),(2.2,.08,2.6),PLANK,m=2.2)
for z in(-2.9,1.9): m.log((-16.1,-1.4,z),(-16.1,H+1.2,z),.14,LOG,7); m.log((-16.1,H-1.4,z),(-14.6,H-.05,z),.08,DARK,5,0); m.rail((-12.2,H+.16,z),(-16.1,H+.16,z))
m.box((-17.4,H+.08,-.5),(1.2,.07,.9),PLANK,m=2.2)                                                                  # a plank to jump off
# stairs up to the gallery along the left wall
for k in range(14): q=(H+.16)/14; m.box((-4.2,(k+1)*q-.04,3.1-(k+.5)*.35),(.62,.04,.2),PLANK,hit=0); m.box((-4.2,(k+.5)*q-.03,3.1-k*.35),(.6,q/2-.02,.02),DARK,hit=0)
for x in(-4.84,-3.56): m.log((x,.05,3.2),(x,H+.05,-1.8),.1,LOG,6,0)
m.slab((-4.85,0,3.1),(1.3,0,0),(0,H+.16,-4.9),.06,DARK,DARK); m.rail((-3.5,0,3.0),(-3.5,H+.16,-1.8),1,1.6)
m.rail((-3.4,H+.16,-1.85),(4.8,H+.16,-1.85)); m.log((-5,H-.12,-1.85),(5,H-.12,-1.85),.14,DARK,7,0)
for x in(-3.3,3.3): m.log((x,0,-1.9),(x,H,-1.9),.13,LOG,8)
for x0 in(-5,5):                                                                                                 # upstairs is open to the hall, with a railing
    m.rail((x0,H+.16,-1.8),(x0,H+.16,2.9))
for z in(-3.4,1.6): m.log((-5,H+1.9,z),(5,H+1.9,z),.13,DARK,7,0)
# the fireplace
m.box((4.45,1.1,-.35),(.35,1.1,.22),STONE,m=1.6,up=1); m.box((4.45,1.1,1.2),(.35,1.1,.22),STONE,m=1.6,up=1); m.box((4.45,1.75,.42),(.38,.3,.98),STONE,m=1.6,up=1); m.box((4.55,3,.42),(.28,1.2,.7),STONE,m=1.6,up=1); m.box((4.6,6.6,.42),(.24,2.8,.5),STONE,m=1.6,up=1)
m.box((4.6,10.2,.42),(.34,1.6,.6),STONE,m=1.6,up=1); m.box((4.45,.06,.42),(.5,.06,.9),STONE); m.box((4.62,.75,.42),(.02,.6,.6),GLOW,hit=0,m=0)
for z in(.1,.42,.75): m.log((4.35,.2,z),(4.7,.24,z+.1),.09,DARK,6,0)
m.box((4.2,2.12,.42),(.3,.05,1.15),PLANK,hit=0); m.box((4.55,2.7,.42),(.03,.35,.45),PAPER,hit=0,m=0,up=1)
# the hall
m.table(1,1.2,1.7,.6); m.bench(1,2.15,1.6,.17); m.bench(1,.25,1.6,.17); m.box((.6,.86,1.2),(.5,.006,.34),PAPER,hit=0,m=0); m.lantern(1.8,1.02,1.3)
m.box((.2,.012,-2.7),(2,.012,1.3),FLAG,hit=0,m=1.6); m.box((0,.012,3),(1.2,.012,.8),FLAG,hit=0,m=1.6)
for x,z in((-2.2,1),(2.2,1),(0,-3)): m.lantern(x,2.75 if z<0 else 4.3,z); 
for x in(-2.2,2.2): m.log((x,4.7,1),(x,5.42,1.6),.02,ROPE,4,0)      # up to the beam across the hall
m.log((0,3.17,-3),(0,H+.01,-3),.012,METAL,4,0)                  # the one under the gallery hangs on a chain
for x in(-5,5): m.log((x,H+.16,1.6),(x,H+3.05,1.6),.1,LOG,6,0)   # posts from the floor upstairs to the rafters carry that beam
m.shelf(-2.6,-4.6); m.shelf(2.9,-4.6); m.banner(-3.9,3.2,3.7,0,.35); m.banner(4.4,3.2,3.7,0,.35)
# left: the bunk room. Four bunk beds, lockers
for z in(-4.3,-2.2,.6,3.2): m.bed(-10.7,z)
for z in(-1,.2,1.4,2.6): m.box((-5.55,1,z),(.3,1,.5),DARK,m=1.6,up=1); m.box((-5.86,1.05,z+.3),(.02,.07,.03),METAL,hit=0)
m.box((-8.2,.012,-.4),(1.1,.012,2.6),FLAG,hit=0,m=1.6); m.table(-7.2,-4.4,.7,.35); m.lantern(-7.2,1.02,-4.4); m.lantern(-8,2.7,1); m.log((-8,3.12,1),(-8,H+.01,1),.012,METAL,4,0); m.crate(-9,0,3.35,.35,12)
# right, back: the armoury with a second refill station; right, front: the kitchen
m.blades(8.5,.1,-4.72,0,8); m.blades(11.6,.1,-4.4,-90,4); m.blades(6.6,.1,-.82,180,6); m.table(8.6,-2.5,1.1,.5); m.box((8.6,.87,-2.5),(.7,.02,.04),METAL,(0,20,0),0); m.box((8.5,.87,-2.3),(.7,.02,.04),METAL,(0,-12,0),0)
m.crate(11.2,0,-1.3,.42,8); m.crate(11.2,.84,-1.25,.32,30); m.lantern(8.5,2.7,-2.6); m.log((8.5,3.12,-2.6),(8.5,H+.01,-2.6),.012,METAL,4,0); m.barrel(5.75,0,-4.3)
m.box((11.35,.5,1.2),(.45,.5,.8),STONE,m=1.4,up=1); m.box((11.35,1.03,1.2),(.48,.03,.84),METAL,hit=0); m.box((10.88,.45,1.2),(.02,.25,.35),GLOW,hit=0,m=0); m.log((11.4,1,1.2),(11.4,3.2,1.2),.12,METAL,8,0)
m.table(8.3,1.9,.9,.6); m.bench(8.3,3.0,.85,.17); m.shelf(9.2,-.12,0,1.3,1.9,books=0); m.barrel(5.7,0,.2); m.barrel(6.5,0,.15,.32,.85); m.crate(11.3,0,3.3,.38,5); m.lantern(8.3,2.7,1.9); m.log((8.3,3.12,1.9),(8.3,H+.01,1.9),.012,METAL,4,0)
for i in range(5): m.box((8.1+i*.5,.752+.633*(i%3==0),-.08),(.1,.09,.09),[METAL,ROPE,CANVAS][i%3],hit=0)
for i in range(4): m.log((6+i*.45,H,3.6),(6+i*.45,2.25,3.6),.02,ROPE,4,0); m.log((6+i*.45,2.25,3.6),(6+i*.45,2.08,3.6),.13,METAL,8,0)
# back: the map room
m.table(0,-7.4,1.8,.9); m.box((0,.86,-7.4),(1.6,.008,.75),PAPER,hit=0,m=0); m.lantern(1.35,1.02,-7); m.box((0,1.75,-9.33),(1.3,.75,.02),PAPER,hit=0,m=0,up=1); m.shelf(-4.55,-6.2,90,.8); m.shelf(4.55,-6.2,-90,.8); m.bench(0,-8.6,1.5,.17); m.lantern(0,2.6,-7.4); m.log((0,3.02,-7.4),(0,H+.3+2.5*1.55/4.3-.1,-7.4),.012,METAL,4,0); m.crate(4.3,0,-8.8,.4,14); m.barrel(-4.3,0,-8.9)      # on a chain from the roof
BS=1.55/4.3; m.slab((-5.7,H+.3,-9.9),(11.4,0,0),(0,7.2*BS,7.2),.15,SHINGLE,DARK,2.4)      # up to where it meets the big roof
for x in(-4.7,-1.6,1.6,4.7): m.log((x,H+.2,-9.6),(x,H+.2+6.7*BS,-2.9),.09,LOG,6,0)
for sg in(1,-1):                                                # the sides under the back roof
    for k in range(14):
        y=H+(k+.5)*.2; z0=max(-9.4,-9.9+(y-H-.3+.05)/BS); z1=max(-4.95,RZ-(RY-y)*4.75/(RY-H)+.1)
        if z1>z0+.05: m.box((sg*5,y,(z0+z1)/2),(.08,.1,(z1-z0)/2),DARK,hit=0,m=2)
    m.solid((sg*5,H+.6,-7),(.1,.6,1.9))
for x,y,z,w,n in((0,0,-2.6,1,'spawn'),(1,0,3,1,'hall'),(-8,0,-1,1,'bunks'),(8.6,0,-1.4,1,'armoury'),(9.6,0,1.9,1,'kitchen'),(-2.6,0,-7,1,'maps'),(0,H+.16,-3.2,1,'gallery'),(-8,H+.16,0,1,'loft left'),(8,H+.16,0,1,'loft right'),(-14.5,H+.16,-.5,1,'balcony'),(-8,0,5.6,1,'porch')): m.room(x*m.sc,y,z*m.sc,w,n)
# upstairs: more beds, chests, a lookout
for x,z in((-10.3,-2.7),(-7.3,-2.7),(10.3,-2.7),(7.3,-2.7)): m.bed(x,z,H+.16,0)
m.crate(11,H+.16,1.5,.4,20); m.crate(9.9,H+.16,1.9,.35,-10); m.table(7.2,1.9,.8,.5,y=H+.16); m.box((7.2,H+1.02,1.9),(.6,.006,.4),PAPER,hit=0,m=0); m.lantern(7.8,H+1.2,1.9); m.shelf(6.2,.2,90,.9,1.1,H+.16); m.crate(-10.6,H+.16,1.7,.4,5); m.lantern(-8.5,H+2.6,-.5); m.lantern(8.5,H+2.6,-.5); [m.log((x,H+3.02,-.5),(x,RY-.2,-.5),.012,METAL,4,0) for x in(-8.5,8.5)]      # on chains from the ridge
# outside: barrels, firewood, a bench, torches
m.barrel(-10.9,0,4.9); m.barrel(-10,0,4.85,.34,.9); m.bench(-6.5,4.6,1.3,.2); m.bench(6.2,4.6,1.3,.2); m.crate(10.8,0,5,.45,9); m.crate(10.7,.9,5,.32,33)
for r_ in range(4):
    for i in range(7-r_): m.log((12.35+.0,-1.2+r_*.24,-3.8+(i+r_*.5)*.28),(13.5,-1.2+r_*.24,-3.8+(i+r_*.5)*.28),.13,LOG,6,0)
m.solid((12.9,-.8,-3),(.6,.55,1)); m.torch(-3,-1.3,10.4); m.torch(3,-1.3,10.4); m.lantern(-1.9,2.6,4.6); m.lantern(1.9,2.6,4.6); m.box((0,3.12,4.6),(2.2,.04,.05),METAL,hit=0); m.banner(-5,PY-.35,7.4,0,.5,1.5); m.banner(5,PY-.35,7.4,0,.5,1.5)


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
def platform_ring(m,x,y,z,R0,R1,n,gaps=(),tile=PLANK,rail=1):
    for k in range(n):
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
def cottage(m,x,z,turn,w=3.6,d=2.8,h=2.7,roof=THATCH,rise=2.6,wood=1,chimney=1,porch=0,two=0):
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
    W(-w,d,w,d,holes=(door,)+((q,) if w>2.6 else ())+up); W(-w,-d,w,-d,holes=((1.2,2.2,1,1.9),)+up); W(-w,-d,-w,d,holes=((d-.6,d+.6,1,1.9),)); W(w,-d,w,d)
    if two: m.box((.75,h+.15,0),(w-.8,.07,d),PLANK,m=2.); m.box((-w+.75,h+.15,-d+.45),(.7,.07,.4),PLANK,m=2.); stairs(m,(-w+.75,.1,d-.7),(-w+.75,h+.2,-d+.85),.55); m.bed(w-1.6,-d+.9,h+.22,0); m.crate(w-.8,h+.22,d-.8,.35,20); m.rail((-w+1.45,h+.22,-d+1.),(-w+1.45,h+.22,d-.2))
    for a in(1,-1): m.slab((-w-.6,H-.15,a*(d+.6)),(2*w+1.2,0,0),(0,rise,-a*(d+.6)),.2,roof,DARK,1.8)
    for a in(1,-1): e=rise-.25; m.point(a*w,H+.1,0,(d+.6)*e/rise,e)      # up to the middle of the roof
    if chimney: m.box((w-.5,H*.5+rise*.6+.3,-.6),(.4,H*.5+rise*.6,.4),STONE,m=1.5,up=1); m.box((w-.35,.8,-.6),(.3,.75,.7),STONE,m=1.5,up=1); m.box((w-.68,.55,-.6),(.02,.35,.45),GLOW,hit=0,m=0)
    if porch:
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
            m.log((ox+sx*q,y,oz+sz*q),(ox+tx*q,y,oz+tz*q),rl*.47,DARK,6,k==0)
            if k<steps-1 and not(stop and ys[k+1]>P*min(stop.values()) and (n in stop or (n+1)%4 in stop)): g=f(ys[k+1]); m.log((ox+sx*q,y,oz+sz*q),(ox+tx*g,ys[k+1],oz+tz*g),rl*.34,LOG,5,0,4.); (m.log((ox+tx*q,y,oz+tz*q),(ox+sx*g,ys[k+1],oz+sz*g),rl*.34,LOG,5,0,4.) if (k+n)%3 or steps<5 else None)
    if stone: 
        for sx,sz,yaw in((0,1,90),(0,-1,90),(1,0,0),(-1,0,0)): m.box((ox+sx*a,stone/2-.3,oz+sz*a),(.55,stone/2+.3,a+.55),STONE,(0,yaw,0),1,2.6,1)
    m.solid((ox,P*.48,oz),(.5,P*.45,.5)); m.log((ox,0,oz),(ox,P-.2,oz),rl*.8,DARK,7,0,4.)
def deck(m,P,w,d=None,ox=0,oz=0,gap=1):
    d=d or w; m.box((ox,P-.12,oz),(w,.12,d),PLANK,m=2.2)
    for i in range(5): m.log((ox-w,P-.35,oz+(i-2)*d*.44),(ox+w,P-.35,oz+(i-2)*d*.44),.15,DARK,6,0)
    if gap==2: return                                           # the rails are made by whoever asked
    for a,b in(((-w,-d),(w,-d)),((w,-d),(w,d)),((w,d),(1.2,d)),((-1.2,d),(-w,d)),((-w,d),(-w,-d))) if gap else (((-w,-d),(w,-d)),((w,-d),(w,d)),((w,d),(-w,d)),((-w,d),(-w,-d))): m.rail((ox+a[0],P,oz+a[1]),(ox+b[0],P,oz+b[1]))

@kind(12,3)
def tower(m,r,i):
    P=[26,31,17.5,22,28,20,24,15.5,34,19,25,12][i]; a=[4.2,4.6,5.2,3.8,3.4,5,3,4.4,0,4.4,4,5.6][i]; b=a*[.62,.5,.86,.8,.55,.9,.95,.7,0,.75,.6,.95][i]; w=b+2.1; ref=[(-w+1.4,P,-w+1.4,45)]
    if i==8:                                                     # one great mast with round nests
        m.log((0,-.6,0),(0,P+6,0),.75,LOG,12,1,4.,.35)
        for k in range(6): q=k*math.pi/3; m.log((math.cos(q)*5,-.4,math.sin(q)*5),(math.cos(q)*.5,9,math.sin(q)*.5),.2,DARK,6,1,4.); m.log((math.cos(q)*11,-.2,math.sin(q)*11),(0,P-8,0),.05,ROPE,5,0)
        for y,R in((14,4),(24,3.4),(P,2.8)): platform_ring(m,0,y,0,.6,R,10); [m.log((math.cos(q)*.6,y-2.2,math.sin(q)*.6),(math.cos(q)*R*.88,y-.27,math.sin(q)*R*.88),.1,DARK,5,0) for q in np.linspace(0,2*math.pi,7)[:-1]]
        ladder(m,0,0,P,1.2,.8); m.banner(0,P+5.6,.3,0,1.6,4); m.lantern(1,P+2,0); return 12,[(1.9,14,-2,40),(-1.6,P,1.2,200)],[(0,0,6)]
    frame(m,P,a,b,1.1 if i in(4,7,9) else 4.2,steps=max(3,round(P/5.4)),rl=.3+.03*(i%4),stone=[0,0,0,0,0,0,0,3,0,6,0,0][i],stop={0:.55} if i==7 else None); deck(m,P,w)
    ladder(m,0,0,P,a+.25,b+.5)
    def prop(top):                                              # the four legs go on up to the roof: it lay on nothing
        for sx in(1,-1):
            for sz in(1,-1): m.log((sx*b,P+4.05,sz*b),(sx*b,top,sz*b),.2,LOG,6,0)
    if i==0: gable(m,-w,w,P+4.1,w,3); prop(P+4.1+3*(1-b/w)); m.box((0,P-.1,w+1.6),(.7,.07,1.7),PLANK,m=2.2)
    if i==1: deck(m,P*.52,a*.76+1.6); cone(m,0,P+4,0,w*1.45,4.5,SHINGLE,8); prop(P+4+4.5*(1-b*1.414/(w*1.45))-.05); ref.append((2.6,P*.52,-3,120)); clutter(m,r,[(-2.5,-3)],P*.52)
    if i==2:                                                     # a whole house on legs
        m.at(0,P,0,0); m.wall(-4.2,-3.6,4.2,-3.6,3,((3,5.4,1,2.1),),.16); m.wall(-4.2,3.4,4.2,3.4,3,((1,2.4,1,2.1),(5.6,7.2,0,2.2)),.16); m.wall(-4.2,-3.6,-4.2,3.4,3,((2.5,4.5,1,2.1),),.16); m.wall(4.2,-3.6,4.2,3.4,3,((2.5,4.5,1,2.1),),.16); m.at(); gable(m,-4.2,4.2,P+3,3.6,2.6,THATCH,1.1,ends=1,rep=1.8); m.bed(-2.8,P*0-2.6,P,1); m.table(1.5,-1,.9,.6,y=P); m.lantern(1.5,P+1.02,-1); ref=[(3.2,P,-2.6,-30)]; m.room(0,P,1.5,0,'house on legs')
    if i==3:                                                     # one that leans on a second, lower one
        cone(m,0,P+3.9,0,w*1.4,3.6,THATCH,8); prop(P+3.9+3.6*(1-b*1.414/(w*1.4))-.05); frame(m,13,2.6,2.2,1.1,13,3,3,.28); deck(m,13,3.6,ox=13,oz=3,gap=0); bridge(m,(9.6,13,2.6),(w-.2,P-.2,1.4),.6,.8); clutter(m,r,[(14,2)],13); ref.append((13.8,13,5,200)); m.banner(13,12.7,6.63,0,1,3.5)
    if i==4: m.log((0,P,0),(0,P+11,0),.2,LOG,8); m.banner(1.9,P+10.4,.1,0,1.8,5.5); m.banner(0,P-.1,-w-.03,180,1.6,7)
    if i==5:                                                     # a big bow on it
        m.log((0,P,0),(0,P+1.55,0),.3,DARK,8); m.log((0,P+1.4,-2.2),(0,P+1.9,2.4),.16,LOG,7); m.log((-2.6,P+1.9,1.1),(0,P+1.85,2.2),.11,PLANK,6); m.log((2.6,P+1.9,1.1),(0,P+1.85,2.2),.11,PLANK,6); m.log((-2.6,P+1.9,1.1),(0,P+1.45,-1.6),.03,ROPE,4,0); m.log((2.6,P+1.9,1.1),(0,P+1.45,-1.6),.03,ROPE,4,0); m.log((0,P+1.62,-1.6),(0,P+2.15,3.4),.05,METAL,6,0)
        for x in(-1,1): m.slab((-w-.6,P+3.38,x*(w+.6)),(2*w+1.2,0,0),(0,.95,-x*(w+.7-b)),.12,CANVAS,CANVAS)
        clutter(m,r,[(3,-3),(-3.6,3)],P)
    if i==6:                                                     # two of them with a bridge between
        gable(m,-w,w,P+4.1,w,2.2,THATCH,rep=1.8); prop(P+4.1+2.2*(1-b/w)); frame(m,P+4,3,2.7,1.1,19,-4,5,.33); deck(m,P+4,4.4,ox=19,oz=-4,gap=0); bridge(m,(w-.2,P,-1),(14.7,P+4,-3.2),1.1,.9); ref.append((21,P+4,-6,150)); m.log((19,P+4,-4),(19,P+11,-4),.14,LOG,7); m.banner(20.2,P+10.6,-4,0,1.1,3.4)
    if i==7: m.box((-6,1,5),(3,.12,1.4),PLANK,(0,30,24)); m.log((2,.4,6.5),(9,.6,9),.33,LOG,8); rocks(m,r,8,5.5,9,.4,.9)
    if i==9: roundwall(m,r,0,0,w+.4,P*0+7,14,(2,3,4),1.2,0); m.log((0,P,0),(0,P+4.36,0),.14,LOG,7); cone(m,0,P+2.6,0,w*1.15,1.8,CANVAS,8,CANVAS)      # the mast holds the tent up at its tip
    if i==10:                                                    # a lamp house of glass
        for q in range(8): g=q*math.pi/4; m.log((math.cos(g)*2.1,P,math.sin(g)*2.1),(math.cos(g)*2.1,P+3.98,math.sin(g)*2.1),.09,METAL,6); m.box((math.cos(g+.39)*1.95,P+1.7,math.sin(g+.39)*1.95),(.03,1.6,.8),WINDOW,(0,-math.degrees(g+.39),0),0,0,1)
        m.log((0,P,0),(0,P+.85,0),.4,METAL,8,0); m.box((0,P+1.6,0),(.55,.8,.55),GLOW,(0,30,0),0,0); m.solid((0,P+1.7,0),(1.9,1.7,1.9)); cone(m,0,P+3.4,0,2.9,2.2,METAL,8)
    if i==11: deck(m,P*.5,w*.9); gable(m,-w,w,P+4.1,w,1.6,DARK); prop(P+4.1+1.6*(1-b/w)); m.box((0,P*.5-3.2,-w*.8),(w*.8,2.6,.08),PLANK,m=2.,up=1); clutter(m,r,[(-3,-2),(3,1),(-2,3)],P*.5); ref.append((3.4,P*.5,-3.2,-40)); [ladder(m,x,0,P*.5,-w-.9,-w+.1) for x in(-3,)]
    if i not in(2,8): clutter(m,r,[(w-1.5,w-1.6)],P); m.lantern(0,P+(1.9 if i in(4,9,5) else 3.2),.7) if i!=7 else m.torch(-w+.5,P,w-.5)
    for t in range(4):
        if (i+t)%3==0 and i!=2: R=euler(0,t*90); q=U(r,-1.5,1.5); q=q if t else (1.75 if q>0 else -1.75); p=R@A(q,P-.2,w-.02); m.banner(p[0],p[1],p[2],t*90,U(r,.6,1.1),U(r,2.4,4.6))
    return (24 if i in(3,6) else 11),ref,[(0,0,a+3)]+([(13,3,5)] if i==3 else [(19,-4,6)] if i==6 else [])

@kind(4)
def village(m,r,i):
    T=[[(0,0),(34,8),(12,37)],[(0,0),(30,-12)],[(0,0),(29,14),(56,2),(30,45)],[(0,0),(-20,28),(16,30)]][i]; Y=[[24,24,24],[19,27],[22,26,21,30],[30,24,18]][i]; n=[12,10,14,9][i]; R1=[8.2,9.2,7.4,8.6][i]; ref=[]; roofs=[THATCH,SHINGLE,DARK,CANVAS]
    J=[[(0,1),(1,2),(2,0)],[(0,1)],[(0,1),(1,2),(1,3)],[(0,1),(0,2),(1,2)]][i]
    for k,(x,z) in enumerate(T):
        y=Y[k]; gaps=[math.degrees(math.atan2(T[b if a==k else a][1]-z,T[b if a==k else a][0]-x)) for a,b in J if k in(a,b)]; free=next(g for g in range(200,560,20) if all(abs((g-h+180)%360-180)>50 for h in gaps)); platform_ring(m,x,y,z,3.6,R1,n,gaps+[free])
        for q in range(n): a=2*math.pi*q/n; m.log((x+math.cos(a)*2.4,y-4.2-(i%2),z+math.sin(a)*2.4),(x+math.cos(a)*R1*.9,y-.25,z+math.sin(a)*R1*.9),.15,LOG,6,0,4.)
        for g in range(2):
            for q in range(10): a0,a1=2*math.pi*q/10,2*math.pi*(q+1)/10; m.log((x+math.cos(a0)*3.7,y-.05+g*.09,z+math.sin(a0)*3.7),(x+math.cos(a1)*3.7,y-.05+g*.09,z+math.sin(a1)*3.7),.12,ROPE,5,0)
        d=euler(0,-free)@A(1,0,0); s_=[4.2,3.8,4.6][(k+i)%3]; c=A(x,y,z)+d*(R1+s_-.6); yaw=-free+90; m.at(*c,yaw)      # its own deck with a hut
        w,h=[(2.4,1.9),(3,2.1),(1.9,2.4),(2.7,1.6)][(k+i)%4]; m.box((0,-.09,0),(s_,.09,s_),PLANK,m=2.2); hh=2.75+.25*(k%2)
        for e in((-s_,-s_,s_,-s_),(s_,-s_,s_,s_*.6),(-s_,s_*.6,-s_,-s_)): m.rail((e[0],0,e[1]),(e[2],0,e[3]))
        for a in(1,-1): m.log((a*s_*.8,-.2,s_*.6),(a*.9,-8.5,-(R1+s_-3.4)),.2,LOG,7,1,4.) if 0 else m.log((a*s_*.8,-.2,-s_*.5),(a*s_*.3,-7,-R1*0-s_*.9),.16,LOG,6,0,4.)
        m.at(*c,yaw); B=(-.3,-.3)
        for x0,z0,x1,z1,holes in((-w,-h,w,-h,((w-.6,w+.6,.9,1.8),)),(-w,h,w,h,((w-.75,w+.75,0,2.45),)),(-w,-h,-w,h,()),(w,-h,w,h,((h-.5,h+.5,.9,1.7),) if k%2 else ())): m.wall(x0+B[0],z0+B[1],x1+B[0],z1+B[1],hh,holes,.13)
        if (k+i)%3==1: cone(m,B[0],hh-2.2*(1-math.hypot(w,h)/(w*1.55))+.04,B[1],w*1.55,2.2,roofs[(k+i)%4],8)      # so low that it lies on the four corners of the walls: it hung over them
        else: gable(m,B[0]-w,B[0]+w,hh,h,1.5,roofs[(k+i)%4],.5,B[1],1,1.8)
        m.room(B[0]+.6,0,B[1]+h*.4,0,'hut in the trees'); m.lantern(B[0],2,B[1]+.3); m.box((B[0]-w+1.1,.35,B[1]-h+.6),(.95,.3,.42),FLAG,hit=1,m=1.2); q=euler(0,yaw)@A(s_-.9,0,s_-1.9)+c; ref.append((q[0],q[1],q[2],yaw+200)); m.at()
        a=math.radians(free+130); clutter(m,r,[(x+math.cos(a)*6.3,z+math.sin(a)*6.3)],y); a=math.radians(free-75); m.torch(x+math.cos(a)*(R1-1),y,z+math.sin(a)*(R1-1))
    for a,b in J: p,q=A(T[a][0],Y[a],T[a][1]),A(T[b][0],Y[b],T[b][1]); d=q-p; d[1]=0; d/=np.linalg.norm(d); bridge(m,p+d*(R1-.35),q-d*(R1-.35),[1.3,.9,1.6,1.1][i],[1,1.3,.8,1][i])
    if i==1: x,z=T[1]; ladder(m,x+5.2,.2,27,z+5.4,z+5.4)
    if i==2: m.box((29,25.9,5.4),(.8,.07,2.),PLANK)
    cx,cz=np.mean(T,0); return 34+6*(i==2),ref,[],T,(cx,cz)

@kind(6,1)
def ruin(m,r,i):
    if i==0:                                                     # the keep
        broken(m,r,-13,-12,-13,12,11,7); broken(m,r,13,-12,13,3,10,2.2); broken(m,r,-13,-12,13,-12,11.5,9.5); broken(m,r,-13,12,-4,12,7,8.5); broken(m,r,4,12,13,12,8.5,1.8); m.box((0,8.6,12),(4.6,.9,1),STONE,m=2.6,up=1); arch(m,0,5,12,3.5,2.9,.95,5,1); roundwall(m,r,-13,-12,5.4,21,12,(1,2,3))
        for y in(6.5,13.5): m.box((-13,y,-12),(4.4,.14,4.4),PLANK,(0,45 if y>10 else 0,0),1,2.2)
        m.box((5,5.6,-9.4),(7,.14,1.8),PLANK,m=2.2)
        for x in(-1,4,9): m.log((x,-.3,-7.8),(x,5.4,-7.8),.2,LOG,7)
        m.log((2,-.2,3),(2,7,3),.9,STONE,9,1,2.6); m.log((5,.6,-1),(11.5,.75,2.5),.85,STONE,9,1,2.6); rocks(m,r,18,5,16); m.banner(-6.4,6.6,12.93,0,.9,4); return 23,[(4.5,5.74,-10.4,0),(-6,0,-10,30)],[(0,0,19),(-13,-12,8)]
    if i==1:                                                     # a chapel without a roof
        broken(m,r,-6.5,-16,-6.5,14,9.5,8,.8,1); broken(m,r,6.5,-16,6.5,8,9,5,.8,1)
        for k in range(5): a=math.pi*(k+.5)/5; m.box((math.cos(a)*6.5,5,-16-math.sin(a)*6.5),(.8,5.3,2.2),STONE,(0,math.degrees(a),0),1,2.6,1)
        for a in(1,-1): m.box((a*4.6,6,14),(2,6.3,.9),STONE,m=2.6,up=1)
        arch(m,0,6.5,14,2.9,2.6,.9,5,1); m.box((0,12.2,14),(6.6,1,.9),STONE,m=2.6,up=1); m.box((0,14.6,14),(3.4,1.6,.8),STONE,m=2.6,up=1); m.box((0,17,14),(1.4,1.2,.7),STONE,m=2.6,up=1)
        for k in range(4):
            if k<2: arch(m,0,9,-11+k*6.4,6.5,4.2,.55,9,.9)
        m.box((0,.8,-13),(2.4,1,.9),STONE,m=2.); m.box((0,1.9,-13),(.2,.3,.2),GLOW,hit=0,m=0)
        for k in range(5):
            for a in(1,-1): m.bench(a*2.9,-7+k*3,1.7,.2)
        rocks(m,r,8,4,8,.3,.7); m.torch(-2.6,0,16.5); m.torch(2.6,0,16.5); return 20,[(3.6,0,-14.5,-20)],[(0,-4,9),(0,8,9),(0,-14,9)]
    if i==2:                                                     # what is left of a big round tower
        roundwall(m,r,0,0,9,26,16,(1,2,3,4,5),1.6)
        for y,t in((7.5,0),(15,25),(22,50)): platform_ring(m,0,y,0,4.5 if y<20 else 6,8.4,14,[],PLANK,0)
        for k in range(40): a=k*.32+1.2; y=(k+1)*.55; m.box((math.cos(a)*7.,y,math.sin(a)*7.),(1.4,.16,.75),STONE,(0,-math.degrees(a),0),1,2.6)
        m.log((13,1.2,-3),(21,.9,2),1.5,STONE,10,1,3.); rocks(m,r,20,11,20,.6,1.8); m.banner(0,23.6,-9.72,180,1.4,8); [m.log((math.cos(k*.32+1.2)*5.75,(k+1)*.55-.1,math.sin(k*.32+1.2)*5.75),(math.cos(k*.32+1.52)*5.75,(k+2)*.55-.1,math.sin(k*.32+1.52)*5.75),.13,DARK,5,0) for k in range(39)]; return 24,[(-5.5,7.5,-3,60),(3,22,-6.4,200)],[(0,0,12),(17,-1,5)]      # a beam under the inner ends of the steps: where the wall has fallen, they hung in the air
    if i==3:                                                     # a yard with rows of pillars
        for k in range(7):
            for a in(1,-1):
                h=[7.5,7.5,3.4,7.5,7.5,5,7.5][k if a>0 else 6-k]; x,z=a*8,-15+k*5; m.box((x,.3,z),(1.3,.5,1.3),STONE,m=2.); m.log((x,.7,z),(x,h,z),.75,STONE,10,1,2.4,.65)
                if h>7: m.box((x,h+.3,z),(1.15,.35,1.15),STONE,m=2.)
        for a,z0,z1 in((1,-15,-10),(1,0,5),(-1,-15,-5),(-1,5,10)): m.box((a*8,8.6,(z0+z1)/2),(.9,.65,(z1-z0)/2+1.1),STONE,m=2.6)
        for k in range(4): m.box((0,.15+k*.35,-19-k*1.1),(7-k*.6,.25,1.4),STONE,m=2.6)
        m.box((0,4.4,-23.6),(5,3.4,.8),STONE,m=2.6,up=1); m.box((0,8.3,-23.6),(3.4,.8,1),STONE,m=2.6); m.log((-3,.7,3),(4,.8,6.5),.72,STONE,10,1,2.4); m.log((0,1.5,-20.5),(0,5,-20.8),.9,STONE,9); m.box((0,5.9,-20.8),(.8,.9,.8),STONE,(0,20,0),1,2.); rocks(m,r,10,3,14,.3,.9); return 27,[(4,1.5,-21.5,-20)],[(0,-20,8),(9,-8,5),(-9,-8,5),(9,8,5),(-9,8,5)]
    if i==4:                                                     # a corner of a wall with two square towers
        for x,z,h,w in((-14,-6,19,4.2),(12,10,14,3.6)):
            for sx,sz,y in((0,1,90),(0,-1,90),(1,0,0),(-1,0,0)): m.box((x+sx*w,h/2-.3,z+sz*w),(.7,h/2+.3,w+.7),STONE,(0,y,0),1,2.6,1) if sz!=1 else [m.box((x+q*w*.65,h/2-.3,z+w),(w*.33,h/2+.3,.7),STONE,m=2.6,up=1) for q in(1,-1)]
            for q in range(4):
                for p in(1,-1): m.box((x+(q-1.5)*w*.62,h+.6,z+p*(w+.1)),(.7,.7,.7),STONE,m=2.); m.box((x+p*(w+.1),h+.6,z+(q-1.5)*w*.62),(.7,.7,.7),STONE,m=2.)
            m.box((x,h-1.2,z),(w,.15,w),PLANK,m=2.2); m.room(x,0,z,1,'square tower')
        broken(m,r,-10,-6,12,-6,9,7.5,1.3); broken(m,r,12,-6,12,6,8,9,1.3); m.box((1,6.4,-3.9),(10,.14,1.2),PLANK,m=2.2)
        for x in(-7,-1,5): m.log((x,0,-3),(x,6.3,-3),.18,LOG,7)
        gable(m,-18,-10,18.9,4.3,3.4,SHINGLE,.7,-6); tent(m,1,3,25); campfire(m,5.5,5,1); rocks(m,r,9,8,17); ladder(m,8.8,0,6.6,-3,-2.6); return 22,[(-12,17.95,-8,40),(4,6.54,-4,0)],[(-13,-6,8),(0,-6,6),(12,2,7)]
    broken(m,r,-9,-8,-9,9,5,2); broken(m,r,-9,-8,9,-8,6.5,3.6,.9,0); arch(m,0,3.5,9,4.6,4.3,1,9,1.2,(6,)); [m.box((a*4.6,1.5,9),(.95,2.,1.05),STONE,m=2.6,up=1) for a in(1,-1)]; m.log((6,.7,2),(6,.7,8),.7,STONE,9)      # a small house of stone with a tree house in it
    for x,z in((-5,-4),(5,-4),(-5,4),(5,4)): m.log((x,-.3,z),(x*.8,10.7,z*.8),.28,LOG,8)
    m.box((0,8,0),(5.4,.14,4.6),PLANK,m=2.2); gable(m,-5.4,5.4,10.85,4.6,2.3,THATCH,.7,0,1,1.8); [m.log((a*5.2,8.1,b*4.4),(a*5.2,10.97,b*4.4),.14,LOG,6,0) for a in(1,-1) for b in(1,-1)]; [m.rail(a,b) for a,b in(((-5.3,8.1,-4.5),(5.3,8.1,-4.5)),((5.3,8.1,-4.5),(5.3,8.1,4.5)),((-5.3,8.1,4.5),(-5.3,8.1,-4.5)))]; ladder(m,0,0,8.2,5.6,4.8); clutter(m,r,[(-3.4,-3)],8.14); rocks(m,r,10,8,14); return 17,[(3.6,8.14,-3.2,-30)],[(0,0,13)]      # four posts carry the roof

@kind(9,3)
def camp(m,r,i):
    R=[13.5,10,16,11,14.5,9,17,12,13][i]; ref=[(4.8,0,.2,-60)]
    if i==0: tent(m,-7,2,20); tent(m,-4.5,-7,75); tent(m,5.5,-7.5,120); wagon(m,8,4,-30); campfire(m,0,0); stakes(m,r,R,-60,60); stakes(m,r,R,95,200)
    if i==1: bell(m,-4,-3,3.6,4.6); campfire(m,3,2,0,1.3); m.log((6,0,-5),(6,8,-5),.13,LOG,7); m.banner(7.1,7.6,-5,0,1,4)
    if i==2:                                                     # a big one: a round tent in the middle, four around it
        bell(m,0,-1,5.2,6.8); [tent(m,math.cos(a)*11.5,math.sin(a)*11.5,-math.degrees(a),U(r,2,3),U(r,1.6,2.2),U(r,2,2.7),pick(r,CANVAS,FLAG)) for a in(.5,2.2,3.6,5.2)]; campfire(m,8,-1); stakes(m,r,R,0,360,17); ref=[(-7,0,1,60),(4,0,10,200)]
    if i==3:                                                     # hunters: hides on racks, a smoke house
        tent(m,5,-4,140,3.2,1.6,1.9); campfire(m,0,1); cottage(m,-6,-4,30,1.9,1.6,2.1,DARK,1.4,0,0)
        for k in range(3): x,z=-5+k*4.2,7; [m.log((x+a*1.2,0,z),(x+a*1.1,2.4,z),.07,LOG,5) for a in(1,-1)]; m.log((x-1.3,2.3,z),(x+1.3,2.3,z),.05,DARK,5,0); m.box((x,1.46,z),(.85,.82,.03),[CANVAS,THATCH,FLAG][k],(0,0,0),0,1.8)
        ref=[(3.5,0,4,200)]
    if i==4: [wagon(m,math.cos(a)*10,math.sin(a)*10,-math.degrees(a)+90,k%3,U(r,2,2.7),k%3==0) for k,a in enumerate((.2,1.4,2.5,3.7,5))]; campfire(m,0,0,1,1.5); tent(m,-3.5,-4,60); ref=[(4,0,-3.4,-30)]      # wagons in a ring
    if i==5:                                                     # beds under a cloth between four poles
        for x,z,h in((-5,-4,4.2),(5,-4,3),(5,4,4.2),(-5,4,3)): m.log((x,-.3,z),(x,h,z),.13,LOG,7); m.log((x,h,z),(x*1.5,0,z*1.5),.025,ROPE,4,0)
        for a in(1,-1): Q=[(-5,4.2,-4),(-5,3,4),(5,4.2,4),(5,3,-4)]; c=(0,3.1,0); [m.face([Q[k],Q[(k+1)%4],c][::a],[(0,0),(1,0),(.5,1)][::a],CANVAS) for k in range(4)]
        [m.bed(x,z,0,0) for x,z in((-3.2,-2.4),(-3.2,0),(3,-1.2))]; campfire(m,1,6); ref=[(3.4,0,2.4,-120)]
    if i==6:                                                     # a yard to train: straw titans and targets
        [tent(m,-11,z,0,U(r,2,2.8),1.9,2.3,t) for z,t in((-7,CANVAS),(-1,FLAG),(5,CANVAS))]
        for k in range(4):
            x,z,h=3+k*3.2,-9+(k%2)*3,U(r,5,9); m.log((x,-.4,z),(x,h,z),.2,LOG,7); m.box((x,h*.62,z),(.95,h*.2,.55),THATCH,m=1.6,up=1); m.box((x,h*.94,z),(.6,.65,.6),THATCH,m=1.4); m.log((x-1.9,h*.74,z),(x+1.9,h*.74,z),.2,THATCH,7); m.box((x,h*.96,z-.62),(.3,.12,.03),FLAG,hit=0,m=.8)
        for k in range(3): x=2+k*4; m.box((x,1.2,9),(.9,.9,.12),PAPER,(-12,0,0),1,1.8); m.log((x-.7,0,9.3),(x-.4,2,9.1),.06,DARK,5,0); m.log((x+.7,0,9.3),(x+.4,2,9.1),.06,DARK,5,0)
        campfire(m,-4,1); m.rail((-1,0,-12),(16,0,-12),1.1,2.2); ref=[(-3,0,-7,30),(9,0,4,180)]
    if i==7:                                                     # a kitchen under a roof with long tables
        for x in(-5,0,5): [m.log((x,-.3,z),(x,3,z),.15,LOG,7) for z in(-3.4,3.4)]
        gable(m,-5,5,3,3.4,1.9,CANVAS,.8,rep=2.); m.table(-1,-1.2,3.2,.6); m.table(-1,1.4,3.2,.6); [m.bench(-1,z,3,.17) for z in(-2.2,-.1,.6,2.4)]; m.box((4.2,.5,0),(.5,.5,1.4),STONE,m=1.4,up=1); m.box((3.68,.45,0),(.02,.25,.5),GLOW,hit=0,m=0); m.log((4.3,1,.6),(4.3,1.45,.6),.3,METAL,10); m.lantern(-2,2.5,0); m.lantern(2,2.5,0); tent(m,-3,9,80); tent(m,5,9,95,2,1.6,2,FLAG); ref=[(-8,0,2,60)]
    if i==8:                                                     # a camp of the wounded that was left behind
        tent(m,-6,-2,10); tent(m,4,-6,100,2.8,2.4,2.8); m.box((6,.35,4),(2.4,.03,2),CANVAS,(0,30,14),0); m.log((4,0,3),(8,1.2,5),.07,LOG,6,0); wagon(m,0,7,160,0,2,1); [m.box((x,.1,z),(1,.1,.45),CANVAS,(0,t,0)) for x,z,t in((-1,-1,20),(1.6,0,40),(-2,2.6,5))]; rocks(m,r,6,9,13,.3,.8); m.log((-9,0,5),(-8.2,6.5,5.6),.13,LOG,7); m.banner(-7.6,6,5.7,0,.8,2.6); ref=[(2,0,2.8,-60)]
    for t in range(int(r.integers(2,5))): a=U(r,0,6.28); q=R*U(r,.72,.88); m.torch(math.cos(a)*q,0,math.sin(a)*q)
    a0=U(r,0,6.28); clutter(m,r,[(math.cos(a0+k*1.9)*R*.62,math.sin(a0+k*1.9)*R*.62) for k in range(2)])
    return R+2,ref,[(0,0,R-1)]

@kind(7,2)
def gate(m,r,i):
    W=[11,8,14,10,9,12,7][i]; H=[21,15,17,24,13,11,18][i]
    if i in(0,2,3):
        for a in(1,-1):
            n=round(H/3.5)
            for k in range(n): m.box((a*(W-.25*k),1.7+k*H/n,0),(3-.12*k,H/n/2+.05,3.2-.15*k),STONE,(0,(k*7%5-2)*1.2,0),1,3.,1)
            m.box((a*W,.1,0),(3.8,.8,4),STONE,m=3); m.log((a*(W-4),0,4),(a*(W-4),2.6,4),.12,DARK,6,0); m.box((a*(W-4),2.9,4),(.22,.35,.22),GLOW,hit=0,m=0); m.banner(a*(W-2.7),H*.8,3.14,0,1.3,H*.36); [m.log((a*(W-2.7)+x,H*.8,1.9),(a*(W-2.7)+x,H*.8,3.2),.06,DARK,5,0) for x in(-1,1)]
        arch(m,0,H,0,W-1.4,[5.2,6.5,4][[0,2,3].index(i)],2.4,9 if i!=0 else 7,1.6,(5,6) if i==2 else ())
        if i==0: m.box((0,H+7,0),(6,.6,2.8),STONE,(0,0,-2),1,3.)
        if i==3: m.box((0,H+5.4,0),(W+2.6,.9,3),STONE,m=3.); [m.box((x,H+7.1,z),(.8,.8,.7),STONE,m=2.) for x in range(-10,11,4) for z in(2.4,-2.4)]; m.log((0,H+6,0),(0,H+15,0),.18,LOG,7); m.banner(1.5,H+14.6,0,0,1.4,4)
        rocks(m,r,8,5,15)
    if i==1:                                                     # a gate of the scouts, made of logs
        for a in(1,-1):
            for z in(-1.6,1.6): m.log((a*W,-.5,z),(a*W,H,z),.55,LOG,10,1,4.)
            for y in range(2,int(H)-1,3): m.log((a*W,y,-1.6),(a*W,y+2.6,1.6),.14,DARK,5,0)
            for k in range(5): x=a*(W+1.6+k*1.1); m.log((x,-.4,0),(x,U(r,6,7.6),0),.5,LOG,8,1,4.,.1)
            m.box((a*(W-2.95),4.25,3.5),(3.1,4.1,.18),PLANK,(0,a*38,0),1,2.4,1); m.banner(a*(W-2.3),H-2.6,1.9,0,1,4.4)
        m.box((0,H-2.2,0),(W+1.2,.14,2.1),PLANK,m=2.2); [m.rail((-W,H-2.1,z),(W,H-2.1,z)) for z in(2,-2)]; gable(m,-W,W,H+.2,1.9,1.7,SHINGLE,.7); ladder(m,W-1.6,0,H-1.9,-2.8,-2.1); clutter(m,r,[(-4,0)],H-2.06)
    if i==4:                                                     # a stone that lies on two others, much too big for people
        m.box((-W,H/2-.5,0),(3.4,H/2+.6,3),STONE,(3,12,2),1,3.4,1); m.box((W,H/2-1,1),(3,H/2+.6,3.4),STONE,(-4,-20,-3),1,3.4,1); m.box((0,H+1,.4),(W+5,1.9,4),STONE,(1,4,-3),1,3.4); m.box((W+7,1.2,-5),(3,1.6,2.2),STONE,(12,30,8),1,3.4); rocks(m,r,7,6,14,.5,1.6)
    if i==5:                                                     # a tunnel under a heap of stone
        for z in(-6,-3,0,3,6): arch(m,0,3.2,z,5.4+(z==0)*.4,5,1.45,9,1.5)
        for a in(1,-1): m.box((a*5.5,1.4,0),(1.3,1.8,7.4),STONE,m=3.,up=1); m.box((a*8.4,3.4,0),(2.2,3.6,6.8),STONE,(0,a*3,a*16),1,3.4,1)
        m.box((0,.02,0),(4.2,.06,7),DIRT,m=3.); [m.torch(a*3.8,0,z) for a in(1,-1) for z in(-5,5)]; rocks(m,r,14,9.5,14,.7,1.9)
    if i==6:                                                     # two towers with a drawbridge that is up
        for a in(1,-1): roundwall(m,r,a*W,0,2.9,H,10,(),.3); cone(m,a*W,H+1.2,0,4.3,5,SHINGLE,10); m.lantern(a*(W-3.9),6,3) if 0 else None; m.banner(a*W,H-3,3.75,0,.9,6)
        m.box((0,H*.62,0),(W-3,.3,1.8),STONE,m=2.6); m.box((0,H*.62+1.2,1.7),(W-3,1,.25),STONE,m=2.6,up=1); m.box((0,H*.62+1.2,-1.7),(W-3,1,.25),STONE,m=2.6,up=1); m.box((0,9.6,3.2),(3.6,3.8,.2),PLANK,(-14,0,0),1,2.4,1); [m.log((a*3.3,13.2,4),(a*3.3,H*.62+1.8,1.9),.06,METAL,5,0) for a in(1,-1)]
    ref=[(3.2,H-2.06,.9,180)] if i==1 else [(-3,0,2,90)] if i==5 else [(-2,H*.62+.3,-.9,0)] if i==6 else [(W-4.6,0,-2.6,-60)] if i in(2,4) else []
    return W+8,ref,[(W,0,5.4),(-W,0,5.4)]+([(0,0,9)] if i==5 else [])

@kind(5)
def hollow(m,r,i):
    n=[14,12,16,10,14][i]; L=[46,30,62,24,38][i]; R=[6.4,8.2,5.2,5.6,7.2][i]; seg=round(L/5); bend=[0,.012,-.007,0,.011][i]; tilt=[0,0,0,.42,0][i]; holes=[(2,3,3,4),(1,2,1,2),(3,5,6,7),(0,0,9,9),(9,10,2,3)][i]; th=R*.17
    g=lambda z,T:T*(1+.13*math.sin(z*.13+1+i))*(1-.14*(z+L/2)/L)
    C=lambda z:A(bend*z*z,R*.77+(z+L/2)*tilt if tilt else g(z,R-th)*.985-.1,z)      # its floor lies on the ground
    away=lambda k,q:holes[0]<=k<=holes[1] and holes[2]<=q<=holes[3] or i==1 and q==seg-1 and k%3==0 or i==4 and q==0 and k%4<2      # holes and torn ends
    def rim(Q,out):
        T_=[(.2,.2),(.2,.8),(.8,.8),(.8,.2)]
        if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),out)<0: Q.reverse(); T_.reverse()
        m.face(Q,T_,DARK)
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2
        for q in range(seg):
            z0,z1=-L/2+L*q/seg,-L/2+L*(q+1)/seg
            if away(k,q): continue
            for b,k2,o in((a0,k-1,1),(a1,k+1,-1)):               # an edge at the side
                if away(k2%n,q): z2=(z0+z1)/2; e=[C(z)+A(math.cos(b)*g(z,T),math.sin(b)*g(z,T),0) for T,z in((R-th,z0),(R,z0),(R,z1),(R-th,z1))]; rim(e,A(math.sin(b),-math.cos(b),0)*o)
            for z,q2,o in((z0,q-1,-1),(z1,q+1,1)):               # an edge along the way
                if q2 in(-1,seg) or away(k,q2): rim([C(z)+A(math.cos(b)*g(z,T),math.sin(b)*g(z,T),0) for b,T in((a0,R-th),(a0,R),(a1,R),(a1,R-th))],A(0,0,o))
            for T,sg,t in((R,1,LOG),(R-th,-1,DARK)):
                Q=[C(z)+A(math.cos(b)*g(z,T),math.sin(b)*g(z,T),0) for b,z in((a0,z0),(a0,z1),(a1,z1),(a1,z0))]; T_=[(0,(k%3)/3),(1,(k%3)/3),(1,(k%3+1)/3),(0,(k%3+1)/3)]; N=[A(math.cos(b)*sg,math.sin(b)*sg,0) for b in(a0,a0,a1,a1)]
                if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),A(math.cos(am),math.sin(am),0)*sg)<0: Q.reverse(); T_.reverse(); N.reverse()
                m.face(Q,T_,t,N)
            zc=(z0+z1)/2; Rm=(g(zc,R)-th/2)*math.cos(math.pi/n); c=C(zc); d=C(z1)-C(z0); m.solid(c+A(math.cos(am)*Rm,math.sin(am)*Rm,0),(th/2,Rm*math.tan(math.pi/n)+.05,np.linalg.norm(d)/2),(-math.degrees(math.atan2(d[1],math.hypot(d[0],d[2]))),math.degrees(math.atan2(d[0],d[2])),math.degrees(am)))
    if not tilt:
        for q in range(4): z=-L/2+L*(q+.5)/4; c=C(z); m.box((c[0],-.1,z),(R*.5,.25,L/8+.1),DIRT,m=3.)
    c=C(0); [m.log(C(z)+A(a*R*.7,R*.5,0),C(z)+A(a*R*1.7,R*(1.3+.3*j)+c[1]-C(z)[1],z*.4),R*.17,DARK,8,1,4.,R*.06) for j,(a,z) in enumerate([(1,-L*.13),(-1,L*.2),(1,L*.33)][:2+(i%2)])]      # a stub of a branch begins in the trunk where the trunk is, also when it leans
    if i==0: m.torch(-2.6,.1,-14); m.torch(2.6,.1,14); m.crate(2.6,.1,7,.5,15)
    if i==1: m.box((0,R*.8,2),(R*.75,.12,5),PLANK,m=2.2); m.table(0,-8,1,.5,y=.15); m.lantern(0,1.17,-8); ladder(m,2,0,R*.8+.1,-3.6,-3)
    if i==2: [m.box((C(z)[0],max(C(z_)[1]+g(z_,R) for z_ in np.linspace(z-3,z+3,7))+.06,z),(1.1,.1,3),PLANK) for z in(-20,-8,16)]; [m.torch(C(z)[0]+2,.1,z) for z in(-24,0,24)]      # each plank lies on the back of the trunk where it is highest there
    if i==3: m.log((0,-.5,-L/2-5),(0,4.6,-L/2-5),R*1.05,LOG,14,1,3.,R*.85); [m.log((math.cos(a)*R,.6,-L/2-5+math.sin(a)*R),(math.cos(a)*R*1.7,-.4,-L/2-5+math.sin(a)*R*1.7),.9,DARK,7,1,3.,.2) for a in(.4,1.5,2.8,4,5.2)]; [m.log((a*3,-.4,L*.36),(a*2.2,C(L*.36)[1]-R*.7,L*.36),.45,LOG,8,1,4.) for a in(1,-1)]
    if i==4: clutter(m,r,[(C(-10)[0]+2,-10),(C(8)[0]-2,8)],.15); [m.log((C(z)[0]-R*.5,R*1.35,z),(C(z)[0]+R*.5,R*1.35,z),.07,ROPE,5,0) for z in(-6,0,6)]; m.lantern(C(0)[0],R*1.1,0)
    ref=[(C(2)[0]-R*.42,.15,2,90)] if not tilt else [(7.5,0,-L/2-3,-70)]
    return L/2+4,ref,[(C(z)[0],z,R+1.6) for z in np.linspace(-L/2+3,L/2-3,max(3,round(L/8)))]+([(0,-L/2-5,9)] if tilt else [])

@kind(18,7)
def post(m,r,i):
    ref=(0,.07,-.3,0); lamp=(0,2.1,.4)
    if i==0: [m.log((a*1.5,-.3,b*1.2),(a*1.5,2.5+(b<0)*.5,b*1.2),.1,LOG,6) for a in(1,-1) for b in(1,-1)]; m.slab((-2,2.4,1.8),(4,0,0),(0,.75,-3.4),.12,SHINGLE,DARK,2.); m.box((0,-.05,0),(1.9,.12,1.6),PLANK,m=2.); m.box((0,1.2,-1.2),(1.5,1,.05),DARK,m=2.)
    if i==1: [m.log((a*2,-.3,b*1.7),(a*2,2.7,b*1.7),.13,LOG,7) for a in(1,-1) for b in(1,-1)]; gable(m,-2,2,2.7,1.7,1.3,THATCH,.6,rep=1.8); m.box((0,-.05,0),(2.4,.12,2.1),STONE,m=2.); lamp=(0,2.7,0)
    if i==2: [m.log((a*2.2,-.3,-1.6),(a*2.2,3.2,-1.6),.09,LOG,6) for a in(1,-1)]; [m.log((a*2.4,-.3,2),(a*2.4,2.1,2),.09,LOG,6) for a in(1,-1)]; m.slab((-2.6,2.1,2.1),(5.2,0,0),(0,1.1,-3.8),.05,FLAG,CANVAS,1.8); [m.log((a*2.4,2.1,2),(a*3.6,0,3.4),.02,ROPE,4,0) for a in(1,-1)]
    if i==3: m.box((0,1.5,-1.3),(1.9,1.9,.45),STONE,m=1.8,up=1); [m.box((a*1.6,1.3,-.2),(.35,1.6,.9),STONE,m=1.8,up=1) for a in(1,-1)]; gable(m,-1.9,1.9,3,1.6,1.1,STONE,.3,-.3); m.box((0,-.05,.2),(2.2,.12,1.7),STONE,m=2.); lamp=(0,2.7,-.2)
    if i==4: wagon(m,0,-1.9,0,2); ref=(.4,0,.3,0); lamp=(-2.6,1.9,-1); m.crate(-2,0,.2,.4,20)
    if i==5:                                                     # inside a huge stump
        for k in range(11):
            if k==3: continue
            a=2*math.pi*k/11+math.pi/2-2*math.pi*3/11; h=3.4+1.3*math.sin(k*2.3); m.box((math.cos(a)*2.4,h/2-.3,math.sin(a)*2.4),(.3,h/2+.3,.78),LOG,(0,-math.degrees(a),0),1,2.4,1); m.log((math.cos(a)*2.6,.5,math.sin(a)*2.6),(math.cos(a)*4.6,-.3,math.sin(a)*4.6),.42,DARK,6,1,3.,.12)
        lamp=(0,2.9,0); ref=(0,0,-.9,0)
    if i==6: m.wall(-2,-1.8,2,-1.8,2.8,(),.13); m.wall(-2,-1.8,-2,1.8,2.8,((1.2,2.4,.9,1.8),),.13); m.wall(2,-1.8,2,1.8,2.8,(),.13); m.wall(-2,1.8,2,1.8,2.8,((1.1,2.9,0,2.45),),.13); gable(m,-2,2,2.85,1.8,1.4,SHINGLE,.4,0,1,1.8); m.box((0,-.02,0),(2,.08,1.8),PLANK,m=2.); m.room(0,.06,.9,1,'hut'); lamp=(0,2.4,.4)
    if i==7: m.log((0,-.3,-1),(0,4.08,-1),.17,LOG,8); cone(m,0,2.6,-1,2.7,1.5,THATCH,10); platform_ring(m,0,.1,-1,.2,2.4,10,(),PLANK,0); ref=(.9,.1,-.3,20); lamp=(-.6,2.2,-.4)
    if i==8: m.box((-2.2,1.6,-1),(1.3,2.1,1.6),STONE,(4,20,6),1,2.8); m.box((2.2,1.3,-1.2),(1.1,1.8,1.5),STONE,(-5,-15,-8),1,2.8); m.box((0,3.6,-1),(3.6,.7,2.2),STONE,(6,8,3),1,2.8); lamp=(0,2.7,-.4); rocks(m,r,5,3.4,5,.3,.7)
    if i==9:                                                     # a stall
        m.box((0,.5,.9),(2.2,.5,.35),PLANK,m=1.6,up=1); [m.log((a*2.2,-.3,z),(a*2.2,2.6+(z<0)*.4,z),.08,LOG,6) for a in(1,-1) for z in(1.2,-1.4)]; [m.slab((x,2.55,1.7),(.62,0,0),(0,.65,-3.4),.04,FLAG if k%2 else CANVAS,CANVAS,1.4) for k,x in enumerate(np.linspace(-2.5,1.88,8))]; [m.crate(-1.6+k*.8,1.0,.9,.2,k*15) for k in range(3)]; ref=(1.1,0,-.7,20); m.barrel(-1.6,0,-.8)
    if i==10:                                                    # up on legs
        frame(m,6,2.4,1.9,2.6,steps=3,rl=.2); m.box((0,5.9,0),(2.7,.1,2.7),PLANK,m=2.2); [m.rail(a,b) for a,b in(((-2.7,6,-2.7),(2.7,6,-2.7)),((2.7,6,-2.7),(2.7,6,2.7)),((-2.7,6,2.7),(-2.7,6,-2.7)))]; gable(m,-2.2,2.2,8.4,2.2,1.4,DARK,.7); ladder(m,0,0,6.2,3.4,2.8); ref=(1.2,6,-1.6,-20); lamp=(0,8.2,.5)
    if i==11:                                                    # a barrel as big as a room, on its side
        for k in range(14):
            q=2*math.pi*(k+.5)/14; m.box((math.cos(q)*1.9,1.75+math.sin(q)*1.9,-.6),(.07,1.9*math.tan(math.pi/14)+.03,1.9),PLANK,(0,0,math.degrees(q)),1,2.)
            for z in(-2.2,-.6,1.): m.box((math.cos(q)*1.99,1.75+math.sin(q)*1.99,z),(.04,2.*math.tan(math.pi/14)+.03,.12),METAL,(0,0,math.degrees(q)),0)
        m.box((0,1.75,-2.35),(1.75,1.75,.07),DARK,m=2.); m.box((0,.12,-.6),(1.1,.1,1.8),PLANK,m=2.); [m.box((a*1.5,.15,z),(.6,.35,.2),DARK) for a in(1,-1) for z in(-1.9,.7)]; ref=(0,.22,-1.5,0); lamp=(0,2.9,-.2)
    if i==12: [m.log((a*2.6,-.4,z),(-a*.5,4.4,z),.22,LOG,8) for a in(1,-1) for z in(1.6,-1.8)]; [m.slab((0,3.9,-2.1),(0,0,4),(a*2.1,-3.5,0),.08,DARK if a>0 else THATCH,DARK,2.) for a in(1,-1)]; lamp=(0,3.1,.6); ref=(0,0,-.8,0)
    if i==13: well(m,-1.9,-.6,THATCH); m.box((1.2,-.02,-.2),(1.4,.1,1.4),STONE,m=2.); m.log((2.3,0,-1.2),(2.3,2.9,-1.2),.09,LOG,6); m.log((2.3,2.8,-1.2),(1.2,2.8,-.6),.06,DARK,5,0); ref=(1.2,.08,-.4,0); lamp=(1.2,2.25,-.6)
    if i==14:                                                    # a boat, upside down on trestles
        for k in range(8):
            z0,z1=-3+k*.75,-3+(k+1)*.75; f=lambda z:1.5*(1-(z/3.2)**2)**.6 if abs(z)<3.2 else .05
            for a in(1,-1):
                for (u0,y0),(u1,y1) in(((1,2.1),(.75,2.75)),((.75,2.75),(0,3.1))): Q=[(a*f(z0)*u0,y0,z0),(a*f(z0)*u1,y1,z0),(a*f(z1)*u1,y1,z1),(a*f(z1)*u0,y0,z1)]; T=[(0,0),(0,1),(.4,1),(.4,0)]; m.face(Q,T,PLANK); m.face(back(Q),back(T),DARK)
        m.log((0,3.12,-3),(0,3.12,3),.08,DARK,6,0); m.solid((0,2.7,0),(1.1,.35,2.6)); [m.log((a*1.3,-.3,z),(a*1.1,2.2,z),.09,LOG,6) for a in(1,-1) for z in(-1.7,1.7)]; lamp=(0,2.3,.8); ref=(0,0,-.4,0)
    if i==15:                                                    # between two walls of firewood
        for a in(1,-1): [m.log((a*2-.5,.18+q*.33,-1.6+j*.36+(q%2)*.18),(a*2+.5,.18+q*.33,-1.6+j*.36+(q%2)*.18),.195,LOG,6,0) for q in range(6) for j in range(8)]; m.solid((a*2,1,-.3),(.5,1.05,1.5))
        m.slab((-2.8,2.15,1.5),(5.6,0,0),(0,.5,-3.6),.1,PLANK,DARK,2.); [m.log((a*2.65,-.3,z),(a*2.65,y,z),.08,DARK,6) for a in(1,-1) for z,y in((1.35,2.15),(-1.95,2.6))]; lamp=(0,1.95,.4)
    if i==16: arch(m,0,1,-.6,2.6,2.6,.8,7,1); [m.box((a*2.7,.4,-.6),(.7,.9,1),STONE,m=2.,up=1) for a in(1,-1)]; m.box((0,-.05,0),(1.9,.12,1.5),STONE,m=2.); lamp=(0,2.7,-.5); rocks(m,r,4,3.6,5,.3,.6)
    if i==17:                                                    # a sign where the paths meet
        m.log((-1.3,-.3,-.4),(-1.3,4.2,-.4),.14,LOG,8); [m.box(A(-1.3,3.7-k*.5,-.23)+euler(0,t)@A(b*.75,0,0),(.8,.17,.05),PLANK,(0,t,0),0) for k,(b,t) in enumerate(((1,10),(-1,-20),(1,35)))]; m.log((-1.3,2.6,-.4),(.2,2.6,-.4),.06,DARK,5,0); lamp=(.1,2.05,-.4); platform_ring(m,0,.1,0,0.05,2.6,9,(),STONE,0); ref=(.5,.1,-.2,15); m.bench(-1,1.6,.9,.17,.1)      # each board turns around the post it is nailed to
    m.lantern(*lamp); clutter(m,r,[(2.9 if i in(0,3,6,10,13) else -2.9 if i in(1,9,16,8) else 3.4,.8)] if i not in(4,17,14) else []); return 5+(i in(5,8,10,16)),[ref],[(0,0,4+(i==10))]

@kind(4)
def hamlet(m,r,i):
    if i==0: cottage(m,-8,-3,35); cottage(m,8,-4,-40,3.2,2.6,2.6,SHINGLE,2.2,0); cottage(m,0,10,180,4,2.6,2.7,THATCH,3,1,1,1); well(m,0,0); wagon(m,5,3,60); R=16.5
    if i==1:                                                     # one street
        for k,(x,z,t) in enumerate(((-7,-11,90),(-7,-1,90),(-7.5,10,90),(7,-8,-90),(7.5,3,-90))): cottage(m,x,z,t,[3.4,2.8,3.8,4,3][k],[2.4,2.6,2.7,2.8,2.4][k],[2.6,2.5,2.7,2.6,2.8][k],[SHINGLE,THATCH,DARK,THATCH,SHINGLE][k],[2.2,3,1.8,2.6,2.1][k],k%2,k!=1,k==3,k==2)
        [m.box((0,.02,z),(1.7,.06,1.9),DIRT if z%2 else STONE,m=2.4) for z in range(-15,16,4)]; m.table(0,13,1.4,.6); wagon(m,.5,-14,80,2); [m.torch(a*2.4,0,z) for a,z in((1,-5),(-1,4),(1,11))]; R=19
    if i==2:                                                     # a farm: a big barn, a house, a field
        m.at(-8,0,-5,20); m.box((0,.05,0),(5,.1,7),PLANK,m=2.2); m.wall(-5,-7,-5,7,4,(),.2,y=.1); m.wall(5,-7,5,7,4,((3,4.4,1.4,2.6),(9,10.4,1.4,2.6)),.2,y=.1); m.wall(-5,-7,5,-7,4,(),.2,y=.1); m.wall(-5,7,5,7,4,((2.8,7.2,.1,3.8),),.2,y=.1); m.at(-8,0,-5,110); gable(m,-7,7,4,5,3.6,SHINGLE,.7,0,1); m.at(-8,0,-5,20); [m.box((x,.75,z),(.9,.65,.65),THATCH,(0,t,0),1,1.4) for x,z,t in((-3,-5,5),(-1,-5.2,-8),(-2.2,-3.6,20))]; m.box((-2,2,-5),(.9,.6,.65),THATCH,(0,12,0),1,1.4); m.box((-2.5,3.4,-3.5),(2.4,.1,3.3),PLANK); m.room(1,.15,1,1,'barn'); m.at()
        cottage(m,8,-9,-15,3.8,2.9,2.7,THATCH,2.8,1,1,1)
        for k in range(7): m.box((8,.12,1+k*1.9),(6,.16,.45),DIRT,(0,0,0),0,2.); [m.box((3+j*1.5,.5,1+k*1.9),(.1,.35,.1),THATCH,(0,j*30,0),0,1.) for j in range(7)]
        m.log((8,0,7),(8,2.6,7),.08,LOG,6); m.log((6.8,1.9,7),(9.2,1.9,7),.06,LOG,5,0); m.box((8,1.6,7),(.4,.5,.18),FLAG,hit=0,m=1.); m.box((8,2.55,7),(.25,.28,.25),THATCH,hit=0,m=.8); [m.rail(a,b,1.1,2.2) for a,b in(((1.4,0,0),(14.8,0,0)),((14.8,0,0),(14.8,0,14)),((14.8,0,14),(1.4,0,14)))]; well(m,-1,6,DARK); R=19
    if i==3:                                                     # an inn of two floors, a smith, a stable
        cottage(m,-5,-6,0,5.4,3.4,2.8,SHINGLE,3.2,0,1,1,1); m.log((1.4,0,-1),(1.4,3.6,-1),.1,LOG,6); m.box((2.1,3,-1),(.6,.4,.05),PLANK,hit=0); m.log((1.4,3.45,-1),(2.8,3.45,-1),.05,DARK,5,0)
        [m.log((x,-.3,z),(x,2.8,z),.14,LOG,7) for x in(6,11) for z in(-8,-3)]; m.slab((5.4,2.7,-2.4),(6.2,0,0),(0,1.3,-6.2),.14,DARK,DARK,2.); m.box((10.4,.6,-7),(.7,.7,.9),STONE,m=1.4,up=1); m.box((9.68,.8,-7),(.02,.3,.4),GLOW,hit=0,m=0); m.log((8,0,-5),(8,.7,-5),.28,DARK,9); m.box((8,.85,-5),(.5,.16,.2),METAL,m=1.); m.blades(6.4,0,-7.6,20,7)
        [m.log((x,-.3,z),(x,2.6,z),.14,LOG,7) for x in(-9,-3,3) for z in(7,11)]; gable(m,-9,3,2.6,2,1.4,THATCH,.7,9,rep=1.8); [m.box((x,.6,9),(.08,.6,1.9),PLANK) for x in(-6,0)]; [m.box((x,.4,10.3),(1.2,.35,.5),THATCH,(0,k*12,0),1,1.4) for k,x in enumerate((-7.5,-3,1.5))]; well(m,6,5); wagon(m,11,7,100,0,2,1); R=17
    if i!=1:
        g0=int(r.integers(0,360))
        for t in range(g0,g0+[280,0,150,230][i],14): a,b=math.radians(t),math.radians(t+14); m.rail((math.cos(a)*R,0,math.sin(a)*R),(math.cos(b)*R,0,math.sin(b)*R),1.1,2.2)
    a=U(r,0,6); clutter(m,r,[(math.cos(a+k)*4.6,math.sin(a+k)*4.6) for k in(0,2.6)]); m.torch(3,0,1.6); return R+2,[[(-3.6,0,-8,15)],[(2.6,0,8,-90)],[(1.5,0,-6,20)],[(3.4,0,1.6,-60)]][i],[(0,0,R)]

def sails(m,y,z,n,L,w,t0,tile=CANVAS):
    m.log((0,y,z-3.8),(0,y,z+.4),.34,DARK,8)
    for k in range(n):
        t=t0+360*k/n; R=euler(0,0,t); f=lambda a,b,c=0.:R@A(a,b,0)+A(0,y,z+c); m.log(f(0,-.3),f(0,L),.17,LOG,6,1,4.,.1)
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
@kind(5,1)
def mill(m,r,i):
    if i==4:                                                     # on one leg, all of wood, the whole house can turn
        m.log((0,-.4,0),(0,7,0),.6,LOG,10); [m.log((math.cos(a)*4.4,-.3,math.sin(a)*4.4),(0,6,0),.3,LOG,8,1,4.) for a in(.8,2.36,3.93,5.5)]; shell(m,0,7.05,0,2.7,1.6,3,180,PLANK,.7,name='mill on a leg'); m.box((0,13.1,0),(2.7,2.75,3),PLANK,m=2.2,up=1); m.box((0,6.9,0),(2.9,.15,3.2),DARK); m.at(0,0,0,90); gable(m,-3,3,15.6,2.7,2.2,SHINGLE,.5,0,1); m.at(); sails(m,12.6,5,4,9.6,1.9,20); m.box((0,6.8,-4.6),(2,.1,1.6),PLANK); ladder(m,0,0,6.9,-9,-6.2); m.rail((-2,6.9,-6.1),(-.8,6.9,-6.1)); return 13,[(1.2,6.9,-4.2,20)],[(0,0,6)]
    H=[17,13,21,15][i]; b=[5.6,6.4,5,5.8][i]; m.room(.6,.1,1.8,1,'mill'); m.room(.9,[5,3,9,5][i],.3,1,'mill, upper floor')
    n=[12,8,14,10][i]; w=[(5,STONE,PLANK),(3,STONE,STONE),(9,STONE,DARK),(5,PLANK,PLANK)][i]; top=b*.62; f=lambda y:b+(top-b)*max(y,0)/H
    drum(m,[(-.4,b,w[1]),(w[0],f(w[0]),w[2]),(H*.68,f(H*.68),w[2]),(H,top,w[2])],n,(round(n/4),) if n!=14 else (3,4),() if i==1 else (round(n/4),))
    climb(m,.12,w[0],f(w[0])*math.cos(math.pi/n)-.2,math.pi*1.05,1,24); y=H*.64; q=f(y)*.72; m.box((0,y,0),(q,.1,q),PLANK,m=2.); m.box((0,y,0),(q,.1,q),PLANK,(0,45,0),1,2.)
    platform_ring(m,0,.12,0,.05,f(0)*math.cos(math.pi/n)-.05,24,(),PLANK,0); cone(m,0,H-[4.7,3.4,5.6,3][i]/6+.03,0,top*1.2,[4.7,3.4,5.6,3][i],[SHINGLE,THATCH,METAL,CANVAS][i],n); sails(m,H*.9,top+2,[4,6,5,4][i],[12.5,9,13,10.5][i],[2.1,1.7,2.4,2.8][i],[12,5,30,40][i],[CANVAS,FLAG,CANVAS,PLANK][i])
    if i!=1: platform_ring(m,0,w[0],0,f(w[0])-.1,f(w[0])+2.1,n,(),PLANK); [m.log((math.cos(a)*f(2),w[0]-2.4,math.sin(a)*f(2)),(math.cos(a)*(f(w[0])+1.9),w[0]-.15,math.sin(a)*(f(w[0])+1.9)),.1,DARK,5,0) for a in np.linspace(0,2*math.pi,n+1)[:-1]]
    if i==1: [m.box((math.cos(a)*b*1.9,1.3,math.sin(a)*b*1.9),(1.1,1.2,.9),THATCH,(0,math.degrees(a),0),1,1.6) for a in(3.4,3.9)]; cottage(m,-10.5,-2,60,2.6,2.2,2.5,THATCH,2.1,1,0)
    if i==2: m.log((-7,1.4,-7),(-7,1.4,-3),.25,DARK,7); [m.log((-7+math.cos(a)*3.4,2.2+math.sin(a)*3.4,-5),(-7-math.cos(a)*3.4,2.2-math.sin(a)*3.4,-5),.1,DARK,5,0) for a in np.linspace(0,math.pi,7)[:-1]]; [m.box((-7+math.cos(a)*3.5,2.2+math.sin(a)*3.5,-5),(.5,.06,.9),PLANK,(0,0,math.degrees(a)),0) for a in np.linspace(0,2*math.pi,13)[:-1]]
    if i==3: cottage(m,9,-4,-30,3,2.3,2.5,SHINGLE,2,0,1); m.rail((3,0,8),(12,0,8),1.1,2.2)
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
        [m.log((a*2.5,-.4,z),(a*.4,9,z),.3,LOG,8) for a in(1,-1) for z in(-3,3)]; m.log((0,8.6,-3.6),(0,8.6,3.6),.3,DARK,8); saw(m,0,5,0,3.2,90); m.log((0,5,-1),(0,5,1),.18,METAL,8); m.log((0,8.6,0),(0,5,0),.09,ROPE,5,0)
        for z in(-.6,.6): [m.log((x*.35,1.5,z),(x*9,1.5,z),.22,DARK,7) for x in(1,-1)]; [m.log((x,-.3,z),(x,1.4,z),.18,LOG,6,0) for x in(-8,-4,-.7,.7,4,8)]
        m.log((-8,2.12,0),(-.5,2.12,0),.65,LOG,10); pile(m,3,9,10,4.5,.5,4,5); pile(m,-8,-9,75,3.6,.36,3,6); tent(m,9,-7,40); campfire(m,5.5,-4); clutter(m,r,[(-5,7)]); return 17,[(6,0,3.6,200)],[(0,0,10),(3,9,6),(-8,-9,6)]
    w=[9,6,12][i]; d=[4.5,5.5,4][i]; h=[4.6,3.8,5.4][i]; n=[4,3,5][i]
    for x in np.linspace(-w,w,n):
        for z in(-d,d): m.log((x,-.4,z),(x,h-.3,z),.24,LOG,8)
        m.log((x,h-.36,-d-.12),(x,h-.36,d+.12),.17,DARK,6,0); m.log((x,h-.3,0),(x,h+[2.5,3.4,1.9][i]-.1,0),.15,DARK,6,0)
    gable(m,-w,w,h,d,[2.5,3.4,1.9][i],[SHINGLE,THATCH,DARK][i],1.1); m.box((0,.05,0),(w+.5,.15,d+.5),PLANK,m=2.2); m.wall(-w,-d,w,-d,2.6,((2,4,1,2.1),(w+2,w+4,1,2.1)),.18,y=.2)
    if i==1: m.wall(-w,-d,-w,d,3.4,((4,7,.2,2.8),),.18,y=.2)
    [m.box((0,1,z),(w*.66,.09,.1),DARK) for z in(-.5,.5)]; [m.box((x*w,.55,0),(.12,.4,.6),DARK,hit=0) for x in(-.55,-.2,.2,.55)]; m.log((-w*.6,1.5,0),(.4,1.5,0),.44,LOG,9); saw(m,1.2,1.25,0,1.3)
    if i==2: saw(m,7,1.6,-1.6,1.7); pile(m,-1,8.5,4,6,.42,4,6); [m.log((x,-.2,-9),(x,.8,-9),U(r,.7,1.2),LOG,10,1,2.) for x in(-8,-4.6,0,3,7)]
    else: pile(m,[17,-11][i],[-1.8,-2][i],[0,80][i],[4,3.4][i],[.45,.6][i],[4,3][i],[6,4][i]); [m.log((x,-.2,z),(x,.8,z),q,LOG,9,1,2.) for x,z,q in[((-8,9,.9),(-2,11,1.1),(-12,6,.8),(1,-9,1)),((5,9.5,1.2),(9,-7,.8),(10,2,1))][i]]
    for q in range(6): [m.box(([-13.5,4,16][i]+k*.05,.3+q*.34,[-3,8,-3][i]+k*1.5),([2.6,3.4,2.2][i],.07,.62),PLANK,hit=0) for k in range(3)]; [m.box(([-13.5,4,16][i]+x,.13+q*.34,[-1.5,9.5,-1.5][i]),(.07,.12,2.1),DARK,hit=0) for x in(-1.6,1.6)]
    m.solid(([-13.5,4,16][i],1.1,[-1.5,9.5,-1.5][i]),([2.6,3.4,2.2][i],1.1,2.2))
    if i==0: m.log((13,-.3,6),(13,11,6),.38,LOG,8); m.log((13,10.4,6),(5,12.6,10),.22,DARK,7,1,4.); m.log((5.3,12.5,9.8),(5.3,5.6,9.8),.05,ROPE,5,0); m.log((3,5.2,9),(7.6,5.4,10.6),.4,LOG,8)
    if i==1: wagon(m,-10,7,20,0,2.6,1)
    clutter(m,r,[(-w+1.6,d-1.4)],.2); m.lantern(0,h-.8,2); m.torch(w+.8,0,d+.9); return [21,16,20][i],[[(7.5,.2,-2.6,-20)],[(4,.2,3.4,200)],[(-10.5,.2,-2.4,30)]][i],[(-w*.5,0,8),(w*.5,0,8)]+[[(17,-1,8)],[(-11,-2,5)],[(-1,8.5,7),(16,-1,5)]][i]

@kind(6,1)
def beacon(m,r,i):
    H=[24,30,18,22,14,27][i]; R=[4.4,3.6,5.4,4,6,4.6][i]; n=[12,10,14,4,16,6][i]; turns=[2.05,3,-1.2,0,.9,-2.3][i]; tp=[.75,.7,.8,.9,.85,.72][i]; f=lambda y:R*(1+(tp-1)*y/H)
    for k in range(n):
        a=2*math.pi*(k+.5)/n; J=max(2,round(H/4))
        for j in range(J): q=f((j+.5)*H/J); m.box((math.cos(a)*q,(j+.5)*H/J,math.sin(a)*q),(.5,H/J/2+.02,q*math.tan(math.pi/n)+.16),STONE if not(i==4 and j) else PLANK,(0,-math.degrees(a),0),1,2.6,1)
    t=f(H); [m.box((0,H-.15-g*.02,0),(t*1.06,.25,t*1.06),STONE if i!=4 else PLANK,(0,45*g,0),1,2.6) for g in(0,1)]
    if i!=3:
        N=round(H*3.8)
        for k in range(N):
            a=2*math.pi*turns*k/N; y=(k+1)*H/N; q=max(f(y),R*.92)+1.35; m.box((math.cos(a)*q,y-.12,math.sin(a)*q),(1.15,.13,.42),[PLANK,STONE,DARK,PLANK,DARK,STONE][i] if k%3 else DARK,(0,-math.degrees(a),0),1,2.)
            if k%6==0: m.log((math.cos(a)*(q-1.4),y-1.6,math.sin(a)*(q-1.4)),(math.cos(a)*(q+.9),y-.2,math.sin(a)*(q+.9)),.1,LOG,5,0)
            if k%3==0: g=min(k+3,N-1); b=2*math.pi*turns*g/N; y2=(g+1)*H/N; q2=max(f(y2),R*.92)+1.35; m.log((math.cos(a)*(q+1.05),y,math.sin(a)*(q+1.05)),(math.cos(a)*(q+1.05),y+1.1,math.sin(a)*(q+1.05)),.06,DARK,5,0); m.log((math.cos(a)*(q+1.05),y+1.05,math.sin(a)*(q+1.05)),(math.cos(b)*(q2+1.05),y2+1.05,math.sin(b)*(q2+1.05)),.05,ROPE,5,0)
    else: ladder(m,0,0,H,R*1.03,t*1.1); [m.box((0,y,t*0+f(y)*1.0+1.1),(1.4,.1,1.1),PLANK) for y in(7.5,15)]
    T=t*1.2; [m.box((math.cos(a)*T,H+.65,math.sin(a)*T),(.35,.7,.75),STONE if i!=4 else DARK,(0,-math.degrees(a),0),1,2.6,1) for a in np.linspace(0,2*math.pi,[9,7,11,9,13,7][i])[:-1]]
    if i in(1,4): [m.log((math.cos(a)*t*.85,H,math.sin(a)*t*.85),(math.cos(a)*t*.85,H+3.45+[0,5,0,0,2.6,0][i]*(1-.85/1.45),math.sin(a)*t*.85),.16,LOG,7) for a in(.8,2.36,3.93,5.5)]; cone(m,0,H+3.5,0,t*1.45,[0,5,0,0,2.6,0][i],[0,SHINGLE,0,0,THATCH,0][i],8)      # the posts reach the roof
    if i==5: m.log((0,H,0),(0,H+4.5,0),.18,METAL,7); [m.log((0,H+4.2,0),(math.cos(a)*2.4,H+3.2,math.sin(a)*2.4),.06,METAL,5,0) for a in(0,2.1,4.2)]; [m.lantern(math.cos(a)*2.4,H+2.6,math.sin(a)*2.4) for a in(0,2.1,4.2)]; [m.box((0,H+4.9,0),(.7,.6,.7),GLOW,(0,q,0),0,0) for q in(0,45)]
    else:
        k_=[1,.8,1.3,1,.9][i]; [m.log((math.cos(a)*1.4*k_,H+.1,math.sin(a)*1.4*k_),(math.cos(a)*.3,H+2.6*k_,math.sin(a)*.3),.13,DARK,6,0) for a in np.arange(8)*math.pi/4]; [m.box((0,H+.3+h*k_/2,0),(q*k_,h*k_/2,q*k_),GLOW,(0,g,0),0,0) for g,q,h in((0,.8,1.3),(45,.6,2.1),(20,.35,2.9))]; m.solid((0,H+1,0),(1,1,1))
    [m.banner(math.sin(math.radians(g))*(f(H-1)+.75),H-1.2,math.cos(math.radians(g))*(f(H-1)+.75),g,U(r,.8,1.3),U(r,4,7)) for g in([0,180],[90],[45,165,285],[90,270],[0],[30])[i]]
    if i==2: rocks(m,r,9,8,11,.5,1.2)
    if i==3: m.at(6.4,0,-3,0); m.box((0,2,0),(2.6,2.2,3),STONE,m=2.4,up=1); m.at(); gable(m,3.8,9,4.2,3,1.7,SHINGLE,.4,-3)
    q=t*.62; return R+[6,6,7,7,6,6][i],[(q*.8,H+.1,-q*.95,40)],[(0,0,R+4)]

@kind(4)
def bones(m,r,i):
    if i==0:                                                     # on its belly, one arm stretched out
        sp=[A(0,1.2+3.4*math.sin(math.pi*min(1,k/13)),-15+k*2.35) for k in range(14)]
        [m.log(p,q,.42,CANVAS,7,0,5.) for p,q in zip(sp,sp[1:])]
        for p in sp: m.box(p,(.95,.7,.8),CANVAS,(0,0,0),1,3.); m.box(p+A(0,1.1,-.2),(.16,.75,.4),CANVAS,(-18,0,0),0,3.)
        for k in range(9):
            z=-7+k*1.9; w=6.6-abs(k-4)*.45; y=sp[min(12,max(1,int((z+15)/2.35)))][1]
            for a in(1,-1): bone(m,[A(a*.7,y,z),A(a*w*.62,y+3.6,z+.2),A(a*w,y+2.2,z+.5),A(a*w*1.02,1.8,z+.9),A(a*w*.75,-.6,z+1.2)],[.42,.42,.4,.34,.2],7)
        bone(m,[A(-6,6.4,11.5),A(6,6.4,11.5)],[.5,.5]); bone(m,[A(6,6.4,11.5),A(12.5,2.2,14),A(18,.8,20)],[.75,.5,.4]); hand(m,A(18.3,-.1,20),40); bone(m,[A(-6,6.4,11.5),A(-9.5,1,8.5),A(-10.5,.5,1)],[.75,.5,.4]); m.box((0,2.6,-16),(3.6,1.5,1.3),CANVAS,(20,0,0),1,3.)
        for a in(1,-1): bone(m,[A(a*2.8,2,-16.5),A(a*6,3,-26),A(a*5,.35,-35)],[.95,.68,.45])
        skull(m,A(0,3.55,20.5)); m.torch(-4,0,24.5); clutter(m,r,[(-3,0)]); return 28,[(-3,0,4,70)],[(0,-28,6),(0,-15,7),(0,0,9),(0,13,9),(0,22,6)]
    if i==1:                                                     # only a skull, as big as a house, half in the ground
        skull(m,A(0,4.2,0),2.3,(-8,0,9),0); rocks(m,r,12,9,14,.5,1.3); [m.log((x,-.3,8.6),(x*1.1,2.2,9.2),.05,LOG,5,0) for x in(-3,3)]; m.torch(-6,0,10); m.torch(6,0,10); hand(m,A(15,0,5),200,1.5,1); return 20,[(9,0,8,-40)],[(0,0,11),(15,5,5)]
    if i==2:                                                     # sitting against a rock
        m.box((0,6,-7),(7,7,3.4),STONE,(-8,6,3),1,3.4,1); m.box((-6,3,-6),(3.4,3.6,3),STONE,(5,30,-9),1,3.4,1); sp=[A(0,1.6+k*1.75,-1.6-k*.32) for k in range(9)]
        for p in sp: m.box(p,(.95,.7,.75),CANVAS,(-12,0,0),1,3.)
        [m.log(p,q,.42,CANVAS,7,0,5.) for p,q in zip(sp,sp[1:])]      # the backbone is one piece: its links hung apart
        for k in range(6):
            y=7+k*1.45; w=4.9-abs(k-2)*.4
            for a in(1,-1): bone(m,[A(a*.7,y,-2.9),A(a*w,y-.2,-1.8),A(a*w*.95,y-1,1.2),A(a*1.2,y-1.5,2.4)],[.4,.4,.36,.24],7)
        m.box((0,1.4,-1),(3.6,1.4,1.6),CANVAS,(0,0,0),1,3.); skull(m,A(0,18.6,-2.4),1,(16,14,-6)); bone(m,[A(-5.4,15.6,-3),A(5.4,15.6,-3)],[.5,.5])
        for a in(1,-1): bone(m,[A(a*2.6,1.6,0),A(a*5.4,7.6,8),A(a*6.4,.6,14)],[.95,.7,.45]); bone(m,[A(a*5.4,15.6,-3),A(a*8.6,8,-1),A(a*8,1.6,4)],[.7,.5,.4]); hand(m,A(a*8,-.1,4.4),a*10)
        return 19,[(0,0,7,180)],[(0,-4,10),(0,6,9)]
    for k in range(5): bone(m,[A(-9+k*4.4,-.6,-3),A(-9.4+k*4.4,6.8,-2.4+k*.2),A(-9+k*4.4,9.6+(k%2),1.5),A(-8.6+k*4.4,7,5.4),A(-8.6+k*4.4,-.6,6.6)] if k!=3 else [A(-9+k*4.4,-.6,-3),A(-9.4+k*4.4,5.6,-2.4)],[.55,.5,.48,.45,.4] if k!=3 else [.55,.2],8)      # a row of ribs like a tunnel, and a hand that reaches up
    hand(m,A(-17,0,2),70,2.1,1); bone(m,[A(15,.7,-4),A(24,.9,3)],[.95,.6]); m.log((-9,.1,1.8),(9.6,.1,1.8),2.4,DIRT,8,0) if 0 else None; m.bench(0,1.8,1.5,.2); m.lantern(0,4.6,1.7); m.log((0,9.9,1.6),(0,5.1,1.7),.02,ROPE,4,0); clutter(m,r,[(4,4)]); return 25,[(-4,0,0,30)],[(-8,2,6),(0,2,7),(8,2,6),(-17,2,6),(19,0,5)]

def balloon_skin(m,C,R,tall,rot,n=14,lat=9,tear=None,cols=(FLAG,CANVAS,4),long=1.,flat=0):
    E=euler(*rot)
    def bp(i,j):
        t=math.pi*j/lat; a=2*math.pi*i/n; q=R*math.sin(t)*(1 if j<6 else 1-.05*(j-5)); p=C+E@A(math.cos(a)*q*long,R*tall*math.cos(t),math.sin(a)*q)
        if flat: p[1]=max(p[1]*(.55 if p[1]>0 else 1),.06+.25*abs(math.sin(i*2.1+j)))
        return p
    for i in range(n):
        for j in range(lat):
            if tear and i==tear[0] and tear[1]<j<tear[2]: continue
            q=[bp(i,j+1),bp(i,j),bp(i+1,j),bp(i+1,j+1)]; T=[(0,0),(0,1),(1,1),(1,0)]; t=cols[0] if (i%cols[2]==0 if cols[2]<9 else j in(3,5)) else cols[1]
            if j==0: q=[q[0],q[1],q[3]]; T=[T[0],(.5,1),T[3]]
            if j==lat-1: q=[q[0],q[1],q[2]]; T=[(.5,0),T[1],T[2]]
            m.face(q,T,t); m.face(back(q),back(T),t)
    if not flat: [m.log(C+(bp(i,j)-C)*1.004,C+(bp(i,j+1)-C)*1.004,.05,ROPE,4,0) for i in range(0,n,2) for j in range(1,lat-1)]
    return bp
def basket(m,B,rot=(4,0,7),w=1.6):
    E=euler(*rot); m.box(B+E@A(0,-.1,0),(w,.1,w),PLANK,rot); [m.box(B+E@A(x*w,.55,z*w),(hx,.6,hz),THATCH,rot,1,1.4) for x,z,hx,hz in((1,0,.08,w),(-1,0,.08,w),(0,1,w,.08),(0,-1,w,.08))]      # its sides turn with it: on a basket that lies on its side they stood apart
@kind(4)
def balloon(m,r,i):
    if i==0:
        C=A(0,17,0); bp=balloon_skin(m,C,7.5,1.12,(12,0,8),tear=(4,2,6)); ball(m,C,7.5,8.4,7.5,(12,0,8)); B=A(2.6,5.8,-1.5); basket(m,B); [m.log(bp(k*2+1,8),B+A(math.cos(k*1.05)*1.4,1.2,math.sin(k*1.05)*1.4),.04,ROPE,4,0) for k in range(6)]; m.box(B+A(.2,2.4,0),(.25,.4,.25),GLOW,hit=0,m=0); [m.log(B+A(a*1.3,1.1,b*1.3),B+A(.2+a*.2,2.1,b*.2),.03,METAL,4,0) for a in(1,-1) for b in(1,-1)]      # four rods hold the burner over the basket
        for x,z,h in((-9,-5,15),(9.5,-6,16),(1,11,14)): m.log((x,-.4,z),(x*.93,h,z*.93),.4,LOG,8,1,4.); d=A(x*.93,h,z*.93); m.log(d,C+(d-C)*.52,.07,ROPE,5,0); m.log(d,(x*1.5,0,z*1.5),.05,ROPE,5,0)
        ladder(m,3,0,5.7,-1.2,-1.2,.28); clutter(m,r,[(6,3)]); return 17,[(-2.5,0,2,-30)],[(0,0,12)]
    if i==1:                                                     # it lies on the ground, half empty
        balloon_skin(m,A(0,1.2,0),9,1.15,(78,20,0),16,9,(5,3,7),(CANVAS,FLAG,3),1,1); m.solid((0,1.3,0),(5,1.1,7)); basket(m,A(0,1.4,13.5),(0,20,68)); [m.log((x*.9,.3,9),(x*.3,1.6,13),.04,ROPE,4,0) for x in(-3,-1,1,3)]; [m.crate(x,0,z,U(r,.3,.5),U(r,0,90)) for x,z in((4,14),(-3.6,15),(5.6,11.6))]; m.log((10,-.3,-4),(4,5.5,-2),.3,LOG,7); tent(m,-11,8,30,2,1.6,2,FLAG); return 18,[(-5,0,13,30)],[(0,0,11),(0,13,4)]
    if i==2:                                                     # a long airship at its mast
        C=A(0,20,0); balloon_skin(m,C,5.6,1,(0,0,0),16,10,None,(FLAG,CANVAS,99),2.6); ball(m,C,14.5,5.6,5.6); m.box((0,11.9,0),(5.4,.12,1.6),PLANK,m=2.2); [m.box((0,12.5,z),(5.4,.6,.07),PLANK) for z in(1.55,-1.55)]; shell(m,-3.4,12.04,0,1.45,1.35,1.9,90,PLANK,.6,floor=0,name='airship cabin'); [m.log((x,12.9,z),(x*1.2,15.6,z*1.6),.05,ROPE,5,0) for x in(-5,-1.6,1.6,5) for z in(1.5,-1.5)]
        [m.box((-13.4,20+y,z),(1.8,hy,hz),FLAG,hit=0,m=1.8) for y,z,hy,hz in((3,0,2.4,.08),(-3,0,2.4,.08),(0,3,.08,2.4),(0,-3,.08,2.4))]; frame(m,16,3,1.4,4,18.5,0,4,.3); deck(m,16,2.6,ox=18.5,gap=0); m.log((18.5,16,0),(14.4,20,0),.09,ROPE,5,0); bridge(m,(16.1,16,0),(5.3,12.1,0),.8,.7); ladder(m,18.5,0,16,3.6,2.7); return 25,[(2.6,12.05,-.7,0),(19.8,16,-1.6,20)],[(18.5,0,6)]
    C=A(-1,11,0); balloon_skin(m,C,5.4,1.25,(0,0,24),12,8,(2,1,5),(FLAG,THATCH,2)); ball(m,C,5.4,6.7,5.4,(0,0,24)); m.log((5,-.4,1),(3.6,15,.6),.55,LOG,9,1,4.,.25); [m.log((5-1.4*(y+.4)/15.4,y,.8),(4.4+math.cos(a)*4,y+2.2,math.sin(a)*4),.16,DARK,6,1,3.,.05) for y,a in((7,.4),(10,2.4),(12,4.6),(13,.9))]; basket(m,A(1.8,3.4,-.6),(10,0,-22),1.3); [m.log((-1+k,6,-.3),(1.4+k*.5,4.6,-.6),.04,ROPE,4,0) for k in range(3)]; campfire(m,-6,5); m.bed(-7,-2,0,0); clutter(m,r,[(2.6,6)]); return 14,[(-3.4,0,-4.4,20)],[(0,0,9)]      # caught in a dead tree

@kind(5,1)
def circle(m,r,i):
    N=[14,9,20,11,7][i]; R=[14,10,17,12,13][i]
    for k in range(N):
        a=2*math.pi*k/N; h=[8,11,4.6,6.5,15][i]*U(r,.9,1.1)*(.4 if (k*7+i)%11==3 else 1); h=8. if i==0 and k in(0,1,2,3,6,7,8,9,12,13) else h; q=R*(1 if i!=3 else .55+.6*k/N); m.box((math.cos(a)*q,h/2-.4,math.sin(a)*q),([.85,1.1,.6,.8,1.5][i],h/2+.4,[1.6,1.2,1.1,1.5,2.1][i]),STONE,(U(r,-6,6),-math.degrees(a)+(35 if i==3 else 0),U(r,-4,4)),1,2.8,1)
        if i==0 and k in(0,2,6,8,12): b=a+math.pi/14; m.box((math.cos(b)*13.8,8.35,math.sin(b)*13.8),(.8,.55,4.1),STONE,(0,-math.degrees(b),0),1,2.8)
        if i==2 and k%2: m.box((math.cos(a)*q,h+.3,math.sin(a)*q),(.25,.35,.25),GLOW,(0,30,0),0,0)
        if i==4: m.box((math.cos(a)*(q-1.55),h*.62,math.sin(a)*(q-1.55)),(.06,1.6,.8),GLOW,(0,-math.degrees(a),0),0,0,1)
    if i==0: [m.box((math.cos(a)*6,5.2,math.sin(a)*6),(.9,5.8,1.3),STONE,(0,-math.degrees(a),0),1,2.8,1) for a in np.arange(5)*1.257+.3]; m.box((0,.35,0),(2.6,.5,1.7),STONE,(0,18,0),1,2.4); m.box((0,1,0),(2.9,.2,2),STONE,(0,18,0),1,2.4)
    if i==1: m.box((0,9,0),(1.9,9.4,1.9),STONE,(0,20,0),1,3.,1); m.box((0,19.4,0),(1.2,1.4,1.2),STONE,(0,20,0),1,3.); [m.box((math.cos(a)*1.95,6+k*3,math.sin(a)*1.95),(.05,.7,.5),GLOW,(0,-math.degrees(a),0),0,0,1) for k,a in enumerate((-.35,1.22,2.79))]
    if i==2: [platform_ring(m,0,.5+k*.5,0,.05,8-k*2,12,(),STONE,0) for k in range(3)]; [m.log((0,-.2,0),(0,.42+k*.5,0),(8-k*2)*.96,STONE,12,0,3.,ends=0) for k in range(3)]; m.log((0,1.4,0),(0,3.2,0),.8,STONE,10); m.box((0,4,0),(.9,.8,.9),GLOW,(0,30,0),0,0); [m.box((math.cos(a)*11,.6,math.sin(a)*11),(.8,.5,2),STONE,(0,-math.degrees(a),0)) for a in np.arange(6)*1.047]      # each step is a drum of stone, not a sheet in the air
    if i==3: m.box((-1,1.6,1),(3.6,.5,2.4),STONE,(3,40,-4),1,2.8); [m.box((x,.6,z),(.7,.9,.7),STONE) for x,z in((-3,0),(1,-1),(0,3))]; m.torch(-1,2.1,1)
    if i==4:                                                     # a big stone head in the middle
        m.box((0,4.2,0),(2.6,4.6,2.8),STONE,(-5,25,2),1,3.,1); R_=euler(-5,25,2); g=lambda x,y,z:R_@A(x,y,z)+A(0,4.2,0); m.box(g(0,-.2,3),(.5,1.5,.6),STONE,(-5,25,2),1,2.4); m.box(g(0,2,2.9),(2.3,.4,.5),STONE,(-5,25,2),1,2.4); m.box(g(0,-2.6,2.8),(1.4,.3,.35),STONE,(-5,25,2),0,2.4); [m.box(g(a*1.25,1,2.84),(.6,.35,.05),GLOW,(-5,25,2),0,0) for a in(1,-1)]; [m.box(g(a*2.8,0,.4),(.35,1.6,.7),STONE,(-5,25,2),0,2.4) for a in(1,-1)]
    a=U(r,0,6); clutter(m,r,[(math.cos(a)*R*.62,math.sin(a)*R*.62)]); [m.torch(math.cos(a+k*2.1)*R*.72,0,math.sin(a+k*2.1)*R*.72) for k in range(3)]; b=a+1; return R+4,[(math.cos(b)*R*.55,.0 if i!=2 else 0,math.sin(b)*R*.68,45)],[(0,0,R+2)]

@kind(5)
def aqueduct(m,r,i):
    n=[5,3,7,4,2][i]; S=[12,17,9,11,20][i]; H=[19,24,13,16,28][i]; fall=[(4,),(),(2,3),(),()][i]; two=i==3; bend=[0,0,8,0,0][i]; P=[]; turn=0; p=A(-(n*S)/2,0,-bend*n/3)
    for k in range(n+1):
        P.append((p.copy(),turn)); turn=k*bend; p=p+euler(0,turn)@A(S,0,0)
    for k,(q,t) in enumerate(P):
        gone=k-1 in fall and k in fall; h=H*(.35 if gone else 1 if not(fall and k==n and n-1 in fall) else .58); m.box((q[0],h/2-.5,q[2]),(S*.155,h/2+.5,2.6),STONE,(0,t,0),1,3.,1); m.box((q[0],.3,q[2]),(S*.21,1.1,3.3),STONE,(0,t,0),1,3.,1)
        if not gone and not(fall and k==n and n-1 in fall): m.box((q[0],H+S*.2,q[2]),(S*.165,S*.2+.3,2.5),STONE,(0,t,0),1,3.,1)
        if k<n:
            t1=P[k+1][1]; c=(q+P[k+1][0])/2
            arch(m,c[0],H-.5,c[2],S*.41,S*.36,2.3,7,1.25,(3,4,5,6) if k in fall and k-1 not in fall else tuple(range(7)) if k in fall else (),t1)
            if two: arch(m,c[0],H*.42,c[2],S*.4,S*.25,2.2,7,1); m.box((c[0],H*.42+S*.3,c[2]),(S/2,.5,2.4),STONE,(0,t1,0),1,3.)
            if k not in fall:
                T=H+S*.42; R=euler(0,t1); m.box((c[0],T,c[2]),(S/2+.1,.6,2.6),STONE,(0,t1,0),1,3.)
                for a in(1,-1): o=R@A(0,0,a*2.35); m.box((c[0]+o[0],T+1.3,c[2]+o[2]),(S/2,.75,.3),STONE,(0,t1,0),1,3.,1)
                if (k+i)%2==0: o=R@A(0,0,2.64); m.banner(c[0]+o[0],T-.4,c[2]+o[2],t1,U(r,.8,1.2),U(r,4,6.5))
    T=H+S*.42+.6; c=(P[0][0]+P[1][0])/2; e=(P[1][0]+P[2][0])/2 if n>1 else c; rocks(m,r,10 if fall else 5,n*S*.3 if not fall else 4,n*S*.42,.6,1.7)
    if i==1: gable(m,-S*.5,S*.5,T+3,2.6,1.6,SHINGLE,.4); [m.log((x,T,z),(x,T+3.42,z),.15,LOG,7) for x in(-S*.45,S*.45) for z in(-1.9,1.9)]; m.table(0,0,1.3,.5,y=T); m.lantern(.5,T+1.02,0); ladder(m,P[1][0][0]+0,0,T+1.6,3.6,3) if 0 else None
    if i==4: m.log((e[0],T,0),(e[0],T+9,0),.2,LOG,8); m.banner(e[0]+1.6,T+8.6,0,0,1.5,4.4); [m.box((x,T+2.1,z),(.7,.7,.4),STONE,m=2.) for x in range(-18,19,5) for z in(2.35,-2.35)]
    m.crate(e[0]+1.4,T,e[2],.45,10); g=P[1][0]; return n*S/2+7,[(c[0],T,c[2]-1.2,0),(g[0]+S*.5,0,g[2]+(4 if bend==0 else 5),0)],[(q[0],q[2],4.6) for q,_ in P]
# ---- the house of the giant lumberjack. There is only one. Drawn as if a person lived there, then made 11 times as big ----
m=new('giant'); K=11.; m.den=K/2.6; gw,gd,gh=2.9,2.3,2.75
m.box((0,-.13,0),(gw+.12,.14,gd+.12),STONE,m=2.); m.box((0,.02,0),(gw,.03,gd),PLANK,m=2.2)
m.wall(-gw,gd,gw,gd,gh,((gw-.62,gw+.62,.03,2.2),(.6,1.5,1.05,1.8),(2*gw-1.5,2*gw-.6,1.05,1.8)),.15,y=.04); m.wall(-gw,-gd,gw,-gd,gh,((2.4,3.4,1.1,1.8),),.15,y=.04); m.wall(-gw,-gd,-gw,gd,gh,((1.7,2.7,1.1,1.8),),.15,y=.04); m.wall(gw,-gd,gw,gd,gh,((2.9,3.8,1.1,1.8),),.15,y=.04)
for a in(1,-1): m.slab((-gw-.4,gh-.15,a*(gd+.45)),(2*gw+.8,0,0),(0,1.9,-a*(gd+.45)),.13,SHINGLE,DARK,1.6)
for a in(1,-1): m.point(a*gw,gh,0,(gd+.45)*1.75/1.9,1.75,.06)
for x in(-1.9,0,1.9): m.log((x,gh-.05,-gd),(x,gh-.05,gd),.09,DARK,7); m.log((x,gh-.05,0),(x,gh+1.45,0),.07,DARK,6)
m.log((-gw-.5,gh+1.77,0),(gw+.5,gh+1.77,0),.09,DARK,7,0)
m.box((gw-.3,.95,-.8),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,.95,.5),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,1.45,-.15),(.3,.3,.8),STONE,m=1.4,up=1); m.box((gw-.2,3,-.15),(.22,1.8,.5),STONE,m=1.4,up=1); m.box((gw-.12,.55,-.15),(.02,.5,.48),GLOW,hit=0,m=0)      # the fireplace
for z in(-.35,0): m.log((gw-.55,.12,z),(gw-.2,.14,z+.15),.08,DARK,7)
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
LX,LZ=-29.,-1.; put('lodge',LX,1.27,LZ,0,[(9.3,0,-5.3,0)],[(0,0,21)])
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
print(len(trees),'trees',len(places),'buildings',len(refills),'refills',len(small),'small groves',len(circles),'circles',len(walk),'places where titans begin')
def pack(raw): c=zlib.compressobj(9,zlib.DEFLATED,-15); return c.compress(raw)+c.flush()
o=struct.pack('<4si',b'DGF3',len(M)); total=0; seen=set(); f=open(os.environ.get('ROOMS','/tmp/rooms.bin'),'wb')
def wire(m,a,b,q): m.log(tuple(a),tuple(b),q,METAL if q<.02 else DARK,4,0,ends=q>.02)
for m in M:
    m.lamps=[] if m.name=='giant' else m.lamps; bad=hang(m,wire)
    if bad: print('!',m.name,'lanterns in the air at',bad)
    print('%-10s %5d faces moved apart, %5d never seen'%(m.name,*settle(m,(-1.26,-1.18) if m.name=='lodge' else (.0,.095),4. if m.name=='giant' else 1.)))
for m in M:
    b=np.array(m.b,'<f4').reshape(-1,10); f.write(struct.pack('<12s2if',m.name.encode(),len(b),len(m.marks),-1.27 if m.name=='lodge' else 0.)+b.tobytes()+b''.join(struct.pack('<3fi20s',*q[:4],q[4].encode()) for q in m.marks))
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
