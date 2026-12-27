# The better Titan Forest: the houses, towers and camps, where they stand, and where every new tree stands. Writes forest.pak, read by both versions.
#   python3 forest.py <the game's own trees.pkl> <out file>
# Everything is drawn with one picture: the atlas of foresttex.py, 16 materials that repeat.
import numpy as np, math, pickle, struct, sys
LOG,PLANK,DARK,SHINGLE,STONE,CANVAS,METAL,ROPE,THATCH,PAPER,BOOKS,GLOW,DIRT,RINGS,WINDOW,FLAG=range(16)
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
class Model:
    def __init__(s,name): s.name=name; s.v=[]; s.n=[]; s.u=[]; s.t=[]; s.b=[]; s.o=A(0,0,0); s.r=np.eye(3); s.den=1.
    def at(s,x=0,y=0,z=0,turn=0): s.o=A(x,y,z); s.r=euler(0,turn); return s
    def face(s,P,uv,tile,n=None):
        P=[s.r@A(*p)+s.o for p in P]; g=np.cross(P[1]-P[0],P[2]-P[0]); l=np.linalg.norm(g)
        if l<1e-9 and len(P)>3: g=np.cross(P[2]-P[0],P[3]-P[0]); l=np.linalg.norm(g)
        if l<1e-9: return
        g/=l; first=len(s.v)
        for i,(p,(a,b)) in enumerate(zip(P,uv)):
            s.v.append(p); s.n.append(g if n is None else s.r@n[i]); s.u.append((((tile%4)*512+32+min(max(a,0),1)*448)/2048,1-((tile//4)*512+32+(1-min(max(b,0),1))*448)/2048))
        for i in range(1,len(P)-1): s.t+=[first,first+i,first+i+1]
    def sheet(s,p,e,f,tile,m=2.,out=None,mv=None):            # p + a*e + b*f; the picture runs along e and stands along f; it repeats every m metres
        p,e,f=A(*p),A(*e),A(*f); le,lf=np.linalg.norm(e),np.linalg.norm(f); mv=(mv or m)/s.den; m=m/s.den
        if le<1e-6 or lf<1e-6: return
        flip=out is not None and np.dot(np.cross(f,e),out)<0
        fit=m==0; ue=1. if fit else le/m; uf=1. if fit else lf/mv
        ce=[0]+[k/ue for k in range(1,math.ceil(ue-1e-6))]+[1]; cf=[0]+[k/uf for k in range(1,math.ceil(uf-1e-6))]+[1]
        for i in range(len(ce)-1):
            for j in range(len(cf)-1):
                a0,a1,b0,b1=ce[i],ce[i+1],cf[j],cf[j+1]; ua,ub=a0*ue-i,a1*ue-i; va,vb=b0*uf-j,b1*uf-j
                Q=[p+e*a0+f*b0,p+e*a0+f*b1,p+e*a1+f*b1,p+e*a1+f*b0]; U=[(ua,va),(ua,vb),(ub,vb),(ub,va)]
                if flip: Q.reverse(); U.reverse()
                s.face(Q,U,tile)
    def solid(s,c,h,rot=(0,0,0)): m=s.r@euler(*rot); s.b.append((*(s.r@A(*c)+s.o),*(max(x,.03) for x in h),*quat(m)))
    def box(s,c,h,tile,rot=(0,0,0),hit=1,m=2.,up=0,top=None,skip=''):
        R=euler(*rot); c=A(*c); ax=[R[:,0]*h[0],R[:,1]*h[1],R[:,2]*h[2]]
        for i in range(3):
            for sg in(1,-1):
                if 'xyz'[i]+('+' if sg>0 else '-') in skip: continue
                j,k=[q for q in range(3) if q!=i]
                if up and i!=1: j,k=(2 if i==0 else 0),1
                elif h[k]>h[j]: j,k=k,j
                n=ax[i]*sg; s.sheet(c+n-ax[j]-ax[k],ax[j]*2,ax[k]*2,top if top is not None and i==1 else tile,m,n)
        if hit: s.solid(c,h,rot)
    def log(s,a,b,r,tile=LOG,seg=7,hit=1,m=3.,r2=None,ends=1,around=1.):
        a,b=A(*a),A(*b); d=b-a; L=np.linalg.norm(d); d/=L; q=A(0,1,0) if abs(d[1])<.9 else A(1,0,0); x=np.cross(d,q); x/=np.linalg.norm(x); y=np.cross(d,x); r2=r if r2 is None else r2
        n=max(1,round(L*s.den/m)); D=[x*math.cos(2*math.pi*i/seg)+y*math.sin(2*math.pi*i/seg) for i in range(seg+1)]
        for k in range(n):
            t0,t1=k/n,(k+1)/n; p0,p1=a+d*L*t0,a+d*L*t1; q0,q1=r+(r2-r)*t0,r+(r2-r)*t1
            for i in range(seg):
                v0,v1=i/seg*around%1,((i+1)/seg*around-1e-6)%1; Q=[p0+D[i]*q0,p1+D[i]*q1,p1+D[i+1]*q1,p0+D[i+1]*q0]; U=[(0,v0),(1,v0),(1,v1),(0,v1)]; N=[D[i],D[i],D[i+1],D[i+1]]
                if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),D[i])<0: Q.reverse(); U.reverse(); N.reverse()
                s.face(Q,U,tile,N)
        if ends:
            for c,g,z in((a,r,-1),(b,r2,1)):
                P=[c+D[i]*g for i in range(seg)]; U=[(.5+.46*math.cos(2*math.pi*i/seg),.5+.46*math.sin(2*math.pi*i/seg)) for i in range(seg)]
                if np.dot(np.cross(P[1]-P[0],P[2]-P[0]),d*z)<0: P.reverse(); U.reverse()
                s.face(P,U,RINGS if tile in(LOG,DARK) else tile)
        if hit:
            yaw=math.degrees(math.atan2(d[0],d[2])); pit=-math.degrees(math.asin(max(-1,min(1,d[1])))); s.solid((a+b)/2,(max(r,r2)*.9,max(r,r2)*.9,L/2),(pit,yaw,0))
    def wall(s,x0,z0,x1,z1,h,holes=(),r=.2,y=0,logs=1):        # logs one on the other; holes: from, to, bottom, top along it
        a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); d=(b-a)/L; rows=round(h/(2*r*.94)); st=h/rows
        for k in range(rows):
            c=y+st*(k+.5); cut=sorted((q[0],q[1]) for q in holes if q[2]<c<q[3]); p=-.35 if k%2 else -.12; end=L-p
            for u,v in cut+[(end,end)]:
                if u-p>.05: s.log(a+d*p+A(0,c,0),a+d*u+A(0,c,0),r,LOG if k%3 else DARK,6,0)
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
        p,e,f=A(*p),A(*e),A(*f); n=np.cross(f,e); n/=np.linalg.norm(n); n=n if n[1]>0 else -n
        s.sheet(p+n*th/2,e,f if f[1]>0 else f,top,m,n); s.sheet(p-n*th/2,e,f,under,m,-n)
        for a,b in((p,e),(p+f,e),(p,f),(p+e,f)): s.sheet(a-n*th/2,b,n*th,DARK,m,None); s.sheet(a+n*th/2,b,-n*th,DARK,m,None)
        x=e/np.linalg.norm(e); z=np.cross(x,n); s.b.append((*(s.r@(p+e/2+f/2)+s.o),np.linalg.norm(e)/2,th/2,np.linalg.norm(f)/2,*quat(s.r@np.stack([x,n,z],1))))
    def rail(s,a,b,h=1.1,step=1.6,y=0,hit=1):
        a,b=A(*a),A(*b); L=np.linalg.norm(b-a); n=max(1,round(L/step))
        for i in range(n+1): p=a+(b-a)*i/n; s.log(p,p+A(0,h,0),.07,DARK,5,0,ends=0)
        for q in(h,h*.55): s.log(a+A(0,q,0),b+A(0,q,0),.055,LOG,5,0,ends=0)
        if hit: d=b-a; s.solid((a+b)/2+A(0,h/2,0),(.06,h/2,L/2),(-math.degrees(math.asin(d[1]/L)),math.degrees(math.atan2(d[0],d[2])),0))
    def lantern(s,x,y,z): s.box((x,y,z),(.1,.14,.1),GLOW,hit=0,m=0); s.box((x,y+.18,z),(.14,.03,.14),METAL,hit=0); s.box((x,y-.17,z),(.13,.03,.13),METAL,hit=0); s.log((x,y+.2,z),(x,y+.5,z),.012,METAL,4,0,ends=0)
    def crate(s,x,y,z,h=.5,turn=0):
        s.box((x,y+h,z),(h*.94,h*.94,h*.94),PLANK,(0,turn,0),1,h*2)
        R=euler(0,turn)
        for a in(1,-1):
            for b in(1,-1): s.box(A(x,y+h,z)+R@A(a*h*.92,0,b*h*.92),(h*.1,h,h*.1),DARK,(0,turn,0),0); s.box(A(x,y+h,z)+R@A(a*h*.92,b*h*.9,0),(h*.1,h*.1,h),DARK,(0,turn,0),0); s.box(A(x,y+h,z)+R@A(0,b*h*.9,a*h*.92),(h,h*.1,h*.1),DARK,(0,turn,0),0)
    def barrel(s,x,y,z,r=.38,h=1.):
        for a,b,p,q in((0,.5,.82,1),(.5,1,1,.82)): s.log((x,y+h*a,z),(x,y+h*b,z),r*p,PLANK,9,0,2,r*q,a==.5)
        for q,g in((.12,.88),(.38,.99),(.62,.99),(.88,.88)): s.log((x,y+h*q-.03,z),(x,y+h*q+.03,z),r*g+.02,METAL,9,0,ends=0)
        s.solid((x,y+h/2,z),(r*.85,h/2,r*.85))
    def torch(s,x,y,z): s.log((x,y,z),(x,y+1.5,z),.06,DARK,5,0); s.box((x,y+1.62,z),(.11,.16,.11),GLOW,hit=0,m=0)
    def table(s,x,z,hx,hz,h=.8,tile=PLANK,y=0):
        s.box((x,y+h,z),(hx,.05,hz),tile,m=2)
        for a in(1,-1):
            for b in(1,-1): s.box((x+a*(hx-.12),y+h/2,z+b*(hz-.12)),(.06,h/2,.06),DARK,hit=0)
    def bench(s,x,z,hx,hz,y=0): s.box((x,y+.45,z),(hx,.04,hz),PLANK); s.box((x-hx*.7,y+.21,z) if hx>hz else (x,y+.21,z-hz*.7),(.05,.21,hz*.8) if hx>hz else (hx*.8,.21,.05),DARK,hit=0); s.box((x+hx*.7,y+.21,z) if hx>hz else (x,y+.21,z+hz*.7),(.05,.21,hz*.8) if hx>hz else (hx*.8,.21,.05),DARK,hit=0)
    def bed(s,x,z,y=0,two=1):                                   # 2 m long along x
        for k in range(two+1):
            q=y+.35+k*1.25; s.box((x,q,z),(1.05,.07,.5),DARK); s.box((x,q+.14,z),(1,.09,.46),CANVAS,hit=0); s.box((x+.25,q+.17,z),(.74,.08,.49),FLAG,hit=0,m=1.2); s.box((x-.8,q+.27,z),(.17,.06,.32),CANVAS,hit=0)
        for a in(1,-1):
            for b in(1,-1): s.log((x+a*1.05,y,z+b*.5),(x+a*1.05,y+.7+two*1.35,z+b*.5),.055,LOG,5,0)
    def shelf(s,x,z,turn=0,w=1.2,h=2.1,y=0,books=1):
        R=euler(0,turn); P=lambda a,b,c:A(x,y,z)+R@A(a,b,c); s.box(P(0,h/2,-.14),(w,h/2,.03),DARK,(0,turn,0),0); s.solid(P(0,h/2,0),(w,h/2,.2),(0,turn,0))
        for a in(1,-1): s.box(P(a*w,h/2,0),(.04,h/2,.2),PLANK,(0,turn,0),0)
        for k in range(4):
            q=h*k/3; s.box(P(0,q,0),(w,.03,.2),PLANK,(0,turn,0),0)
            if books and k<3: s.sheet(P(-w+.05,q+.03,.1),R@A(2*w-.1,0,0),A(0,h/3*.86,0),BOOKS,1.1,R@A(0,0,1),.62)
    def blades(s,x,y,z,turn=0,n=5):                             # a rack with sword blades
        R=euler(0,turn); P=lambda a,b,c:A(x,y,z)+R@A(a,b,c)
        for q in(.35,1.35): s.box(P(0,q,0),(n*.13+.1,.05,.06),DARK,(0,turn,0),0)
        for i in range(n): u=(i-(n-1)/2)*.24; s.box(P(u,.95,.09),(.028,.62,.008),METAL,(0,turn,0),0); s.box(P(u,.26,.09),(.035,.13,.025),DARK,(0,turn,0),0)
    def banner(s,x,y,z,turn=0,w=.6,h=1.8):
        R=euler(0,turn); s.box((x,y,z),(w+.1,.04,.04),DARK,(0,turn,0),0); s.box(A(x,y-h/2,z),(w,h/2,.015),FLAG,(0,turn,0),0,1.4)
class Wide(Model):                                              # the same plan with more floor: walls and roofs grow, furniture keeps its size and only moves
    sc=1.
    def _do(s,f,*a,**k):
        c=s.sc; s.sc=1.
        try: return f(*a,**k)
        finally: s.sc=c
    def P(s,p): return (p[0]*s.sc,p[1],p[2]*s.sc)
    def box(s,c,h,*a,**k): return s._do(super().box,s.P(c),s.P(h),*a,**k)
    def solid(s,c,h,*a,**k): return s._do(super().solid,s.P(c),s.P(h),*a,**k)
    def sheet(s,p,e,f,*a,**k): return s._do(super().sheet,s.P(p),s.P(e),s.P(f),*a,**k)
    def log(s,a,b,*q,**k): return s._do(super().log,s.P(a),s.P(b),*q,**k)
    def slab(s,p,e,f,*a,**k): return s._do(super().slab,s.P(p),s.P(e),s.P(f),*a,**k)
    def rail(s,a,b,*q,**k): return s._do(super().rail,s.P(a),s.P(b),*q,**k)
    def wall(s,x0,z0,x1,z1,h,holes=(),**k): c=s.sc; return s._do(super().wall,x0*c,z0*c,x1*c,z1*c,h,tuple((q[0]*c,q[1]*c,q[2],q[3]) for q in holes),**k)
for _n in('lantern','crate','barrel','torch','blades','banner'):
    def _f(s,x,y,z,*a,_n=_n,**k): c=s.sc; return s._do(getattr(super(Wide,s),_n),x*c,y,z*c,*a,**k)
    setattr(Wide,_n,_f)
for _n in('table','bench','bed','shelf'):
    def _f(s,x,z,*a,_n=_n,**k): c=s.sc; return s._do(getattr(super(Wide,s),_n),x*c,z*c,*a,**k)
    setattr(Wide,_n,_f)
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
    m.slab((-12.8,RY,RZ),(25.6,0,0),(0,y1-RY,z1-RZ),.16,SHINGLE,DARK,2.4)
    for x in(-12,-8.5,-5,-1.7,1.7,5,8.5,12): m.log((x,y1+.02,z1+(.2 if sg<0 else -.2)),(x,RY-.12,RZ),.1,LOG,6,0)
m.log((-13,RY+.05,RZ),(13,RY+.05,RZ),.17,DARK,7,0)
m.slab((-12.8,H+.35,4.3),(25.6,0,0),(0,-.95,3.8),.14,SHINGLE,DARK,2.4)                                               # the porch
for x in(-11.6,-7,-2.9,2.9,7,11.6): m.log((x,0,7.2),(x,2.75,7.2),.15,LOG,8); m.log((x,2.05,7.2),(x+(.8 if x<0 else -.8),2.7,7.2),.07,DARK,5,0)
m.log((-12.4,2.72,7.2),(12.4,2.72,7.2),.13,DARK,7,0)
m.rail((-11.6,0,7.2),(-2.9,0,7.2)); m.rail((2.9,0,7.2),(11.6,0,7.2)); m.rail((-11.8,0,4.4),(-11.8,0,7.2)); m.rail((11.8,0,4.4),(11.8,0,7.2))
for k in range(6): m.box((0,-.1-(k+.5)*.21,7.7+k*.38),(2.5,.06,.26),PLANK,hit=0); 
m.slab((-2.5,-.02,7.5),(5,0,0),(0,-1.3,2.4),.1,DARK,DARK)
for a in(1,-1): m.log((a*2.6,-1.35,9.8),(a*2.6,-.1,9.8),.1,LOG,6,0); m.log((a*2.6,-.25,9.9),(a*2.6,1.05,7.3),.07,DARK,6,0)
# the pointed ends upstairs. Left: a door to the balcony
for sg in(1,-1):
    x=sg*12; n=11
    for k in range(n):
        y0=H+k*(RY-H)/n; y1=y0+(RY-H)/n; w=4.75*(1-(k+.5)/n); parts=((RZ-w,RZ+w),)
        if (sg<0 and y1<H+2.5) or (sg>0 and H+.9<y0 and y1<H+2.3): g=.95 if sg<0 else .7; parts=((RZ-w,RZ-g),(RZ+g,RZ+w))
        for a,b in parts:
            if b-a>.05: m.box((x,(y0+y1)/2,(a+b)/2),(.09,(y1-y0)/2,(b-a)/2),DARK,m=2)
    if sg>0: m.box((x,H+1.6,RZ),(.03,.7,.7),WINDOW,m=0,up=1)
m.box((-14.2,H+.08,-.5),(2.2,.08,2.6),PLANK,m=2.2)
for z in(-2.9,1.9): m.log((-16.1,-1.4,z),(-16.1,H+1.2,z),.14,LOG,7); m.log((-16.1,H-1.4,z),(-14.6,H-.05,z),.08,DARK,5,0); m.rail((-12.2,H+.16,z),(-16.1,H+.16,z))
m.box((-17.4,H+.08,-.5),(1.2,.07,.9),PLANK,m=2.2)                                                                  # a plank to jump off
# stairs up to the gallery along the left wall
for k in range(11): m.box((-4.2,(k+.5)*(H+.16)/11,3.1-(k+.5)*.445),(.62,.035,.25),PLANK,hit=0)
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
for x in(-2.2,2.2): m.log((x,4.7,1),(x,5.1,1.6),.02,ROPE,4,0)
m.shelf(-2.6,-4.6); m.shelf(2.9,-4.6); m.banner(-3,2.95,3.72); m.banner(3,2.95,3.72)
# left: the bunk room. Four bunk beds, lockers
for z in(-4.3,-2.2,.6,3.2): m.bed(-10.7,z)
for z in(-1,.2,1.4,2.6): m.box((-5.55,1,z),(.3,1,.5),DARK,m=1.6,up=1); m.box((-5.86,1.05,z+.3),(.02,.07,.03),METAL,hit=0)
m.box((-8.2,.012,-.4),(1.1,.012,2.6),FLAG,hit=0,m=1.6); m.table(-7.2,-4.4,.7,.35); m.lantern(-7.2,1.02,-4.4); m.lantern(-8,2.7,1); m.crate(-9,0,3.35,.35,12)
# right, back: the armoury with a second refill station; right, front: the kitchen
m.blades(8.5,.1,-4.72,0,8); m.blades(11.6,.1,-3,-90,7); m.blades(6.6,.1,-.82,180,6); m.table(8.6,-2.5,1.1,.5); m.box((8.6,.87,-2.5),(.7,.02,.04),METAL,(0,20,0),0); m.box((8.5,.87,-2.3),(.7,.02,.04),METAL,(0,-12,0),0)
m.crate(11.2,0,-1.3,.42,8); m.crate(11.2,.84,-1.25,.32,30); m.lantern(8.5,2.7,-2.6); m.barrel(5.75,0,-4.3)
m.box((11.35,.5,1.2),(.45,.5,.8),STONE,m=1.4,up=1); m.box((11.35,1.03,1.2),(.48,.03,.84),METAL,hit=0); m.box((10.88,.45,1.2),(.02,.25,.35),GLOW,hit=0,m=0); m.log((11.4,1,1.2),(11.4,3.2,1.2),.12,METAL,8,0)
m.table(8.3,1.9,.9,.6); m.bench(8.3,3.0,.85,.17); m.shelf(9.2,-.12,0,1.3,1.9,books=0); m.barrel(5.7,0,.2); m.barrel(6.5,0,.15,.32,.85); m.crate(11.3,0,3.3,.38,5); m.lantern(8.3,2.7,1.9)
for i in range(5): m.box((8.1+i*.5,.72+.63*(i%3==0),-.08),(.1,.09,.09),[METAL,ROPE,CANVAS][i%3],hit=0)
for i in range(4): m.log((6+i*.45,2.6,3.6),(6+i*.45,2.25,3.6),.02,ROPE,4,0); m.log((6+i*.45,2.25,3.6),(6+i*.45,2.08,3.6),.13,METAL,8,0)
# back: the map room
m.table(0,-7.4,1.8,.9); m.box((0,.86,-7.4),(1.6,.008,.75),PAPER,hit=0,m=0); m.lantern(1.35,1.02,-7); m.box((0,1.75,-9.25),(1.3,.75,.02),PAPER,hit=0,m=0,up=1); m.shelf(-4.55,-6.2,90,.8); m.shelf(4.55,-6.2,-90,.8); m.bench(0,-8.6,1.5,.17); m.lantern(0,2.6,-7.4); m.crate(4.3,0,-8.8,.4,14); m.barrel(-4.3,0,-8.9)
m.slab((-5.7,H+.3,-9.9),(11.4,0,0),(0,1.55,4.3),.15,SHINGLE,DARK,2.4)
for sg in(1,-1):
    for k in range(4): z0=-9.4+k*1.1; m.box((sg*5,H+.1+(k+.6)*.19,(z0-5.05)/2),(.08,.1+k*.0+.1,(-5.05-z0)/2),DARK,hit=0)
# upstairs: more beds, chests, a lookout
for x,z in((-10.3,-2.7),(-7.3,-2.7),(10.3,-2.7),(7.3,-2.7)): m.bed(x,z,H+.16,0)
m.crate(11,H+.16,1.5,.4,20); m.crate(9.9,H+.16,1.9,.35,-10); m.table(7.2,1.9,.8,.5,y=H+.16); m.box((7.2,H+1.02,1.9),(.6,.006,.4),PAPER,hit=0,m=0); m.lantern(7.8,H+1.2,1.9); m.shelf(6.2,.2,90,.9,1.1,H+.16); m.crate(-10.6,H+.16,1.7,.4,5); m.lantern(-8.5,H+2.6,-.5); m.lantern(8.5,H+2.6,-.5)
# outside: barrels, firewood, a bench, torches
m.barrel(-10.9,0,4.9); m.barrel(-10,0,4.85,.34,.9); m.bench(-6.5,4.6,1.3,.2); m.bench(6.2,4.6,1.3,.2); m.crate(10.8,0,5,.45,9); m.crate(10.7,.9,5,.32,33)
for r_ in range(4):
    for i in range(7-r_): m.log((12.35+.0,-1.2+r_*.24,-3.8+(i+r_*.5)*.28),(13.5,-1.2+r_*.24,-3.8+(i+r_*.5)*.28),.13,LOG,6,0)
m.solid((12.9,-.8,-3),(.6,.55,1)); m.torch(-3,-1.3,10.4); m.torch(3,-1.3,10.4); m.lantern(-1.9,2.35,4.45); m.lantern(1.9,2.35,4.45); m.banner(-5,2.5,7.35,0,.5,1.5); m.banner(5,2.5,7.35,0,.5,1.5)

# ---- the watchtower: a platform 26 m up, to hook on to and look around ----
m=new('tower'); P=26.
for a in(1,-1):
    for b in(1,-1): m.log((a*4.2,-.6,b*4.2),(a*2.9,P+4.2,b*2.9),.36,LOG,8,1,4.); m.box((a*4.2,.25,b*4.2),(.75,.45,.75),STONE,m=1.6,up=1)
def leg(y): return 4.2-1.3*(y+.6)/(P+4.8)
ys=[1.2,6.8,12.4,18,23.6]
for k in range(len(ys)):
    q=leg(ys[k])
    for s_,t_ in(((1,1),(-1,1)),((-1,1),(-1,-1)),((-1,-1),(1,-1)),((1,-1),(1,1))):
        m.log((s_[0]*q,ys[k],s_[1]*q),(t_[0]*q,ys[k],t_[1]*q),.17,DARK,6,0)
        if k<4: g=leg(ys[k+1]); m.log((s_[0]*q,ys[k],s_[1]*q),(t_[0]*g,ys[k+1],t_[1]*g),.12,LOG,5,0,4.); m.log((t_[0]*q,ys[k],t_[1]*q),(s_[0]*g,ys[k+1],s_[1]*g),.12,LOG,5,0,4.)
m.solid((0,12.4,0),(.5,11.6,.5)); m.log((0,0,0),(0,P,0),.3,DARK,7,0,4.)
m.box((0,P-.12,0),(5,.12,5),PLANK,m=2.2)
for i in range(5): m.log((-5,P-.35,(i-2)*2.2),(5,P-.35,(i-2)*2.2),.15,DARK,6,0)
for a,b in(((-5,-5),(5,-5)),((5,-5),(5,5)),((5,5),(1.2,5)),((-1.2,5),(-5,5)),((-5,5),(-5,-5))): m.rail((a[0],P,a[1]),(b[0],P,b[1]))
for a in(1,-1): m.slab((-5.8,P+4.1,a*5.8),(11.6,0,0),(0,3,-a*5.8),.14,SHINGLE,DARK,2.4); m.log((a*2.95,P+3.9,-3),(a*2.95,P+3.9,3),.15,DARK,6,0)
m.log((-6,P+7.15,0),(6,P+7.15,0),.16,DARK,6,0); m.box((0,P-.1,6.6),(.7,.07,1.7),PLANK,m=2.2)
for k in range(48): m.log((-.45,.5+k*.54,4.45-1.05*(.5+k*.54)/P),(.45,.5+k*.54,4.45-1.05*(.5+k*.54)/P),.035,ROPE,4,0,ends=0)
for a in(1,-1): m.log((a*.45,0,4.45),(a*.45,P,3.4),.06,DARK,5,0,4.,ends=0)
m.crate(3.9,P,3.9,.45,8); m.crate(3.9,P+.9,3.8,.32,35); m.barrel(-4.1,P,3.9); m.blades(-1.5,P,-4.75,0,5); m.lantern(0,P+3.6,0)
for t in range(4): R=euler(0,t*90); p=R@A(0,P-.2,5.06); m.banner(p[0]+(R@A(3,0,0))[0],p[1],p[2]+(R@A(3,0,0))[2],t*90,.8,3.4)
TOWER_REFILL=(-3.6,P,-3.6,45)

# ---- the village in the trees: three round platforms around the plainest trunks, rope bridges and a hut. Trees at VT ----
VT=[(0,0),(34,8),(12,37)]; VY=24.; TC=A(-3.4,0,-2.0)          # TC: where the trunk is at that height, seen from the tree's foot
m=new('village')
for i,(tx,tz) in enumerate(VT):
    n=12; R0,R1=3.6,8.2
    for k in range(n):
        a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2; c=A(tx,VY,tz); w=2*R1*math.tan(math.pi/n)/2
        p=[c+A(math.cos(q)*g,0,math.sin(q)*g) for q,g in((a0,R0),(a0,R1),(a1,R1),(a1,R0))]
        for up in(1,-1):
            Q=[v+A(0,0 if up>0 else -.18,0) for v in p]; U=[(.35,0),(0,1),(1,1),(.65,0)]
            if np.dot(np.cross(Q[1]-Q[0],Q[2]-Q[0]),A(0,up,0))<0: Q.reverse(); U.reverse()
            m.face(Q,U,PLANK)
        m.sheet(p[1]+A(0,-.18,0),p[2]-p[1],A(0,.18,0),DARK,2,A(math.cos(am),0,math.sin(am)))
        m.solid(c+A(math.cos(am)*5.9,-.09,math.sin(am)*5.9),(2.3,.09,w),(0,-math.degrees(am),0))
        m.log(c+A(math.cos(a0)*2.4,-4.2,math.sin(a0)*2.4),c+A(math.cos(a0)*7.4,-.25,math.sin(a0)*7.4),.15,LOG,6,0,4.)
        gap=any(abs((math.degrees(am)-g+180)%360-180)<17 for g in [math.degrees(math.atan2(VT[j][1]-tz,VT[j][0]-tx)) for j in range(3) if j!=i]+([200] if i==0 else []))
        if not gap: m.rail(p[1]*1+A(-math.cos(a0)*.15,0,-math.sin(a0)*.15),p[2]+A(-math.cos(a1)*.15,0,-math.sin(a1)*.15),1.1,2.2)
    for g in(2.6,3.4): 
        for k in range(10): a0,a1=2*math.pi*k/10,2*math.pi*(k+1)/10; m.log((tx+math.cos(a0)*3.7,VY+g*.1-.3,tz+math.sin(a0)*3.7),(tx+math.cos(a1)*3.7,VY+g*.1-.3,tz+math.sin(a1)*3.7),.12,ROPE,5,0)
for i,j in((0,1),(1,2),(2,0)):                                 # the bridges hang down a little in the middle
    a,b=A(VT[i][0],VY,VT[i][1]),A(VT[j][0],VY,VT[j][1]); d=(b-a)/np.linalg.norm(b-a); a=a+d*7.9; b=b-d*7.9; L=np.linalg.norm(b-a); sd=np.cross(A(0,1,0),d); n=round(L/.62); yaw=math.degrees(math.atan2(d[0],d[2])); sag=lambda t:-1.3*4*t*(1-t)
    for k in range(n): t=(k+.5)/n; m.box(a+(b-a)*t+A(0,sag(t)-.04,0),(.95,.035,.25),PLANK if k%4 else DARK,(math.degrees(math.atan(1.3*4*(1-2*t)/L)),yaw,(k*37%7-3)*.8),0,2.)
    q=8
    for k in range(q):
        t0,t1=k/q,(k+1)/q; p0,p1=a+(b-a)*t0+A(0,sag(t0),0),a+(b-a)*t1+A(0,sag(t1),0); e=p1-p0; l=np.linalg.norm(e); m.solid((p0+p1)/2-A(0,.05,0),(1,.05,l/2+.05),(-math.degrees(math.asin(e[1]/l)),yaw,0))
        for s_ in(1,-1):
            m.log(p0+sd*s_+A(0,1.1,0),p1+sd*s_+A(0,1.1,0),.05,ROPE,5,0,1.); m.log(p0+sd*s_,p0+sd*s_+A(0,1.1,0),.03,ROPE,4,0,1.); m.log(p0+sd*s_,p1+sd*s_,.045,ROPE,4,0,1.); m.solid((p0+p1)/2+sd*s_+A(0,.55,0),(.04,.55,l/2),(-math.degrees(math.asin(e[1]/l)),yaw,0))
def hut(m,x,y,z,turn):                                          # small, one room, on a platform
    m.at(x,y,z,turn); m.wall(-1.9,-1.5,1.9,-1.5,2.3,((1.3,2.5,.9,1.8),),.13); m.wall(-1.9,-1.5,-1.9,1.5,2.3,(),.13); m.wall(1.9,-1.5,1.9,1.5,2.3,(),.13); m.wall(-1.9,1.5,1.9,1.5,2.3,((1.15,2.65,0,2.0),),.13)
    for a in(1,-1): m.slab((-2.4,2.2,a*2.0),(4.8,0,0),(0,1.4,-a*2),.16,THATCH,DARK,1.8)
    for a in(1,-1):
        for k in range(4): w=1.5*(1-(k+.5)/4); m.box((a*1.9,2.3+(k+.5)*.3,0),(.06,.15,w),DARK,hit=0)
    m.bed(-.7,-.9,0,0); m.lantern(0,2,.4); m.at()
hut(m,0,VY,5.9,180) if 0 else None
def big_hut(m,x,y,z,turn):
    hut(m,x,y,z,turn)
# the hut stands on its own deck next to the first platform
m.box((-12.4,VY-.09,-4.6),(4.4,.09,3.6),PLANK,m=2.2); hut(m,-13.2,VY,-4.8,110)
for a,b in(((-16.8,-8.2),(-8,-8.2)),((-16.8,-1),(-16.8,-8.2)),((-16.8,-1),(-8.4,-1))): m.rail((a[0],VY,a[1]),(b[0],VY,b[1]))
for x in(-16,-9.5):
    for z in(-7.8,-1.4): m.log((x*.35-1.4,VY-9.5,z*.35-.6),(x,VY-.2,z),.2,LOG,7,1,4.)
for x,z,t in((5.6,-3.4,20),(38.5,12,50),(38,3,10)): m.crate(x,VY,z,.45,t)
m.barrel(-3.5,VY,5.4); m.barrel(17,VY,39.5); m.table(12,43.3,1,.5,y=VY); m.lantern(12,VY+1.02,43.3); m.blades(34.2,VY,14.6,180,5)
for x,z in((6.8,3),(27.4,6),(33,15.8),(16,30.6),(5,36)): m.torch(x,VY,z)
VILLAGE_REFILL=[(4.2,VY,-6,150),(39.8,VY,6,-70),(7,VY,42,140)]

# ---- the ruin: an old keep, half fallen down ----
m=new('ruin'); r_=np.random.default_rng(3)
def broken(x0,z0,x1,z1,h,low,th=.9):                           # a wall whose top is broken off
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); n=max(2,round(L/2.2)); yaw=math.degrees(math.atan2(x1-x0,z1-z0)); q=h
    for k in range(n): t=(k+.5)/n; g=h+(low-h)*t+r_.uniform(-1,1)*h*.12; m.box(a+(b-a)*t+A(0,g/2-.3,0),(th,g/2+.3,L/n/2),STONE,(0,yaw,0),1,2.6,1)
