# The building set for the game: everything is a closed body, boards and stones have the same size everywhere, nothing lies in the same plane as something else.
import math,numpy as np
V=lambda *a:np.array(a,float); Z=V(0,0,1)
TILE=dict(wall=4.5,rubble=3.,plaster=5.,worn=5.,tiles=4.,slate=4.,planks=2.3,floor=2.3,brick=2.4,timber=2.6,dark=2.6,wood=2.2,iron=1.5,inside=5.,shade=6.,glass=2.,leaf=2.)
class Kit:
    def __init__(s,piece,col,rng,at=(0,0,0),ang=0.): s.B=piece; s.C=col; s.r=rng; s.at=np.array(at,float); s.ca,s.sa=math.cos(ang),math.sin(ang); s.lamps=[]; s.cut=None
    def W(s,p): p=np.asarray(p,float); return V(p[0]*s.ca-p[1]*s.sa,p[0]*s.sa+p[1]*s.ca,p[2])+s.at
    def quad(s,P,mat,uv=None,along=None,off=None):
        """a flat face, corners against the clock seen from outside. mat: a name of the sheet, or a colour"""
        P=[np.asarray(p,float) for p in P]
        if isinstance(mat,tuple): P=s.trim(P,[(0,0)]*len(P))[0]; len(P)>2 and s.B.flat([s.W(p) for p in P],mat); return
        if uv is None:
            n=np.cross(P[1]-P[0],P[2]-P[0]); n/=np.linalg.norm(n)+1e-12;
            if mat in('brick','rubble','wall','plaster','worn','shade','inside') and abs(n[2])<.7: along=np.cross(Z,n)      # stones lie flat
            u=P[1]-P[0] if along is None else np.asarray(along,float)-n*(np.asarray(along,float)@n)
            if np.linalg.norm(u)<1e-6: u=P[1]-P[0]
            u/=np.linalg.norm(u); v=np.cross(n,u); t=TILE[mat]; uv=np.array([[p@u,p@v] for p in P])/t
            if off is not None: lo=uv.min(0); sp=uv.max(0)-lo; uv=uv-lo+np.where(sp<1,off*(1-np.minimum(sp,1)),off)
        P,uv=s.trim(P,uv)
        if len(P)>2: s.B.face([s.W(p) for p in P],uv,mat)
    def trim(s,P,uv):
        """only what lies above the plane s.cut (direction, distance) stays"""
        if s.cut is None: return P,uv
        n,d=s.cut; h=[float(p@n-d) for p in P]; p,u=[],[]
        for i in range(len(P)):
            j=(i+1)%len(P)
            if h[i]>=0: p.append(P[i]); u.append(uv[i])
            if h[i]*h[j]<0: t=h[i]/(h[i]-h[j]); p.append(P[i]+(P[j]-P[i])*t); u.append(np.asarray(uv[i])+(np.asarray(uv[j])-np.asarray(uv[i]))*t)
        return p,np.array(u)
    def solid(s,Q):
        for i in range(1,len(Q)-1): s.C.extend([s.W(Q[0]),s.W(Q[i]),s.W(Q[i+1])])
    def body(s,v,faces,mat,along=None,solid=False,mats=None):
        c=np.mean(v,0); o=s.r.random(2)
        for i,f in enumerate(faces):
            P=[v[k] for k in f]; n=np.cross(P[1]-P[0],P[2]-P[0])
            if n@(np.mean(P,0)-c)<0: P=P[::-1]
            m=(mats or {}).get(i,mat)
            if m is not None: s.quad(P,m,along=along,off=o)
            if solid: s.solid(P)
    HEX=((0,1,2,3),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7))
    def box(s,c,sz,mat,a=0.,solid=False,taper=1.,along=None,mats=None,tilt=None):
        """stands on c. sz: wide, deep, high"""
        x,y,h=sz[0]/2,sz[1]/2,sz[2]; ca,sa=math.cos(a),math.sin(a); v=[]
        for z,k in((0,1.),(h,taper)):
            for px,py in((-x,-y),(x,-y),(x,y),(-x,y)):
                q=V(px*k,py*k,z)
                if tilt: ct,st=math.cos(tilt),math.sin(tilt); q=V(q[0],q[1]*ct-q[2]*st,q[1]*st+q[2]*ct)
                v.append(V(c[0]+q[0]*ca-q[1]*sa,c[1]+q[0]*sa+q[1]*ca,c[2]+q[2]))
        if along is None: k=int(np.argmax(sz)); along=(V(ca,sa,0),V(-sa,ca,0),Z)[k]
        s.body(v,s.HEX,mat,along,solid,mats)
    def beam(s,a,b,w,h,mat,up=Z,solid=False):
        a,b=np.asarray(a,float),np.asarray(b,float); d=b-a; d/=np.linalg.norm(d); x=np.cross(d,up); 
        if np.linalg.norm(x)<1e-3: x=np.cross(d,V(1,0,0))
        x/=np.linalg.norm(x); y=np.cross(x,d); v=[p+x*w/2*i+y*h/2*j for p in(a,b) for i,j in((-1,-1),(1,-1),(1,1),(-1,1))]; s.body(v,s.HEX,mat,d,solid)
    def turned(s,c,prof,mat,n=10,solid=False,axis=Z,caps=True):
        """round things: profile of (height, radius)"""
        ax=np.asarray(axis,float); a=np.cross(ax,V(1,0,0) if abs(ax[0])<.9 else V(0,1,0)); a/=np.linalg.norm(a); b=np.cross(ax,a); c=np.asarray(c,float); R=[[c+ax*h+(a*math.cos(t)+b*math.sin(t))*r for t in np.arange(n)*2*math.pi/n] for h,r in prof]; L=2*math.pi*max(r for _,r in prof)
        T=TILE.get(mat,1.) if not isinstance(mat,tuple) else 1.; rep=max(1,round(L/T)); H=0
        for (A,B),(p,q) in zip(zip(R[:-1],R[1:]),zip(prof[:-1],prof[1:])):
            d=math.hypot(q[0]-p[0],q[1]-p[1])/T
            for i in range(n): j=(i+1)%n; s.quad([A[i],A[j],B[j],B[i]],mat,uv=np.array([[i/n*rep,H],[(i+1)/n*rep,H],[(i+1)/n*rep,H+d],[i/n*rep,H+d]]))
            H+=d
        if caps:
            for P in(R[0][::-1],R[-1]):
                if np.ptp(np.array(P),axis=0).max()>.02: s.quad(P,mat if isinstance(mat,tuple) or mat!='leaf' else mat,off=s.r.random(2))
        if solid: r=max(q[1] for q in prof)*.92; h0,h1=prof[0][0],prof[-1][0]; k=6; P=[[c+ax*h+(a*math.cos(t)+b*math.sin(t))*r for t in np.arange(k)*2*math.pi/k] for h in(h0,h1)]; [s.solid([P[0][i],P[0][(i+1)%k],P[1][(i+1)%k],P[1][i]]) for i in range(k)]; s.solid(P[1])
    def wall(s,p0,p1,z0,z1,th,holes,out,inn,inset=None,caps=''):
        """a wall with openings (from,to,below,above along it); outside is on the right of p0 -> p1"""
        p0,p1=V(*p0),V(*p1); L=np.linalg.norm(p1-p0); u=(p1-p0)/L; n=V(u[1],-u[0]); i0=th if inset is None else inset[0]; i1=L-(th if inset is None else inset[1]); base=p0@u
        us=sorted({0.,L,*[h[0] for h in holes],*[h[1] for h in holes]}); zs=sorted({z0,z1,*[h[2] for h in holes],*[h[3] for h in holes]}); us=[x for x in us if 0<=x<=L]; zs=[x for x in zs if z0<=x<=z1]
        P=lambda a,z,o:V(*(p0+u*a-n*o),z); In=lambda a,b,c,d:any(h[0]-1e-6<=a and b<=h[1]+1e-6 and h[2]-1e-6<=c and d<=h[3]+1e-6 for h in holes)
        def sheet(a,b,c,d,o,m,flip,w):
            Q=[P(a,c,o),P(b,c,o),P(b,d,o),P(a,d,o)]; t=TILE[m]; uv=np.array([[(base+w+x)/t,z/t] for x,z in((a,c),(b,c),(b,d),(a,d))]); s.quad(Q[::-1] if flip else Q,m,uv=uv[::-1] if flip else uv); s.solid(Q[::-1] if flip else Q)
        for c,d in zip(zs[:-1],zs[1:]):
            run=None
            for a,b in list(zip(us[:-1],us[1:]))+[(None,None)]:
                full=a is not None and not In(a,b,c,d)
                if full: run=(run[0] if run else a,b)
                elif run:
                    a_,b_=run; run=None; sheet(a_,b_,c,d,0.,out,False,0.); q,w=max(a_,i0),min(b_,i1)
                    if w>q+.01: sheet(q,w,c,d,th,inn,True,1.7)
        rim=inn if inn!='rubble' else 'wall'
        for a,b,c,d in holes:                             # the thickness of the wall in the openings
            c=max(c,z0)
            for Q in([P(a,c,0),P(a,d,0),P(a,d,th),P(a,c,th)],[P(b,c,th),P(b,d,th),P(b,d,0),P(b,c,0)],[P(a,d,0),P(b,d,0),P(b,d,th),P(a,d,th)],[P(a,c,th),P(b,c,th),P(b,c,0),P(a,c,0)]):
                s.quad(Q,rim,off=s.r.random(2)); s.solid(Q)
        if 't' in caps: s.quad([P(0,z1,0),P(L,z1,0),P(L,z1,th),P(0,z1,th)],rim)
        if 'e' in caps: s.quad([P(0,z0,th),P(0,z0,0),P(0,z1,0),P(0,z1,th)],rim); s.quad([P(L,z0,0),P(L,z0,th),P(L,z1,th),P(L,z1,0)],rim)
    def slab(s,x0,y0,x1,y1,zt,th,hole,top,bot):
        """a floor with one opening"""
        xs=sorted({x0,x1,*( (hole[0],hole[2]) if hole else ())}); ys=sorted({y0,y1,*((hole[1],hole[3]) if hole else ())})
        for a,b in zip(xs[:-1],xs[1:]):
            run=None
            for c,d in list(zip(ys[:-1],ys[1:]))+[(None,None)]:
                full=c is not None and not(hole and a>=hole[0]-1e-6 and b<=hole[2]+1e-6 and c>=hole[1]-1e-6 and d<=hole[3]+1e-6)
                if full: run=(run[0] if run else c,d)
                elif run:
                    c_,d_=run; run=None
                    for z,m,f in((zt,top,1),(zt-th,bot,-1)):
                        if m is None: continue
                        Q=[V(a,c_,z),V(b,c_,z),V(b,d_,z),V(a,d_,z)]; t=TILE[m]; uv=np.array([[q[1]/t,q[0]/t] for q in Q]); s.quad(Q[::f],m,uv=uv[::f]); s.solid(Q[::f])
        if hole:
            a,c,b,d=hole; zb=zt-th
            for Q in([V(a,c,zb),V(a,d,zb),V(a,d,zt),V(a,c,zt)],[V(b,d,zb),V(b,c,zb),V(b,c,zt),V(b,d,zt)],[V(b,c,zb),V(a,c,zb),V(a,c,zt),V(b,c,zt)],[V(a,d,zb),V(b,d,zb),V(b,d,zt),V(a,d,zt)]): s.quad(Q,'dark',off=s.r.random(2)); s.solid(Q)
    # ---- furniture: c = middle on the floor, a = which way it looks (its front to -y when 0) ----
    def P_(s,c,a,x,y,z=0.): return V(c[0]+x*math.cos(a)-y*math.sin(a),c[1]+x*math.sin(a)+y*math.cos(a),c[2]+z)
    def bx(s,c,a,x,y,z,sx,sy,sz,m,**k): s.box(s.P_(c,a,x,y,z),(sx,sy,sz),m,a=a+k.pop('t',0.),**k)
    def hit(s,c,a,x,y,z,sx,sy,sz):
        B=s.B; s.B=Nothing; s.box(s.P_(c,a,x,y,z),(sx,sy,sz),'wood',a=a,solid=True); s.B=B
    def table(s,c,a,L=2.2,W=1.1,H=.95):
        s.bx(c,a,0,0,H-.09,L,W,.09,'floor'); s.bx(c,a,0,0,H-.24,L-.3,W-.3,.15,'wood'); [s.bx(c,a,i*(L/2-.14),j*(W/2-.14),0,.13,.13,H-.09,'wood') for i in(-1,1) for j in(-1,1)]; s.hit(c,a,0,0,0,L,W,H)
    def chair(s,c,a):
        [s.bx(c,a,i*.21,j*.2,0,.07,.07,.5 if j<0 else 1.15,'wood') for i in(-1,1) for j in(-1,1)]; s.bx(c,a,0,0,.5,.54,.52,.06,'floor'); [s.bx(c,a,0,.2,z,.36,.045,.13,'wood') for z in(.72,.95)]; s.hit(c,a,0,0,0,.5,.5,.56)
    def bench(s,c,a,L=1.9): s.bx(c,a,0,0,.46,L,.42,.08,'floor'); [s.bx(c,a,i*(L/2-.25),0,0,.12,.36,.46,'wood') for i in(-1,1)]; s.bx(c,a,0,0,.2,L-.5,.08,.12,'wood'); s.hit(c,a,0,0,0,L,.42,.54)
    def bed(s,c,a,W=1.5):
        L=2.4; q=[(.42,.16,.14),(.18,.28,.42),(.24,.36,.2),(.5,.4,.2)][s.r.integers(4)]; [s.bx(c,a,i*(W/2-.05),j*(L/2-.05),0,.12,.12,1.25 if j>0 else .85,'wood') for i in(-1,1) for j in(-1,1)]
        s.bx(c,a,0,L/2-.05,.45,W-.2,.08,.65,'floor'); s.bx(c,a,0,-L/2+.05,.35,W-.2,.08,.38,'floor'); [s.bx(c,a,i*(W/2-.05),0,.28,.09,L-.2,.26,'wood') for i in(-1,1)]
        s.bx(c,a,0,0,.32,W-.2,L-.22,.36,(.86,.83,.75)); s.bx(c,a,0,-.32,.5,W-.08,L-.95,.24,q); s.bx(c,a,0,.38,.7,W-.08,.42,.06,(.92,.9,.84)); s.bx(c,a,0,L/2-.42,.68,W*.6,.42,.17,(.94,.92,.87),taper=.85); s.hit(c,a,0,0,0,W,L,.74)
    def books(s,c,a,x0,x1,y,z,h):
        x=x0
        while x<x1-.07:
            w=s.r.uniform(.045,.095)
            if s.r.random()<.85: k=[(.42,.13,.1),(.15,.25,.18),(.16,.2,.36),(.5,.38,.16),(.3,.2,.13),(.62,.56,.42)][s.r.integers(6)]; s.bx(c,a,x+w/2,y,z,w-.008,.22,h*s.r.uniform(.68,.92),k)
            x+=w
    def shelf(s,c,a,W=1.7,H=2.5,kind='books'):
        D=.38; [s.bx(c,a,i*(W/2-.035),0,0,.07,D,H,'wood') for i in(-1,1)]; s.bx(c,a,0,D/2-.02,.06,W-.14,.04,H-.1,'floor'); n=5
        for i in range(n+1):
            z=.08+(H-.16)*i/n; s.bx(c,a,0,-.02,z,W-.14,D-.05,.05,'floor')
            if i==n: break
            g=(H-.16)/n-.05
            if kind=='books': s.books(c,a,-W/2+.1,W/2-.1,-.02,z+.05,g)
            else:
                x=-W/2+.22
                while x<W/2-.15:
                    r=s.r.uniform(.07,.12); k=[(.62,.42,.28),(.75,.72,.62),(.34,.42,.44),(.45,.3,.2)][s.r.integers(4)]; s.turned(s.P_(c,a,x,-.02,z+.05),[(0,r*.7),(r*.8,r),(r*1.7,r*.8),(r*2.1,r*.55)],k,7); x+=r*2+s.r.uniform(.05,.2)
        s.bx(c,a,0,-.01,H,W+.1,D+.08,.07,'wood'); s.hit(c,a,0,0,0,W,D,H)
    def wardrobe(s,c,a):
        W,D,H=1.6,.68,2.5; s.bx(c,a,0,0,.1,W,D,H-.1,'floor',along=Z); s.bx(c,a,0,0,0,W+.08,D+.06,.12,'wood'); s.bx(c,a,0,0,H,W+.16,D+.12,.1,'wood')
        for i in(-1,1): s.bx(c,a,i*W/4,-D/2-.02,.2,W/2-.06,.04,H-.32,'planks',along=Z); [s.bx(c,a,i*W/4,-D/2-.05,z,W/2-.16,.03,.1,'wood') for z in(.5,1.95)]; s.bx(c,a,i*.09,-D/2-.075,1.2,.04,.04,.18,'iron')
        s.hit(c,a,0,0,0,W,D,H)
    def chest(s,c,a):
        s.bx(c,a,0,0,0,1.2,.62,.5,'floor'); s.bx(c,a,0,0,.5,1.24,.66,.2,'wood',taper=.86); [s.bx(c,a,i*.42,-.005,-.005,.07,.655,.52,'iron') for i in(-1,1)]; s.bx(c,a,0,-.34,.42,.16,.05,.18,'iron'); s.hit(c,a,0,0,0,1.24,.66,.7)
    def barrel(s,c,k=1.,lid=True): h=1.05*k; s.turned(c,[(0,.33*k),(h*.3,.41*k),(h*.7,.41*k),(h,.33*k)],'planks',12,True); [s.turned(V(*c)+Z*z*h,[(0,r*k),(.07*k,r*k)],'iron',12) for z,r in((.10,.375),(.82,.392))]
    def crate(s,c,a,k=.9):
        s.bx(c,a,0,0,0,k,k,k,'floor'); e=.09
        for z in(0,k-e): [s.bx(c,a,0,j*(k/2),z,k+.06,.06,e,'wood') for j in(-1,1)]; [s.bx(c,a,i*(k/2),0,z,.06,k-.06,e,'wood') for i in(-1,1)]
        [s.bx(c,a,i*(k/2-.01),j*(k/2-.01),e,.09,.09,k-2*e,'wood') for i in(-1,1) for j in(-1,1)]; s.hit(c,a,0,0,0,k,k,k)
    def sack(s,c,k=1.): s.turned(c,[(0,.24*k),(.12*k,.32*k),(.42*k,.29*k),(.6*k,.13*k),(.66*k,.09*k),(.74*k,.15*k)],(.62,.52,.36),9,True)
    def hearth(s,c,a,top):
        W,D=2.3,.95; m='rubble'; [s.bx(c,a,i*(W/2-.25),0,0,.5,D,1.5,m) for i in(-1,1)]; s.bx(c,a,0,D/2-.1,0,W-1.,.2,1.5,'shade'); s.bx(c,a,0,0,1.5,W+.14,D+.12,.22,'wall'); s.bx(c,a,0,.1,1.72,W-.5,D-.25,top-1.72,m); s.bx(c,a,0,-.55,0,W+.1,.75,.1,'wall')
        s.bx(c,a,0,.1,0,1.25,.6,.06,'shade'); [s.beam(s.P_(c,a,-.42,y,z),s.P_(c,a,.42,y+d,z+.03),.13,.13,'dark') for y,z,d in((0,.13,.06),(.2,.13,-.05),(.1,.25,.02))]; s.turned(s.P_(c,a,0,.1,.55),[(0,.16),(.08,.24),(.3,.24),(.34,.27)],(.12,.12,.13),10); s.beam(s.P_(c,a,0,.1,.88),s.P_(c,a,0,.1,1.5),.03,.03,'iron'); s.hit(c,a,0,0,0,W,D,1.72); s.lamps.append((s.W(s.P_(c,a,0,-.5,.7)),1.0))
        s.turned(s.P_(c,a,-.8,-.05,1.72),[(0,.07),(.12,.1),(.24,.06)],(.62,.42,.28),8); s.bx(c,a,.75,-.05,1.72,.3,.1,.22,(.5,.38,.16))
    def rug(s,c,a,L,W): k=[(.42,.14,.12),(.16,.24,.36),(.3,.34,.18)][s.r.integers(3)]; s.bx(c,a,0,0,0,L,W,.018,k); s.bx(c,a,0,0,.018,L-.3,W-.3,.006,(.72,.62,.42)); s.bx(c,a,0,0,.024,L-.5,W-.5,.005,k)
    def lantern(s,c,drop=.7):
        c=np.asarray(c,float); s.beam(c,c-Z*drop,.025,.025,'iron'); b=c-Z*(drop+.42); s.box(b,(.26,.26,.04),'iron'); s.box(b+Z*.04,(.17,.17,.28),(1.,.86,.5)); [s.box(b+V(i*.1,j*.1,.04),(.025,.025,.28),'iron') for i in(-1,1) for j in(-1,1)]; s.box(b+Z*.32,(.3,.3,.1),'iron',taper=.25); s.lamps.append((s.W(b+Z*.1),1.25))
    def candle(s,c): s.turned(c,[(0,.07),(.02,.07)],'iron',8); s.turned(V(*c)+Z*.02,[(0,.022),(.16,.02)],(.93,.9,.8),6); s.turned(V(*c)+Z*.185,[(0,.004),(.02,.013),(.06,.002)],(1.,.8,.3),5)
    def plate(s,c,food=False):
        s.turned(c,[(0,.08),(.02,.13)],(.72,.68,.58),10)
        if food: s.turned(V(*c)+Z*.02,[(0,.07),(.05,.08),(.09,.03)],(.72,.48,.22),7)
    def mug(s,c): s.turned(c,[(0,.05),(.12,.055)],(.5,.36,.22),8)
    def stairs(s,x0,x1,y0,y1,z0,z1,rail=0):
        """up from y0 to y1; every step is a block, a smooth way to walk on lies over them"""
        n=max(4,round((z1-z0)/.24)); g=(y1-y0)/n; h=(z1-z0)/n; w=x1-x0; xm=(x0+x1)/2; t=.07; d=1 if y1>y0 else -1
        for i in range(n): y=y0+g*(i+.5); z=z0+h*(i+1); s.box(V(xm,y,z-t),(w,abs(g)+.05,t),'floor',along=V(1,0,0)); s.box(V(xm,y0+g*(i+.0)+d*.045,z-h),(w-.08,.035,h-t),'planks',along=V(1,0,0))
        for x in(x0+.05,x1-.05): s.beam(V(x,y0-d*.05,z0+.02),V(x,y1,z1-.14),.09,.34,'wood')
        Q=[V(x0,y0-d*.12,z0),V(x1,y0-d*.12,z0),V(x1,y1,z1+.01),V(x0,y1,z1+.01)]; n_=np.cross(Q[1]-Q[0],Q[2]-Q[0]); s.solid(Q if n_[2]>0 else Q[::-1])
        if rail:
            x=x0+.05 if rail<0 else x1-.05; s.beam(V(x,y0,z0+1.05),V(x,y1,z1+1.05),.08,.08,'wood'); [s.beam(V(x,y0+(y1-y0)*f,z0+(z1-z0)*f),V(x,y0+(y1-y0)*f,z0+(z1-z0)*f+1.05),.07,.07,'wood') for f in(.02,.25,.5,.75,.98)]
class _N:
    def face(s,*a): pass
    def flat(s,*a): pass
Nothing=_N()