broken(-13,-12,-13,12,11,7); broken(13,-12,13,3,10,2.2); broken(-13,-12,13,-12,11.5,9.5); broken(-13,12,-4,12,7,8.5); broken(4,12,13,12,8.5,1.8)
m.box((0,8.6,12),(4.6,.9,1),STONE,m=2.6,up=1)
for k in range(5): a=math.pi*(k+.5)/5; m.box((math.cos(a)*3.5,5+math.sin(a)*2.9,12),(.7,1.15,.95),STONE,(0,0,math.degrees(a)),1,2.6)
for k in range(12):                                             # the round tower
    a=2*math.pi*k/12; h=21 if k not in(1,2,3) else [12,8.5,13][k-1]; h+=r_.uniform(-.8,.8); m.box((-13+math.cos(a)*5.4,h/2-.3,-12+math.sin(a)*5.4),(.75,h/2+.3,1.5),STONE,(0,-math.degrees(a),0),1,2.6,1)
    if h>18 and k%2==0: m.box((-13+math.cos(a)*5.5,h+.5,-12+math.sin(a)*5.5),(.8,.6,.8),STONE,(0,-math.degrees(a),0),1,2.6,1)
for y in(6.5,13.5): m.box((-13,y,-12),(4.4,.14,4.4),PLANK,(0,45 if y>10 else 0,0),1,2.2)
m.box((-9.4,9.6,-12),(1,.1,4.2),PLANK) if 0 else None
m.box((5,5.6,-9.4),(7,.14,1.8),PLANK,m=2.2); 
for x in(-1,4,9): m.log((x,5.4,-11.2),(x,5.4,-7.4),.18,DARK,6,0); m.log((x,-.3,-7.8),(x,5.4,-7.8),.2,LOG,7)
for i in range(26):
    x,z=r_.uniform(-16,18),r_.uniform(-9,17); s_=r_.uniform(.35,1.15)
    if abs(x)<3 and z>6: continue
    m.box((x,s_*.45,z),(s_,s_*.7,s_*.8),STONE,(r_.uniform(-25,25),r_.uniform(0,360),r_.uniform(-25,25)),s_>.6,2.6)
m.log((-6,-.2,3),(-6,4.5,3),.9,STONE,9,1,2.6); m.log((2,-.2,3),(2,7,3),.9,STONE,9,1,2.6); m.log((5,.6,-1),(11.5,.75,2.5),.85,STONE,9,1,2.6)
m.banner(-4.4,8.5,13.1,0,.9,4); m.banner(4.4,8,13.1,0,.9,4); m.torch(-3,0,14); m.torch(3,0,14); m.crate(9,0,-9,.6,20); m.crate(7.6,0,-10,.5,-12); m.barrel(10.6,0,-10)
RUIN_REFILL=[(4.5,5.74,-10.4,0),(-6,0,-10,30)]

# ---- the camp of the scouts: tents, a fire, a wagon ----
m=new('camp')
def tent(x,z,turn,L=2.6,w=2.1,h=2.5):
    m.at(x,0,z,turn)
    for a in(1,-1): m.slab((-L,0,a*w),(2*L,0,0),(0,h,-a*w),.05,CANVAS,CANVAS,2.); m.log((a*L,0,0),(a*L,h+.35,0),.07,LOG,6,0); m.log((a*L,h,0),(a*(L+1.6),0,0),.02,ROPE,4,0)
    m.face([(-L,0,-w),(-L,h,0),(-L,0,w)],[(0,0),(.5,1),(1,0)],CANVAS); m.face([(-L,0,w),(-L,h,0),(-L,0,-w)],[(0,0),(.5,1),(1,0)],CANVAS)
    m.log((-L,h,0),(L,h,0),.06,DARK,6,0); m.box((0,.1,-.8),(1,.1,.45),FLAG,hit=0,m=1.2); m.box((-.2,.1,.8),(1,.1,.45),CANVAS,hit=0); m.lantern(.6,h-.6,0); m.at()
tent(-7,2,20); tent(-4.5,-7,75); tent(5.5,-7.5,120); 
m.at(8,0,4,-30)                                                 # the wagon
m.box((0,1.05,0),(2.3,.08,1.05),PLANK,m=2); 
for a in(1,-1): m.box((0,1.4,a*1.05),(2.3,.3,.05),PLANK,hit=0)
for x in(-1.5,1.5):
    m.log((x,.62,-1.25),(x,.62,1.25),.06,DARK,5,0)
    for a in(1,-1):
        for k in range(10): p,q=2*math.pi*k/10,2*math.pi*(k+1)/10; m.log((x+math.cos(p)*.6,.62+math.sin(p)*.6,a*1.25),(x+math.cos(q)*.6,.62+math.sin(q)*.6,a*1.25),.06,DARK,4,0); 
        for k in range(5): p=math.pi*k/5; m.log((x-math.cos(p)*.58,.62-math.sin(p)*.58,a*1.25),(x+math.cos(p)*.58,.62+math.sin(p)*.58,a*1.25),.035,LOG,4,0)
for k in range(6):
    p,q=math.pi*k/6,math.pi*(k+1)/6; m.slab((-2.2,1.6+math.sin(p)*1.35,math.cos(p)*1.1),(4.4,0,0),(0,(math.sin(q)-math.sin(p))*1.35,(math.cos(q)-math.cos(p))*1.1),.04,CANVAS,CANVAS)
m.log((2.3,1,-.4),(4.6,.4,-.4),.06,LOG,5,0); m.log((2.3,1,.4),(4.6,.4,.4),.06,LOG,5,0); m.at()
for k in range(9): a=2*math.pi*k/9; m.box((math.cos(a)*1.05,.12,math.sin(a)*1.05),(.24,.2,.2),STONE,(k*20,k*70,0),0,1.2)
for k in range(5): a=k*1.26; m.log((math.cos(a)*.75,.08,math.sin(a)*.75),(-math.cos(a)*.1,.75,-math.sin(a)*.1),.09,DARK,6,0)
m.box((0,.42,0),(.26,.36,.26),GLOW,(0,45,0),0,0); m.box((0,.75,0),(.14,.3,.14),GLOW,(0,10,0),0,0); m.solid((0,.3,0),(.8,.3,.8))
for a in(1,-1): m.log((a*1.5,0,0),(a*1.5,1.9,0),.06,LOG,5,0)
m.log((-1.6,1.8,0),(1.6,1.8,0),.05,DARK,5,0); m.log((0,1.8,0),(0,1.45,0),.02,ROPE,4,0); m.log((0,1.45,0),(0,1.1,0),.24,METAL,9,0)
for t in(30,150,265): R=euler(0,t); p=R@A(0,.28,2.7); q=R@A(1.3,0,0); m.log(p-q,p+q,.28,LOG,8)
m.crate(2.8,0,7.2,.55,12); m.crate(4.1,0,7.6,.5,-20); m.crate(3.4,1.1,7.4,.42,40); m.barrel(1.4,0,7.7); m.barrel(.6,0,8.3); m.blades(-1.8,0,8.4,160,6); m.table(-1.5,-3.9,1.1,.55); m.box((-1.5,.86,-3.9),(.8,.008,.42),PAPER,hit=0,m=0); m.lantern(-.8,1.02,-3.9)
for t in range(-60,200,13):                                      # sharp stakes around half of it
    a=math.radians(t); x,z=math.cos(a)*13.5,math.sin(a)*13.5
    if 60<t<90: continue
    m.log((x*.97,-.3,z*.97),(x*1.09,2.6,z*1.09),.17,LOG,6,1,3.,.03)
for t in(66,86): a=math.radians(t); m.torch(math.cos(a)*13,0,math.sin(a)*13)
m.log((-10.5,0,-3),(-10.5,9,-3),.14,LOG,7); m.banner(-9.4,8.6,-3,0,1,4.6)
CAMP_REFILL=[(4.8,0,.2,-60)]

# ---- the old gate: an arch of stone 26 m high ----
m=new('gate')
for a in(1,-1):
    for k in range(6): m.box((a*(11-.25*k),1.9+k*3.6,0),(3-.12*k,1.85,3.2-.15*k),STONE,(0,(k*7%5-2)*1.2,0),1,3.,1)
    m.box((a*11,.1,0),(3.8,.8,4),STONE,m=3); m.box((a*11.2,-.2,5.5),(1.6,1.2,1.3),STONE,(12,30*a,8),1,3.)
for k in range(7): b=math.pi*(k+.5)/7; m.box((math.cos(b)*9.6,20.5+math.sin(b)*5.2,0),(1.5,2.5,2.4),STONE,(0,0,math.degrees(b)),1,3.)
m.box((0,28.1,0),(6,.6,2.8),STONE,(0,0,-2),1,3.); m.box((-4.6,29.3,0),(.9,.8,2.4),STONE,(0,4,-3),1,3.); m.box((3.4,29.1,0),(1.1,.8,2.4),STONE,(0,-3,0),1,3.)
for a in(1,-1): m.banner(a*8.2,17.5,2.9,0,1.3,8); m.log((a*7,0,4),(a*7,2.6,4),.12,DARK,6,0); m.box((a*7,2.9,4),(.22,.35,.22),GLOW,hit=0,m=0)
for i in range(9): x,z=r_.uniform(-16,16),r_.uniform(5,12)*(1 if i%2 else -1); s_=r_.uniform(.5,1.4); m.box((x,s_*.4,z),(s_,s_*.6,s_*.8),STONE,(r_.uniform(-20,20),r_.uniform(0,360),0),1,3.)

# ---- a fallen giant: a hollow trunk you can walk and fly through ----
m=new('hollow'); n=14; L=46.; seg=9
for k in range(n):
    a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2
    if 4<k<6 : pass
    for q in range(seg):
        z0,z1=-L/2+L*q/seg,-L/2+L*(q+1)/seg; g=lambda z,R:R*(1+.13*math.sin(z*.13+1))*(1-.12*(z+L/2)/L)
        if k in(2,3) and 3<=q<=4: continue                         # a hole in its roof
        for R,sg,t in((6.4,1,LOG),(5.3,-1,DARK)):
            Q=[(math.cos(b)*g(z,R),4.9+math.sin(b)*g(z,R),z) for b,z in((a0,z0),(a0,z1),(a1,z1),(a1,z0))]; U=[(0,(k%3)/3),(1,(k%3)/3),(1,(k%3+1)/3),(0,(k%3+1)/3)]; N=[A(math.cos(b)*sg,math.sin(b)*sg,0) for b in(a0,a0,a1,a1)]
            if np.dot(np.cross(A(*Q[1])-A(*Q[0]),A(*Q[2])-A(*Q[0])),A(math.cos(am),math.sin(am),0)*sg)<0: Q.reverse(); U.reverse(); N.reverse()
            m.face(Q,U,t,N)
        zc=(z0+z1)/2; Rm=(g(zc,6.4)+g(zc,5.3))/2; m.solid((math.cos(am)*Rm,4.9+math.sin(am)*Rm,zc),(.55,Rm*math.tan(math.pi/n)+.05,L/seg/2),(0,0,math.degrees(am)))
    for z,sg in((-L/2,-1),(L/2,1)):
        Q=[(math.cos(b)*g(z,R),4.9+math.sin(b)*g(z,R),z) for b,R in((a0,5.3),(a0,6.4),(a1,6.4),(a1,5.3))]; U=[(.2,.2),(.2,.8),(.8,.8),(.8,.2)]
        if np.dot(np.cross(A(*Q[1])-A(*Q[0]),A(*Q[2])-A(*Q[0])),A(0,0,sg))<0: Q.reverse(); U.reverse()
        m.face(Q,U,DARK)
m.box((0,-.1,0),(3.2,.25,L/2-.5),DIRT,m=3.); m.log((5,8.5,-6),(13,14,-9),1.1,DARK,8,1,4.,.4); m.log((-5,7,10),(-12,11,14),.9,DARK,8,1,4.,.3); m.torch(-2.6,.1,-14); m.torch(2.6,.1,0); m.torch(-2.6,.1,14); m.crate(2.6,.1,7,.5,15)
HOLLOW_REFILL=[(-3,.1,2,90)]

# ---- a small roof over a refill station ----
m=new('post')
for a in(1,-1):
    for b in(1,-1): m.log((a*1.5,-.3,b*1.2),(a*1.5,2.5+(b<0)*.5,b*1.2),.1,LOG,6)
m.slab((-2,2.4,1.8),(4,0,0),(0,.75,-3.4),.12,SHINGLE,DARK,2.); m.box((0,-.05,0),(1.9,.12,1.6),PLANK,m=2.); m.box((0,1.2,-1.2),(1.5,1,.05),DARK,m=2.); m.lantern(0,2.1,.4); m.crate(1.1,.07,-.7,.32,10); m.box((-1.05,.3,-.6),(.3,.25,.4),CANVAS,(0,20,8),0)
POST_REFILL=[(0,.07,-.3,0)]

# ---- a small village: three houses, a well, a cart ----
m=new('hamlet')
def cottage(x,z,turn,w=3.6,d=2.8,h=2.7):
    m.at(x,.15,z,turn); m.box((0,-.2,0),(w+.25,.3,d+.25),STONE,m=2.); m.box((0,.05,0),(w,.06,d),PLANK,hit=1)
    m.wall(-w,d,w,d,h,((w-.75,w+.75,.1,2.2),(1,2.1,1,1.9)),.15,y=.1); m.wall(-w,-d,w,-d,h,((1.3,2.4,1,1.9),(2*w-2.4,2*w-1.3,1,1.9)),.15,y=.1); m.wall(-w,-d,-w,d,h,((d-.6,d+.6,1,1.9),),.15,y=.1); m.wall(w,-d,w,d,h,(),.15,y=.1)
    for a in(1,-1): m.slab((-w-.6,h-.25,a*(d+.6)),(2*w+1.2,0,0),(0,2.6,-a*(d+.6)),.2,THATCH,DARK,1.8)
    for a in(1,-1):
        for k in range(6): q=(d+.1)*(1-(k+.5)/6); m.box((a*w,h+.1+(k+.5)*.38,0),(.07,.19,q),DARK,hit=0)
    m.box((w-.5,h+1.4,-.6),(.4,2.1,.4),STONE,m=1.5,up=1); m.box((w-.35,.8,-.6),(.3,.75,.7),STONE,m=1.5,up=1); m.box((w-.68,.55,-.6),(.02,.35,.45),GLOW,hit=0,m=0)
    m.bed(-w+1.3,-d+.8,.1,0); m.table(.2,-.3,.9,.55,y=.1); m.bench(.2,.7,.8,.16,.1); m.lantern(.5,1.12,-.3); m.barrel(w-.6,.1,d-.7); m.lantern(-.95,2.1,d+.25); m.at()
cottage(-8,-3,35); cottage(8,-4,-40); cottage(0,10,180)
for k in range(10): a=2*math.pi*k/10; m.box((math.cos(a)*1.25,.45,math.sin(a)*1.25),(.2,.5,.42),STONE,(0,-math.degrees(a),0),1,1.4,1)
m.box((0,.35,0),(1.1,.03,1.1),WINDOW,hit=0,m=0)
for a in(1,-1): m.log((a*1.3,0,0),(a*1.3,2.6,0),.1,LOG,6); m.slab((-1.8,2.35,a*1.2),(3.6,0,0),(0,.85,-a*1.2),.1,SHINGLE,DARK,1.8)
m.log((-1.4,2.2,0),(1.4,2.2,0),.1,DARK,6,0); m.log((0,2.2,0),(0,1.1,0),.025,ROPE,4,0); m.log((0,1.1,0),(0,.8,0),.17,PLANK,8,0)
for x,z,t in((4,3,10),(4.9,3.6,40),(-5,5,20)): m.crate(x,0,z,.45,t)
m.barrel(-4,0,5.7); m.barrel(3.4,0,-7); m.torch(-2.5,0,3.5); m.torch(2.8,0,4.2); m.banner(-3,3.4,0,90,.5,1.6); m.log((-3,0,0),(-3,3.6,0),.07,LOG,6)
for t in range(-50,230,14):
    a,b=math.radians(t),math.radians(t+14); m.rail((math.cos(a)*16.5,0,math.sin(a)*16.5),(math.cos(b)*16.5,0,math.sin(b)*16.5),1.1,2.2)
HAMLET_REFILL=[(-3.6,0,-8,15)]

# ---- the windmill: 22 m high, with four sails you can hook on to ----
m=new('mill'); n=12
for k in range(n):
    a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; am=(a0+a1)/2
    for y0,y1,q0,q1,t in((-.4,5,5.6,5,STONE),(5,10,5,4.35,PLANK),(10,15,4.35,3.7,PLANK),(15,17,3.7,3.5,PLANK)):
        if y0<0 and k in(3,): continue                            # the door
        for j in range(2):
            u0,u1=j/2,(j+1)/2; p=[A(math.cos(a)*q,y,math.sin(a)*q) for a,q,y in((a0,q0+(q1-q0)*u0,y0+(y1-y0)*u0),(a0,q0+(q1-q0)*u1,y0+(y1-y0)*u1),(a1,q0+(q1-q0)*u1,y0+(y1-y0)*u1),(a1,q0+(q1-q0)*u0,y0+(y1-y0)*u0))]
            for sg in(1,-1): Q=p if sg>0 else p[::-1]; U=[(0,0),(0,1),(1,1),(1,0)]; U=U if sg>0 else U[::-1]; m.face(Q,U,t)
        q=(q0+q1)/2; m.solid((math.cos(am)*q,(y0+y1)/2,math.sin(am)*q),(.15,(y1-y0)/2,q*math.tan(math.pi/n)+.05),(0,-math.degrees(am),0))
for y,q in((5,5.4),(10.05,4.4)): m.box((0,y,0),(q*.72,.1,q*.72),PLANK,m=2.); m.box((0,y,0),(q*.72,.1,q*.72),PLANK,(0,45,0),1,2.)
m.box((0,.02,0),(3.7,.1,3.7),PLANK,m=2.2); m.box((0,.01,0),(3.7,.1,3.7),PLANK,(0,45,0),1,2.2)
for k in range(n):                                              # a walk around it
    a=2*math.pi*(k+.5)/n; m.box((math.cos(a)*6.1,5,math.sin(a)*6.1),(1.15,.08,1.75),PLANK,(0,-math.degrees(a),0),1,2.); b0,b1=2*math.pi*k/n,2*math.pi*(k+1)/n; m.rail((math.cos(b0)*7.1,5.08,math.sin(b0)*7.1),(math.cos(b1)*7.1,5.08,math.sin(b1)*7.1),1.1,2.); m.log((math.cos(b0)*5.2,2.6,math.sin(b0)*5.2),(math.cos(b0)*7,4.9,math.sin(b0)*7),.1,DARK,5,0)
for k in range(n):
    a0,a1=2*math.pi*k/n,2*math.pi*(k+1)/n; b=A(0,21.4,0); p,q=A(math.cos(a0)*4.2,16.7,math.sin(a0)*4.2),A(math.cos(a1)*4.2,16.7,math.sin(a1)*4.2); m.face([p,b,q],[(0,0),(.5,1),(1,0)],SHINGLE); m.face([q,b,p],[(0,0),(.5,1),(1,0)],DARK)
m.solid((0,18.3,0),(2.4,1.6,2.4)); m.log((0,15.6,2),(0,15.6,5.8),.34,DARK,8)
for t in(12,102,192,282):
    R=euler(0,0,t); f=lambda x,y,z=5.4:R@A(x,y,0)+A(0,15.6,z)
    m.log(f(0,-.3),f(0,12.5),.17,LOG,6,1,4.,.1)
    for x in(-.25,.9,2.1): m.log(f(x,2),f(x,12),.05,DARK,4,0)
    for y in range(2,13,2): m.log(f(-.25,y),f(2.1,y),.05,DARK,4,0)
    for z,sg in((5.44,1),(5.36,-1)): m.sheet(f(0,2.2,z),f(2.1,2.2,z)-f(0,2.2,z),f(0,11.8,z)-f(0,2.2,z),CANVAS,2.4,A(0,0,sg))
    m.solid(f(1,7),(1.1,5,.06),(0,0,t))
m.box((-2,.75,-1.5),(1.1,.6,1.1),STONE,(0,20,0),1,1.4); m.log((-2,1.35,-1.5),(-2,1.75,-1.5),.95,STONE,12); m.log((-2,1.7,-1.5),(-2,5,-1.5),.12,DARK,6,0)
for x,z,t in((2,-2,10),(2.8,-1,30)): m.box((x,.42,z),(.3,.32,.45),CANVAS,(0,t,6),0)
m.log((2.6,0,1.2),(1.6,5.3,.2),.05,LOG,5,0); m.log((2.6,0,1.8),(1.6,5.3,.8),.05,LOG,5,0)
for k in range(12): t=k/12; m.log((2.6-t,.3+5*t,1.2-t),(2.6-t,.3+5*t,1.8-t),.03,DARK,4,0)
m.barrel(-6.8,0,3); m.crate(6.6,0,2.5,.5,15); m.lantern(0,4.2,0); m.torch(-1.7,0,6.8); m.torch(1.7,0,6.8)
MILL_REFILL=[(3,5.1,5.4,30)]

# ---- the sawmill ----
m=new('sawmill')
for x in(-9,-3,3,9):
    for z,h in((-4.5,4.6),(4.5,4.6)): m.log((x,-.4,z),(x,h,z),.24,LOG,8)
    m.log((x,4.5,-5),(x,4.5,5),.17,DARK,6,0); m.log((x,4.5,0),(x,7.1,0),.15,DARK,6,0)
for a in(1,-1): m.slab((-10.2,4.2,a*5.8),(20.4,0,0),(0,3.1,-a*5.8),.16,SHINGLE,DARK,2.4); m.log((-9.6,4.6,a*4.5),(9.6,4.6,a*4.5),.18,DARK,6,0)
m.box((0,.05,0),(9.5,.15,5),PLANK,m=2.2); m.wall(-9,-4.5,9,-4.5,2.6,((4,6,1,2.1),(12,14,1,2.1)),.18,y=.2)
for z in(-.5,.5): m.box((0,1,z),(6,.09,.1),DARK)                 # the saw table with a log on it
for x in(-5,-2,2,5): m.box((x,.55,0),(.12,.4,.6),DARK,hit=0)
m.log((-5.2,1.5,0),(.6,1.5,0),.44,LOG,9)
for a in range(20): p,q=2*math.pi*a/20,2*math.pi*(a+1)/20; m.face([(1.2+0,1.25,.03),(1.2+math.cos(q)*1.3,1.25+math.sin(q)*1.3,.03),(1.2+math.cos((p+q)/2)*1.12,1.25+math.sin((p+q)/2)*1.12,.03)],[(.5,.5),(.9,.5),(.5,.9)],METAL); m.face([(1.2+math.cos((p+q)/2)*1.12,1.25+math.sin((p+q)/2)*1.12,-.03),(1.2+math.cos(q)*1.3,1.25+math.sin(q)*1.3,-.03),(1.2,1.25,-.03)],[(.5,.9),(.9,.5),(.5,.5)],METAL)
for a in range(20): p,q=2*math.pi*a/20,2*math.pi*(a+1)/20; g=(p+q)/2; m.face([(1.2,1.25,.03),(1.2+math.cos(g)*1.12,1.25+math.sin(g)*1.12,.03),(1.2+math.cos(p)*1.3,1.25+math.sin(p)*1.3,.03)],[(.5,.5),(.9,.5),(.5,.9)],METAL); m.face([(1.2+math.cos(p)*1.3,1.25+math.sin(p)*1.3,-.03),(1.2+math.cos(g)*1.12,1.25+math.sin(g)*1.12,-.03),(1.2,1.25,-.03)],[(.5,.9),(.9,.5),(.5,.5)],METAL)
for r0 in range(4):
    for i in range(6-r0): m.log((13,.45+r0*.78,-4+(i+r0*.5)*.9),(21,.45+r0*.78,-4+(i+r0*.5)*.9),.45,LOG,8,0)
m.solid((17,1.4,-1.8),(4,1.5,2.4))
for r0 in range(6):
    for i in range(3): m.box((-13.5+i*.05,.3+r0*.34,-3+i*1.5),(2.6,.07,.62),PLANK,hit=0)
m.solid((-13.5,1.1,-1.5),(2.6,1.1,2.2))
m.log((13,-.3,6),(13,11,6),.38,LOG,8); m.log((13,10.4,6),(5,12.6,10),.22,DARK,7,1,4.); m.log((13,6,6),(9,11.4,8),.14,DARK,6,0); m.log((5.3,12.5,9.8),(5.3,5.6,9.8),.05,ROPE,5,0); m.log((3,5.2,9),(7.6,5.4,10.6),.4,LOG,8)      # the crane
for x,z,q in((-8,9,.9),(-2,11,1.1),(-12,6,.8),(1,-9,1),(9,-10,.85)): m.log((x,-.2,z),(x,.8,z),q,LOG,9,1,2.)
m.crate(-7.5,.2,2.8,.5,8); m.barrel(7.8,.2,3); m.lantern(0,4,2); m.lantern(-6,4,2); m.torch(-9.8,0,5.4); m.torch(9.8,0,5.4); m.blades(5,.2,-4.1,0,5)
SAWMILL_REFILL=[(7.5,.2,-2.6,-20)]

# ---- the beacon: a round tower of stone with stairs around it and a fire on top ----
m=new('beacon'); BH=24.; n=12
for k in range(n):
    a=2*math.pi*(k+.5)/n
    for j in range(6): q=4.4-.22*j; m.box((math.cos(a)*q,2+j*4,math.sin(a)*q),(.5,2.02,q*math.tan(math.pi/n)+.16),STONE,(0,-math.degrees(a),0),1,2.6,1)
m.box((0,BH-.15,0),(4.6,.25,4.6),STONE,m=2.6); m.box((0,BH-.17,0),(4.6,.25,4.6),STONE,(0,45,0),1,2.6)
for k in range(16):
    a=2*math.pi*k/16
    if k%2: m.box((math.cos(a)*5.3,BH+.65,math.sin(a)*5.3),(.35,.7,.75),STONE,(0,-math.degrees(a),0),1,2.6,1)
    m.box((math.cos(a)*5.2,BH-.4,math.sin(a)*5.2),(.45,.35,1.1),STONE,(0,-math.degrees(a),0),0,2.6)
steps=92; turns=2.05
for k in range(steps):
    a=2*math.pi*turns*k/steps; y=(k+1)*BH/steps; q=6.; m.box((math.cos(a)*(q-.2),y-.12,math.sin(a)*(q-.2)),(1.15,.13,.36),PLANK if k%3 else DARK,(0,-math.degrees(a),0),1,2.)
    if k%6==0: m.log((math.cos(a)*4.3,y-1.6,math.sin(a)*4.3),(math.cos(a)*6.8,y-.2,math.sin(a)*6.8),.1,LOG,5,0)
    if k%3==0:
        b=2*math.pi*turns*min(k+3,steps-1)/steps; y2=(min(k+3,steps-1)+1)*BH/steps; m.log((math.cos(a)*6.9,y,math.sin(a)*6.9),(math.cos(a)*6.9,y+1.1,math.sin(a)*6.9),.06,DARK,5,0); m.log((math.cos(a)*6.9,y+1.05,math.sin(a)*6.9),(math.cos(b)*6.9,y2+1.05,math.sin(b)*6.9),.05,ROPE,5,0)
for k in range(8): a=k*math.pi/4; m.log((math.cos(a)*1.4,BH+.1,math.sin(a)*1.4),(math.cos(a)*.3,BH+2.6,math.sin(a)*.3),.13,DARK,6,0)
for t,q,h in((0,.8,1.3),(45,.6,2.1),(20,.35,2.9)): m.box((0,BH+.3+h/2,0),(q,h/2,q),GLOW,(0,t,0),0,0)
m.solid((0,BH+1,0),(1,1,1)); m.banner(0,BH-1,5.7,0,1.2,6); m.banner(0,BH-1,-5.7,0,1.2,6); m.torch(7.4,0,-1.6); m.torch(7.4,0,1.6); m.crate(-3.4,BH+.1,1.2,.42,10); m.barrel(-3.2,BH+.1,-.6)
BEACON_REFILL=[(2.4,BH+.1,-2.9,40)]

# ---- the bones of a giant that fell here long ago ----
m=new('bones')
def bone(pts,rs,seg=8):
    for (a,b),(q,w) in zip(zip(pts,pts[1:]),zip(rs,rs[1:])): m.log(a,b,q,CANVAS,seg,1,5.,w,0)
spine=[A(0,1.2+3.4*math.sin(math.pi*min(1,k/13)),-15+k*2.35) for k in range(14)]
for k,p in enumerate(spine): m.box(p,(.95,.7,.8),CANVAS,(0,0,0),1,3.); m.box(p+A(0,1.1,-.2),(.16,.75,.4),CANVAS,(-18,0,0),0,3.)
for k in range(9):
    z=-7+k*1.9; w=6.6-abs(k-4)*.45; y=spine[min(12,max(1,int((z+15)/2.35)))][1]
    for a in(1,-1): bone([A(a*.7,y,z),A(a*w*.62,y+3.6,z+.2),A(a*w,y+2.2,z+.5),A(a*w*1.02,1.8,z+.9),A(a*w*.75,-.6,z+1.2)],[.42,.42,.4,.34,.2],7)
bone([A(-6,6.4,11.5),A(6,6.4,11.5)],[.5,.5])                      # the shoulders, one arm stretched out
bone([A(6,6.4,11.5),A(12.5,2.2,14)],[.75,.55]); bone([A(12.5,2,14),A(18,.6,20)],[.5,.4]); bone([A(12.9,2.4,14.2),A(18.6,.9,19.6)],[.42,.32])
for k in range(4): bone([A(18.2+k*.5,.7,20-k*.4),A(19.4+k*.9,1.4,22.2-k*.7),A(20.2+k*1.1,.2,24-k*1.1)],[.24,.2,.12],6)
bone([A(-6,6.4,11.5),A(-9.5,1,8.5)],[.75,.55]); bone([A(-9.5,1,8.5),A(-10.5,.5,1)],[.5,.4])
m.box((0,2.6,-16),(3.6,1.5,1.3),CANVAS,(20,0,0),1,3.)
for a in(1,-1): bone([A(a*2.8,2,-16.5),A(a*6,3.2,-26)],[.95,.7]); bone([A(a*6,3,-26),A(a*5,.6,-35)],[.65,.45])
S=A(0,4.6,20.5)                                                  # the skull, on its side of the forest floor
for (x,y,z),(hx,hy,hz),t in(((0,1.4,-.3),(3.2,2.3,3),(0,0,0)),((0,3.3,-.6),(2.5,.9,2.4),(0,0,0)),((0,-.9,2.5),(2.1,1.,1.2),(0,0,0)),((-2.9,.8,1.6),(.5,1.2,1),(0,20,0)),((2.9,.8,1.6),(.5,1.2,1),(0,-20,0))): m.box(S+A(x,y,z),(hx,hy,hz),CANVAS,t,1,4.)
for a in(1,-1): m.box(S+A(a*1.35,1.5,2.72),(.85,.75,.06),DARK,(0,0,a*8),0,3.); m.box(S+A(a*1.35,1.5,2.75),(.28,.28,.05),DIRT,hit=0)
m.box(S+A(0,.25,2.75),(.4,.6,.05),DARK,hit=0); m.box(S+A(0,-3.1,1.6),(2.2,.5,1.9),CANVAS,(12,0,0),1,3.)
for k in range(9): x=(k-4)*.45; m.box(S+A(x,-2,3.6),(.18,.42,.14),PAPER,hit=0); m.box(S+A(x,-2.5,3.35),(.17,.32,.14),PAPER,hit=0)
m.torch(-4,0,24.5); m.torch(4,0,24.5); m.crate(-3,0,0,.55,20); m.crate(2.6,0,3,.45,-10); m.blades(3.4,0,-3,-80,6)
BONES_REFILL=[(-3,0,4,70)]

# ---- a balloon of the scouts that hangs in ropes, half down ----
m=new('balloon'); C=A(0,17,0); n=14; lat=9; BR=7.5
def bp(i,j): t=math.pi*j/lat; a=2*math.pi*i/n; q=BR*math.sin(t)*(1 if j<6 else 1-.05*(j-5)); return C+euler(12,0,8)@A(math.cos(a)*q,BR*1.12*math.cos(t),math.sin(a)*q)
for i in range(n):
    for j in range(lat):
        if i==4 and 2<j<6: continue                                # the tear
        q=[bp(i,j+1),bp(i,j),bp(i+1,j),bp(i+1,j+1)]; U=[(0,0),(0,1),(1,1),(1,0)]; t=FLAG if i%4==0 else CANVAS
        if j==0: q=[q[0],q[1],q[3]]; U=[U[0],(.5,1),U[3]]
        if j==lat-1: q=[q[0],q[1],q[2]]; U=[(.5,0),U[1],U[2]]
        m.face(q,U,t); m.face(q[::-1],U[::-1],t)
for i in range(0,n,2):
    for j in range(1,lat-1): a,b=bp(i,j),bp(i,j+1); m.log(a*1.004,b*1.004,.05,ROPE,4,0)
for t in(0,45): m.solid(C,(5.6,5.6,5.6),(0,t,0))
B=A(2.6,5.8,-1.5)
for i in range(6): a=math.pi*i/3; m.log(bp(i*2+1,lat-1),B+A(math.cos(a)*1.4,1.2,math.sin(a)*1.4),.04,ROPE,4,0)
m.box(B+A(0,-.1,0),(1.6,.1,1.6),PLANK,(4,0,7))
for x,z,hx,hz in((1.6,0,.08,1.6),(-1.6,0,.08,1.6),(0,1.6,1.6,.08),(0,-1.6,1.6,.08)): m.box(B+A(x,.55,z),(hx,.6,hz),THATCH,(4,0,7),1,1.4)
m.crate(B[0]-.7,B[1],B[2]+.6,.3,10); m.box(B+A(.2,2.2,0),(.3,.35,.3),METAL,hit=0); m.box(B+A(.2,2.75,0),(.2,.25,.2),GLOW,hit=0,m=0)
for x,z,h in((-9,-5,15),(9.5,-6,16),(1,11,14)): m.log((x,-.4,z),(x*.93,h,z*.93),.4,LOG,8,1,4.); d=A(x*.93,h,z*.93); m.log(d,C+(d-C)*.52,.07,ROPE,5,0); m.log(d,(x*1.5,0,z*1.5),.05,ROPE,5,0)
m.log((2.6,5.6,-1.5),(3.2,0,-1),.05,ROPE,5,0)
for k in range(12): m.log((2.75+k*.03,.4+k*.44,-1.2),(3.25+k*.03,.4+k*.44,-1.2),.03,DARK,4,0)
m.crate(5,0,3,.6,14); m.crate(6.2,0,2.4,.5,-9); m.barrel(4,0,3.9); m.torch(-3,0,5); m.box((-4,.25,-3),(1.6,.12,1.1),FLAG,(0,30,4),0,1.6)
BALLOON_REFILL=[(-2.5,0,2,-30)]

# ---- the ring of old stones ----
m=new('circle')
for k in range(14):
    a=2*math.pi*k/14; h=[8,8.6,7.4,8,3.2,8.2,8,7.7,8.4,8,8.1,2.4,7.9,8.2][k]; tl=[0,2,0,-3,6,0,2,0,-2,0,3,-9,0,0][k]; m.box((math.cos(a)*14,h/2-.4,math.sin(a)*14),(.85,h/2+.4,1.6),STONE,(tl,-math.degrees(a),0),1,2.8,1)
    if k in(0,2,6,8,12): b=a+math.pi/14; m.box((math.cos(b)*13.8,8.35,math.sin(b)*13.8),(.8,.55,4.1),STONE,(0,-math.degrees(b),0),1,2.8)
for k in range(5): a=2*math.pi*k/5+.3; m.box((math.cos(a)*6,5.2,math.sin(a)*6),(.9,5.8,1.3),STONE,(0,-math.degrees(a),0),1,2.8,1); m.box((math.cos(a)*6-.0,8.5,math.sin(a)*6),(.96,.5,.5),GLOW,(0,-math.degrees(a),0),0,0)
m.box((0,.35,0),(2.6,.5,1.7),STONE,(0,18,0),1,2.4); m.box((0,1,0),(2.9,.2,2),STONE,(0,18,0),1,2.4); m.box((0,1.55,0),(.3,.35,.3),GLOW,(0,30,0),0,0); m.box((8,.5,9),(3.4,.8,1.1),STONE,(0,50,8),1,2.8)
for k in range(4): a=k*math.pi/2+.8; m.torch(math.cos(a)*10,0,math.sin(a)*10)
CIRCLE_REFILL=[(3.6,0,3.4,45)]

# ---- a piece of the old water bridge: five arches, 27 m high ----
m=new('aqueduct')
for k in range(6):
    x=(k-2.5)*12; h=19 if k!=5 else 11; m.box((x,h/2-.5,0),(1.9,h/2+.5,2.6),STONE,m=3.,up=1); m.box((x,.3,0),(2.6,1.1,3.3),STONE,m=3.,up=1)
    if k<5:
        for j in range(7):
            if k==4 and j>2: continue                              # this arch has fallen
            b=math.pi*(1-(j+.5)/7); m.box((x+6+math.cos(b)*4.9,18.3+math.sin(b)*4.4,0),(.95,1.35,2.3),STONE,(0,0,math.degrees(b)),1,3.)
        if k<4: m.box((x+6,24.4,0),(6,.75,2.6),STONE,m=3.); m.box((x+6,25.9,2.35),(6,.8,.3),STONE,m=3.,up=1); m.box((x+6,25.9,-2.35),(6,.8,.3),STONE,m=3.,up=1); m.box((x+6,21.7,2.3),(1,1.4,.3),STONE,hit=0,m=3.); m.banner(x+6,23.6,2.75,0,.9,5)
    if k<5: m.box((x,21.6,0),(2,2.2,2.5),STONE,m=3.,up=1)
rs=np.random.default_rng(8)
for i in range(12): x,z=rs.uniform(18,34),rs.uniform(-8,8); q=rs.uniform(.6,1.6); m.box((x,q*.4,z),(q,q*.6,q*.8),STONE,(rs.uniform(-25,25),rs.uniform(0,360),rs.uniform(-20,20)),1,3.)
m.crate(-20,25.15,0,.5,10); m.barrel(-24,25.15,.8); m.torch(-8,25.15,-1.5); m.torch(8,25.15,-1.5)
AQUEDUCT_REFILL=[(-28,25.15,0,90),(-12,0,4.5,0)]

# ---- the house of the giant lumberjack. There is only one. Drawn as if a person lived there, then made 11 times as big ----
m=new('giant'); K=11.; m.den=K/2.6; gw,gd,gh=2.9,2.3,2.75
m.box((0,-.13,0),(gw+.12,.14,gd+.12),STONE,m=2.); m.box((0,.02,0),(gw,.03,gd),PLANK,m=2.2)
m.wall(-gw,gd,gw,gd,gh,((gw-.62,gw+.62,.03,2.2),(.6,1.5,1.05,1.8),(2*gw-1.5,2*gw-.6,1.05,1.8)),.15,y=.04); m.wall(-gw,-gd,gw,-gd,gh,((2.4,3.4,1.1,1.8),),.15,y=.04); m.wall(-gw,-gd,-gw,gd,gh,((1.7,2.7,1.1,1.8),),.15,y=.04); m.wall(gw,-gd,gw,gd,gh,((2.9,3.8,1.1,1.8),),.15,y=.04)
for a in(1,-1): m.slab((-gw-.4,gh-.3,a*(gd+.45)),(2*gw+.8,0,0),(0,1.9,-a*(gd+.45)),.13,SHINGLE,DARK,1.6)
for a in(1,-1):
    for k in range(7): q=(gd+.02)*(1-(k+.5)/7); m.box((a*gw,gh+(k+.5)*.22,0),(.06,.11,q),DARK)
for x in(-1.9,0,1.9): m.log((x,gh-.05,-gd),(x,gh-.05,gd),.09,DARK,7); m.log((x,gh-.05,0),(x,gh+1.45,0),.07,DARK,6)
m.log((-gw-.5,gh+1.6,0),(gw+.5,gh+1.6,0),.09,DARK,7,0)
m.box((gw-.3,.95,-.8),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,.95,.5),(.28,.95,.18),STONE,m=1.4,up=1); m.box((gw-.3,1.45,-.15),(.3,.3,.8),STONE,m=1.4,up=1); m.box((gw-.2,3,-.15),(.22,1.8,.5),STONE,m=1.4,up=1); m.box((gw-.12,.55,-.15),(.02,.5,.48),GLOW,hit=0,m=0)      # the fireplace
for z in(-.35,0): m.log((gw-.55,.14,z),(gw-.2,.17,z+.15),.08,DARK,7)
m.log((gw-.62,1.2,-.15),(gw-.62,.55,-.15),.015,ROPE,5,0); m.log((gw-.62,.55,-.15),(gw-.62,.3,-.15),.17,METAL,10)
m.table(-.6,-.35,.8,.5,.78,y=.04); m.bench(-.6,.5,.7,.17,.04); m.bench(-.6,-1.2,.7,.17,.04)
m.log((-.9,.87,-.4),(-.9,.98,-.4),.1,PLANK,9); m.box((-.35,.89,-.25),(.2,.02,.14),METAL,(0,20,0)); m.lantern(-.1,1.02,-.55); m.box((-.62,.93,-.62),(.16,.07,.1),THATCH,(0,15,0))
m.bed(-1.75,-1.65,.04,0); m.box((.4,.04,1.3),(.9,.012,.5),FLAG,hit=0,m=1.); m.shelf(1.1,-2.05,0,.8,1.7,.04,0); m.crate(2.45,.04,1.75,.26,8); m.crate(2.45,.56,1.72,.2,25); m.barrel(-2.55,.04,1.75,.26,.7); m.barrel(-1.95,.04,1.85,.24,.62)
for i in range(4): m.box((.55+i*.36,.62+.56*(i%2),-2.02),(.09,.09,.08),[METAL,ROPE,CANVAS,THATCH][i],hit=0)
def axe(x,y,z,ry,rz,L=1.25):                                      # a big felling axe: its handle goes up from its place, the head at the end
    R=euler(0,ry)@euler(0,0,rz); f=lambda a,b,c=0:A(x,y,z)+R@A(a,b,c); m.log(f(0,0),f(0,L),.035,PLANK,7); m.box(f(.02,L-.1),(.1,.1,.045),METAL,(0,ry,rz))
    e=[(.1,.09,.045),(.3,.22,.004),(.3,-.24,.004),(.1,-.09,.045)]
    for sg in(1,-1): Q=[f(a,L-.1+b,c*sg) for a,b,c in e]; m.face(Q if sg<0 else Q[::-1],[(0,.6),(1,1),(1,0),(0,.4)],METAL)
    c=f(.2,L-.1); q=quat(m.r@R); m.b.append((*(m.r@c+m.o),.11,.17,.03,*q))
axe(-2.68,.5,.9,90,8); axe(-2.68,.5,1.35,90,-6,1.1)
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
for k in range(3): m.den=1.; m.box((0,1.5-.5*k-.28,gd*K+2.5+k*1.3),(9,.28,1.6),STONE,m=2.6)      # steps for small people
GIANT_REFILL=[(-13,0,gd*K+4,0),(13,0,gd*K+4,0)]

# ==== where everything stands ====
G=pickle.load(open(sys.argv[1],'rb'))                          # base: type,x,z of the game's trees; mids: trunks of its ring; foot: middle of each trunk near the ground
rng=np.random.default_rng(20261228); NAMES=['ThickTree1','ThickTree2','ThickTree3','ThickTree4','SkinnyTree1','SkinnyTree2','SkinnyTree3','SkinnyTree4']; R_IN,R_OUT=430,985
base=[(x,z) for _,x,z in G['base']]; hard=np.array(base+[tuple(p) for p in G['mids']]+[tuple(p) for p in G['small']]+[(-105,-29),(75,-16),(169,-15),(-74,111),(125,137),(7,-140),(-157,-123),(-147,134),(165,322),(-95,355),(-284,-134),(143,-368),(283,-323),(369,53),(295,276),(-348,264),(-359,43)]); places=[]; refills=[]; circles=[]; trees=[]
ID={q.name:i for i,q in enumerate(M)}
def put(name,x,y,z,yaw,ref=(),circ=()):
    places.append((ID[name],x,y,z,yaw)); R=euler(0,yaw)
    for rx,ry,rz,t in ref: p=R@A(rx,ry,rz); refills.append((x+p[0],y+p[1],z+p[2],yaw+t))
    for cx,cz,r in circ: p=R@A(cx,0,cz); circles.append((x+p[0],z+p[2],r))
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
KIND=dict(giant=(66,GIANT_REFILL,[(0,0,36),(-14,-18,20),(14,-18,20),(-14,18,20),(14,18,20),(-49,-9,12),(23,45,6)]),hamlet=(18,HAMLET_REFILL,[(0,0,18)]),mill=(12,MILL_REFILL,[(0,0,8)]),sawmill=(20,SAWMILL_REFILL,[(-8,0,9),(4,0,9),(17,-1,8)]),beacon=(11,BEACON_REFILL,[(0,0,8)]),bones=(28,BONES_REFILL,[(0,-28,6),(0,-15,7),(0,0,9),(0,13,9),(0,22,6)]),balloon=(17,BALLOON_REFILL,[(0,0,12)]),circle=(18,CIRCLE_REFILL,[(0,0,16)]),aqueduct=(36,AQUEDUCT_REFILL,[((k-2.5)*12,0,5) for k in range(6)]),tower=(9,[TOWER_REFILL],[(0,0,7)]),camp=(15,CAMP_REFILL,[(0,0,12)]),ruin=(23,RUIN_REFILL,[(0,0,19),(-13,-12,8)]),gate=(17,[],[(11,0,5),(-11,0,5)]),hollow=(26,HOLLOW_REFILL,[(0,-16,8),(0,-8,8),(0,0,8),(0,8,8),(0,16,8)]),post=(5,POST_REFILL,[(0,0,4)]))
def some(name,count,r0,r1):
    need,ref,circ=KIND[name]
    for _ in range(count):
        q,x,z=spot(r0,r1,need); yaw=float(rng.uniform(0,360)); print(name,round(x),round(z),'room to spare %.1f'%q)
        if q<-3 and r1<430: continue
        put(name,x,0,z,yaw,ref,circ); taken.append((x,z,need))
for name,c in(('camp',3),('tower',4),('post',7),('gate',2),('ruin',1),('mill',1),('beacon',1),('circle',1)): some(name,c,70,395)
foot=G['foot']; some('giant',1,640,800); GIANT=places[-1]
for _ in range(4):                                              # the villages: their three trees belong to them
    q,x,z=spot(560,860,40); yaw=float(rng.uniform(0,360)); R=euler(0,yaw); put('village',x,0,z,yaw,VILLAGE_REFILL); taken.append((x+(R@A(14,0,14))[0],z+(R@A(14,0,14))[2],40))
    for tx,tz in VT: p=R@A(tx-TC[0],0,tz-TC[2]); trees.append((7,x+p[0],z+p[2],yaw))
for name,c in(('hamlet',4),('aqueduct',4),('bones',3),('sawmill',3),('mill',3),('balloon',4),('circle',3),('beacon',4),('ruin',4),('tower',8),('camp',8),('gate',5),('hollow',6),('post',14)): some(name,c,480,900)
T=np.array([(t[1],t[2]) for t in trees]+[tuple(p) for p in hard]); n0=len(trees)
for _ in range(60000):                                          # the new trees
    a=rng.uniform(0,2*math.pi); r=math.sqrt(rng.uniform(R_IN**2,R_OUT**2)); x,z=r*math.cos(a),r*math.sin(a)
    if max(abs(x),abs(z))<425 and np.hypot(*(np.array(base)-(x,z)).T).min()<60: continue
    if np.hypot(T[:,0]-x,T[:,1]-z).min()<(35 if rng.random()<.55 else 50): continue
    if any(math.hypot(x-t[0],z-t[1])<t[2]+12 for t in taken): continue
    trees.append((int(rng.integers(0,8)),x,z,float(rng.uniform(0,360)))); T=np.vstack([T,(x,z)])
    if len(trees)-n0>=640: break
for k,x,z,yaw in trees: p=euler(0,yaw)@A(foot[k][0],0,foot[k][1]); circles.append((x+p[0],z+p[2],foot[k][2]))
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
o=struct.pack('<4si',b'DGF1',len(M))
for m in M:
    v=np.array(m.v,'<f4'); nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; u=np.array(m.u); assert len(v)<65000 and np.isfinite(v).all()
    o+=struct.pack('<12s3i',m.name.encode(),len(v),len(m.t),len(m.b)); rec=np.zeros(len(v),dtype=[('p','<f4',3),('n','i1',4),('u','<u2',2)]); rec['p']=v; rec['n'][:,:3]=np.round(nn*127); rec['u']=np.round(np.clip(u,0,1)*65535); o+=rec.tobytes()
    t=np.array(m.t,'<u2').tobytes(); o+=t+b'\0'*(-len(t)%4); o+=np.array(m.b,'<f4').reshape(-1,10).tobytes()
    print(m.name,len(v),'corners',len(m.t)//3,'triangles',len(m.b),'boxes','from',v.min(0).round(1),'to',v.max(0).round(1))
def table(rows,f): return struct.pack('<i',len(rows))+b''.join(struct.pack(f,*r) for r in rows)
o+=table(places,'<i4f')+table(refills,'<4f')+table(trees,'<i3f')+table(small,'<3f')+table(circles,'<3f')+table(walk,'<2f')
o+=b''.join(struct.pack('<4f',*q) for row in G['prof'] for q in row)                # how thick each kind of trunk is, at six heights
open(sys.argv[2],'wb').write(o); print(len(o)//1024,'KB'); print('the giant house',GIANT); pickle.dump((places,refills,trees,small,circles,walk),open('/tmp/fplaces.pkl','wb'))
