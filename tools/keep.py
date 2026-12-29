# The better Utgard map. Writes utgard.pak, read by both versions, in the format of camp.pak:
#   layout 0, "The old keep": furniture and repairs for the game's own castle, and moor and woods around it;
#   layout 1, "Greywatch": a fortress of our own in its place. Five walls, a tall bell tower, a long hall, a library, a water tower, a garden.
#   python3 keep.py <utgardfacts.pkl: what stands where on the game's map> <out file> [0 or 1: which one goes into the file for pictures]
# Uses the tools of forest.py; the picture is utgard_atlas: SHINGLE is slate, STONE big blocks, THATCH lime plaster, RINGS flagstones, FLAG our own cloth. x is east, z is north.
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from settle import settle, hang
SRC=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'forest.py')).read().split('\n')
def part(a,b): i=[k for k,l in enumerate(SRC) if l.startswith(a)][0]; j=[k for k,l in enumerate(SRC) if k>i and l.startswith(b)][0]; return '\n'.join(SRC[i:j])
exec(part('import numpy','class Wide').replace('RINGS if tile in(LOG,DARK) else tile','tile')); M=[]; ALL=[]
exec(part('def U(','def well(')); exec(part('def well(','def cottage(')); exec(part('def tent(','def bell('))
SLATE,PLASTER,FLAGS,CLOTH=SHINGLE,THATCH,RINGS,FLAG
pi,cos,sin,tan=math.pi,math.cos,math.sin,math.tan
unit=lambda v:v/np.linalg.norm(v)
mix=lambda a,b,c_=0:math.sin(a*127.1+b*311.7+c_*74.7)*43758.5453%1
COURSES={PLANK:(0.,.2221,.423,.7266,1.),STONE:(0.,.2734,.4989,.7712,1.),FLAGS:(0.,.2467,.5391,.7511,1.)}      # where the joints between the rows are in the picture, from below
PUSHED=(PLANK,STONE,FLAGS,SLATE); TURNED=(DIRT,)

# ---- how this fortress is built: every flat piece is cut along the squares of its picture, so the stones go on from one piece to the next ----
class Sub:
    def __init__(t,m,x,y,z,turn): t.m,t.p,t.turn=m,A(x,y,z),turn
    def __enter__(t): m=t.m; t.o,t.r=m.o,m.r; m.o=m.r@t.p+m.o; m.r=m.r@euler(0,t.turn); return m
    def __exit__(t,*a): t.m.o,t.m.r=t.o,t.r
class Keep(Model):
    home=(0.,0.)
    def sub(s,x,y,z,turn=0.): return Sub(s,x,y,z,turn)         # with m.sub(...): everything inside is seen from there
    def poly(s,P,tile,n,m=3.,mv=None,shift=0.):                # a flat piece with corners that all point outwards; n: where it looks
        P=[A(*p) for p in P]; n=unit(A(*n)); g=np.zeros(3)
        for i in range(1,len(P)-1): g+=np.cross(P[i]-P[0],P[i+1]-P[0])
        if np.linalg.norm(g)<1e-6: return
        if np.dot(g,n)<0: P.reverse()
        n=unit(g) if np.dot(g,n)>0 else -unit(g); u=unit(A(1,0,0)-n*n[0]) if abs(n[1])>.97 else unit(np.cross(A(0,1,0),n)); v=np.cross(n,u) if abs(n[1])<=.97 else (lambda w:w if w[2]>0 else -w)(np.cross(u,n)); mv=mv or m      # u and v lie in the piece itself, also when it is nearly but not quite level: else its parts come out level, one beside the other like steps (the vault of the gate did)
        if abs(n[1])<=.97 and v[1]<0: v=-v
        c=P[0]; cu,cv=float(c@u),float(c@v); Q=[(float(p@u)/m+shift,float(p@v)/mv) for p in P]
        def cut(Q,a,w,sg):                                     # what is left of it on one side of a line
            o=[]
            for i in range(len(Q)):
                p,q=Q[i],Q[(i+1)%len(Q)]; dp,dq=(p[a]-w)*sg,(q[a]-w)*sg
                if dp>=-1e-9: o.append(p)
                if (dp>1e-9 and dq<-1e-9) or (dp<-1e-9 and dq>1e-9): t=dp/(dp-dq); o.append((p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t))
            return o
        s.k+=1; W=s.r@n; a0,a1=min(q[0] for q in Q),max(q[0] for q in Q)
        # No two places look alike. Stones, boards and slates lie in rows, and the edge of the picture is a joint: every row of pictures is pushed along by its own amount. On floors every single course is.
        # Earth has no rows: there whole columns and rows of pictures are mirrored, which fits at every edge. The plaster has no marks to recognise (plasterpatch.py).
        b0,b1=min(q[1] for q in Q),max(q[1] for q in Q); rows=(0.,1.)
        if n[1]>.97 and tile in COURSES and (a1-a0)*(b1-b0)>.9 and s.name!='yard': rows=COURSES[tile]
        for j in range(math.floor(b0+1e-6),math.ceil(b1-1e-6)):
            for r0,r1 in zip(rows[:-1],rows[1:]):
                if j+r1<=b0+1e-6 or j+r0>=b1-1e-6: continue
                push=mix(j,tile,int(r0*100)) if tile in PUSHED else 0.; fv=tile in TURNED and mix(j,tile,7)<.5; R=[(q[0]+push,q[1]) for q in cut(cut(Q,1,j+r0,1),1,j+r1,-1)]
                if len(R)<3: continue
                for i in range(math.floor(min(q[0] for q in R)+1e-6),math.ceil(max(q[0] for q in R)-1e-6)):
                    D=cut(cut(R,0,i,1),0,i+1,-1); E=[]; fu=tile in TURNED and mix(i,tile,3)<.5
                    for q in D:
                        if not E or abs(q[0]-E[-1][0])+abs(q[1]-E[-1][1])>1e-6: E.append(q)
                    if len(E)>1 and abs(E[0][0]-E[-1][0])+abs(E[0][1]-E[-1][1])<1e-6: E.pop()
                    if len(E)<3 or abs(sum(E[k][0]*E[(k+1)%len(E)][1]-E[(k+1)%len(E)][0]*E[k][1] for k in range(len(E))))*m*mv<1e-5: continue
                    f=len(s.v)
                    for q in E:
                        s.v.append(s.r@(c+u*((q[0]-push-shift)*m-cu)+v*(q[1]*mv-cv))+s.o); s.n.append(W); s.p.append(s.k); a_,b_=min(max(q[0]-i,0),1),min(max(q[1]-j,0),1)
                        s.u.append((((tile%4)*512+32+(1-a_ if fu else a_)*448)/2048,1-((tile//4)*512+32+(b_ if fv else 1-b_)*448)/2048))
                    s.t+=[w for k in range(1,len(E)-1) for w in(f,f+k,f+k+1)]
        s.k+=1
    def plate(s,P,th,top,under=DARK,side=None,m=2.6,hit=0,no=()):     # a flat piece with a thickness, below the points
        P=[A(*p) for p in P]; g=unit(np.cross(P[1]-P[0],P[2]-P[0])); g=g if g[1]>0 else -g; d=-g*th; c=sum(P)/len(P); s.poly(P,top,g,m); s.poly([p+d for p in P],under,-g,m)
        for i in range(len(P)):
            a,b=P[i],P[(i+1)%len(P)]; o=np.cross(b-a,g); o=o if np.dot(o,a-c)>0 else -o
            if side is not None and i not in no: s.poly([a,b,b+d,a+d],side,o,m)
        if hit and len(P)==4: s.raw((P[0]+P[1]+P[2]+P[3])/4+d/2,(np.linalg.norm(P[1]-P[0])/2,th/2,np.linalg.norm(P[3]-P[0])/2),unit(P[1]-P[0]),g)
    def raw(s,c,h,x,y):                                        # something to bump into: middle, half sizes, and where its own x and y point
        x=unit(A(*x)); y=A(*y); y=unit(y-x*np.dot(x,y)); s.b.append((*(s.r@A(*c)+s.o),*(max(q,.03) for q in h),*quat(s.r@np.stack([x,y,np.cross(x,y)],1))))
    def panel(s,a,b,out,th,y0,y1,holes=(),to=STONE,ti=None,e0=0.,e1=0.,m=3.,mi=None,cap=1,foot=0,hit=1,sides=(0,0),jamb=None,sill=1):
        # a wall from a to b (x, z of its outer face). holes: middle, half width, bottom, top, how much of the top is round, and what is in it ('' nothing, 'w' glass)
        a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); d=(b-a)/L; out=A(out[0],0,out[1]); out=unit(out); ti=to if ti is None else ti; mi=mi or m; up=A(0,1,0); jamb=to if jamb is None else jamb
        O=lambda u,y:a+d*u+up*y; I=lambda u,y:a+d*(e0 if u<1e-6 else L-e1 if u>L-1e-6 else u)-out*th+up*y
        def both(u0,u1,l0,l1,h0,h1):
            s.poly([O(u0,l0),O(u1,l1),O(u1,h1),O(u0,h0)],to,out,m); s.poly([I(u0,l0),I(u1,l1),I(u1,h1),I(u0,h0)],ti,-out,mi)
        def box(u0,u1,l,h):
            if hit and u1-u0>.05 and h-l>.05: s.raw(a+d*(u0+u1)/2-out*th/2+up*(l+h)/2,((u1-u0)/2,(h-l)/2,th/2),d,up)
        X=sorted(set(holes)); p=0.
        for h in X+[None]:
            q=L if h is None else h[0]-h[1]
            if q-p>.01:
                both(p,q,y0,y0,y1,y1); box(p,q,y0,y1)
                if cap: s.poly([O(p,y1),O(q,y1),I(q,y1),I(p,y1)],to,up,m)
                if foot: s.poly([O(p,y0),O(q,y0),I(q,y0),I(p,y0)],to,-up,m)
            if h is None: break
            c,w,lo,hi,ro,fill=h; k=(14 if w>4 else 6) if ro else 1; top=lambda u:hi-ro*(1-math.sqrt(max(0,1-((u-c)/w)**2))) if ro else hi
            jb=PLASTER if ro and to==STONE and w<4 else jamb         # a round opening in a stone wall is lined with the same smooth cut stone as its frame: wall blocks, cut anew on each piece of the arch, looked like loose slabs
            for i in range(k):
                u0,u1=c-w+2*w*i/k,c-w+2*w*(i+1)/k; t0,t1=top(u0),top(u1)
                if y1-max(t0,t1)>.01: both(u0,u1,t0,t1,y1,y1); s.poly([O(u0,t0),O(u1,t1),I(u1,t1),I(u0,t0)],jb,A(0,-1,0)-d*((t1-t0)/(u1-u0))*-1,m)
                if cap: s.poly([O(u0,y1),O(u1,y1),I(u1,y1),I(u0,y1)],to,up,m)
            if sill and lo>y0-.01: s.poly([O(c-w,lo),O(c+w,lo),I(c+w,lo),I(c-w,lo)],jamb,up,m)
            if lo>y0+.01: both(c-w,c+w,y0,y0,lo,lo); box(c-w,c+w,y0,lo)
            for u,g in((c-w,1),(c+w,-1)): s.poly([O(u,lo),I(u,lo),I(u,hi-ro),O(u,hi-ro)],jb,d*g,m)
            box(c-w,c+w,hi-ro*.35,y1)
            if fill=='w':
                z=th*.45
                for sg in(1,-1): s.sheet(O(c-w,lo)-out*(z-sg*.03),d*2*w,up*(hi-lo),WINDOW,0,out*sg)
                if hit: s.raw(O(c,(lo+hi)/2)-out*z,(w,(hi-lo)/2,.06),d,up)
            p=c+w
        for g,u in zip(sides,(0,L)):
            if g: s.poly([O(u,y0),I(u,y0),I(u,y1),O(u,y1)],to,d*(1 if u else -1),m)
    def hood(s,a,b,out,holes,wide=.28,deep=.14,tile=PLASTER,sill=1,m=1.6):     # a frame of cut stone around openings of a panel
        a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); d=unit(b-a); out=unit(A(out[0],0,out[1])); up=A(0,1,0)
        for c,w,lo,hi,ro,_ in holes:
            k=6 if ro else 1; top=lambda u:hi-ro*(1-math.sqrt(max(0,1-((u-c)/w)**2))) if ro else hi; Q=[(c-w,lo)]+[(c-w+2*w*i/k,top(c-w+2*w*i/k)) for i in range(k+1)]+[(c+w,lo)]; C=(c,(lo+hi-ro)/2) if ro<w else (c,hi-ro)
            R=[]
            for i,(u,y) in enumerate(Q): R.append((u+(wide if u>c else -wide if u<c else 0)*(1 if y<=hi-ro+1e-6 else abs(u-c)/w),y+(0 if i in(0,len(Q)-1) else wide if not ro else wide*max(0,(y-(hi-ro))/max(ro,.01)))))
            P=lambda q,z:a+d*q[0]+up*q[1]+out*z
            for i in range(len(Q)-1):
                q0,q1,r0,r1=Q[i],Q[i+1],R[i],R[i+1]; mid=lambda e,f:d*(e[0]+f[0]-2*c)+up*((e[1]+f[1])-2*C[1])
                s.poly([P(q0,deep),P(q1,deep),P(r1,deep),P(r0,deep)],tile,out,m)
                e=q1[0]-q0[0],q1[1]-q0[1]; nn=d*-e[1]+up*e[0]; nn=nn if np.dot(nn,mid(q0,q1))>0 else -nn; s.poly([P(r0,0),P(r1,0),P(r1,deep),P(r0,deep)],tile,nn,m); s.poly([P(q0,0),P(q1,0),P(q1,deep),P(q0,deep)],tile,-nn,m)
            if sill and lo>.4: s.slot(a+d*c+out*(deep*.8)+up*(lo-.14),d,out,(w+wide+.1,.1,deep*.8),tile)
    def slot(s,c,d,out,h,tile,m=1.6,hit=0,skip=''):             # a box that looks to 'out'; without its hidden back
        c,d,out=A(*c),unit(A(*d)),unit(A(*out)); up=np.cross(out,d); up=up if up[1]>0 else -up; a,b,e=d*h[0],up*h[1],out*h[2]
        for n,p,q in((e,a,b),(b,a,e),(-b,a,e),(a,b,e),(-a,b,e)):
            s.poly([c+n-p-q,c+n+p-q,c+n+p+q,c+n-p+q],tile,n,m)
        if hit: s.raw(c,h,d,up)
    def ring(s,P,th,y0,y1,holes=None,to=STONE,ti=None,m=3.,mi=None,cap=1,frames=1,foot=0,hit=1,skip=()):     # walls around these corners; holes: side -> list
        c=sum(A(*p) for p in P)/len(P); n=len(P); N=[]; H=holes or {}
        for i in range(n): d=unit(A(*P[(i+1)%n])-A(*P[i])); o=A(d[1],-d[0]); N.append(o if np.dot(o,A(*P[i])-c)>0 else -o)
        T=[th*tan(math.acos(max(-1,min(1,float(np.dot(N[i-1],N[i])))))/2) for i in range(n)]
        for i in range(n):
            if i in skip: continue
            s.panel(P[i],P[(i+1)%n],N[i],th,y0,y1,H.get(i,()),to,ti,0. if (i-1)%n in skip else T[i],0. if (i+1)%n in skip else T[(i+1)%n],m,mi,cap,foot,hit)      # beside a side without a wall the inner face goes right to the end: else there is a slit you look out through
            if frames and H.get(i): s.hood(P[i],P[(i+1)%n],N[i],[h for h in H[i] if h[1]>.4],sill=1)
        return N
def ngon(n,ap,rot,x=0.,z=0.): r=ap/cos(pi/n); return [(x+cos(rot+(k-.5)*2*pi/n)*r,z+sin(rot+(k-.5)*2*pi/n)*r) for k in range(n)]    # its side k looks to rot + k * 360/n
def apart(f):
    def g(m,*a,**k):
        t=Keep('t'); f(t,*a,**k); n=len(m.v); q=lambda p:m.r@A(*p)+m.o; m.v+=[q(p) for p in t.v]; m.n+=[m.r@A(*p) for p in t.n]; m.u+=t.u; m.t+=[i+n for i in t.t]; m.p+=[i+m.k+1 for i in t.p]; m.full+=[(i+m.k+1,q(c),m.r@R_,h) for i,c,R_,h in t.full]; m.k+=t.k+2
        for b in t.b: x,y,z,w=b[6:]; R=A((1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)),(2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)),(2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y))); m.b.append((*q(b[:3]),*b[3:6],*quat(m.r@R)))
        m.lamps+=[(q(l[0]),*l[1:]) for l in t.lamps]; m.marks+=[(*q(c[:3]),*c[3:]) for c in t.marks]
    return g
wagon,tent,campfire,well=(apart(f) for f in(wagon,tent,campfire,well))
def new(n,x=0.,z=0.): m=Keep(n); m.home=(x,z); M.append(m); return m

# ---- a tower of any number of sides: walls, floors, and stairs that wind up inside along the walls ----
class Tower:
    def __init__(t,x,z,n,ap,th,w,rot,y0,rise,floors,first=0,lean=(0,0),top=None):
        # ap: how far its outer sides are from the middle; w: how wide the stairs are; floors: after how many flights there is one; first: the side of the first flight
        t.x,t.z,t.n,t.ap,t.th,t.w,t.rot,t.y0,t.rise,t.floors,t.first,t.lean,t.ri=x,z,n,ap,th,w,rot,y0,rise,floors,first,lean,ap-th; t.r0=t.ri-w; t.l=2*t.r0*tan(pi/n); t.ys=[y0+rise*k for k in floors]; t.top=t.ys[-1]
        assert rise/t.l<.86,('too steep',rise,t.l)
    def sd(t,j): return (t.first+j+(0 if t.n==4 else sum(1 for f in t.floors[:-1] if 0<f<=j)))%t.n       # on which side flight j is. After every floor one side stays free, to step off the stairs; in square towers the next stairs begin a metre later
    def blocked(t,j0,k,h=2.75):                                # does a flight of stairs stand in the way of a door here?
        y=t.y0+j0*t.rise; return any(t.sd(j)==k and t.y0+j*t.rise-.32<y+h and t.y0+(j+1)*t.rise>y-.1 for j in range(t.floors[-1]))
    def settle(t,doors):                                       # begins the stairs on a side where no door is blocked
        fl=[0]+t.floors; bad=lambda f:sum(t.blocked(fl[i],k) for i,q in doors.items() for k,w in q.items() if len(w)<4) if setattr(t,'first',f) is None else 0
        best=min(range(t.n),key=bad); t.first=best; assert not bad(best),('a door is blocked',t.x,t.z,bad(best)); t.door_sides={fl[i]:{k:w[0] for k,w in q.items()} for i,q in doors.items()}
    def dirs(t,k): a=t.rot+k*2*pi/t.n; return A(cos(a),0,sin(a)),A(-sin(a),0,cos(a))
    def at(t,k,r,s,y): o,d=t.dirs(k); return A(t.x,y,t.z)+o*r+d*s
    def side(t,x,z): return int(round((math.atan2(z-t.z,x-t.x)-t.rot)/(2*pi/t.n)))%t.n       # which side looks there
    def flights(t,m,j0=0,j1=None,tile=STONE,rail=1):
        l,h=t.l,t.rise; TH=.32
        for j in range(j0,t.floors[-1] if j1 is None else j1):
            k=t.sd(j); y=t.y0+j*h; o,d=t.dirs(k); N=round(h/.27); P=lambda s,r,q:t.at(k,r,s,q); a_=-l/2+(.95 if t.n==4 and j in t.floors else 0); l_=l/2-a_; assert h/l_<.88,('too steep',t.x,h/l_)
            for i in range(N):
                s0,s1=a_+l_*i/N,a_+l_*(i+1)/N; q0,q1=y+h*i/N,y+h*(i+1)/N; b0,b1=y-TH+h*i/N,y-TH+h*(i+1)/N
                m.poly([P(s0,t.r0,q1),P(s1,t.r0,q1),P(s1,t.ri,q1),P(s0,t.ri,q1)],FLAGS,(0,1,0),2.6); m.poly([P(s0,t.r0,q0),P(s0,t.r0,q1),P(s0,t.ri,q1),P(s0,t.ri,q0)],tile,-d,2.6); m.poly([P(s0,t.r0,b0),P(s0,t.r0,q1),P(s1,t.r0,q1),P(s1,t.r0,b1)],tile,-o,2.6)
            m.poly([P(a_,t.r0,y-TH),P(l/2,t.r0,y+h-TH),P(l/2,t.ri,y+h-TH),P(a_,t.ri,y-TH)],tile,A(0,-1,0)+d*h/l_,2.6)
            L=math.hypot(l_,h); sl=(d*l_+A(0,h,0))/L; nn=unit(np.cross(sl,o)); nn=nn if nn[1]>0 else -nn; m.raw((P(a_,(t.r0+t.ri)/2,y)+P(l/2,(t.r0+t.ri)/2,y+h))/2-nn*.14,(t.w/2,.14,L/2),o,nn)
            g_=.55 if t.n==4 and j in t.floors else .05         # in square towers the way from the floor onto the stairs is narrow: the rail begins two steps later, and the one of the floor ends earlier
            if rail: m.rail(P(a_+g_,t.r0+.06,y+.1+(g_-.05)*h/l_),P(l/2,t.r0+.06,y+h),1.,1.8)
            if j+1 not in t.floors: t.kite(m,k+1,y+h,TH,tile)
    def kite(t,m,k,y,TH=.32,tile=STONE,top=None):                       # the corner between side k-1 and side k
        a=t.rot+(k-.5)*2*pi/t.n; c=lambda r:A(t.x+cos(a)*r/cos(pi/t.n),y,t.z+sin(a)*r/cos(pi/t.n)); Q=[c(t.r0),t.at(k-1,t.ri,t.l/2,y),c(t.ri),t.at(k,t.ri,-t.l/2,y)]
        m.poly(Q,FLAGS if top is None else top,(0,1,0),2.6); m.poly([q-A(0,TH,0) for q in Q],tile,(0,-1,0),2.6); r0,r1=t.r0/cos(pi/t.n),t.ri/cos(pi/t.n)
        if t.n==4: o,d=t.dirs(k%t.n); m.raw(sum(Q)/4-A(0,TH/2,0),(t.w/2,TH/2,t.w/2),o,(0,1,0)); return      # a square corner: a box along its diagonal would stand half a metre high over the last steps, and nobody came up or down
        m.raw(A(t.x+cos(a)*(r0+r1)/2,y-TH/2,t.z+sin(a)*(r0+r1)/2),((r1-r0)/2,TH/2,np.linalg.norm(Q[1]-Q[3])/2*.92),(cos(a),0,sin(a)),(0,1,0))
    def floor(t,m,j,TH=.32,tile=PLANK,under=DARK,rail=1,ledge=0,open_=1):      # the floor after flight j; it stays open over that flight
        y=t.y0+j*t.rise; cuts=[t.sd(j-1-q) for q in range(2 if t.rise<2.6 else 1) if j-1-q not in t.floors or q==0] if j and open_ else []; cut=cuts[0] if cuts else None; last=cuts[-1] if cuts else None; C=ngon(t.n,t.r0,t.rot,t.x,t.z); up=A(0,1,0); ri=t.ri+ledge
        m.poly([(a,y,b) for a,b in C],tile,up,2.6)
        if j: m.poly([(a,y-TH,b) for a,b in C],under,-up,2.6)
        for k in range(t.n):
            o,d=t.dirs(k); w=t.ri*tan(pi/t.n)
            if k not in cuts:
                Q=[t.at(k,t.r0,-t.l/2,y),t.at(k,t.r0,t.l/2,y),t.at(k,t.ri,t.l/2,y),t.at(k,t.ri,-t.l/2,y)]; m.poly(Q,tile,up,2.6)
                if j: m.poly([q-up*TH for q in Q],under,-up,2.6)
            else:
                m.poly([t.at(k,t.r0,-t.l/2,y),t.at(k,t.r0,t.l/2,y),t.at(k,t.r0,t.l/2,y-TH),t.at(k,t.r0,-t.l/2,y-TH)],DARK,o,2.6); 
                if k==last: m.poly([t.at(k,t.r0,-t.l/2,y),t.at(k,t.ri,-t.l/2,y),t.at(k,t.ri,-t.l/2,y-TH),t.at(k,t.r0,-t.l/2,y-TH)],DARK,d,2.6)
                dw=getattr(t,'door_sides',{}).get(j,{}).get(k) if k!=cut else None      # a door on a side where the floor is open over the flight before the last (towers with low steps): a deck leads across to it between two rails, else the way out ends at a railing
                if dw:
                    hw=min(t.l/2,dw+.3); Q=[t.at(k,t.r0,-hw,y),t.at(k,t.r0,hw,y),t.at(k,t.ri,hw,y),t.at(k,t.ri,-hw,y)]; m.poly(Q,tile,up,2.6); m.poly([q-up*.16 for q in Q],under,-up,2.6); [m.poly([t.at(k,t.r0,g*hw,y),t.at(k,t.ri,g*hw,y),t.at(k,t.ri,g*hw,y-.16),t.at(k,t.r0,g*hw,y-.16)],DARK,d*g,2.6) for g in(1,-1)]; m.raw(A(t.x,y-.08,t.z)+o*(t.r0+t.ri)/2,(t.w/2,.08,hw),o,up)
                    if rail: [m.rail(t.at(k,t.r0-.06,g*t.l/2,y),t.at(k,t.r0-.06,g*hw,y),1.05,1.8) for g in(1,-1) if t.l/2-hw>.3]; [m.rail(t.at(k,t.r0,g*(hw-.06),y),t.at(k,t.ri,g*(hw-.06),y),1.05,1.8) for g in(1,-1)]
                if rail:
                    if not dw: m.rail(t.at(k,t.r0-.06,-t.l/2,y),t.at(k,t.r0-.06,t.l/2-(.45 if t.n==4 else 0),y),1.05,1.8)
                    if k==last: m.rail(t.at(k,t.r0,-t.l/2-.06,y),t.at(k,t.ri,-t.l/2-.06,y),1.05,1.8)
            if j and not (len(cuts)>1 and k==cuts[0]): t.kite(m,k,y,TH,under,tile)      # the corners have the floor's own boards, not stone
            elif not j:
                a=t.rot+(k-.5)*2*pi/t.n; c=lambda r:A(t.x+cos(a)*r/cos(pi/t.n),y,t.z+sin(a)*r/cos(pi/t.n)); m.poly([c(t.r0),t.at(k-1,t.ri,t.l/2,y),c(t.ri),t.at(k,t.ri,-t.l/2,y)],tile,up,2.6)
            if k<t.n/2 or t.n%2:                               # boxes across, one for every pair of sides
                e=(k+t.n//2)%t.n; r1=t.r0 if k==cut else t.ri; r2=(t.r0 if e==cut else t.ri) if t.n%2==0 else 0; 
                if (t.n==4 or len(cuts)>1) and cuts: r1=r2=t.r0; w=t.r0*tan(pi/t.n)
                m.raw(A(t.x,y-.16,t.z)+o*(r1-r2)/2,((r1+r2)/2,.16,w),o,up)
            if (t.n==4 or len(cuts)>1) and cuts and k not in cuts: m.raw(A(t.x,y-.16,t.z)+o*(t.r0+t.ri)/2,(t.w/2,.16,t.ri*tan(pi/t.n)),o,up)
    def walls(t,m,j0,j1,doors={},wins=(),to=STONE,ti=None,mt=3.,slits=1,ap=None,cap=0,y0=None,y1=None,fill='w',frames=1):     # from the floor after flight j0 up to the one after j1. doors: side -> (half width, height, how round, bottom)
        lo=t.y0+j0*t.rise if y0 is None else y0; hi=t.y0+j1*t.rise if y1 is None else y1; H={}; base=t.y0+j0*t.rise
        for k,q in doors.items(): w,h,ro=q[:3]; b=q[3] if len(q)>3 else 0; H.setdefault(k,[]).append((0,w,base+b,base+b+h,ro,''))
        for k in wins:
            if not any(t.sd(j)==k for j in range(j0,j1) if t.y0+j*t.rise<base+3.6) and k not in H: H.setdefault(k,[]).append((0,.75 if t.l>3.4 else .5,base+1.15,base+3.35,.7,fill))
        if slits:
            for j in range(j0,j1):
                k=t.sd(j); b=t.y0+(j+.5)*t.rise+.95
                if b+1.7<hi-.2 and k not in H: H.setdefault(k,[]).append((0,.24,b,b+1.6,.2,''))
        L=2*(ap or t.ap)*tan(pi/t.n); H={k:[(L/2+q[0],)+q[1:] for q in v] for k,v in H.items()}
        m.ring(ngon(t.n,ap or t.ap,t.rot,t.x,t.z),t.th+((ap or t.ap)-t.ap),lo,hi,H,to,ti,mt,3.,cap,frames)
    def band(t,m,y,h=.35,deep=.18,tile=PLASTER,ap=None):       # a row of stones that stands out a little
        ap=ap or t.ap; P=ngon(t.n,ap-.05,t.rot,t.x,t.z); Q=ngon(t.n,ap+deep,t.rot,t.x,t.z); up=A(0,1,0)
        for k in range(t.n):
            o,d=t.dirs(k); a,b,c,e=P[k],P[(k+1)%t.n],Q[(k+1)%t.n],Q[k]; m.poly([(e[0],y,e[1]),(c[0],y,c[1]),(c[0],y+h,c[1]),(e[0],y+h,e[1])],tile,o,2.)
            m.poly([(a[0],y,a[1]),(b[0],y,b[1]),(c[0],y,c[1]),(e[0],y,e[1])],tile,-up,2.)
            ch=min(deep,.3)*1.1; m.poly([(a[0],y+h+ch,a[1]),(b[0],y+h+ch,b[1]),(c[0],y+h,c[1]),(e[0],y+h,e[1])],tile,o+up,2.)      # its top slopes back to the wall: a flat ledge so narrow showed the picture in thin streaks
    def spire(t,m,y,ap,high,tile=SLATE,gone=(),steps=1,hit=1): # a pointed roof
        gone=()
        P=ngon(t.n,ap,t.rot,t.x,t.z); T=A(t.x,y+high,t.z)
        for k in range(t.n):
            a,b=A(P[k][0],y,P[k][1]),A(P[(k+1)%t.n][0],y,P[(k+1)%t.n][1]); f=lambda p,q:p+(T-p)*q; o,d=t.dirs(k); nn=o*high+A(0,ap,0); dn=-unit(nn)*.16
            for q0,q1 in((0,.34),(.34,.68),(.68,1)):
                if (k,round(q0*3)) in gone: 
                    for z in np.linspace(.2,.8,3): p=a+(b-a)*z; m.log(f(p,q0),f(p,q1),.07,DARK,4,0,ends=0)
                    continue
                Q=[f(a,q0),f(b,q0),f(b,q1),f(a,q1)] if q1<1 else [f(a,q0),f(b,q0),T]; m.poly(Q,tile,nn,2.6); m.poly([p+dn for p in Q],DARK,-nn,2.6)
            m.poly([a,b,b+dn,a+dn],DARK,o-A(0,1,0),2.6); m.log(a+dn*.4,T,.09,DARK,5,0,4.,.05,0)
            if hit and k<(t.n+1)//2: pass
        if hit:
            for i in range(4): r=ap*(1-(i+.5)/4)*.92; [m.raw((t.x,y+high*(i+.5)/4,t.z),(r,high/8,r*tan(pi/t.n)*1.),t.dirs(k)[0],(0,1,0)) for k in range((t.n+1)//2)]
        m.log(T-A(0,.5,0),T+A(0,1.8,0),.07,METAL,5,0); m.box(T+A(.28,1.45,0),(.3,.15,.015),METAL,hit=0,m=1.); m.log(T+A(0,1.45,0),T+A(-.5,1.45,0),.03,METAL,4,0,1.,.004)      # a wind vane
    def merlons(t,m,y,ap,th=.6,low=1.05,high=2.05,gaps=(),to=STONE,per=1.9):      # low wall and teeth with little slate roofs
        P=ngon(t.n,ap,t.rot,t.x,t.z); e=th*tan(pi/t.n)
        for k in range(t.n):
            if k in gaps: continue
            teeth(m,P[k],P[(k+1)%t.n],t.dirs(k)[0][[0,2]],y,th,low,high,to,per,(0 if (k-1)%t.n in gaps else e,0 if (k+1)%t.n in gaps else e))
def teeth(m,a,b,out,y,th=.6,low=1.05,high=2.05,tile=STONE,per=1.9,e=(0,0),hit=1):
    a_,b_=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b_-a_); d=(b_-a_)/L; o=unit(A(out[0],0,out[1])); up=A(0,1,0); n=max(1,round(L/per/2)); st=L/n
    m.panel(a,b,out,th,y,y+low,(),tile,None,e[0],e[1],2.4,cap=1,sides=(not e[0],not e[1]),hit=hit)
    for i in range(n):
        c=a_+d*(st*(i+.5))-o*th/2+up*(y+low); w=st*.27; h=high-low
        for g in(1,-1): m.poly([c+o*g*th/2-d*w,c+o*g*th/2+d*w,c+o*g*th/2+d*w+up*h,c+o*g*th/2-d*w+up*h],tile,o*g,2.4); m.poly([c+d*g*w-o*th/2,c+d*g*w+o*th/2,c+d*g*w+o*th/2+up*h,c+d*g*w+up*(h+.34),c+d*g*w-o*th/2+up*h],tile,d*g,2.4)
        for g in(1,-1): r=o*g*(th/2+.12); m.plate([c+up*(h+.4)-d*(w+.1),c+up*(h+.4)+d*(w+.1),c+up*(h-.02)+d*(w+.1)+r,c+up*(h-.02)-d*(w+.1)+r],.07,SLATE,DARK,DARK,1.6,no=(0,))

def water(m,x,y,z,r,rz=None,n=12):                             # still water: round, or with rz a rectangle
    Q=[(x+cos(-2*pi*k/n)*r,z+sin(-2*pi*k/n)*r) for k in range(n)] if rz is None else [(x-r,z-rz),(x-r,z+rz),(x+r,z+rz),(x+r,z-rz)]
    m.face([(a,y,b) for a,b in Q],[(.36+.36*(a-x+r)/2/r,.87+.12*(b-z+(rz or r))/2/(rz or r)) for a,b in Q],METAL)
# ==== what people have left behind. Everything stands on y = 0 of its own little frame, and looks to +z ====
def slabbox(m,c,h,tile,yaw=0,hit=0,k=1.6,skip='y-'): m.box(c,h,tile,(0,yaw,0),hit,k,skip=skip)
def candle(m,x,y,z,h=.16,lit=1): m.kit('candle' if lit else 'candle0',x,y,z,(x*211+z*97)%360,(1.5,h/.2,1.5))      # with a real flame: it was a small glowing block
def chair(m,x,z,turn=0,fallen=0,arms=0):
    fallen=0
    with m.sub(x,.23 if fallen else 0,z,turn):
        r0=m.r; m.r=m.r@euler(-90 if fallen else 0)
        m.kit('chair')
        if arms: [m.box((a*.23,.68,0),(.03,.02,.2),DARK,hit=0) for a in(1,-1)]; m.box((0,1.15,-.2),(.24,.16,.02),FLAG,hit=0,m=1.)
        m.r=r0
def stool(m,x,z): m.kit('stool',x,0,z,(x*77+z*31)%360)
def mug(m,x,y,z,k=0): m.kit('mug',x,y,z,k*70,tiles={'PLANK':['METAL','PLANK','DARK'][k%3]})
def plate_(m,x,y,z): m.kit('plate',x,y,z)
def longtable(m,L,w=.55,seats=1,r=None,laid=.6):
    m.box((0,.78,0),(L,.045,w),PLANK,m=2.2); n=max(2,round(L/1.5)); r=r or rnd(1)
    for i in range(n): x=-L+.4+(2*L-.8)*i/(n-1); m.box((x,.37,0),(.05,.365,w*.55),DARK,hit=0,skip='y+y-'); m.box((x,.05,0),(.07,.05,w*.85),DARK,hit=0,skip='y-')
    m.box((0,.3,0),(L-.45,.035,.05),DARK,hit=0)
    if seats: [(m.box((0,.43,g*(w+.42)),(L-.15,.03,.15),PLANK,m=2.),[m.box((x,.2,g*(w+.42)),(.035,.2,.12),DARK,hit=0,skip='y+y-') for x in(-L+.5,0,L-.5)]) for g in(1,-1)]
    for i in range(int(L*2)):
        if r.random()<laid: x=-L+.35+i*(2*L-.7)/max(1,int(L*2)-1); g=1 if i%2 else -1; plate_(m,x,.825,g*w*.55) if r.random()<.6 else None; mug(m,x+.2,.825,g*w*.5,i)
def chandelier(m,x,y,z,R=1.1,up=3.,lit=.7,r=None,n=10):       # an iron wheel full of candles on a chain
    r=r or rnd(3); P=[A(x+cos(k*2*pi/n)*R,y,z+sin(k*2*pi/n)*R) for k in range(n)]
    for k in range(n): m.log(P[k],P[(k+1)%n],.045,METAL,5,0,2.,ends=0); m.log(P[k]+A(0,.04,0),P[k]+A(0,.07,0),.075,METAL,6,0,1.); candle(m,P[k][0],y+.07,P[k][2],U(r,.08,.2),r.random()<lit)
    for k in range(0,n,2 if n%4 else n//4): m.log(P[k],(x,y,z),.03,METAL,4,0,2.,ends=0)
    [m.log(P[k],(x,y+R*.9,z),.015,METAL,4,0,2.,ends=0) for k in range(0,n,max(1,n//3))]; m.log((x,y-.12,z),(x,y+.1,z),.1,METAL,7,0,1.)
    if up: m.log((x,y+R*.9,z),(x,y+up,z),.025,METAL,4,0,2.,ends=0)
    m.solid((x,y,z),(R*.75,.08,R*.75))
def fireplace(m,w=1.3,h=1.9,deep=.75,hood=3.2,lit=1,top=None): # stands against the wall at its back, z = 0
    for g in(1,-1): m.box((g*(w+.28),h/2,deep/2),(.28,h/2,deep/2),STONE,m=1.8,up=1,skip='y-z-')
    m.box((0,h+.22,deep/2+.06),(w+.66,.22,deep/2+.06),PLASTER,m=1.6,skip='z-'); m.poly([(-w,0,.03),(w,0,.03),(w,h,.03),(-w,h,.03)],STONE,(0,0,1),2.)
    y0,y1=h+.44,h+.44+hood; a,b=w+.4,w*.5; P=[(-a,y0,deep),(a,y0,deep),(b,y1,.3),(-b,y1,.3)]; m.poly(P,PLASTER,(0,deep-.3,hood),2.2); [m.poly([(g*a,y0,0),(g*a,y0,deep),(g*b,y1,.3),(g*b,y1,0)],PLASTER,(hood,a-b,0) if g>0 else (-hood,a-b,0),2.2) for g in(1,-1)]
    if top: m.box((0,(y1+top)/2,.15),(b,(top-y1)/2,.15),PLASTER,m=2.2,up=1,skip='y-z-')
    m.solid((0,h+.44+hood*.4,deep*.3),(w*.8,hood*.45,deep*.3)); m.box((0,.05,deep*.8),(w+.6,.05,deep*.8+.25),FLAGS,m=1.8,skip='y-z-')
    for g in(1,-1): m.box((g*w*.55,.22,deep*.5),(.03,.12,.28),METAL,hit=0,skip='y-')
    if lit: m.kit('hearth',0,.1,deep*.5,8,(w*1.25,min(1.05,h*.5),min(.9,deep*.9)))      # wood, embers and flames: it was a glowing slab with three blocks
    else: [m.log((-w*.75,.14+.03*q,deep*.35+.13*q),(w*.75,.14+.05*(q%2),deep*.4+.11*q),.085,LOG,7,0) for q in range(3)]      # cold: only the wood lies there
def bed1(m,x,z,turn=0,k=0,wide=.5):                            # one bed, 2 m along z, its head at -z. k: made, left open, or bare
    if k<2:
        with m.sub(x,0,z,turn): m.solid((0,.27,0),(wide,.09,1.)); m.kit('bed',0,0,0,-90,(.95,1.,wide/.5))
        return
    with m.sub(x,0,z,turn):
        m.box((0,.27,0),(wide,.09,1.),DARK,m=1.8); [m.box((a*(wide-.05),.09,b*.93),(.05,.09,.05),DARK,hit=0,skip='y+y-') for a in(1,-1) for b in(1,-1)]; m.box((0,.62,-1.03),(wide+.03,.62,.035),PLANK,hit=0,m=1.6,skip='y-'); m.box((0,.33,1.03),(wide+.03,.33,.035),PLANK,hit=0,m=1.6,skip='y-')
        m.box((0,.43,0),(wide-.04,.07,.96),CANVAS,hit=0,skip='y-')
        if k<2: m.box((0,.54,-.75),(wide*.62,.05,.16),CANVAS,(8,0,0),0)
        if k==0: m.box((0,.485,.25),(wide+.015,.06,.72),FLAG,hit=0,m=1.4,skip='y-')
        if k==1: m.box((.12,.5,.5),(wide*.9,.06,.42),FLAG,(0,14,3),0,1.4)
def chest(m,x,z,turn=0,open_=0,w=.45):
    with m.sub(x,0,z,turn):
        if not open_: m.solid((0,.26,0),(w,.26,.26)); m.kit('chest',scale=(w/.45,1,1)); return
        m.box((0,.2,0),(w,.2,.26),PLANK,m=1.6,skip='y-'+('y+' if open_ else '')); [m.box((a*w*.7,.2,0),(.035,.205,.27),METAL,hit=0,skip='y-') for a in(1,-1)]; R=euler(-62 if open_ else 0); c=A(0,.4,-.26)+R@A(0,.06,.26); m.box(c,(w+.01,.06,.27),DARK,(-62 if open_ else 0,0,0),0,1.6,skip='' if open_ else 'y-')
        if open_: m.box((0,.33,0),(w-.03,.03,.22),CANVAS,hit=0,skip='y-')
def wardrobe(m,x,z,turn=0,ajar=0):
    with m.sub(x,0,z,turn):
        m.box((0,1.05,0),(.62,1.05,.3),DARK,m=1.8,up=1,skip='y-'); m.box((0,2.14,0),(.7,.05,.36),PLANK,hit=0); m.box((-.31,1.05,.32),(.28,.93,.022),PLANK,hit=0,m=1.6,up=1); m.box((.31,1.05,.32),(.28,.93,.022),PLANK,hit=0,m=1.6,up=1) if not ajar else m.box((.62,1.05,.58),(.022,.93,.28),PLANK,hit=0,m=1.6,up=1); m.box((-.07,1.05,.35),(.015,.06,.015),METAL,hit=0)
def desk(m,x,z,turn=0,k=0):
    with m.sub(x,0,z,turn): m.box((0,.76,0),(.75,.03,.4),PLANK,m=1.8); [m.box((a*.6,.365,0),(.12,.365,.35),DARK,hit=0,m=1.4,skip='y+y-') for a in(1,-1)]; m.box((.1,.796,.05),(.24,.005,.17),PAPER,(0,12+k*20,0),0,0,skip='y-'); m.box((-.4,.82,-.1),(.13,.03,.1),[FLAG,DARK,METAL][k%3],(0,25,0),0,.8,skip='y-'); candle(m,.55,.79,-.2,.18,k%2==0); m.log((.45,.79,.12),(.45,.84,.12),.03,METAL,6,0,1.)
def washstand(m,x,z,turn=0):
    with m.sub(x,0,z,turn): m.table(0,0,.35,.25,.75); m.log((0,.8,0),(0,.92,0),.13,METAL,9,0,1.,.2)
def bookcase(m,x,z,turn=0,w=1.1,h=2.6,k=0,ladder_=0):          # deep, dark, with a few gaps
    with m.sub(x,0,z,turn):
        m.box((0,h/2,-.17),(w,h/2,.025),DARK,hit=0,m=1.8,up=1,skip='y-z-'); m.solid((0,h/2,0),(w,h/2,.2)); [m.box((a*(w-.03),h/2,.02),(.03,h/2,.17),DARK,hit=0,m=1.8,up=1,skip='y-') for a in(1,-1)]; n=max(2,round(h/.62)); q=h/n
        for i in range(n+1): m.box((0,max(.03,q*i-.02),.02),(w-.06,.025,.17),PLANK,hit=0,skip='y-' if i==0 else '')
        for i in range(n):
            gap=(k*7+i*5)%4==0; a=-w+.08; b=w-.08-(w*.7 if gap else 0); m.sheet((a,q*i+.02,.1),(b-a,0,0),(0,q*.8,0),BOOKS,1.05,(0,0,1),.58); m.sheet((a,q*i+.02+q*.8,-.1),(b-a,0,0),(0,0,.2),DARK,1.,(0,1,0))
            if gap: m.box((b+.02,q*i+.03+q*.33,.02),(.035,q*.34,.09),FLAG,(0,0,-16),0,.8)
        m.box((0,h+.05,.02),(w+.06,.05,.22),PLANK,hit=0)
        if ladder_: [m.log((ladder_+a*.22,0,.75),(ladder_+a*.22,h,.24),.025,PLANK,4,0) for a in(1,-1)]; [m.log((ladder_-.22,h*j/8,.75-.51*j/8),(ladder_+.22,h*j/8,.75-.51*j/8),.02,PLANK,4,0,ends=0) for j in range(1,8)]
def kegs(m,x,z,turn=0,n=3,rows=1):                             # barrels that lie on a rack
    with m.sub(x,0,z,turn):
        for j in range(rows):
            for i in range(n-j):
                X=(i-(n-1-j)/2)*.95; Y=.52+j*.72; 
                for a,b,p,q in((-.5,0,.82,1),(0,.5,1,.82)): m.log((X,Y,a),(X,Y,b),.42*p,PLANK,10,0,2.,.42*q)
                for q,g in((-.4,.87),(-.12,.99),(.12,.99),(.4,.87)): m.log((X,Y,q-.03),(X,Y,q+.03),.42*g+.015,METAL,10,0,ends=0)
                if j==0: m.log((X,.3,.5),(X,.3,.62),.03,METAL,5,0)
        [m.box((0,.07,g*.3),(n*.48,.07,.06),DARK,hit=0,skip='y-') for g in(1,-1)]; m.solid((0,.45+.4*(rows-1),0),(n*.47,.45+.4*(rows-1),.48))
def pots(m,x,y,z,n=5,turn=0):                                 # pans on hooks under a bar
    with m.sub(x,y,z,turn): m.log((-n*.2,0,0),(n*.2,0,0),.025,METAL,5,0); [(m.log((u,0,0),(u,-.25-.08*(i%3),0),.012,METAL,4,0,ends=0),m.log((u,-.42-.08*(i%3),0),(u,-.25-.08*(i%3),0),.12+.03*(i%2),METAL,8,0,1.,.15)) for i,u in enumerate(np.linspace(-n*.18,n*.18,n))]
def cauldron(m,x,y,z,r=.42): m.log((x,y,z),(x,y+r*.6,z),r*.72,METAL,11,1,3.,r); m.log((x,y+r*.6,z),(x,y+r*1.15,z),r,METAL,11,0,3.,r*.86); m.log((x,y+r*1.12,z),(x,y+r*1.17,z),r*.92,METAL,11,0,3.)
def rug(m,x,z,hx,hz,turn=0,tile=FLAG): m.box((x,.012,z),(hx,.012,hz),tile,(0,turn,0),0,1.5,skip='y-')
def sacks(m,x,z,turn=0,n=3):
    with m.sub(x,0,z,turn): [m.log((i*.5-.5,0,.05*(i%2)),(i*.5-.45,.62,-.06),.26,CANVAS,7,0,1.4,.12) for i in range(n)]; m.solid((0,.3,0),(n*.25,.3,.25))
def pictureframe(m,x,y,z,w,h,turn=0,tile=PAPER,tilt=0): tilt=0; m.box((x,y,z),(w+.06,h+.06,.02),DARK,(0,turn,tilt),0,1.6); R=euler(0,turn); m.box(A(x,y,z)+R@A(0,0,.022),(w,h,.012),tile,(0,turn,tilt),0,0,up=1)
def drape(m,x,y,z,w,h,turn=0,tile=FLAG,rod=1,torn=0):          # cloth that hangs in folds
    with m.sub(x,y,z,turn):
        if rod: m.log((-w-.12,.03,0),(w+.12,.03,0),.03,DARK,5,0)
        n=max(3,round(w*2/.28)); 
        for i in range(n):
            u0,u1=-w+2*w*i/n,-w+2*w*(i+1)/n; z0,z1=(.05 if i%2 else -.05),(-.05 if i%2 else .05); l=h*(1-torn*((i*5)%3)*.22); p,q=A(u0,0,z0),A(u1,0,z1); nn=np.cross(q-p,A(0,1,0)); nn=nn if nn[2]>0 else -nn
            for g in(1,-1): m.sheet(p-A(0,l,0),q-p,A(0,l,0),tile,1.3,nn*g)
def lampstand(m,x,z,h=1.5): m.log((x,.03,z),(x,h,z),.03,METAL,5,0,ends=0); m.log((x,0,z),(x,.04,z),.2,METAL,8,0,1.,.12); m.log((x,h,z),(x,h+.05,z),.13,METAL,8,0,1.); candle(m,x,h+.05,z,.2)
def wallamp(m,x,y,z,turn=0):                                   # an arm with a lantern at a wall; it looks to +z
    with m.sub(x,y,z,turn): m.box((0,.05,.03),(.07,.2,.03),METAL,hit=0,m=1.,skip='z-'); m.log((0,.12,.05),(0,.24,.42),.022,METAL,5,0); m.kit('lantern',0,-.19,.42)      # a real lantern hangs on the arm
def rubble(m,r,x,z,R,n,y=0.): pass                              # nothing lies around any more: it looked like a mistake
def broken_planks(m,r,x,z,n=5): pass

# ==== layout 1: Greywatch. Everything is given in places of the map; every model has its own middle ====
FACTS=pickle.load(open(sys.argv[1],'rb')); SHE=FACTS['female']['resources.assets/FemaleMulti/Path'][:,[0,2]]
CIRC=([],[])                                                    # circles that titans walk around, per layout
def ring_of(l,x,z,r): CIRC[l].append((float(x),float(z),float(r),70.))
def row_of(l,a,b,r):                                            # a wall for titans
    n=max(1,math.ceil(math.hypot(b[0]-a[0],b[1]-a[1])/(r*1.15)))
    for i in range(n+1): ring_of(l,a[0]+(b[0]-a[0])*i/n,a[1]+(b[1]-a[1])*i/n,r)
RISE=(65.08-.16)/18; W=.16+3*RISE                                # the walls are as high as three flights of stairs
V=[(0.,121.),(51.,196.),(134.,158.),(114.,51.),(20.,44.)]        # the five corners
def way_to(a,b): return math.atan2(b[1]-a[1],b[0]-a[0])
def rnd(k): return np.random.default_rng(k)

# ---- things made of stone and iron that are used in many places ----
def stonestairs(m,a,b,w,y0,y1,side,base=None,tile=STONE):       # solid steps from a up to b (x, z of their middle line); side: walls at 1 left, 2 right, 3 both
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); d=(b-a)/L; r=np.cross(A(0,1,0),d); N=round((y1-y0)/.26); h=(y1-y0)/N; g=y0 if base is None else base; up=A(0,1,0); assert (y1-y0)/L<.86
    for i in range(N):
        p,q=a+d*L*i/N,a+d*L*(i+1)/N; t=y0+h*(i+1); m.poly([p-r*w+up*t,q-r*w+up*t,q+r*w+up*t,p+r*w+up*t],FLAGS,up,2.6); m.poly([p-r*w+up*(t-h),p-r*w+up*t,p+r*w+up*t,p+r*w+up*(t-h)],tile,-d,2.6)
        for k,s_ in((1,-1),(2,1)):
            if side&k: m.poly([p+r*w*s_+up*g,q+r*w*s_+up*g,q+r*w*s_+up*t,p+r*w*s_+up*t],tile,r*s_,2.6)
    sl=unit(d*L+up*(y1-y0)); nn=np.cross(sl,r); nn=nn if nn[1]>0 else -nn; m.raw((a+b)/2+up*(y0+y1)/2-nn*.15+up*.06,(w,.15,math.hypot(L,y1-y0)/2),r,nn)
    for i in range(3): q=y0+(y1-y0)*(i+.35)/3; m.raw(a+d*L*(i+1.2)/3+up*(g+(q-g)/2),(L/6,(q-g)/2,w*.96),d,up) if q-g>.4 and i<2 else None
def pier(m,x,z,hx,hz,y0,y1,yaw=0,tile=STONE,cap=SLATE,m_=2.6,hit=1): # a square pillar with a slanted slate on top
    R=euler(0,yaw); m.box((x,(y0+y1)/2,z),(hx,(y1-y0)/2,hz),tile,(0,yaw,0),hit,m_,1,skip='y-'); f=lambda a,b,c:A(x,y1+b,z)+R@A(a*(hx+.12),0,c*(hz+.12))
    if cap is not None: m.box((x,y1+.1,z),(hx+.12,.1,hz+.12),PLASTER,(0,yaw,0),0,1.6); T=A(x,y1+.2+min(hx,hz)*1.3,z); C=[f(-1,.2,-1),f(1,.2,-1),f(1,.2,1),f(-1,.2,1)]; [m.poly([C[i],C[(i+1)%4],T],cap,((C[i]+C[(i+1)%4])/2-A(x,y1+.2,z))*A(1,0,1)+A(0,.6*hx,0),1.8) for i in range(4)]
def flying(m,p,q,y0,y1,w=.4,n=6):                              # half an arch that holds a wall: from p (x, z) at the height y0 up to the wall q at y1
    p,q=A(p[0],0,p[1]),A(q[0],0,q[1]); d=unit(q-p); s_=np.cross(A(0,1,0),d); L=np.linalg.norm(q-p); up=A(0,1,0); top=lambda t:y0+1.+(y1-y0)*t; low=lambda t:y0-1.4+(y1-y0+1.2)*math.sin(t*pi/2)
    for i in range(n):
        t0,t1=i/n,(i+1)/n; a,b=p+d*L*t0,p+d*L*t1; Q=[a+up*low(t0),b+up*low(t1),b+up*top(t1),a+up*top(t0)]
        for g in(1,-1): m.poly([v+s_*w*g for v in Q],STONE,s_*g,2.2)
        m.poly([Q[3]-s_*(w+.1),Q[2]-s_*(w+.1),Q[2]+s_*(w+.1),Q[3]+s_*(w+.1)],SLATE,up*L-d*(y1-y0),2.); m.poly([Q[0]-s_*w,Q[1]-s_*w,Q[1]+s_*w,Q[0]+s_*w],STONE,d*(low(t1)-low(t0))-up*L/n,2.2)
        for g in(1,-1): m.poly([Q[3]+s_*(w+.1)*g-up*.14,Q[2]+s_*(w+.1)*g-up*.14,Q[2]+s_*(w+.1)*g,Q[3]+s_*(w+.1)*g],SLATE,s_*g,2.)
    e=unit(q-p+up*(y1-y0)); nn=unit(np.cross(s_,e)); nn=nn if nn[1]>0 else -nn; m.raw((p+q)/2+up*((y0+y1)/2+.45),(w,.5,math.hypot(L,y1-y0)/2),s_,nn)
def roof(m,x0,x1,z0,z1,y,rise,over=.7,tile=SLATE,gone=(),under=DARK,cols=1,hit=1,th=.2,ends=0,etile=PLASTER,eth=.5): # a roof with its ridge along x, seen from its own middle; gone: (side, bay) without slates; ends: walls under it at both ends
    gone=()                                                     # all roofs are whole
    zm,hz=(z0+z1)/2,(z1-z0)/2; X=[x0-over+(x1-x0+2*over)*i/cols for i in range(cols+1)]; k=rise/hz
    for g in(1,-1):
        for i in range(cols):
            a,b=X[i],X[i+1]; e=y-over*k; Q=[(a,e,zm+g*(hz+over)),(b,e,zm+g*(hz+over)),(b,y+rise,zm),(a,y+rise,zm)]; n=A(0,hz,g*rise)
            if (g,i) in gone:
                for q in np.linspace(.12,.88,4): x=a+(b-a)*q; m.log((x,e,zm+g*(hz+over)),(x,y+rise,zm),.07,DARK,4,0,ends=0)
                for q in(.25,.6): m.log((a,e+(y+rise-e)*q+.1,zm+g*(hz+over)*(1-q)),(b,e+(y+rise-e)*q+.1,zm+g*(hz+over)*(1-q)),.05,DARK,4,0,ends=0)
                m.poly([Q[0],(b,e,zm+g*(hz+over)),(b,e+(y+rise-e)*.3,zm+g*(hz+over)*.7),((a+b)/2,e+(y+rise-e)*.18,zm+g*(hz+over)*.82),(a,e+(y+rise-e)*.42,zm+g*(hz+over)*.58)][:3],tile,n,2.6); continue
            m.poly(Q,tile,n,2.6); nn=unit(n)*th; m.poly([A(*p)-nn for p in Q],under,-n,2.6); m.poly([A(*Q[0]),A(*Q[1]),A(*Q[1])-nn,A(*Q[0])-nn],DARK,(0,-hz,g*rise),2.6)
            for s_,j in((-1,0),(1,1)):
                if (i==0 and s_<0) or (i==cols-1 and s_>0) or (g,i+s_) in gone: p,q=A(*Q[j]),A(*Q[3-j]); m.poly([p,q,q-nn,p-nn],DARK,(s_,0,0),2.6)
            if hit: m.raw((A(*Q[0])+A(*Q[2]))/2-nn/2,((b-a)/2,th/2,math.hypot(hz+over,rise+over*k)/2),(1,0,0),n)
    m.log((x0-over-.05,y+rise+.02,zm),(x1+over+.05,y+rise+.02,zm),.2,DARK,6,0,1.6)      # the ridge: dark, as wide as both slopes are thick. A light one looked like a slit between them
    if ends:
        for x,s_ in((x0,-1),(x1,1)):
            if not ends&(1 if s_<0 else 2): continue
            for q,g in((0,1),(eth,-1)): m.poly([(x-s_*q,y,z0),(x-s_*q,y,z1),(x-s_*q,y+rise-.12,zm)],etile,(s_*g,0,0),3.)
            for i in range(3): m.raw((x-s_*eth/2,y+rise*(i+.5)/3,zm),(hz*(1-(i+.5)/3),rise/6,eth/2),(0,0,1),(0,1,0))
def truss(m,x,z0,z1,y,rise,post=1,r=.14):                      # beams under a roof, across
    zm=(z0+z1)/2; m.log((x,y,z0),(x,y,z1),r,DARK,6,0,ends=0); m.solid((x,y,zm),(r,r,(z1-z0)/2))
    if post: m.log((x,y,zm),(x,y+rise-.25,zm),r*.8,DARK,5,0,ends=0)
    for g in(1,-1): h=(z1-z0)/2; m.log((x,y+.1,zm+g*h*.45),(x,y+rise*.55,zm+g*h*.05),r*.6,DARK,5,0,ends=0) if post else None; m.log((x,y,zm+g*(h-.15)),(x,y+rise-.2,zm),r*.8,DARK,5,0,ends=0)
def reach(t,P,d,out,s_,sg):                                    # where a line along the wall comes to the middle of the wall of a tower
    if t is None: return 0.
    c=A(t.x,t.z) if not isinstance(t,tuple) else A(*t[1:]); t=t if not isinstance(t,tuple) else t[0]; Q=ngon(t.n,t.ap-t.th*.5,t.rot,*c); o=A(*P)+out*s_; best=None
    for i in range(t.n):
        a,b=A(*Q[i]),A(*Q[(i+1)%t.n]); e=b-a; D=d[0]*-e[1]+d[1]*e[0]
        if abs(D)<1e-9: continue
        w=a-o; u=(w[0]*-e[1]+w[1]*e[0])/D; v=(d[0]*w[1]-d[1]*w[0])/D
        if -1e-6<=v<=1+1e-6 and (best is None or u*sg>best*sg): best=u
    return best
WALLSTAIRS={'wall5':(46.,66.),'wall2':(8.,28.)}                 # stairs stand against the inside of these walls, from where to where along them (see wallstairs): no arches behind them, and no railing where they come up
def curtain(name,p,q,t0,t1,doors=(),rails=.75,seed=1,W=W):      # a piece of the great wall between two towers. doors: how far from p, half width, height
    x,z=(p[0]+q[0])/2,(p[1]+q[1])/2; m=new(name,x,z); r=rnd(seed); d=unit(A(q[0]-p[0],0,q[1]-p[1])); out=A(d[2],0,-d[0]); out=out if np.dot(out,A(x-70,0,z-112))>0 else -out; o2=out[[0,2]]; d2=d[[0,2]]; P=A(*p); up=A(0,1,0); T=W-.03
    lo=lambda s_:reach(t0,p,d2,o2,s_,1); hi=lambda s_:reach(t1,p,d2,o2,s_,-1); pt=lambda u,s_,y:A(P[0],y,P[1])+d*u+out*s_; at=lambda u,s_:P+d2*u+o2*s_
    l0,l1=lo(2),hi(2); a,b=at(l0,2),at(l1,2); H=[(u-l0,w,0.02,h,min(w,1.6),'') for u,w,h in doors]; m.panel(a,b,o2,4,-.3,W-.12,H,cap=0,m=3.6,e0=lo(-2)-l0,e1=l1-hi(-2)); m.hood(a,b,o2,H,.4,.16)
    m.poly([pt(lo(2.25),2.25,T),pt(hi(2.25),2.25,T),pt(hi(-3),-3,T),pt(lo(-3),-3,T)],FLAGS,up,3.); u0,u1=max(lo(2),lo(-3)),min(hi(2),hi(-3)); m.raw(pt((u0+u1)/2,-2.45,T-.2),((u1-u0)/2,.2,.55),d,up); m.raw(pt((lo(0)+hi(0))/2,0,T-.2),((hi(0)-lo(0))/2,.2,1.9),d,up)
    E=sorted((u-w-.5,u+w+.5) for u,w,h in doors); s=lo(2.7); e_=hi(2.7)                                 # its foot gets wider
    for u0,u1 in E+[(e_,e_)]:
        if u0-s>.3: m.poly([pt(s,2.7,-.2),pt(u0,2.7,-.2),pt(u0,2,2.4),pt(s,2,2.4)],STONE,out*2.6+up*.7,3.6); [m.poly([pt(e,2.7,-.2),pt(e,2,-.2),pt(e,2,2.4)],STONE,d*g,3.6) for e,g in((s,-1),(u0,1))]; m.raw(pt((s+u0)/2,2.3,.5),((u0-s)/2,.7,.3),d,up)      # solid: its lower half stood up to 0.6 m in front of the wall's own box
        s=u1
    l2,l3=lo(2.3),hi(2.3); m.slot(pt((l2+l3)/2,2.1,W-.425),d,out,((l3-l2)/2,.175,.1),PLASTER,2.); teeth(m,at(l2,2.25),at(l3,2.25),o2,T,.6,1.05,2.05)
    m.poly([pt(l2,2.25,T),pt(l3,2.25,T),pt(l3,2,W-.4),pt(l2,2,W-.4)],STONE,out-up,2.4)
    l4,l5=lo(-3),hi(-3); L=l5-l4; n=max(1,round(L/7.6)); st=L/n; H=[]                                  # inside: a row of arches carries the way on top
    cuts=[st*i for i in range(n+1)]; st_=WALLSTAIRS.get(name)
    for q in doors:                                          # an arch stands right in front of every door, the door in its middle: that bay is moved there, and the bays beside it share what is left. Else a pier hides half of the way out
        ud=q[0]-l4; a_,b_=max(0.,ud-st/2),min(L,ud+st/2); nl,nr=round(a_/st),round((L-b_)/st); a_,b_=(a_ if nl else 0.),(b_ if nr else L)
        cuts=[a_*i/nl for i in range(nl)]+[a_,b_]+[b_+(L-b_)*i/nr for i in range(1,nr+1)]
    for i,(s0,s1) in enumerate(zip(cuts,cuts[1:])):
        near=[q[0]-l4 for q in doors if s0<=q[0]-l4<=s1]; u=near[0] if near else (s0+s1)/2; w_=min(2.8,min(u-s0,s1-u)-.7)
        if near: assert w_>=[q[1] for q in doors if s0<=q[0]-l4<=s1][0]+.4,('a door of the great wall is not free',name,w_)
        if w_>.8 and not (st_ and l4+u+w_>min(st_)-.4 and l4+u-w_<max(st_)+.4): H.append((u,w_,-.05,W-2.2+.4*sin(i*2.1+seed),w_*.9,''))
    ia,ib=at(l4,-3),at(l5,-3); m.panel(ia,ib,-o2,1.,-.05,W-.12,H,cap=0,m=3.,e0=lo(-2)-l4,e1=l5-hi(-2)); m.hood(ia,ib,-o2,H,.34,.12,sill=0); m.poly([pt(l4,-3,W-.12),pt(l5,-3,W-.12),pt(l5,-3,T),pt(l4,-3,T)],FLAGS,-out,3.)
    for c_ in cuts:                                             # the foot of every pier: solid, nobody walks through it. None where stairs stand
        u=min(max(c_,.6),L-.6)+l4
        if not (st_ and min(st_)-.7<u<max(st_)+.7): m.slot(pt(u,-3.3,1.),d,-out,(.6,1.05,.32),STONE,2.6,1)
    l4,l5=lo(-2.85)+.6,hi(-2.85)-.6; k=max(1,round((l5-l4)/3.2))                                       # an old railing with holes in it
    for i in range(k):
        u0,u1=l4+(l5-l4)*i/k,l4+(l5-l4)*(i+1)/k; top=st_ and (min(st_[1],st_[1]-1.2*(1 if st_[1]>st_[0] else -1))-.3,max(st_[1],st_[1]-1.2*(1 if st_[1]>st_[0] else -1))+.3)      # where the stairs come up, the way is open
        if r.random()<rails and not (top and u0<top[1] and u1>top[0]): m.rail(pt(u0+.08,-2.85,T),pt(u1-.08,-2.85,T),1.05,3.)
    q=pt((lo(0)+hi(0))/2,0,T+.02); m.room(*q,1,name)
    return m

# ---- rooms in towers: things stand only at sides without stairs, holes and doors ----
def at_wall(t,m,j,k,s_=0.,off=0.): o,d=t.dirs(k); p=t.at(k,t.ri-.02-off,s_,t.y0+j*t.rise); return m.sub(*p,math.degrees(math.atan2(-o[0],-o[2])))
def middle(t,m,j,turn=0.): return m.sub(t.x,t.y0+j*t.rise,t.z,turn)
def furnish(t,m,j,doors,L):
    no={k for k,q in doors.items()}; ar=[t.sd(j-1-q) for q in range(2) if j-1-q>=0 and (q==0 or t.rise<2.6)]; free=[k for k in range(t.n) if k not in no and k not in ar and not t.blocked(j,k,2.4)]
    for k,f in zip(free,L):
        with at_wall(t,m,j,k): f(m)
    if len(free)<len(L): print('! only',len(free),'free sides of',len(L),'on floor',j,'of the tower at',round(t.x),round(t.z))
def shelfful(m,w=1.1,h=2.,k=0): m.shelf(0,.24,0,w,h,0,0); [m.log((-w*.8+w*1.6*i/4,.04+h/3*((i+k)%3),.24),(-w*.8+w*1.6*i/4,.28+h/3*((i+k)%3),.24),.1,[ROPE,METAL,CANVAS,PLANK][(i+k)%4],8,0,1.,.075) for i in range(5)]
def coil(m,x,y,z,r=.28,n=3): [m.log((x,y+.075*i,z),(x,y+.075*(i+1)-.01,z),r-.012*i,ROPE,10,0,1.) for i in range(n)]
def coils(m): [coil(m,x,.0,.45,.3,3+k) for k,x in enumerate((-.75,.0,.75))]; m.log((-1.1,1.7,.06),(1.1,1.7,.06),.05,DARK,5,0); [m.log((x,1.72,.14),(x,1.05,.14),.13,ROPE,7,0,1.) for x in(-.7,0,.7)]
def bunk(m): m.at_=None; m.bed(0,.6,0,1)
def stove(m): m.log((0,.12,.62),(0,1.05,.62),.36,METAL,10,1,2.); m.log((0,1.05,.62),(0,1.12,.62),.42,METAL,10,0,2.); [m.log((cos(a)*.26,0,.62+sin(a)*.26),(cos(a)*.26,.14,.62+sin(a)*.26),.03,METAL,4,0) for a in(.8,2.4,4.,5.5)]; m.log((0,1.12,.62),(0,2.7,.62),.085,METAL,7,0,2.); m.log((0,2.66,.7),(0,2.66,.0),.085,METAL,7,0,2.); m.box((0,.5,.97),(.13,.1,.015),GLOW,hit=0,m=0)
def racks(m): m.blades(0,0,.12,0,7)
def maps(m): pictureframe(m,0,1.9,.04,.8,.6,0); m.table(0,.55,.8,.35); m.box((.1,.86,.55),(.4,.008,.26),PAPER,(0,8,0),0,0,skip='y-'); candle(m,-.55,.85,.5)
def boxes(m): m.crate(-.6,0,.6,.42,8); m.crate(.45,0,.55,.36,-14); m.crate(-.55,.84,.6,.3,30)
def drums(m): m.barrel(-.6,0,.5,.36,.95); m.barrel(.25,0,.46,.33,.85)
def bedside(m): bed1(m,-.35,1.12,0,1,.46); m.box((.55,.25,.3),(.25,.25,.24),DARK,hit=0,m=1.2,skip='y-'); candle(m,.55,.5,.3)
def trunks(m): chest(m,-.5,.4,0,1); chest(m,.65,.45,8)
def cupboard(m): wardrobe(m,0,.36,0,1)
def works(m): desk(m,0,.5,0,1); chair(m,0,1.2,180)
def books_(m): bookcase(m,0,.24,0,1.,2.4,2)
def wheel(m,p,ax,r,th=.12,teeth_=16,tile=PLANK,spokes=6):      # a big wooden wheel with teeth
    p,ax=A(*p),unit(A(*ax)); x=unit(np.cross(ax,A(0,1,0) if abs(ax[1])<.9 else A(1,0,0))); y=np.cross(ax,x); f=lambda a,q:p+x*cos(a)*q+y*sin(a)*q; n=max(12,teeth_)
    for i in range(n):
        a,b=2*pi*i/n,2*pi*(i+1)/n
        for g in(1,-1): m.poly([f(a,r*.82)+ax*g*th/2,f(b,r*.82)+ax*g*th/2,f(b,r)+ax*g*th/2,f(a,r)+ax*g*th/2],tile,ax*g,1.6)
        for q,g in((r,1),(r*.82,-1)): m.poly([f(a,q)-ax*th/2,f(b,q)-ax*th/2,f(b,q)+ax*th/2,f(a,q)+ax*th/2],tile,(f(a,1)+f(b,1)-2*p)*g,1.6)
        c=(a+b)/2; m.log(f(c,r-.02),f(c,r+.12),.05,DARK,4,0,1.)
    for i in range(spokes): a=2*pi*i/spokes; m.log(p,f(a,r*.84),.06,DARK,4,0,2.,ends=0)
    m.log(p-ax*th*1.6,p+ax*th*1.6,.13,METAL,8,0,1.); m.raw(p,(r*.8,r*.8,th/2),x,y)
def crown(m,x,y,z,up,r=.9,lit=.6,k=0): chandelier(m,x,y,z,r,up,lit,rnd(k),8)

# ---- the bell tower. On its top everybody arrives ----
B=Tower(38.2,176.8,8,10.,1.7,1.9,way_to(V[0],V[1]),.16,RISE,[3,6,8,11,14,18],0); LEAN=(0.,0.)      # it stands straight now
def leaning(m):                                                 # everything is moved to the side by its height; floors stay flat
    q=quat(np.stack([unit(A(1,0,0)),unit(A(LEAN[0],1,LEAN[1])),unit(A(0,0,1))],1)); f=lambda y:A(LEAN[0],0,LEAN[1])*(y-65.08)
    m.v=[p+f(p[1]) for p in m.v]; m.full=[(k,c+f(c[1]),R_,h) for k,c,R_,h in m.full]; m.lamps=[(q[0]+f(q[0][1]),*q[1:]) for q in m.lamps]; nb=[]
    for b in m.b:
        c=A(*b[:3])+f(b[1]); x,y,z,w=b[6:]; R=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
        if b[4]>1.2 and abs(R[1,1])>.99: up=unit(A(LEAN[0],1,LEAN[1])); a=unit(R[:,0]-up*np.dot(R[:,0],up)); R=np.stack([a,up,np.cross(a,up)],1)
        nb.append((*c,*b[3:6],*quat(R)))
    m.b=nb; m.marks=[(p[0]+LEAN[0]*(p[1]-65.08),p[1],p[2]+LEAN[1]*(p[1]-65.08),*p[3:]) for p in m.marks]
def btop(y): return A(38.2+LEAN[0]*(y-65.08),y,176.8+LEAN[1]*(y-65.08))
BT_=[new('bell%d'%i,*btop([11,34,58,68][i])[[0,2]]) for i in range(4)]
FL=B.floors; Yb=[B.y0]+B.ys
DO={0:{6:(1.5,4.2,1.3)},1:{0:(1.05,2.6,.8),4:(1.05,2.6,.8)},2:{0:(1.05,2.7,.8),4:(1.05,2.7,.8)},3:{5:(1.05,2.7,.8)},4:{6:(1.8,4.2,1.6),0:(1.3,3.6,1.2)},5:{1:(1.8,4.6,1.6),3:(1.8,4.6,1.6),7:(1.8,4.6,1.6)}}
WI={0:(5,7,3),1:(5,6,7),2:(2,3),3:(2,3,4),4:(5,4),5:(2,)}
B.settle(DO)
for i in range(6):
    m=BT_[(0,0,1,1,2,2)[i]]; j0=([0]+FL)[i]; j1=FL[i]; B.walls(m,j0,j1,DO[i],WI[i],cap=0); B.flights(m,j0,j1); B.floor(m,j0,tile=FLAGS if i==0 else PLANK); B.band(m,Yb[i+1]-.75)
    [B.walls(m,j0,j1,{},(),y0=Yb[i]-.4,y1=Yb[i],slits=0,cap=0,ti=DARK) for _ in ((1,) if i==0 else ())]
m=BT_[3]; B.floor(m,18,tile=FLAGS,under=DARK); Y=65.08
P0,P1=ngon(8,10.,B.rot,38.2,176.8),ngon(8,10.9,B.rot,38.2,176.8)
for k in range(8):
    o,d=B.dirs(k); a,b,c,e=P0[k],P0[(k+1)%8],P1[(k+1)%8],P1[k]; ri=ngon(8,B.ri,B.rot,38.2,176.8); i0,i1=ri[k],ri[(k+1)%8]
    m.poly([(i0[0],Y,i0[1]),(i1[0],Y,i1[1]),(c[0],Y,c[1]),(e[0],Y,e[1])],FLAGS,(0,1,0),2.6); m.poly([(e[0],Y-.45,e[1]),(c[0],Y-.45,c[1]),(c[0],Y,c[1]),(e[0],Y,e[1])],PLASTER,o,2.); m.poly([(a[0],Y-1.6,a[1]),(b[0],Y-1.6,b[1]),(c[0],Y-.45,c[1]),(e[0],Y-.45,e[1])],STONE,o*1.15-A(0,.9,0),2.6)
    m.raw(A(38.2,Y-.2,176.8)+o*9.55,(4.4,.2,1.35),d,(0,1,0))
JET=(6,7,4)                                                    # on these sides there is no low wall but a jetty to jump off
B.merlons(m,Y,10.9,.6,1.0,1.75,JET)
for k in JET:
    o,d=B.dirs(k); c=A(38.2,Y,176.8)+o*10.9; w=B.ap*tan(pi/8); jy=math.degrees(math.atan2(o[0],o[2]))
    for g in(1,-1): teeth(m,(c+d*g*1.25)[[0,2]],(c+d*g*10.9*tan(pi/8))[[0,2]],o[[0,2]],Y,.6,1.0,1.75,STONE,1.9)      # the low wall with its teeth comes right up to the jetty on both sides and ends square there: the gap is as wide as the boards
    [m.box(c+o*1.5+d*g*1.02-A(0,.13,0),(.1,.1,2.2),DARK,(0,jy,0),0) for g in(1,-1)]; m.box(c+o*3.58-A(0,.13,0),(1.3,.1,.1),DARK,(0,jy,0),0)      # two beams carry the boards, with one across at their end: seen from above, too
    for g in(-.9,-.3,.3,.9): m.box(c+o*1.5+d*g*.98+A(0,.03+.012*abs(g),0),(.27,.05,2.2),PLANK if g>0 else DARK,(0,math.degrees(math.atan2(o[0],o[2])),0),0)
    m.solid(c+o*1.5,(1.2,.06,2.2),(0,math.degrees(math.atan2(o[0],o[2])),0)); [m.log(c+d*g*1.02+o*3.3-A(0,.2,0),c+d*g*1.02-A(0,2.5,0)-o*.9,.13,DARK,6,0) for g in(1,-1)]
for k in range(8):                                             # eight pillars, arches between them, and what is left of the roof
    a=B.rot+(k-.5)*pi/4; c=A(38.2+cos(a)*10.75,Y,176.8+sin(a)*10.75); yaw=-math.degrees(a); m.box(c+A(0,3.5,0),(.5,3.5,.5),STONE,(0,yaw,0),1,2.4,1,skip='y-'); m.box(c+A(0,7.1,0),(.68,.16,.68),PLASTER,(0,yaw,0),0,1.6)
    o,d=B.dirs(k); L=2*10.4*tan(pi/8); c=A(38.2,Y,176.8)+o*10.4; p,q=c-d*L/2,c+d*L/2; m.panel(p[[0,2]],q[[0,2]],o[[0,2]],.7,Y+7.2,Y+10.4,[(L/2,3.2,Y+7.0,Y+9.2,0.,'')],m=2.4,foot=1); B.band
class BT(Tower): pass
SP=Tower(38.2,176.8,8,10.,1.7,1.9,B.rot,0,1.,[1],0); SP.spire(m,Y+10.2,11.1,13.,gone=((0,1),(0,2),(1,1),(5,0),(5,1),(6,1),(6,2),(7,2),(3,1)))
BY=-math.degrees(B.rot)
for g in(1,-1): m.box((38.2,Y+10.1,176.8+g*1.6),(9.6,.28,.28),DARK,(0,BY,0),0,2.4)
m.solid((38.2,Y+10.1,176.8),(9.6,.28,1.8),(0,BY,0)); m.box((38.2,Y+9.7,176.8),(.25,.25,2.6),DARK,(0,BY,0),0)
prof=[(1.95,0),(1.8,.3),(1.45,.9),(1.2,1.7),(1.05,2.5),(.7,3.0),(.2,3.2)]                                        # the bell; a piece of its rim is gone
for (r0,h0),(r1,h1) in zip(prof,prof[1:]):
    m.log((38.2,Y+6.3+h0,176.8),(38.2,Y+6.3+h1,176.8),r0,METAL,14,0,9.,r1,0,2.)
    for k in range(14):
        a0,a1=2*pi*k/14,2*pi*(k+1)/14; f=lambda a,r,h:A(38.2+cos(a)*r,Y+6.3+h,176.8+sin(a)*r); m.poly([f(a0,r0-.08,h0),f(a1,r0-.08,h0),f(a1,r1-.08,h1),f(a0,r1-.08,h1)],DARK,-A(cos((a0+a1)/2),.3,sin((a0+a1)/2)),2.)
m.solid((38.2,Y+7.8,176.8),(1.3,1.5,1.3)); m.log((38.2,Y+9.44,176.8),(38.2,Y+6.1,176.8),.09,METAL,6,0); m.log((38.2,Y+6.2,176.8),(38.2,Y+5.8,176.8),.26,METAL,8,0); m.box((38.2,Y+9.45,176.8),(.5,.12,.3),METAL,(0,BY,0),0)
m.log((38.2,Y+5.85,176.8),(38.2,Y+2.4,176.8),.035,ROPE,5,0,1.); m.log((38.2,Y+2.4,176.8),(38.2,Y+1.7,176.8),.06,ROPE,5,0,1.)
H_=[B.y0+j*RISE for j in [0]+FL]; m=BT_[0]                  # what is in the bell tower, from below to the top
furnish(B,m,0,DO[0],[racks,drums,boxes]); crown(m,38.2,H_[0]+5.6,176.8,H_[1]-.28-H_[0]-5.6,1.5,.7,81)
with middle(B,m,0,30): m.box((0,.35,0),(1.5,.35,.8),STONE,m=1.6,skip='y-'); m.box((0,.76,0),(1.7,.06,.95),PLANK,m=2.); m.box((-.5,.835,.1),(.5,.01,.35),PAPER,(0,14,0),0,0,skip='y-'); candle(m,1.,.82,-.3); mug(m,.6,.82,.4)     # the register of everybody who came. The last page is empty
furnish(B,m,3,DO[1],[bunk,stove,works,racks]); crown(m,38.2,H_[1]+4.4,176.8,H_[2]-.28-H_[1]-4.4,1.2,.5,82)
with middle(B,m,3,-20): longtable(m,1.5,.55,1,rnd(83),.7)
m=BT_[1]; furnish(B,m,6,DO[2],[coils,boxes,drums,shelfful]); crown(m,38.2,H_[2]+3.6,176.8,H_[3]-.28-H_[2]-3.6,1.,.4,84)
with middle(B,m,6,50): m.log((-1.4,1.,0),(1.4,1.,0),.42,PLANK,12,1,2.); [m.box((g*1.5,.55,0),(.08,.55,.55),DARK,m=1.6,skip='y-') for g in(1,-1)]; [m.log((x,1.,0),(x+.16,1.,0),.5-.03*(k%2),ROPE,11,0,1.) for k,x in enumerate(np.arange(-1.2,1.1,.17))]     # the winch for the bridges
furnish(B,m,8,DO[3],[maps,books_,books_,works]); crown(m,38.2,H_[3]+4.6,176.8,H_[4]-.28-H_[3]-4.6,1.2,.8,85)
with middle(B,m,8): m.log((0,0,0),(0,.72,0),.5,DARK,8,1,1.6,.35); m.log((0,.72,0),(0,.8,0),1.75,PLANK,16,1,2.); m.box((0,.812,0),(1.15,.012,1.15),PAPER,(0,20,0),0,0,skip='y-'); [m.box((cos(a)*.7,.86,sin(a)*.6),(.05,.04,.05),[FLAG,METAL][k%2],(0,k*40,0),0,.6) for k,a in enumerate(np.arange(5)*1.3)]; [chair(m,cos(a)*2.4,sin(a)*2.4,math.degrees(math.atan2(-cos(a),-sin(a)))) for a in(.6,2.6,4.4)]
m=BT_[2]; furnish(B,m,11,DO[4],[works,shelfful,bedside,boxes])
with middle(B,m,11,15): m.table(0,0,1.3,.6); broken_planks(m,rnd(86),0,1.6,4); m.box((.3,.87,0),(.5,.02,.03),PLANK,(0,30,0),0); m.box((-.4,.86,.1),(.4,.008,.26),PAPER,(0,-10,0),0,0,skip='y-')
furnish(B,m,14,DO[5],[coils,shelfful,drums])                    # the works of the bell: wheels, a drum with a rope, a weight that hangs down
with middle(B,m,14,20):
    for x in(-2.,2.): [m.log((x,0,z),(x,4.6,z*.6),.16,DARK,7,1) for z in(-1.4,1.4)]; m.box((x,4.6,0),(.17,.17,1.2),DARK,hit=0); m.box((x,2.4,0),(.13,.13,1.2),DARK,hit=0)
    m.log((-2.3,2.5,0),(2.3,2.5,0),.11,METAL,8,0); wheel(m,(-1.2,2.5,0),(1,0,0),1.75,.18,26); wheel(m,(1.35,2.5,0),(1,0,0),.7,.16,12); m.log((-.6,2.5,0),(.8,2.5,0),.45,PLANK,12,0,2.); [m.log((x,2.5,0),(x+.1,2.5,0),.49,ROPE,11,0,1.) for x in np.arange(-.5,.7,.13)]; m.log((-2.3,4.6,0),(2.3,4.6,0),.09,METAL,7,0); wheel(m,(-1.2,4.6,0),(1,0,0),.42,.2,12); wheel(m,(1.35,4.6,0),(1,0,0),1.1,.14,18)
    m.log((0,2.5,.47),(0,.9,.47),.03,ROPE,5,0); m.log((0,.95,.47),(0,.1,.47),.24,STONE,9,1,1.5); m.log((1.35,5.7,0),(1.35,13.9,0),.035,ROPE,5,0,2.)
for i,j in enumerate([0]+FL): BT_[min(3,(0,0,1,1,2,2,3)[i])].room(38.2+(2.9 if j else 0),B.y0+j*RISE+.02,176.8,1,'bell %d'%j)
for m in BT_[:3]: leaning(m)
ring_of(1,41,173.4,10.5)

# ---- the four smaller towers at the corners, and the turret of the hall ----
def corner_tower(name,x,z,n,ap,th,w,rot,floors,first,doors,wins,stop=None,tileup=STONE,**k):
    t=Tower(x,z,n,ap,th,w,rot,.16,k.get('rise',RISE),floors,first); m=new(name,x,z); fl=[0]+floors; t.settle(doors)
    for i in range(len(floors)):
        B2=t.y0+floors[i]*t.rise; t.walls(m,fl[i],floors[i],doors.get(i,{}),wins.get(i,()),cap=1 if i==len(floors)-1 and k.get('open') else 0); t.flights(m,fl[i],floors[i]); t.floor(m,fl[i],tile=FLAGS if i==0 else PLANK)
        if i<len(floors)-1: t.band(m,B2-.6)
    [m.room(x+(2.4 if (name,q) in(('wick',10),('stump',3)) else 0),t.y0+q*t.rise+.02,z,1,name+' %d'%q) for q in fl]
    t.walls(m,0,0,{},(),y0=-.3,y1=.16,slits=0); t.floor(m,floors[-1],tile=FLAGS if k.get('open') else PLANK); return t,m
def upper(t,m,y,h,ap,holes,roofh=6.,gone=(),tile=PLASTER,th=.35,glass='w',floor=1):   # a wider room of beams and plaster on top of a tower
    P=ngon(t.n,ap,t.rot,t.x,t.z); L=2*ap*tan(pi/t.n); H={k:[(L/2+q[0],q[1],y+q[2],y+q[3],0,q[4]) for q in v] for k,v in holes.items()}; m.ring(P,th,y-.3,y+h,H,tile,PLANK,2.4,2.2,1,0,1)
    I=ngon(t.n,t.ap-.02,t.rot,t.x,t.z); IN=ngon(t.n,ap-th,t.rot,t.x,t.z)
    for k in range(t.n):
        o,d=t.dirs(k); a,b=P[k],P[(k+1)%t.n]; i0,i1=I[k],I[(k+1)%t.n]; m.poly([(a[0],y-.3,a[1]),(b[0],y-.3,b[1]),(i1[0],y-1.6,i1[1]),(i0[0],y-1.6,i0[1])],DARK,o*1.3-A(0,ap-t.ap,0),2.); ip=ngon(t.n,t.ri,t.rot,t.x,t.z); j0,j1=ip[k],ip[(k+1)%t.n]; m.poly([(IN[k][0],y,IN[k][1]),(IN[(k+1)%t.n][0],y,IN[(k+1)%t.n][1]),(j1[0],y,j1[1]),(j0[0],y,j0[1])],PLANK,(0,1,0),2.6); m.raw(A(t.x,y-.15,t.z)+o*(t.ri+ap)/2,(ap*tan(pi/t.n),.15,(ap-t.ri)/2),d,(0,1,0))
        wall_beams(m,a,b,o,y-.3,y+h,[q for q in H.get(k,())])
    t.spire(m,y+h-.15,ap+.7,roofh,gone=gone)
def wall_beams(m,a,b,o,y0,y1,holes=(),step=2.2,r=.13):         # dark posts in front of plaster, never in front of a window
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); d=(b-a)/L; o=unit(A(o[0],0,o[-1])); up=A(0,1,0); n=max(1,round(L/step)); U=[L*i/n for i in range(n+1)]; free=lambda u:not any(abs(u-h[0])<h[1]+r+.02 and h[3]>y0 for h in holes)
    for q in(y0+r+.015,y1-r-.02): m.slot(a+d*L/2+up*q+o*.05,d,o,(L/2+.02,r,.07),DARK,2.)
    for u in U:
        if free(u): m.slot(a+d*min(max(u,r+.015),L-r-.015)+up*(y0+y1)/2+o*.04,d,o,(r,(y1-y0)/2-2*r-.01,.06),DARK,2.)
    for i in range(n):
        u0,u1=U[i]+r,U[i+1]-r
        if (i%2==0) and all(free(u0+(u1-u0)*t) for t in(0,.25,.5,.75,1)):
            p,q=a+d*u0+up*(y0+2*r),a+d*u1+up*(y1-2*r); e=unit(q-p); s_=np.cross(o,e); m.poly([p+s_*.1+o*.07,q+s_*.1+o*.07,q-s_*.1+o*.07,p-s_*.1+o*.07],DARK,o,2.); [m.poly([p+s_*.1*g,q+s_*.1*g,q+s_*.1*g+o*.07,p+s_*.1*g+o*.07],DARK,s_*g,2.) for g in(1,-1)]
RA=math.radians
d1=(1.05,2.6,.8)
# west: the Wick, a slim one with a big lamp for people on the moor
TW,m=corner_tower('wick',*V[0],4,5.,1.1,1.3,RA(36.8),[3,7,10],3,{0:{},1:{0:d1,3:d1},2:{0:d1}},{0:(2,),1:(1,2),2:(1,2,3)},open=1); Yw=TW.top
TW.band(m,Yw-.55,.55,.5); TW.merlons(m,Yw,5.45,.5); ring_of(1,*V[0],7.)
for g in(1,-1):
    for h in(1,-1): c=TW.at(0,g*2.1,h*2.1,Yw); m.log(c,c+A(0,7.,0),.16,DARK,6)      # up into the roof: it lies on them
    m.log(TW.at(0,g*2.1,-2.1,Yw+4.9),TW.at(0,g*2.1,2.1,Yw+4.9),.12,DARK,5,0); m.log(TW.at(0,-2.1,g*2.1,Yw+4.9),TW.at(0,2.1,g*2.1,Yw+4.9),.12,DARK,5,0)
c=A(V[0][0],Yw,V[0][1]); m.box(c+A(0,.35,0),(1.3,.35,1.3),STONE,(0,-36.8,0),1,2.); m.log(c+A(0,.7,0),c+A(0,1.1,0),.5,METAL,10,1,3.,1.1); m.kit('hearth',c[0],c[1]+1.02,c[2],20,(2.1,2.3,2.1));      # the beacon: a great fire in its iron bowl (it was a glowing cone) [m.log(c+A(cos(a)*1.05,1.1,sin(a)*1.05),c+A(cos(a)*.8,2.9,sin(a)*.8),.05,METAL,4,0) for a in np.arange(8)*pi/4]
Tower(*V[0],4,5.,1.1,1.3,RA(36.8),0,1,[1]).spire(m,Yw+5.,3.8,4.6,METAL)
# north: the Loft, for the messenger birds
TL,m=corner_tower('loft',*V[1],4,5.2,1.1,1.3,RA(241.8),[3,6],0,{0:{},1:{0:d1,1:d1}},{0:(2,),1:(2,3)}); upper(TL,m,TL.top,4.2,6.2,{0:[(0,1.05,0,2.7,'')],1:[(-2.6,.8,1.1,2.6,''),(2.6,.8,1.1,2.6,'')],2:[(0,1.4,1.,3.,'')],3:[(-2.6,.8,1.1,2.6,'w'),(2.6,.8,1.1,2.6,'w')]},8.5,((2,0),(3,1)))
ring_of(1,*V[1],7.)
for y in(1.,1.9,2.8):                                          # nests on two walls
    for k in(3,):
        for j in range(8): u=(j-3.5)*1.05; c=TL.at(k,5.5,u,TL.top+y); m.slot(c,TL.dirs(k)[1],-TL.dirs(k)[0],(.48,.04,.32),PLANK,1.6); m.slot(c+TL.dirs(k)[1]*.5+A(0,.42,0),TL.dirs(k)[1],-TL.dirs(k)[0],(.03,.4,.3),DARK,1.6)
# south east: the Tanner, with a wide room of plaster on top
TT,m=corner_tower('tanner',*V[3],4,5.5,1.1,1.3,RA(86.9),[3,5],0,{0:{},1:{0:d1,1:d1}},{0:(2,3),1:(2,3)}); upper(TT,m,TT.top,4.6,6.9,{k:[(-3.,.8,1.1,2.7,'w'),(3.,.8,1.1,2.7,'w'),(0,1.,.0 if k==1 else 1.1,2.9,'' if k==1 else 'w')] for k in range(4)},7.,((1,1),(2,0)))
ring_of(1,*V[3],7.5)
# south west: the Stump. Low, round and wide, with an old stone thrower
TS,m=corner_tower('stump',*V[4],8,8.6,1.4,1.5,RA(8.2),[3,5],2,{0:{1:(1.3,3.,1.)},1:{0:d1,2:d1}},{0:(0,2,7),1:(5,6)},open=1); TS.band(m,TS.top-.55,.55,.5); TS.merlons(m,TS.top,9.1,.6); ring_of(1,*V[4],10.)
# north east: the Cistern, a round tower that holds the water of the fortress
R2=RISE/2; TC,m=corner_tower('cistern',*V[2],12,7.6,1.2,1.5,RA(157),[6,12],0,{0:{2:(1.2,2.7,.9)},1:{0:(1.,2.6,.8),3:(1.,2.6,.8)}},{0:(9,10),1:(4,8,9,10)},rise=R2,open=1); ring_of(1,*V[2],9.5); Y=TC.top
TC.band(m,Y-.5,.5,.5); TC.merlons(m,Y,8.1,.5,1.,1.,(0,1,2,6))
for k in range(12):
    if k%2: continue
    c=TC.at(k,6.7,0,Y); m.box(c+A(0,2.6,0),(.42,2.6,.42),STONE,(0,-math.degrees(TC.rot+k*pi/6),0),1,2.4,1); q=TC.at(k,2.,0,Y+5.2); m.log(TC.at(k,7.2,0,Y+5.35),TC.at(k,.3,0,Y+5.35),.19,DARK,6,0)
m.solid(TC.at(0,0,0,Y+5.4),(6.4,.2,6.4))
c=A(V[2][0],Y+5.55,V[2][1]); m.log(c,c+A(0,6.2,0),6.3,PLANK,16,0,3.1,6.1,1,8.); [m.log(c+A(0,q,0),c+A(0,q+.22,0),6.34-q*.0323,METAL,16,0,ends=0) for q in(.5,2.1,3.7,5.4)]; [m.solid(c+A(0,3.1,0),(5.9,3.1,2.4),(0,a,0)) for a in(0,45,90,135)]
Tower(*V[2],16,6.3,1,1.,0,0,.1,[1]).spire(m,Y+11.25,6.9,4.2,SLATE,((3,0),(4,0),(4,1),(10,1)))      # so low that it lies on the rim of the tank
m.log(c+A(-5.85,.6,-1.9),c+A(-8.2,.1,-2.7),.16,METAL,7,0); m.log(c+A(-8.2,.1,-2.7),c+A(-8.2,-Y-5.75,-2.7),.16,METAL,7,0)
# the turret at the long hall
TH,m=corner_tower('turret',43.1,126.,4,4.6,.9,1.15,0.,[2,5,9],1,{0:{0:(1.05,2.7,.8),2:(1.05,2.7,.8)},1:{2:(1.05,2.7,.8)},2:{}},{1:(0,),2:(1,0,3)},rise=(29.0-.16)/9+.0); ring_of(1,43.1,126,4.8)
upper(TH,m,TH.top,3.6,5.4,{1:[(0,1.05,0,2.7,'')],0:[(0,.9,1.1,2.7,'')],2:[(0,.9,1.1,2.7,'')],3:[(0,1.05,0,2.7,'')]},7.5,((0,1),(3,0)))

# ---- the walls between the towers ----
def on(p,q,u): d=math.hypot(q[0]-p[0],q[1]-p[1]); return(p[0]+(q[0]-p[0])*u/d,p[1]+(q[1]-p[1])*u/d)
def dist(p,q): return math.hypot(q[0]-p[0],q[1]-p[1])
gd=unit(A(*V[3])-A(*V[4])); gu=float((A(64,47.3)-A(*V[4]))@gd); GX=lambda x,z:(V[4][0]+gd[0]*(gu+x)-gd[1]*z,V[4][1]+gd[1]*(gu+x)+gd[0]*z)      # places at the great gate: x along the wall, z inwards

# ---- the great gate: two unlike towers, a room over the way in, and doors that nobody has closed for a long time ----
gt=-math.degrees(math.atan2(gd[1],gd[0])); gr=math.atan2(gd[1],gd[0]); m=new('gate',*GX(0,0)); G0=GX(0,0); Yg=.16+5*RISE
m.at(G0[0],0,G0[1],gt); H=[(8.8,7.6,-.2,16.6,6.,'')]; m.panel((-8.8,-4.5),(8.8,-4.5),(0,-1),9.,-.25,Yg-.32,H,cap=0,m=3.6);
def arc(a,off=0.): n_=unit(A(cos(a)/7.6,sin(a)/6.)); return A(7.6*cos(a),10.6+6*sin(a),0)+A(n_[0],n_[1],0)*off      # the edge of the great arch; off: that far outside it
def block(m,Q,z0,z1,tile=PLASTER):                              # a stone with four corners Q (x, y), from z0 to z1 (the side that is seen)
    s_=1 if z1>z0 else -1; q=[A(p[0],p[1],z1) for p in Q]; b_=[A(p[0],p[1],z0) for p in Q]; c_=sum(q)/4; m.poly(q,tile,(0,0,s_),2.4,None,(c_[0]*.37+c_[1]*.21)%1)
    for i in range(4): j=(i+1)%4; e_=(q[i]+q[j])/2-c_; m.poly([b_[i],b_[j],q[j],q[i]],tile,e_*A(1,1,0),2.4)
for s_ in(-1,1):                                                # its frame: single cut stones on both sides, long and short by turns, wedges over the arch and a big one in the middle
    for g in(1,-1):
        for k in range(9): y0=-.2+k*1.2; w_=1.35 if k%2 else .95; block(m,[(g*7.6,y0+.02),(g*(7.6+w_),y0+.02),(g*(7.6+w_),y0+1.18),(g*7.6,y0+1.18)],s_*4.4,s_*(4.78+.05*(k%2)))
    for k in range(17):
        a0,a1=pi*k/17+.004,pi*(k+1)/17-.004; key=k==8; w_=1.75 if key else 1.3 if k%2 else 1.; block(m,[arc(a0,-.12 if key else 0)[:2],arc(a1,-.12 if key else 0)[:2],arc(a1,w_)[:2],arc(a0,w_)[:2]],s_*4.4,s_*(5.1 if key else 4.78+.05*(k%2)))
for zc in(-1.05,1.6,3.9):                                       # three ribs carry the vault inside, each on a foot of its own
    pr=[A(7.6,-.2,0),A(7.6,5.2,0)]+[arc(pi*k/14) for k in range(15)]+[A(-7.6,5.2,0),A(-7.6,-.2,0)]; pn=[A(7.25,-.2,0),A(7.25,5.2,0)]+[arc(pi*k/14,-.35) for k in range(15)]+[A(-7.25,5.2,0),A(-7.25,-.2,0)]
    for i in range(len(pr)-1):
        a_,b_,c_,d_=pr[i],pr[i+1],pn[i+1],pn[i]; Z=A(0,0,.38); o_=A(0,zc,0)*0+A(0,0,zc); m.poly([d_+o_-Z,c_+o_-Z,c_+o_+Z,d_+o_+Z],PLASTER,(c_+d_)/2-(a_+b_)/2,2.); [m.poly([a_+o_+Z*q,b_+o_+Z*q,c_+o_+Z*q,d_+o_+Z*q],PLASTER,(0,0,q),2.) for q in(1,-1)]
    for g in(1,-1): m.box((g*7.33,.45,zc),(.42,.62,.56),STONE,hit=0,m=1.8,skip='y-')
for g in(1,-1): m.box((g*7.5,.18,0),(.16,.36,4.5),STONE,hit=0,m=2.,skip='y-')      # a kerb along both sides, where the wheels ran
m.poly([(-7.75,Yg,-3.8),(7.95,Yg,-3.8),(7.95,Yg,3.8),(-7.75,Yg,3.8)],PLANK,(0,1,0),2.6); m.solid((0,Yg-.3,0),(8.8,.3,4.4)); RH=6.2
for z,s_ in((-4.5,-1),(4.5,1)):
    H=[(4.4,.7,Yg+1.2,Yg+3.6,.7,'w'),(8.8,.7,Yg+1.2,Yg+3.6,.7,'w' if s_<0 else ''),(13.2,.7,Yg+1.2,Yg+3.6,.7,'w')]; m.panel((-8.8,z),(8.8,z),(0,s_),.7,Yg-.32,Yg+RH,H,m=3.); m.hood((-8.8,z),(8.8,z),(0,s_),H); m.slot((-.975,Yg-.5,z+s_*.12),(1,0,0),(0,0,s_),(9.025,.22,.16),PLASTER,2.)      # the band runs from tower to tower and ends inside both: it stopped a metre before them
roof(m,-6.55,6.4,-4.5,4.5,Yg+RH,4.6,.75,cols=4,gone=((1,2),)); [truss(m,x,-4.2,4.2,Yg+RH,4.5) for x in(-4.6,0,4.6)]      # it ends in the wall of the room on the right tower, which is wider than its tower: 7.6 came out inside that room
for x in np.arange(-7,7.1,1.4): h=16.6-6*(1-math.sqrt(max(0,1-(x/7.6)**2))); (h>13.8) and (m.log((x,13.6,-2.6),(x,h+.1,-2.6),.12,METAL,5,0,3.),m.log((x,13.6,-2.6),(x,12.9,-2.6),.12,METAL,5,0,3.,.01))      # none in the corners of the arch: they would be stubs that hang on nothing
for y,w in((13.9,7.2),(15.2,5.8)): m.box((0,y,-2.6),(w,.13,.15),METAL,hit=0)
m.solid((0,14.6,-2.6),(6.5,1.,.15)); [m.log((x,Yg,-2.6),(x,Yg+2.9,-2.6),.04,METAL,4,0) for x in(-3,3)]; m.log((-4.4,Yg+2.9,-2.6),(4.85,Yg+2.9,-2.6),.3,LOG,9,1); [m.box((x,Yg+1.6,-2.6),(.15,1.6,.3),DARK) for x in(-4.4,4.4)]
for k in range(8): a=k*pi/4; m.log((4.75,Yg+2.9,-2.6),(4.75,Yg+2.9+cos(a)*1.25,-2.6+sin(a)*1.25),.05,DARK,4,0)     # the wheel that lifts the grating
for k in range(12): a,b=k*pi/6,(k+1)*pi/6; m.log((4.75,Yg+2.9+cos(a)*1.05,-2.6+sin(a)*1.05),(4.75,Yg+2.9+cos(b)*1.05,-2.6+sin(b)*1.05),.06,LOG,5,0,ends=0)
def leaf(m,c,turn,g):                                          # one half of the great door: upright boards in a frame of beams that follows the arch, iron on the outside, braces on the inside. g: on which side its hinges are
    m0,r0=m.o,m.r; m.o=r0@A(*c)+m0; m.r=r0@euler(0,turn); W_=7.36; X=lambda u:g*(W_/2-u); top=lambda u:10.35+6*math.sqrt(max(0,1-((7.45-u)/7.6)**2)); n=11
    for k in range(n):                                         # u runs from the hinges to the middle of the gate
        u0,u1=W_*k/n,W_*(k+1)/n; t0,t1=top(u0),top(u1); lo=min(t0,t1); m.box((X((u0+u1)/2),lo/2+.06,0),(W_/n/2-.012,lo/2-.06,.1+.012*(k%2)),PLANK,hit=0,m=2.6)
        for s_ in(1,-1): m.poly([(X(u0),lo-.02,s_*.1),(X(u1),lo-.02,s_*.1),(X(u1),t1,s_*.1),(X(u0),t0,s_*.1)],DARK,(0,0,s_),2.)
    for k in range(0,n,2): u0,u1=W_*k/n,W_*min(n,k+2)/n; lo=min(top(u0),top(u1)); m.solid((X((u0+u1)/2),lo/2,0),((u1-u0)/2,lo/2,.2))
    beam=lambda a,b,q=.2,z=0.:m.log((X(a[0]),a[1],z),(X(b[0]),b[1],z),q*1.41,DARK,4,0,2.2,None,1,1.,pi/4)
    beam((.2,.1),(.2,top(.2)-.1),.24); beam((W_-.2,.1),(W_-.2,top(W_)-.1),.24); U_=[.2+(W_-.4)*(k/9)**1.6 for k in range(10)]; [beam((U_[k],top(U_[k])-.2),(U_[k+1],top(U_[k+1])-.2),.24) for k in range(9)]
    Y=(.34,3.7,7.1,10.3); [m.box((0,y,0),(W_/2-.1,.25,.2),DARK,hit=0,m=2.2) for y in Y]
    for k in range(3):                                         # inside: a brace in each field, from the hinges upwards, as they are built so that the free end doesn't sink
        beam((.45,Y[k]+.35),(W_-.5,Y[k+1]-.35),.15,-.16)
    for y in Y[:4]:                                            # outside: long straps that end in a point, with nails, and the hinges they hang on
        y=y+.02; L_=W_*(.86 if y>1 else .8); a_=X(-.1); b_=X(L_); m.box(((a_+b_)/2,y,.235),(abs(b_-a_)/2,.13,.03),METAL,hit=0,m=1.6); m.poly([(b_,y-.13,.262),(b_-g*.55,y,.262),(b_,y+.13,.262)],METAL,(0,0,1),1.6); [m.log((X(.5+1.1*q),y,.25),(X(.5+1.1*q),y,.33),.075,METAL,6,0,1.,.03) for q in range(6)]
        m.log((X(-.18),y-.28,.12),(X(-.18),y+.28,.12),.12,METAL,7,0,1.); m.box((X(-.42),y,.1),(.24,.1,.1),METAL,hit=0,m=1.2)
    for y in(2.,5.4,8.7): [m.log((X(W_*(q+.5)/n*1.),y,.1),(X(W_*(q+.5)/n),y,.17),.06,METAL,5,0,1.,.02) for q in range(1,n-1)]
    for s_ in(1,-1): R_=[A(X(W_-.75),4.9,s_*.3)+A(cos(q*pi/4)*.3,sin(q*pi/4)*.3-.3,0) for q in range(9)]; [m.log(R_[q],R_[q+1],.045,METAL,5,0,1.) for q in range(8)]; m.box((X(W_-.75),4.92,s_*.24),(.12,.16,.05),METAL,hit=0,m=1.)      # a ring to pull it with
    m.o,m.r=m0,r0
[m.box((-9.25,(Yg+RH-.25)/2,g*4.05),(.45,(Yg+RH+.25)/2,.45),STONE,m=3.,skip='y-') for g in(1,-1)]      # the left tower has eight sides and falls back from the gate at its corners: the gate's wall and the room over it ended in the open there, 0.2 to 0.9 m before the tower. These run on into it
# The room over the gate has an end wall of stone at both ends, up to its roof, with the door of the tower through it. Before, the towers themselves were its ends: on the left the top of the eight-sided tower with its teeth and its band stood in the roof space, on the right the underside of the wider room on that tower
E_=Yg+RH; gz=3.8; g1=E_+4.6*(1-gz/4.5)-.1; g2=E_+4.5
m.panel((-7.25,gz),(-7.25,-gz),(1,0),.5,Yg,E_,[(gz,1.15,Yg,Yg+2.8,.8,'')],cap=0,m=3.); m.panel((6.85,-gz),(6.85,gz),(-1,0),1.1,Yg,23.8,[(gz,1.15,Yg,Yg+2.8,.8,'')],cap=0,m=3.)
for x,n,lo_ in((-7.25,1,E_),(-7.75,-1,E_),(6.85,-1,23.8),(6.88,1,23.8)): m.poly([(x,lo_,gz),(x,lo_,-gz),(x,g1,-gz),(x,g2,0),(x,g1,gz)],STONE,(n,0,0),3.)
for s_ in(1,-1): m.poly([(-7.25,g1,s_*gz),(-7.25,g2,0),(-7.75,g2,0),(-7.75,g1,s_*gz)],STONE,(0,1,s_*.9),3.)      # the roof ends at the left wall; this is its top, seen from the tower
leaf(m,(-7.95,0.12,8.75),86,1); leaf(m,(7.95,0.12,8.75),-86,-1)
m.at()
gl,gr_=GX(-14.2,0),GX(14.2,0)
GL,m=corner_tower('gateleft',*gl,8,6.4,1.1,1.5,gr,[6,10,14],4,{0:{2:(1.1,2.7,.9)},1:{4:(1.,2.6,.8)},2:{0:(1.,2.6,.8)}},{0:(6,5),1:(5,6,7),2:(2,6)},rise=R2,open=1); GL.band(m,GL.top-.55,.55,.45); GL.merlons(m,GL.top,6.85,.5,per=1.7)
GR,m=corner_tower('gateright',*gr_,4,6.2,1.2,1.4,gr,[3,5,7],0,{0:{1:(1.2,2.8,.9)},1:{0:d1},2:{2:(1.,2.6,.8)}},{0:(3,),1:(3,),2:(3,1)}); upper(GR,m,GR.top,4.4,7.3,{k:[(-3.4,.8,1.1,2.7,'w'),(0,1.1,0 if k==0 else 1.1,2.9,'' if k==0 else 'w'),(3.4,.8,1.1,2.7,'w')] for k in range(4)},9.,((1,0),(1,1)))
ring_of(1,*gl,8.); ring_of(1,*gr_,8.)
BW=(B,*btop(5.)[[0,2]])
for n_,p,q,t0,t1,do,sd in(('wall0',V[0],V[1],TW,BW,(),1),('wall1',V[0],V[1],BW,TL,(),2),('wall2',V[1],V[2],TL,TC,((35.,1.3,3.),),3),('wall3',V[2],V[3],TC,TT,((67.5,1.3,3.),),4),('wall5',V[4],V[0],TS,TW,((36.,1.3,3.),),6),('wall4a',V[4],V[3],TS,GL,(),5),('wall4b',V[4],V[3],GR,TT,(),7)):
    m=curtain(n_,p,q,t0,t1,do,.7,sd); d=unit(A(*q)-A(*p)); u0,u1=reach(t0,p,d,A(0,0),0,1),reach(t1,p,d,A(0,0),0,-1); m.home=tuple(A(*p)+d*(u0+u1)/2); row_of(1,A(*p)+d*u0,A(*p)+d*u1,4.6)
#HOUSES
# ---- the long hall. Its long side runs north and south; x = -26 is the side of the kitchen, z = -8 looks to the court ----
m=new('hall',31,104); m.at(31,0,104,-90); hx,hz,HH=26.,8.,12.; F=.14; bay=[-21,-14,-7,7,14]; r=rnd(40)
P=[(-hx,-hz),(hx,-hz),(hx,hz),(-hx,hz)]; g6=.16+2*3.2044           # the gallery is as high as the second floor of the turret
low={0:[(hx,1.75,F,5.,1.6,''),(hx+22,1.1,F-.02,F+2.75,.84,'')],1:[(hz,1.1,F,F+2.9,.9,'')],3:[(hz-3.,1.1,F,F+2.7,.9,'')]}; Yh=5.4
m.ring(P,1.1,-.3,Yh,low,cap=0,ti=PLASTER,mi=3.4)
m.ring(P,1.1,Yh,HH,{0:[(hx+x,.9,5.9,10.2,.9,'' if x==7 else 'w') for x in bay+[0]]+[(hx+22,1.1,g6-.02,g6+2.75,.84,'')],2:[(hx-x,.9,5.9,10.2,.9,'' if x==-14 else 'w') for x in bay+[0,21]],1:[(4.,.8,8.,10.4,.8,'w'),(12.,.8,8.,10.4,.8,'w')],3:[(8.,1.3,7.5,10.8,1.3,'w')]},cap=1,ti=PLASTER,mi=3.4)
for a,b,o in((P[0],P[1],(0,-1)),(P[2],P[3],(0,1)),(P[1],P[2],(1,0)),(P[3],P[0],(-1,0))): c=(A(a[0],0,a[1])+A(b[0],0,b[1]))/2; L=math.hypot(a[0]-b[0],a[1]-b[1])/2; m.slot(c+A(o[0]*.1,Yh+.02*abs(o[0]),o[1]*.1),(abs(o[1]),0,abs(o[0])),(o[0],0,o[1]),(L+.1,.16,.13),PLASTER,2.); m.slot(c+A(o[0]*.1,HH-.2-.02*abs(o[0]),o[1]*.1),(abs(o[1]),0,abs(o[0])),(o[0],0,o[1]),(L+.1,.18,.15),PLASTER,2.)
m.poly([(-hx+1.1,F,-hz+1.1),(hx-1.1,F,-hz+1.1),(hx-1.1,F,hz-1.1),(-hx+1.1,F,hz-1.1)],FLAGS,(0,1,0),3.); m.solid((0,F-.2,0),(hx,.2,hz))
roof(m,-hx,hx,-hz,hz,HH,9.,.9,cols=8,gone=((1,2),(-1,5),(1,6)),ends=3); [truss(m,x,-hz+1.,hz-1.,HH-.05,8.8) for x in(-19.5,-13,-6.5,0,6.5,13,19.5)]
for x in(-17.5,-10.5,-3.5,3.5,10.5,17.5):                      # stone supports: on the west side they fly, on the court side they lean at the wall
    if x<17: pier(m,x,13.9,.75,1.,-.2,8.4); flying(m,(x,13.),(x,8.),7.,10.6)
    if abs(x)>3.6: pier(m,x,-8.75,.6,.8,-.2,8.8)
for g in(1,-1): pier(m,g*3.2,-8.8,.6,.85,-.2,7.2)
m.poly([(-3.8,7.2,-8),(3.8,7.2,-8),(3.8,6.1,-10.4),(-3.8,6.1,-10.4)],SLATE,(0,2.4,-1.1),2.2); m.poly([(-3.8,7.05,-8),(3.8,7.05,-8),(3.8,5.95,-10.4),(-3.8,5.95,-10.4)],DARK,(0,-2.4,1.1),2.2); m.box((0,5.98,-10.35),(3.8,.12,.12),DARK,hit=0); [m.log((g*3.4,-.1,-10.2),(g*3.4,5.9,-10.2),.17,DARK,8) for g in(1,-1)]; m.raw((0,6.55,-9.2),(3.8,.1,1.35),(1,0,0),(0,2.4,-1.1))
m.box((0,.02,-9.3),(2.6,.13,1.3),FLAGS,m=2.4,skip='y-'); [wallamp(m,g*2.35,3.,-8.,180) for g in(1,-1)]
for g in(1,-1):                                                # the doors stand open, one hangs a little
    with m.sub(g*1.85,0,-6.95,g*-72): m.box((-g*.0+(-.85 if g>0 else .85),2.1,0),(.85,2.05,.07),PLANK,(0,0,0 if g>0 else 2.5),1,2.,1); [m.box(((-.85 if g>0 else .85),q,.09),(.8,.07,.02),METAL,(0,0,0 if g>0 else 2.5),0) for q in(.7,3.3)]
# the gallery at the north end, with a stair in the hall
m.box((22.6,g6-.12,0),(2.4,.12,6.9),PLANK,m=2.4); [m.log((20.4,F,z),(20.4,g6-.25,z),.16,DARK,8) for z in(-6.4,-2.4,2.4,6.4)]; m.box((20.4,g6-.36,0),(.14,.14,6.9),DARK,hit=0); m.rail((20.3,g6,-6.8),(20.3,g6,5.2)); [m.log((20.4,g6-1.5,z),(20.4+0,g6-.4,z+(.9 if z<0 else -.9)),.08,DARK,5,0) for z in(-6.4,-2.4,2.4,6.4)]
stairs(m,(12.2,F,6.1),(20.2,g6,6.1),.72,PLANK); m.rail((13.4,F+(g6-F)*.15,5.3),(20.2,g6,5.3),1.,2.)
# tables: this is where everybody ate. One place is still laid, for somebody who comes home late
for k,(x,z,L) in enumerate(((-15.,-3.4,4.6),(-15.,2.6,4.6),(-3.6,-3.3,4.2),(-3.6,2.6,4.2),(8.,-3.3,3.6))):
    with m.sub(x,F,z): longtable(m,L,.6,1,rnd(50+k),[.5,.35,.3,.7,.2][k]); [ (candle(m,u,.825,0,.2,k%2==0),m.log((u,.825,0),(u,.84,0),.07,METAL,7,0,1.)) for u in(-L*.6,L*.6)]
with m.sub(-9.4,F,.1,34): broken_planks(m,r,0,0,6)
chair(m,-9.6,-.6,120,1)
with m.sub(16.6,F,0,90):                                       # the high table: a game that was never finished
    m.box((0,.12,0),(4.6,.12,1.9),PLANK,m=2.2)
    with m.sub(0,.24,0): longtable(m,3.2,.62,0,rnd(60),.4); [chair(m,x,-1.15,0,0,1) for x in(-1.9,0,1.9)]; chair(m,2.6,1.2,160); m.box((-1.9,.835,0),(.27,.012,.27),PAPER,hit=0,m=0,skip='y-'); [m.log((-1.9+u*.08,.847,w_*.08),(-1.9+u*.08,.93+.03*(k%3),w_*.08),.022,[METAL,DARK][k%2],5,0,1.,.012) for k,(u,w_) in enumerate(((-2,-2),(1,-1),(0,2),(2,0),(-1,1),(2,2),(-3,0),(0,-3)))]; plate_(m,1.9,.825,-.25); mug(m,2.2,.825,-.2); candle(m,1.5,.825,0,.24)
for x,lit in((-3.5,1),(3.5,0)):                               # two fireplaces in the middle of the long wall, across from the great door: far from the stairs, between the windows
    with m.sub(x,F,6.9,180): fireplace(m,1.5,2.,.85,2.6,lit,9.)
    m.box((x,HH+3.9,6.6),(.75,4.4,.6),STONE,m=2.2,up=1,skip='y-'); m.box((x,HH+8.4,6.6),(.92,.14,.77),PLASTER,m=1.6); [m.log((x+g*.35,HH+8.5,6.6),(x+g*.35,HH+9.2,6.6),.2,ROPE,8,0,1.,.15) for g in(1,-1)]
with m.sub(-3.5,F,4.6,0): rug(m,0,0,1.6,.6); chair(m,-1.,-.3,200,0,1); chair(m,1.1,.1,160,0,1); stool(m,.1,.2); [mug(m,.1,.45,.2)]
for x,h,l in((-13,7.6,.7),(0,7.2,.5),(13,8.,.6)): chandelier(m,x,h,0,1.35,HH-h,l,rnd(int(x)+30),12)
for x in(-17.5,-3.5,3.5,17.5): drape(m,x,10.6,-6.83,.8,4.2,0,FLAG,1,1 if x<0 else 0)
for x in(-17.5,-10.5,10.5): wallamp(m,x,3.1,6.9,180)
for x in(-10.5,10.5): pictureframe(m,x,4.3,6.86,.9,.65,180,PAPER,0 if x<0 else 7)
with m.sub(0,F,0): [kegs(m,23.3,z,-90,3,2-k) for k,z in enumerate((-4.6,3.8))]; sacks(m,-23.6,-5.6,20); chest(m,23.6,1.2,-90,1)
if 1: clutter(m,r,[(-23.4,5.6),(23.,-1.6)],F); chest(m,24.1,-3.5,-90) if 0 else None
with m.sub(22.9,g6,0,90): longtable(m,1.6,.45,1,rnd(66),.2)
with m.sub(23.9,g6,-5.2,-90): bookcase(m,0,0,0,.9,2.2,3)
m.room(0,F+.02,0,1,'hall'); m.room(22.6,g6+.02,-2,1,'gallery'); m.at(); row_of(1,(31,82),(31,126),8.2)

# ---- the kitchen, against the end of the hall ----
m=new('kitchen',31,68.4); m.at(31,0,68.4,-90); r=rnd(41); hx,hz=9.55,6.6; P=[(-hx,-hz),(hx,-hz),(hx,hz),(-hx,hz)]     # x: south to north; z = -6.6 is the court
m.ring(P,.9,-.3,5.,{0:[(hx+3.4,1.,F,F+2.7,.8,''),(hx-4,.7,1.4,3.4,.6,'w')],2:[(hx,.7,1.4,3.4,.6,'w'),(hx-5,.7,1.4,3.4,.6,'w')],3:[(hz-3.4,.7,1.4,3.4,.6,'w')]},cap=1,ti=PLASTER,skip=(1,))
m.poly([(-hx+.9,F,-hz+.9),(hx,F,-hz+.9),(hx,F,hz-.9),(-hx+.9,F,hz-.9)],FLAGS,(0,1,0),2.6); m.solid((0,F-.2,0),(hx,.2,hz)); roof(m,-hx,hx-.16,-hz,hz,5.,5.,.08,cols=5,gone=((-1,3),),ends=1); [truss(m,x,-hz+.8,hz-.8,4.95,4.8) for x in(-4.8,0,4.8)]
for g in(1,-1): m.poly([(-hx-.05,4.72,g*(hz+.75)),(hx-.05,4.72,g*(hz+.75)),(hx-.05,5.02,g*(hz-.02)),(-hx-.05,5.02,g*(hz-.02))],SLATE,(0,1,g*.4),2.6); m.poly([(-hx-.05,4.6,g*(hz+.75)),(hx-.05,4.6,g*(hz+.75)),(hx-.05,4.9,g*(hz-.02)),(-hx-.05,4.9,g*(hz-.02))],DARK,(0,-1,-g*.4),2.6); m.poly([(-hx-.05,4.6,g*(hz+.75)),(hx-.05,4.6,g*(hz+.75)),(hx-.05,4.72,g*(hz+.75)),(-hx-.05,4.72,g*(hz+.75))],DARK,(0,0,g),2.)
with m.sub(-hx+.9,F,-1.2,90): fireplace(m,2.2,2.2,1.2,3.2,1,8.); cauldron(m,.3,.55,.72); [m.log((g*2.24,2.05,.75),(g*.2+.3,2.05,.75),.03,METAL,5,0) for g in(1,)]; m.log((.3,2.05,.75),(.3,1.05,.75),.018,METAL,4,0,ends=0); pots(m,0,3.4,1.35,7)
m.box((-hx+.75,10.4,-1.2),(.85,6.2,1.5),STONE,m=2.4,up=1,skip='y-'); m.box((-hx+.75,16.7,-1.2),(1.05,.16,1.7),PLASTER,m=1.6); [m.log((-hx+.75,16.8,-1.2+g*.8),(-hx+.75,17.7,-1.2+g*.8),.3,ROPE,9,0,1.,.22) for g in(1,-1)]      # the fireplace and its stack stand beside the window of this wall (z 2.7 to 4.1), not in front of it
for x,z,L in((-2.6,-.4,1.7),(2.6,-.4,1.7)):
    with m.sub(x,F,z,90): longtable(m,L,.55,0,rnd(int(x*3)+30),.7)
for i,(x,z) in enumerate(((-2.4,-1.2),(-2.7,.5),(2.7,.4))): m.log((x,F+.83,z),(x,F+.83+.16,z),.17,[PLANK,METAL,ROPE][i],9,0,1.,.21); 
m.box((2.5,F+.86,-1.3),(.22,.03,.34),PLANK,(0,15,0),0); m.box((2.5,F+.93,-1.35),(.1,.05,.14),CANVAS,(0,30,0),0)     # bread, by now as hard as the board under it
with m.sub(0,F,hz-1.2,180): m.shelf(-3.,.0,0,1.1,2.2,0,0); m.shelf(3.4,.0,0,1.1,2.2,0,0); [m.log((-3.8+.42*k,.05+.7*(k%3),.03),(-3.8+.42*k,.32+.7*(k%3),.03),.11,[ROPE,METAL,CANVAS][k%3],8,0,1.,.08) for k in range(5)]; [m.log((2.6+.42*k,.05+.7*((k+1)%3),.03),(2.6+.42*k,.32+.7*((k+1)%3),.03),.11,[CANVAS,ROPE,METAL][k%3],8,0,1.,.08) for k in range(5)]
m.barrel(7.8,F,4.9,.42,1.05); m.barrel(6.8,F,5.1,.36,.95); m.barrel(7.9,F,3.8,.36,.95); m.crate(-8.,F,-4.6,.42,12); m.crate(-7.9,F+.84,-4.6,.3,40)
with m.sub(0,F,0): sacks(m,6.9,-4.9,170,4); sacks(m,-5.6,4.8,20); kegs(m,-3.4,-5.,0,3,1)
m.box((8.9,.6,-4.),(.45,.46,1.3),STONE,m=1.6,skip='y-'); water(m,8.9,1.11,-4.,.36,1.15)                   # the sink still has water
m.log((-4.9,4.74,2.8),(4.9,4.74,2.8),.05,DARK,5,0); [m.log((u,4.7,2.8),(u,3.9-.1*(k%3),2.8),.015,ROPE,4,0,ends=0) for k,u in enumerate((-1,0,1,2,3))]; [m.log((u,3.9-.1*(k%3),2.8),(u,3.35-.1*(k%3),2.8),.12,[ROPE,CANVAS][k%2],7,0,1.,.05) for k,u in enumerate((-1,0,1,2,3))]
m.lantern(-2.,3.4,-1.) ; m.log((-2.,3.9,-1.),(-2.,4.9,-1.),.012,METAL,4,0,ends=0); m.lantern(4.8,3.3,1.2); m.log((4.8,3.8,1.2),(4.8,4.9,1.2),.012,METAL,4,0,ends=0); m.room(0,F+.02,1.8,1,'kitchen'); m.at(); row_of(1,(31,62),(31,74),8.)

# ---- the library: high and narrow, with a round end. x runs along the wall, z = -6.5 looks to the court ----
LT=math.degrees(math.atan2(38,83)); LX,LZ=86.3,163.4; m=new('library',LX,LZ); m.at(LX,0,LZ,LT); r=rnd(42); LH=13.; P=[(-16,-6.5),(13,-6.5),(18.2,-3.),(18.2,3.),(13,6.5),(-16,6.5)]; F=.3
LB=[-12.6,-7.,-1.4,4.2,9.8]; LG=5.6                              # windows; how high the gallery with the second row of books is
m.ring(P,1.,-.3,6.2,{0:[(16-7.,1.15,F,F+3.1,1.,'')],5:[(6.5,1.5,F,F+4.6,1.5,'')]},cap=0,ti=PLASTER,mi=3.4)
m.ring(P,1.,6.2,LH,{0:[(16+x,.75,7.,11.8,.75,'' if k==3 else 'w') for k,x in enumerate(LB)],4:[(13-x,.75,7.,11.8,.75,'w' if k!=2 else '') for k,x in enumerate(LB)],1:[(3.13,.75,7.,11.8,.75,'w')],2:[(3.,.9,7.,11.8,.9,'w')],3:[(3.13,.75,7.,11.8,.75,'w')],5:[(6.5,1.7,7.,11.6,1.7,'w')]},cap=1,ti=PLASTER,mi=3.4)
I=[(-15,-5.5),(12.7,-5.5),(17.2,-2.5),(17.2,2.5),(12.7,5.5),(-15,5.5)]; m.poly([(a,F,b) for a,b in I],FLAGS,(0,1,0),2.4); m.solid((-1,F-.2,0),(15,.2,6.5)); m.solid((15.4,F-.2,0),(2.8,.2,3.6))
for k_,(a,b) in enumerate(zip(P,P[1:]+P[:1])): o=A(b[1]-a[1],a[0]-b[0]); o=o if o@A(a[0]+b[0]-4,a[1]+b[1])>0 else -o; o=unit(o); c=A((a[0]+b[0])/2+o[0]*.1,0,(a[1]+b[1])/2+o[1]*.1); d_=unit(A(b[0]-a[0],0,b[1]-a[1])); [m.slot(c+A(0,q-.02*(k_%2),0),d_,(o[0],0,o[1]),(dist(a,b)/2+.1,.16,.13),PLASTER,2.) for q in(6.2,LH-.2)]
roof(m,-16,13.,-6.5,6.5,LH,9.,.7,cols=6,gone=((-1,4),),ends=1); [truss(m,x,-5.5,5.5,LH-.05,8.8) for x in(-11,-6,-1,4,9)]
RT=A(13.7,LH+9.,0); E_=[(13.72,-7.28),(18.9,-3.4),(18.9,3.4),(13.72,7.28)]
for a,b in zip(E_,E_[1:]): e=LH-.97; Q=[A(a[0],e,a[1]),A(b[0],e,b[1]),RT]; n_=np.cross(Q[1]-Q[0],Q[2]-Q[0]); n_=n_ if n_[1]>0 else -n_; m.poly(Q,SLATE,n_,2.6); dn=unit(n_)*-.2; m.poly([q+dn for q in Q],DARK,-n_,2.6); m.poly([Q[0],Q[1],Q[1]+dn,Q[0]+dn],DARK,A((a[0]+b[0])/2-12,-1,(a[1]+b[1])/2),2.); c=(Q[0]+Q[1])/2; m.raw((c+RT)/2-unit(n_)*.1,(np.linalg.norm(Q[1]-Q[0])*.32,.1,np.linalg.norm(RT-c)/2),Q[1]-Q[0],n_)
for k,x in enumerate([-15.2,-9.8,-4.2,1.4,7.,12.4]): [pier(m,x,g*7.2,.5,.75,-.2,9.4 if k%2 else 10.2) for g in(1,-1)]
m.box((-4.,LH+9.6,0),(1.2,1.6,1.2),PLANK,m=2.,up=1); [m.box((-4.+a*1.21,LH+10.2,b*1.21),(.02 if a else .7,.6,.02 if b else .7),WINDOW,hit=0,m=0,up=1) for a,b in((1,0),(-1,0),(0,1),(0,-1))]; Tower(-4.,0.,4,1.2,.1,.5,0,0,.1,[1]).spire(m,LH+11.2,1.6,5.2)
# books down below, a gallery over them, books up there
for g in(1,-1):
    gx0=-15. if g<0 else -7.6; m.box(((gx0+12.4)/2,LG-.1,g*4.4),((12.4-gx0)/2,.1,1.1),PLANK,m=2.4); m.box(((gx0+12.4)/2,LG-.3,g*3.35),((12.4-gx0)/2,.12,.09),DARK,hit=0); m.rail((gx0,LG,g*3.36),(10.4,LG,g*3.36),1.05,2.4); [m.log((x,F,g*3.4),(x,LG-.35,g*3.4),.12,DARK,8) for x in(-14.,-9.,-4.2,1.4,7.,12.) if x>gx0]
    xs=[-13.4,-11.,-3.3,-.9,1.5,3.9,6.3,8.7,11.] if g<0 else [-6.8,-4.4,-2.,.4,2.8,5.2,7.6,10.,]
    for k,x in enumerate(xs): bookcase(m,x,g*5.2,0 if g<0 else 180,1.12,2.75,k+(g>0)*3,.4 if k==4 else 0) if 0 else None
    for k,x in enumerate(xs):
        with m.sub(0,F,0): bookcase(m,x,g*5.24,0 if g<0 else 180,1.12,2.75,k+(g>0)*3,.4 if k==4 else 0)
    for k,x in enumerate((-9.8,-4.2,1.4,7.) if g<0 else (-5.9,-2.6,1.4,7.)):
        with m.sub(0,LG,0): bookcase(m,x,g*5.24,0 if g<0 else 180,1.3,2.5,k+5+(g>0)*2)
m.box((11.4,LG-.1,0),(1.,.1,3.3),PLANK,m=2.4); m.rail((10.45,LG,-3.3),(10.45,LG,3.3),1.05,2.2); m.box((10.45,LG-.3,0),(.09,.12,3.3),DARK,hit=0)
stairs(m,(-13.9,F,4.4),(-7.6,LG,4.4),.8,PLANK); m.rail((-12.9,F+.85,3.5),(-7.8,LG-.15,3.5),1.,1.8)
for x in(-4.6,3.4):
    with m.sub(x,F,0): longtable(m,2.1,.6,0,rnd(5),0); [chair(m,u,g*1.05,0 if g<0 else 180) for u in(-1.2,.9) for g in(1,-1) if u*g<1]; m.box((-.6,.835,.1),(.42,.008,.3),PAPER,(0,9,0),0,0,skip='y-'); [m.box((1.3+U(r,-.1,.1),.86+.07*k,-.2),(.17,.033,.12),[FLAG,DARK,METAL,CANVAS][k%4],(0,U(r,-30,30),0),0,.9) for k in range(5)]; candle(m,.4,.825,-.2,.22,x>0); candle(m,-1.6,.825,.2,.12,x>0)
chair(m,-1.2,1.9,75,1)
with m.sub(14.2,F,0):                                          # under the round end: a globe of a world nobody has seen, and a map of the stars
    m.log((0,0,0),(0,.1,0),.55,DARK,10); m.log((0,.1,0),(0,.75,0),.07,DARK,6); 
    for a_ in range(6):
        h0,h1=-cos(a_*pi/6)*.62,-cos((a_+1)*pi/6)*.62; q0,q1=max(.02,sin(a_*pi/6)*.62),max(.02,sin((a_+1)*pi/6)*.62); m.log((0,1.45+h0,0),(0,1.45+h1,0),q0,PAPER,14,0,9.,q1,0)
    [m.log((cos(k*pi/6)*.74,1.45+sin(k*pi/6)*.74,0),(cos((k+1)*pi/6)*.74,1.45+sin((k+1)*pi/6)*.74,0),.03,METAL,5,0,ends=0) for k in range(12)]; m.solid((0,1.4,0),(.5,.6,.5))
pictureframe(m,17.1,3.6,0,1.9,1.5,-90,PAPER)
with m.sub(9.2,F,-2.6): bed1(m,0,0,90,1,.42); candle(m,.2,0,-.8,.1); [m.box((-1.4+.1*k,.06+.075*k,-.6),(.19,.036,.14),[DARK,FLAG,METAL][k%3],(0,k*21,0),0,.9) for k in range(4)]     # somebody has read here until they fell asleep
with m.sub(-12.4,F,-1.6,20): m.box((0,.55,0),(.1,.55,.1),DARK,m=1.2); m.box((0,1.15,0),(.42,.03,.3),PLANK,(-24,0,0),0); m.box((0,1.2,.01),(.3,.012,.21),PAPER,(-24,0,0),0,0)
rug(m,-.5,0,9.,1.3) ; m.o=m.o+A(0,0,0)
for k,x in enumerate((-9.,-1.,7.)): chandelier(m,x,8.4,0,1.15,LH-8.45,.6,rnd(70+k),10)
for x in(-9.,7.): m.log((x,LH+.06,-6.3),(x,LH+.06,6.3),.14,DARK,6,0)                    # a beam from wall to wall carries each of the two that hung on nothing
for x in(-15.0,): [wallamp(m,x,3.,z,90) for z in(-3.,3.)]
drape(m,-14.85,6.1,2.55,.6,0.01,90) if 0 else None
m.room(-8,F+.02,0,1,'library'); m.room(0,LG+.02,-4.4,1,'library gallery'); m.box((-17.1,.02,0),(1.1,.18,2.),FLAGS,m=2.4,skip='y-x+'); m.box((-7.,.02,-7.3),(1.5,.18,.8),FLAGS,m=2.4,skip='y-z+'); [wallamp(m,-16.0,3.6,z,-90) for z in(-2.4,2.4)]; m.at()
row_of(1,(LX-14*cos(RA(LT)),LZ+14*sin(RA(LT))),(LX+16*cos(RA(LT)),LZ-16*sin(RA(LT))),8.)

# ---- the house of the keepers: stone below, beams and plaster above, three floors. x: south to north, z = +6.5 looks to the court ----
m=new('house',101,69.5); m.at(101,0,69.5,-90); r=rnd(43); hx,hz=11.,6.5; F=.3; H1,H2,H3=4.2,8.1,11.4; P=[(-hx,-hz),(hx,-hz),(hx,hz),(-hx,hz)]; J=[(-hx-.4,-hz-.4),(hx+.4,-hz-.4),(hx+.4,hz+.4),(-hx-.4,hz+.4)]
wi=lambda c,y,f='w':(c,.6,y+1.,y+2.5,0,f); ro3=[-3.7,3.,8.]
m.ring(P,.8,-.3,H1-.3,{2:[(hx-x,.6,F+1.1,F+2.7,.5,'w') for x in(-5.4,4.4,8.)]+[(hx+.4,1.,F,F+2.6,.8,'')],0:[(hx+x,.6,F+1.1,F+2.7,.5,'w') for x in(3.,8.)],1:[(hz,.8,F,F+2.5,.7,'')]},cap=1,ti=PLASTER)      # no window at x = -4 down here: the fireplace stands at that wall
for y0,y1 in((H1-.3,H2-.3),(H2-.3,H3)):
    y=y0+.3; W_={2:[(hx+.4-x,.6,y+1.,y+2.5,0,'w' if (k+int(y))%3 else '') for k,x in enumerate((-9.6,-5.4,4.4,8.))]+([(hx+.4,.8,y,y+2.3,0,'')] if y<5 else [(hx+.4,.6,y+1.,y+2.5,0,'w')]),0:[(hx+.4+x,.6,y+1.,y+2.5,0,'w') for x in(-4.,3.,8.)],1:[(hz+.4+u,.55,y+1.,y+2.4,0,'w') for u in(-3.6,3.6)],3:[(hz+.4+u,.55,y+1.,y+2.4,0,'w') for u in(-3.6,)]}
    m.ring(J,.3,y0,y1,W_,PLASTER,PLASTER,2.6,2.6,1,0,1)
    for k,o in((0,(0,-1)),(1,(1,0)),(2,(0,1)),(3,(-1,0))): wall_beams(m,J[k],J[(k+1)%4],(o[0],0,o[1]),y0,y1,W_.get(k,()),2.4,.12)
for a,b,o in((P[0],P[1],(0,-1)),(P[1],P[2],(1,0)),(P[2],P[3],(0,1)),(P[3],P[0],(-1,0))): pass
m.poly([(-hx-.4,H1-.3,-hz-.4),(hx+.4,H1-.3,-hz-.4),(hx+.4,H1-.3,-hz),(-hx-.4,H1-.3,-hz)],DARK,(0,-1,0),2.); m.poly([(-hx-.4,H1-.3,hz+.4),(hx+.4,H1-.3,hz+.4),(hx+.4,H1-.3,hz),(-hx-.4,H1-.3,hz)],DARK,(0,-1,0),2.); [m.poly([(g*(hx+.4),H1-.3,-hz),(g*(hx+.4),H1-.3,hz),(g*hx,H1-.3,hz),(g*hx,H1-.3,-hz)],DARK,(0,-1,0),2.) for g in(1,-1)]
m.poly([(-hx+.8,F,-hz+.8),(hx-.8,F,-hz+.8),(hx-.8,F,hz-.8),(-hx+.8,F,hz-.8)],FLAGS,(0,1,0),2.4); m.solid((0,F-.2,0),(hx,.2,hz)); T0,T1=-2.4,3.1          # the stairs go up along the south wall, from z = T0 to T1
def storey(y,x1,z1): 
    for a,b,c,d in((-8.75,x1,-z1,z1),(-x1,-8.75,-z1,T0-.3),(-x1,-8.75,T1,z1)): m.box(((a+b)/2,y-.13,(c+d)/2),((b-a)/2,.13,(d-c)/2),PLANK,m=2.4,skip='x+x-z+z-')
    m.poly([(-8.75,y,T0-.3),(-8.75,y,T1),(-8.75,y-.26,T1),(-8.75,y-.26,T0-.3)],DARK,(-1,0,0),2.); m.poly([(-x1,y,T0-.3),(-8.75,y,T0-.3),(-8.75,y-.26,T0-.3),(-x1,y-.26,T0-.3)],DARK,(0,0,1),2.); m.poly([(-x1,y,T1),(-8.75,y,T1),(-8.75,y-.26,T1),(-x1,y-.26,T1)],DARK,(0,0,-1),2.); m.rail((-8.7,y,T0-.3),(-8.7,y,T1),1.,1.8); m.rail((-10.1,y,T0-.36),(-8.75,y,T0-.36),1.,1.4) if y>H1 else None
storey(H1,hx+.1,hz+.1); storey(H2,hx+.1,hz+.1); stairs(m,(-9.5,F,T0-.1),(-9.5,H1,T1),.62,PLANK) if H1-F<(T1-T0)*.72 else stairs(m,(-9.5,F,T0-.9),(-9.5,H1,T1),.62,PLANK); stairs(m,(-9.5,H1,T0-.1),(-9.5,H2,T1),.62,PLANK)
def inner(y,h,z,x0,x1,doors): m.panel((x0,z-.07),(x1,z-.07),(0,-1),.14,y,y+h,[(d-x0,.55,y,y+2.15,0,'') for d in doors],PLASTER,m=2.6,cap=0,sill=0); [m.box((d+g*.61,y+1.1,z),(.07,1.1,.11),DARK,hit=0,skip='y-') for d in doors for g in(1,-1)]; [m.box((d,y+2.24,z),(.7,.08,.11),DARK,hit=0) for d in doors]
def across(y,h,x,z0,z1,doors=(),sides=(0,0)): m.panel((x-.07,z0),(x-.07,z1),(-1,0),.14,y,y+h,[(d-z0,.55,y,y+2.15,0,'') for d in doors],PLASTER,m=2.6,cap=0,sill=0,sides=sides)      # sides: an end that stands free is closed
for y,h,e in((F,H1-F-.26,-.72),(H1,H2-H1-.26,.12),(H2,H3-H2-.1,.12)):
    z=1.15; inner(y,h,-z,-7.47,hx+e,(-4.,2.2,7.4)); across(y,h,-7.4,-hz-e,-z+.07); across(y,h,-7.4,z-.07 if y>F else z+4.9,hz+e,(),(0,0) if y>F else (1,0))      # where two of these thin walls meet at a corner, each begins at the outer face of the other: no slit, nothing stands proud
    if y>F: inner(y,h,z,-7.47,hx+e,(-5.4,0.9,7.4) if y<5 else (-5.4,2.2,7.4)); [across(y,h,x,z+.07,hz+e) for x in(-2.2,4.9 if y>5 else 5.2)]
    else: inner(y,h,z,3.33,hx+e,(7.4,)); across(y,h,3.4,z-.07,hz+e)
    for x in((-1.2,4.8)): across(y,h,x,-hz-e,-z-.07)
roof(m,-hx-.4,hx+.4,-hz-.4,hz+.4,H3,6.2,.8,cols=5,gone=((1,3),),ends=3,eth=.3); [truss(m,x,-hz-.1,hz+.1,H3-.02,6.) for x in(-6.8,-2.2,2.4,7.)]
m.box((0,H1-.13,hz+1.5),(2.,.12,1.1),PLANK,m=2.); m.rail((-1.95,H1,hz+2.5),(1.95,H1,hz+2.5)); [m.rail((g*1.95,H1,hz+.5),(g*1.95,H1,hz+2.5),1.1,1.1) for g in(1,-1)]; [m.log((g*1.8,-.1,hz+2.4),(g*1.8,H1-.3,hz+2.4),.13,DARK,7) for g in(1,-1)]   # the balcony, over the door
for x,z in((7.9,-5.9),(-5.5,-5.9)): m.box((x,H3+3.4,z+.9),(.55,4.7,.45),STONE,m=2.,up=1,skip='y-'); m.box((x,H3+8.2,z+.9),(.7,.12,.6),PLASTER,m=1.6)
with m.sub(0,F,0):                                             # below: where they sat in the evening, the pantry, the study
    with m.sub(-5.5,0,-hz+.8,0): fireplace(m,.9,1.5,.6,1.3,1)
    chair(m,-4.8,-3.,150,0,1); chair(m,-6.4,-3.2,210,0,1); rug(m,-5.5,-3.2,1.,.8); m.table(-2.4,-4.,.6,.45); mug(m,-2.2,.86,-4.); [m.box((.5+k*.9,.0+.4,-5.2),(.4,.4,.35),PLANK,m=1.4) for k in range(3)]; m.shelf(2.,-5.55,0,1.5,2.,0,0); [m.log((.9+.4*k,.72,-5.5),(.9+.4*k,.98,-5.5),.1,[METAL,ROPE,CANVAS][k%3],8,0,1.,.07) for k in range(6)]; sacks(m,3.8,-3.,70,3); desk(m,7.8,-4.4,180,0); chair(m,7.8,-3.5,180); bookcase(m,9.9,-3.4,-90,1.4,2.7,2); m.shelf(6.,-5.55,0,.9,2.1)
    longtable(m,0.01,.1,0) if 0 else None
    with m.sub(-3.6,0,3.9): longtable(m,1.9,.55,1,rnd(80),.5); candle(m,0,.825,0)
    [wardrobe(m,x,5.35,180,k) for k,x in enumerate((-6.6,2.4))]; m.table(7.4,3.8,.9,.6); m.blades(9.6,0,2.4,-90,5); m.crate(5.,0,5.2,.35,10); chest(m,9.4,5.1,200,1); [m.box((9.3,.0+.2+.36*k,3.9),(.4,.17,.28),[PLANK,DARK][k%2],(0,k*7,0),0,1.2) for k in range(2)]; lampstand(m,1.4,2.2)
with m.sub(0,H1,0):                                            # the first floor: four rooms for two each
    for k,(x,z,t) in enumerate(((-6.7,-5.2,0),(-2.,-5.2,0),(1.1,-5.2,0),(3.6,-5.2,0),(6.,-5.2,0),(9.6,-5.2,0),(-6.7,5.3,180),(-3.2,5.3,180),(8.,5.3,180))): bed1(m,x,z+(.35 if z<0 else -.35),t,(0,1,0,0,2,1,0,1,0)[k])
    wardrobe(m,-4.9,-6.2,0); washstand(m,-1.9,-2.2,-90); chest(m,2.4,-2.,180); desk(m,7.8,-6.1,0,1); chair(m,7.8,-5.2,180); chest(m,9.8,-2.2,250,1); wardrobe(m,-5.1,6.2,180,1); rug(m,-5.,3.6,1.2,.7); rug(m,2.4,-3.6,.9,.6); wardrobe(m,5.75,4.6,90); washstand(m,10.4,3.8,-90); chair(m,1.6,4.6,200); m.table(3.8,5.9,.6,.4); candle(m,3.8,.86,5.9); stool(m,3.4,2.6); m.box((0.9,1.02,3.4),(.02,.01,.02),PAPER,hit=0) if 0 else None
    [m.box((-2.09,.9+.14*k,2.),(.012,.008,.09+.03*(k%2)),DARK,hit=0) for k in range(7)]         # somebody has been measured here every year; seven times
    for x in(-5.4,4.4,8.): [drape(m,x+g*.62,2.75,6.53,.2,1.9,180,CLOTH if x<5 else CANVAS,0) for g in(1,-1)]
with m.sub(0,H2,0):                                            # under the roof: one long room of beds, the washing, and the room of the last keeper
    for k,x in enumerate((-6.8,-5.,-2.4)): bed1(m,x,-5.1,0,(0,2,0)[k],.42)
    [m.log((-.6,2.1,z),(4.4,2.1,z),.012,ROPE,4,0,ends=0) for z in(-3.,-4.6)]; [m.log((x,0,z),(x,2.16,z),.04,DARK,5,0) for x in(-.6,4.4) for z in(-3.,-4.6)]; [m.box((-.1+k*.95,1.55,-3. if k%2 else -4.6),(.4,.5,.012),[CANVAS,FLAG,CANVAS][k%3],hit=0,m=1.4) for k in range(5)]; m.log((1.,0,-5.9),(1.,.5,-5.9),.42,PLANK,10,1); water(m,1.,.51,-5.9,.36,None,10)
    bed1(m,9.7,-4.9,0,0,.65); desk(m,6.8,-6.05,0,2); chair(m,6.8,-5.2,180); bookcase(m,5.1,-3.4,90,1.1,2.3,1); rug(m,7.6,-3.4,1.1,.8); pictureframe(m,10.98,1.7,-2.6,.5,.38,-90,PAPER) ; chest(m,-6.6,5.4,170); chest(m,-3.4,5.6,190,1); m.crate(-5.2,0,5.7,.4,20); broken_planks(m,r,1.4,4.4,5); m.crate(3.7,0,5.6,.45,5); m.crate(3.6,.9,5.6,.3,35); bed1(m,9.6,4.9,180,2,.42); stool(m,7.,3.); m.log((7.,.46,3.),(7.,.5,3.),.1,PAPER,6,0,1.)
[m.lantern(x,y+2.75,0) for x in(-3.,5.) for y in(F,H1)]; m.lantern(-3.,H2+2.4,0); [wallamp(m,x,2.9,hz,0) for x in(-1.1,1.9)]
m.box((-.4,.02,hz+.9),(1.6,.18,.9),FLAGS,m=2.,skip='y-z-'); m.bench(6.4,hz+.6,1.2,.2); m.barrel(9.8,0,hz+.6)
for x,y,z,w,n in((-4,F,0,1,'house'),(1.2,H1,0,1,'house 1'),(1.2,H2,0,1,'house 2'),(0,H1,hz+1.5,1,'house balcony'),(-6.6,H1,3,1,'bedroom'),(8,H2,-3.6,1,'keeper'),(8,F,-3,1,'study')): m.room(x,y+.02,z,w,n)
m.at(); row_of(1,(101,65),(101,75),7.6)
# ---- the stables along the east wall, open to the court, with a smithy at one end. x runs south, z = -4 is the open side ----
WE=unit(A(*V[3])-A(*V[2])); WD=A(WE[0],0,WE[1]); WO=A(-WE[1],0,WE[0]); WO=WO if WO[0]>0 else -WO; EX=lambda u,s_:(V[2][0]+WE[0]*u+WO[0]*s_,V[2][1]+WE[1]*u+WO[2]*s_)
ET=math.degrees(math.atan2(-WE[1],WE[0])); sx,sz=EX(49.,-7.3); m=new('stable',sx,sz); m.at(sx,0,sz,ET); r=rnd(44); hx,hz=13.5,4.
m.poly([(-hx,.12,-hz),(hx,.12,-hz),(hx,.12,hz),(-hx,.12,hz)],DIRT,(0,1,0),3.); m.poly([(-hx,-.1,-hz),(hx,-.1,-hz),(hx,.12,-hz),(-hx,.12,-hz)],DIRT,(0,0,-1),3.)
Q=[(-hx-.4,3.5,-hz-.9),(hx+.4,3.5,-hz-.9),(hx+.4,6.6,hz-.02),(-hx-.4,6.6,hz-.02)]; m.plate(Q,.16,SLATE,DARK,DARK,2.6,1)
RY=lambda z:3.5+3.1/(2*hz+.88)*(z+hz+.9)-.27                    # the middle of a rafter: right under the skin of the roof
for x in np.linspace(-hx,hx,7): m.log((x,-.1,-hz),(x,3.33,-hz),.17,DARK,7); m.log((x,-.1,.3),(x,RY(.3)-.2,.3),.13,DARK,6); m.log((x,RY(-hz-.75),-hz-.75),(x,RY(hz-.1),hz-.1),.1,DARK,5,0); m.log((x,2.55,-hz),(x+(.8 if x<hx-1 else -.8),3.3,-hz),.07,DARK,5,0)      # posts, and rafters from the wall down to the eaves: they carry the roof from below and end with it
m.log((-hx-.3,RY(-hz)-.23,-hz),(hx+.3,RY(-hz)-.23,-hz),.13,LOG,7,0,4.); m.log((-hx,RY(.3)-.22,.3),(hx,RY(.3)-.22,.3),.12,LOG,6,0,4.); m.log((-hx,RY(hz-.2)-.2,hz-.2),(hx,RY(hz-.2)-.2,hz-.2),.1,LOG,6,0,4.)      # the beam at the eaves, one in the middle, and a plate at the wall: the rafters lie on all three
for g in(1,-1): m.box((g*hx,2.,1.9),(.08,2.05,2.05),PLANK,m=2.2,up=1,skip='y-')
for k,x in enumerate((-11.25,-6.75,-2.25,2.25)):                 # four stalls: a wall of boards between two posts with a rail on top, two bars in front from post to post, a trough at the wall
    m.box((x+2.25,.8,1.9),(.06,.75,1.7),PLANK,m=1.8,skip='y-'); m.log((x+2.25,1.6,.3),(x+2.25,1.6,3.62),.07,LOG,6,0); m.log((x+2.25,.05,3.6),(x+2.25,1.66,3.6),.09,DARK,6,0); [m.log((x-2.25,y,.3),(x+2.25,y,.3),.05,LOG,6,0) for y in(.75,1.2)]; m.solid((x,.95,.3),(2.25,.32,.06)); m.box((x,.5,3.5),(1.2,.3,.32),DARK,m=1.6); [m.box((x+g*.95,.1,3.5),(.08,.1,.26),DARK,hit=0,m=1.2) for g in(1,-1)]; m.box((x,.82,3.5),(1.05,.04,.24),ROPE,hit=0,m=1.,skip='y-')
for x,z,y in((-12.9,-2.7,0),(-11.75,-2.7,0),(-12.3,-2.7,.62)): m.box((x,.43+y,z),(.52,.31,.36),THATCH,m=1.3); [m.box((x+g*.28,.43+y,z),(.02,.317,.367),ROPE,hit=0,m=1.) for g in(1,-1)]      # three bales of straw by the first post, stacked straight
for i,(x,z,y) in enumerate(((5.2,3.3,0),(6.3,3.3,0),(5.2,2.5,0),(6.3,2.5,0),(5.2,3.3,.62),(6.3,3.3,.62),(5.75,2.5,.62),(5.75,3.3,1.24))):      # the bay beside the stalls: straw for the winter, stacked straight against the wall
    m.box((x,.43+y,z),(.52,.31,.36),THATCH,hit=0,m=1.3); [m.box((x+g*.28,.43+y,z),(.02,.317,.367),ROPE,hit=0,m=1.) for g in(1,-1)]
m.solid((5.75,.75,2.9),(1.1,.65,.8))
m.box((10.6,.6,3.),(1.,.6,.8),STONE,m=1.6,skip='y-'); m.box((10.6,1.23,3.),(.7,.04,.5),DARK,hit=0,m=1.,skip='y-'); m.kit('embers',10.6,1.25,3.,0,(.9,1.,.7)); m.box((10.6,4.9,3.45),(.5,3.2,.4),STONE,m=2.,up=1,skip='y-'); m.poly([(9.5,2.3,2.1),(11.7,2.3,2.1),(11.1,3.4,3.05),(10.1,3.4,3.05)],METAL,(0,.95,-1.1),2.); [m.poly([(10.6+g*1.1,2.3,2.1),(10.6+g*1.1,2.3,3.8),(10.6+g*.5,3.4,3.4),(10.6+g*.5,3.4,3.05)],METAL,(g,.5,0),2.) for g in(1,-1)]
m.log((8.6,.06,1.2),(8.6,.6,1.2),.3,LOG,9); m.box((8.6,.72,1.2),(.5,.12,.15),METAL); m.box((9.05,.79,1.2),(.17,.06,.09),METAL,hit=0); m.blades(12.6,.06,-1.6,-90,6); m.table(8.,3.2,.8,.4,.85,DARK); m.box((7.8,.96,3.2),(.3,.02,.04),METAL,(0,30,0),0); m.barrel(12.7,.06,.6,.38,.8)
for x in(-6.75,2.25,11.): m.lantern(x,3.,-3.8)
wagon(m,-9.,-7.6,8,0,2.2,1); m.crate(-4.5,0,-5.6,.45,20); m.room(3.4,.1,-2.6,1,'stables'); m.at(); row_of(1,EX(38,-7),EX(60,-7),4.6)

# ---- the sunken garden: a terrace around it, and paths and beds a man's height below. The last keeper has looked after it ----
gx,gz=111.4,140.2; m=new('garden',gx,gz); m.at(gx,0,gz,0); r=rnd(45); OX,OZ,IX,IZ,GH=10.6,8.2,6.6,4.6,2.1; F=.05
O_=[(-OX,-OZ),(OX,-OZ),(OX,OZ),(-OX,OZ)]; I_=[(-IX,-IZ),(IX,-IZ),(IX,IZ),(-IX,IZ)]
for k,o in enumerate(((0,-1),(1,0),(0,1),(-1,0))):
    a,b,c,d=O_[k],O_[(k+1)%4],I_[(k+1)%4],I_[k]; m.poly([(a[0],-.2,a[1]),(b[0],-.2,b[1]),(b[0],GH,b[1]),(a[0],GH,a[1])],STONE,(o[0],0,o[1]),2.4)
    if k!=0: m.poly([(d[0],0,d[1]),(c[0],0,c[1]),(c[0],GH,c[1]),(d[0],GH,d[1])],STONE,(-o[0],0,-o[1]),2.4)
    else: m.poly([(-IX,0,-IZ),(IX-1.7,0,-IZ),(IX-1.7,GH,-IZ),(-IX,GH,-IZ)],STONE,(0,0,1),2.4)
    m.poly([(a[0],GH,a[1]),(b[0],GH,b[1]),(c[0],GH,c[1]),(d[0],GH,d[1])],FLAGS,(0,1,0),2.4)
for c,h in(((0,(OZ+IZ)/2),(OX,(OZ-IZ)/2)),((0,-(OZ+IZ)/2),(OX,(OZ-IZ)/2)),((-(OX+IX)/2,0),((OX-IX)/2,IZ)),(((OX+IX)/2,0),((OX-IX)/2,IZ))): m.solid((c[0],GH/2-.1,c[1]),(h[0],GH/2+.1,h[1]))
stonestairs(m,(-7.4,-OZ-2.95),(-7.4,-OZ),1.3,-.02,GH,3); stonestairs(m,(IX-4.6,-IZ+.86),(IX-1.7,-IZ+.86),.85,F,GH,2) if 0 else stonestairs(m,(IX-.86,-IZ+2.95),(IX-.86,-IZ),.85,F,GH,3)
m.poly([(-IX,F,-IZ),(IX,F,-IZ),(IX,F,IZ),(-IX,F,IZ)],FLAGS,(0,1,0),2.4)
for x0,x1,z0,z1 in((-5.7,-2.2,1.6,3.7),(-5.7,-2.2,-3.7,-1.2),(1.9,4.4,1.8,3.7)):    # beds. One of them is freshly dug
    m.box(((x0+x1)/2,.2,(z0+z1)/2),((x1-x0)/2,.17,(z1-z0)/2),STONE,m=1.4,skip='y-y+'); m.poly([(x0,.37,z0),(x1,.37,z0),(x1,.37,z1),(x0,.37,z1)],DIRT,(0,1,0),2.); m.b.append(m.b[-1])
    m.b.pop()
[m.box((x,.45,z),(.13,.1,.13),[CANVAS,ROPE][k%2],(20,k*50,10),0,.7) for k,(x,z) in enumerate((x,z) for x in(-5.2,-4.3,-3.4,-2.6) for z in(-3.2,-2.4,-1.7))]; m.log((-2.9,.37,2.9),(-2.6,1.5,3.3),.022,PLANK,4,0); m.box((-2.93,.4,2.86),(.12,.15,.015),METAL,(15,30,0),0)
m.log((0.,F,0.),(0.,.5,0.),1.55,STONE,12,1,2.); water(m,0,.52,0,1.3,None,12); m.log((0,.5,0),(0,1.7,0),.16,STONE,8,1,2.); m.log((0,1.55,0),(0,1.75,0),.3,PLASTER,10,1,2.,.62); water(m,0,1.77,0,.52,None,10)
def oldtree(m,r,x,y,z,H):                                      # a dead tree
    p=A(x,y-.2,z); q=A(x+.5,y+H*.3,z-.2); s_=A(x+.1,y+H*.62,z+.3); m.log(p,q,.42,LOG,8,1,3.,.32,0); m.log(q,s_,.32,LOG,8,1,3.,.22,0); m.log(s_,s_+A(-.6,H*.38,.2),.22,LOG,7,1,3.,.05,0)
    for k in range(7): a=k*2.3; b=(q if k<3 else s_)+A(0,(k%3)*H*.06,0); e=b+A(cos(a),.75,sin(a))*H*(.3-.02*k); m.log(b-A(0,.1,0),e,.14,LOG,5,k<3,2.5,.05,0); m.log(e,e+A(cos(a+.8),.5,sin(a+.8))*H*.13,.05,LOG,4,0,2.5,.015,0); m.log(b+(e-b)*.6,b+(e-b)*.6+A(cos(a-1.),.6,sin(a-1.))*H*.12,.045,LOG,4,0,2.5,.015,0)
    for k in range(5): a=k*1.26; m.log((x+cos(a)*1.1,y-.12,z+sin(a)*1.1),(x,y+.5,z),.1,LOG,5,0,2.,.2,0)
oldtree(m,r,-8.6,GH,5.6,9.)
for x in(3.4,6.2,9.):                                          # a walk under beams on the north side
    for z in(IZ+.5,OZ-.6): m.log((x,GH,z),(x,GH+2.6,z),.12,DARK,7)
    m.log((x,GH+2.65,IZ),(x,GH+2.65,OZ),.1,DARK,6,0)
for z in(IZ+.5,OZ-.6): m.log((2.8,GH+2.5,z),(9.6,GH+2.5,z),.1,LOG,6,0)
[m.log((2.9+.75*k,GH+2.66,IZ),(2.9+.75*k,GH+2.66,OZ),.05,PLANK,4,0) for k in range(9)]; m.bench(6.2,IZ+2.9,1.5,.2,GH); candle(m,7.2,GH+.49,IZ+2.9,.12)
for a,b in(((-IX,-IZ-.25),(IX-1.9,-IZ-.25)),((IX+.25,-IZ-.2),(IX+.25,IZ+.25)),((IX+.25,IZ+.25),(-IX-.25,IZ+.25)),((-IX-.25,IZ+.25),(-IX-.25,-IZ-.25))):       # a low wall of little pillars
    a,b=A(a[0],GH,a[1]),A(b[0],GH,b[1]); L=np.linalg.norm(b-a); n=round(L/.8); yaw=math.degrees(math.atan2(b[0]-a[0],b[2]-a[2])); m.box((a+b)/2+A(0,.82,0),(.16,.07,L/2),PLASTER,(0,yaw,0),0,1.8); m.solid((a+b)/2+A(0,.45,0),(.14,.45,L/2),(0,yaw,0))
    for k in range(n): 
        if r.random()<.88: p=a+(b-a)*(k+.5)/n; m.log(p,p+A(0,.75,0),.1,STONE,6,0,1.6,.07,0)
m.box((-9.4,GH+.35,-5.),(.7,.35,.7),STONE,m=1.4,skip='y-'); m.box((-9.4,GH+.73,-5.),(.6,.03,.6),DIRT,hit=0,skip='y-'); m.barrel(9.6,GH,-6.6,.36,.9); m.crate(-3.6,GH,-7.,.34,20); m.room(0,F+.02,-2.9,1,'garden'); m.room(4,GH+.02,-6.4,1,'terrace'); m.at(); ring_of(1,gx-3,gz,8.6); ring_of(1,gx+3,gz,8.6)

# ---- what is in the smaller towers ----
def fit(t,name,L):
    m=[q for q in M if q.name==name][0]
    for j,doors,things in L: furnish(t,m,j,{k:1 for k in doors},things)
    return m
m=fit(TW,'wick',[(0,(),[drums]),(7,(0,),[shelfful])])
m=fit(TL,'loft',[(0,(),[coils])])
with middle(TL,m,6): m.table(1.2,-3.6,.8,.35); sacks(m,-2.8,2.6,200,3); m.log((-6.62,1.9,0),(6.62,1.9,0),.05,LOG,5,0); m.box((1.2,.86,-3.6),(.3,.008,.2),PAPER,(0,14,0),0,0,skip='y-')
m=fit(TT,'tanner',[(0,(),[drums])])
with middle(TT,m,5,-TT.rot*180/pi):                           # skins on frames, tubs, and a bed behind a cloth
    for k,(x,z,t) in enumerate(((-4.6,-4.4,40),(4.5,4.3,215),(4.6,-4.2,-40))):
        with m.sub(x,0,z,t): [m.log((g*.8,0,0),(g*.8,2.,0),.05,LOG,5,0) for g in(1,-1)]; [m.log((-.85,y,0),(.85,y,0),.045,LOG,5,0) for y in(.35,1.9)]; m.box((0,1.12,0),(.58,.6,.012),[CANVAS,ROPE,CANVAS][k],hit=0,m=1.5); [m.log((g*.58,1.12+h_*.6,0),(g*.8,1.12+h_*.78,0),.012,ROPE,4,0,1.,ends=0) for g in(1,-1) for h_ in(1,-1)]; m.solid((0,1.,0),(.85,1.,.06))      # laced to its frame at the four corners
    m.log((-4.6,0,4.2),(-4.6,.62,4.2),.6,PLANK,11,1); water(m,-4.6,.61,4.2,.53,None,11)
m=fit(TS,'stump',[(0,(1,),[drums,boxes,racks]),(3,(0,2),[bunk,shelfful,drums])])
with middle(TS,m,3): longtable(m,1.3,.5,1,rnd(87),.6)
with middle(TS,m,5,205):                                      # the old stone thrower has not been moved for so long that a bird has built a nest in its spoon
    [m.box((g*.8,.42,0),(.14,.2,2.5),DARK,m=2.) for g in(1,-1)]; [m.box((0,.42,z),(.7,.13,.13),DARK,hit=0) for z in(-2.1,0,2.1)]; [m.log((g*1.,.42,z),(g*1.2,.42,z),.42,PLANK,12,1,2.) for g in(1,-1) for z in(-1.7,1.7)]; [m.log((g*.8,.6,.3),(g*.72,2.6,.6),.11,DARK,6,0) for g in(1,-1)]; [m.log((g*.8,.6,1.9),(g*.72,2.5,.65),.08,DARK,5,0) for g in(1,-1)]; m.log((-.95,2.6,.6),(.95,2.6,.6),.12,DARK,7,0)
    m.log((0,.55,1.),(0,2.4,-2.4),.12,LOG,7,1,3.,.08); m.log((0,2.32,-2.4),(0,2.55,-2.52),.2,PLANK,9,0,1.,.36); m.log((0,2.5,-2.5),(0,2.6,-2.55),.3,ROPE,9,0,1.); m.log((-.7,.6,.95),(.7,.6,.95),.17,ROPE,8,0,1.); m.solid((0,1.2,0),(.8,.9,1.6))
    for q in range(3): [m.log((2.6+(i+q*.5)*.42,.0+q*.33,1.2+j*.42+q*.2),(2.6+(i+q*.5)*.42,.38+q*.33,1.2+j*.42+q*.2),.2,STONE,7,0,1.6) for i in range(3-q) for j in range(3-q)]
    m.solid((3.,.5,1.6),(.6,.5,.6))
m=fit(TC,'cistern',[(0,(2,),[drums,coils]),(6,(0,3),[shelfful,boxes])]); m.log((V[2][0]+1.,.16,V[2][1]),(V[2][0]+1.,TC.top+5.5,V[2][1]),.2,METAL,8,1,3.)
with middle(TC,m,0): m.log((1.,0,-.55),(1.,1.2,-.55),.16,METAL,8,1,2.); m.log((1.,1.05,-.55),(1.,1.7,.6),.05,PLANK,5,0); m.log((1.,.8,-.7),(1.,.75,-1.05),.06,METAL,6,0); m.log((1.,0,-1.2),(1.,.42,-1.2),.3,PLANK,9,1,2.)
m=fit(TH,'turret',[(0,(0,2),[]),(5,(0,3,1,2),[]),])
m=fit(GL,'gateleft',[(0,(2,),[racks,drums]),(6,(4,),[bunk,stove]),(10,(0,),[works,boxes])])
m=fit(GR,'gateright',[(0,(1,),[drums,racks]),(3,(0,),[bunk]),(5,(2,),[works])])
with middle(GR,m,7,-GR.rot*180/pi):                           # where the keeper of the gate lived, with a tube to look at the moor
    bed1(m,-5.2,-5.,0,0,.55); wardrobe(m,-3.6,-6.3,0); rug(m,-4.6,-2.6,1.,.7); m.table(4.6,-4.8,.9,.6); chair(m,4.6,-3.8,180); mug(m,4.3,.86,-4.6); bookcase(m,-6.5,4.,90,1.,2.3,1); lampstand(m,-5.6,2.2); [m.log((5.2,0+0.,4.6),(5.2+cos(a)*.4,-0.,4.6+sin(a)*.4),.025,PLANK,4,0) if 0 else m.log((5.2,1.15,4.6),(5.2+cos(a)*.45,0,4.6+sin(a)*.45),.025,PLANK,4,0) for a in(.3,2.4,4.5)]; m.log((4.8,1.,4.3),(6.1,1.5,5.2),.05,METAL,8,0,1.,.075)
m=[q for q in M if q.name=='gate'][0]
with m.sub(G0[0],Yg,G0[1],gt): m.crate(-6.3,0,2.8,.42,10); m.barrel(6.4,0,3.,.38,.95); m.bench(1.5,3.3,1.6,.2); coil(m,-6.4,0,-2.9,.34,4); racks_=None; crown(m,0,3.9,1.,3.3,1.,.5,88)
# ---- high bridges ----
m=new('ropes',30,150); D0=lambda t,k,y,out=0.,c=None:(A(t.x,y,t.z) if c is None else c)+t.dirs(k)[0]*(t.ap+out)
Y6,Y8=B.ys[1],B.ys[2]
def landing(m,p,q,w=1.2,out=1.7):                              # a small deck with struts in front of a door
    d=unit((A(*q)-A(*p))*A(1,0,1)); s_=np.cross(A(0,1,0),d); p=A(*p); yaw=math.degrees(math.atan2(d[0],d[2])); m.box(p+d*(out/2-.35)-A(0,.15,0),(w,.12,out/2+.35),PLANK,(0,yaw,0),1,2.); [m.log(p+d*(out*.8)+s_*g*w*.8-A(0,.2,0),p-d*.1+s_*g*w*.8-A(0,2.,0),.09,DARK,5,0) for g in(1,-1)]; return p+d*out
def span(m,p,q,sag,w=1.): a=landing(m,p,q); b=landing(m,q,p); bridge(m,a-A(0,.0,0),b,sag,w)
span(m,D0(B,0,Y6,0,btop(Y6)),D0(TL,0,TL.top,.3+.0),.5); span(m,D0(B,4,Y6,0,btop(Y6)),D0(TW,0,TW.ys[1]),3.2); span(m,D0(B,5,Y8,0,btop(Y8)),D0(TH,1,TH.top,.8),2.2)
m=new('ropes2',100,48); span(m,D0(GR,0,GR.top,1.1),D0(TT,1,TT.top,1.4),1.8); m=None
for n_,t,k,y in(('jet1',TH,3,TH.top),):                       # places to jump off
    m=new(n_,TH.x,TH.z); o,d=t.dirs(k); c=A(t.x,y,t.z)+o*(t.ap+.8); yaw=math.degrees(math.atan2(o[0],o[2])); m.box(c+o*1.6-A(0,.13,0),(.9,.08,1.9),PLANK,(0,yaw,0),1,2.); [m.log(c+o*2.6+d*g*.7-A(0,.2,0),c+d*g*.7-A(0,2.2,0)-o*.9,.08,DARK,5,0) for g in(1,-1)]

# ---- the yard: a floor of flagstones, a well, stairs up to the walls, and what stands around ----
r=rnd(46); m=new('yard',72,104)
def inside(x,z,off=3.4):
    for (x0,z0),(x1,z1) in zip(V,V[1:]+V[:1]):
        d=unit(A(x1-x0,z1-z0)); n_=A(d[1],-d[0]); n_=n_ if n_@A(70-x0,110-z0)>0 else -n_
        if n_@A(x-x0,z-z0)<off: return False
    return True
HOUSE=[(31,104,8.6,26.6,0),(31,68.4,7.2,10,0),(101,69.5,7.2,11.6,0),(LX,LZ,18.,8.2,LT),(gx,gz,10.7,8.3,0),(sx,sz,13.6,4.1,ET)]; TOWERS=[(38.2,176.8,10.6),(*V[0],6.5),(*V[1],6.5),(*V[2],8.),(*V[3],7.),(*V[4],9.),(43.1,126,6.4),(*gl,6.8),(*gr_,8.)]
def built(x,z,e=0.): return any(abs((euler(0,-t)@A(x-a,0,z-b))[0])<hx_+e and abs((euler(0,-t)@A(x-a,0,z-b))[2])<hz_+e for a,b,hx_,hz_,t in HOUSE) or any(math.hypot(x-a,z-b)<q+e for a,b,q in TOWERS)
C=3.; cells=set()
for i in range(-26,27):
    for k in range(-32,33):
        x,z=72+(i+.5)*C,104+(k+.5)*C; road=(abs(x-64.5)<9 and z<70 and z>50) or abs(x-66)<30 and abs(z-108)<44
        if inside(x,z,2.4) and not built(x,z,-1.8): cells.add((i,k))      # the whole yard is paved
used=set(); wide=lambda x,z:1.1+1.1*abs(math.sin(x*12.9898+z*78.233)*43758.5453%1)      # how far the trodden earth reaches out from a corner of the paving
for i,k in sorted(cells):                                      # slabs of one, two or four fields. Each lies a little higher or lower than the next, and each has another part of the picture, as large as it likes: no two look alike
    if (i,k) in used: continue
    ni,nk=[(1,1),(2,1),(1,2),(2,2),(1,1),(2,2)][int(r.integers(0,6))]
    if any((i+a_,k+b_) not in cells or (i+a_,k+b_) in used for a_ in range(ni) for b_ in range(nk)): ni=nk=1
    used.update((i+a_,k+b_) for a_ in range(ni) for b_ in range(nk))
    x,z=72.17+i*C,104.23+k*C; y=.085+U(r,-.012,.012); s_=float(r.choice([2.6,3.,3.6,4.4])); m.poly([(x,y,z),(x+C*ni,y,z),(x+C*ni,y,z+C*nk),(x,y,z+C*nk)],FLAGS if r.random()>.22 else STONE,(0,1,0),s_,s_*U(r,.85,1.2),U(r,0,1))
for i,k in cells:
    x,z=72.17+i*C,104.23+k*C
    for (di,dk),P,n_ in(((1,0),((x+C,z),(x+C,z+C)),(1,0)),((-1,0),((x,z+C),(x,z)),(-1,0)),((0,1),((x+C,z+C),(x,z+C)),(0,1)),((0,-1),((x,z),(x+C,z)),(0,-1))):      # where the paving ends, trodden earth runs out into the grass, ragged
        if (i+di,k+dk) not in cells and not built((P[0][0]+P[1][0])/2+n_[0]*1.2,(P[0][1]+P[1][1])/2+n_[1]*1.2,.3):
            w0,w1=wide(*P[0]),wide(*P[1]); m.poly([(P[0][0],.07,P[0][1]),(P[1][0],.07,P[1][1]),(P[1][0]+n_[0]*w1,-.03,P[1][1]+n_[1]*w1),(P[0][0]+n_[0]*w0,-.03,P[0][1]+n_[1]*w0)],DIRT,(0,1,0),3.4,3.4,U(r,0,1))
    for (di,dk),P,n_ in(((1,0),((x+C,z),(x+C,z+C)),(1,0,0)),((-1,0),((x,z),(x,z+C)),(-1,0,0)),((0,1),((x,z+C),(x+C,z+C)),(0,0,1)),((0,-1),((x,z),(x+C,z)),(0,0,-1))):
        if (i+di,k+dk) not in cells: m.poly([(P[0][0],-.04,P[0][1]),(P[1][0],-.04,P[1][1]),(P[1][0],.085,P[1][1]),(P[0][0],.085,P[0][1])],FLAGS,n_,3.)
m=new('things',50,140); r=rnd(47); well(m,34,150)
wagon(m,57.,152.,64,0,2.2,1)
for k,(x,z,t) in enumerate(((49.4,112,0),(49.6,92,0),(88.,152.,LT),(92.6,79.,90))): m.at(x,.09,z,t); m.bench(0,0,.2,1.3) if t==0 else m.bench(0,0,1.3,.2); m.at()
for k,(x,z) in enumerate(((52.,60.),(77.,60.),(50.,100.),(92.4,88.),(66.,156.),(98.,126.),(28.,160.),(86.,149.))): m.log((x,-.2,z),(x,3.1,z),.09,DARK,6); m.log((x,2.9,z),(x+.75,3.05,z),.05,DARK,5,0); m.lantern(x+.7,2.6,z); m.box((x,.2,z),(.22,.2,.22),STONE,m=1.2,skip='y-')
with m.sub(20.4,0,152.6,-60):                                  # firewood, stacked under a small roof
    for q in range(5):
        for j in range(12-q%2): m.log((-2.+j*.36+.18*(q%2),.2+q*.31,-.5),(-2.+j*.36+.18*(q%2),.2+q*.31,.6),.17,LOG,6,0)
    m.solid((0,.8,.05),(2.2,.8,.55)); m.plate([(-2.6,2.2,-1.),(2.6,2.2,-1.),(2.6,2.9,1.1),(-2.6,2.9,1.1)],.1,SLATE,DARK,DARK,2.,1); [m.log((x,-.1,z),(x,2.2+(z+1)*.33,z),.09,DARK,5) for x in(-2.4,2.4) for z in(-.8,.9)]
m=new('steps',14,92); r=rnd(48)                                # up to the walk on the west wall and on the north wall
def wallstairs(m,p,q,u0,u1,w=1.15):                            # along the inner side of a wall, in two parts with a landing
    d=unit(A(q[0]-p[0],q[1]-p[1])); n_=A(d[1],-d[0]); n_=n_ if n_@A(70-p[0],110-p[1])>0 else -n_; f=lambda u,s_:tuple(A(*p)+d*u+n_*s_); s_=(3.+4.05+2*w)/2; hw=(4.05+2*w-3.)/2; sg=1 if u1>u0 else -1;      # they stand against the wall itself (its inner face is 3 m from its middle): they stood a metre off it, and the top landing was a pier of its own beside the way on the wall
    L=abs(u1-u0)-2.4; um=u0+sg*L/2; ym=W/2; D=A(d[0],0,d[1])*sg; N_=A(n_[0],0,n_[1]); up=A(0,1,0); rt=np.cross(up,D); side=2 if rt@N_>0 else 1
    a,b=f(u0,s_),f(um,s_); c,e=f(um+sg*1.2,s_),f(u1-sg*1.2,s_); stonestairs(m,a,b,hw,0,ym,side); stonestairs(m,c,e,hw,ym,W,side,0)
    for (p0,p1,y) in((b,c,ym),(e,f(u1,s_),W)):
        P=[A(p0[0],y,p0[1])+N_*hw,A(p1[0],y,p1[1])+N_*hw,A(p1[0],y,p1[1])-N_*hw,A(p0[0],y,p0[1])-N_*hw]; m.poly(P,FLAGS,up,2.6); m.poly([P[0]*A(1,0,1),P[1]*A(1,0,1),P[1],P[0]],STONE,N_,2.6); m.raw((P[0]+P[2])/2-up*y/2,(np.linalg.norm(P[1]-P[0])/2,y/2,hw),D,up)
    y0=A(*[f(u1,s_)[0],0,f(u1,s_)[1]]); m.poly([y0+N_*hw,y0-N_*hw,y0-N_*hw+up*W,y0+N_*hw+up*W],STONE,D,2.6)
    z=lambda u,y:A(f(u,4.05+2*w-.08)[0],y,f(u,4.05+2*w-.08)[1]); m.rail(z(u0,0),z(um,ym),1.,2.); m.rail(z(um+sg*1.2,ym),z(u1-sg*1.2,W),1.,2.); m.rail(z(um,ym),z(um+sg*1.2,ym),1.,1.2)
wallstairs(m,V[4],V[0],46.,66.); 
m=new('steps2',60,188); wallstairs(m,V[1],V[2],8.,28.) 
# ---- outside the gate: a dry ditch with banks of earth, and a bridge of stone over it ----
m=new('ditch',*GX(0,-14)); m.at(*[GX(0,0)[0],0,GX(0,0)[1]],gt); r=rnd(49)
def bank(m,x0,x1,z,h=2.7,w0=4.6,w1=1.1):
    n=max(2,round((x1-x0)/4)); f=lambda i:(x0+(x1-x0)*i/n,z+.7*sin(i*1.9+x0),h*(.02 if i in(0,n) else 1+.14*sin(i*2.7)))
    for i in range(n):
        (a,za,ha),(b,zb,hb)=f(i),f(i+1)
        for s0,q0,s1,q1 in((-w0,0,-w1,1),(-w1,1,w1,1),(w1,1,w0,0)): m.poly([(a,ha*q0-.06,za+s0),(b,hb*q0-.06,zb+s0),(b,hb*q1-.06,zb+s1)],DIRT,(0,1,s0+s1),3.); m.poly([(a,ha*q0-.06,za+s0),(b,hb*q1-.06,zb+s1),(a,ha*q1-.06,za+s1)],DIRT,(0,1,s0+s1),3.)
        if 0<i<n-1:
            for s0,s1 in((-w0,-w1),(w1,w0)): t=math.hypot(w0-w1,h); m.raw(((a+b)/2,h/2-.2,(za+zb)/2+(s0+s1)/2),((b-a)/2+.1,.2,t/2),(1,0,0),(0,w0-w1,(1 if s0>=0 else -1)*h))
            m.raw(((a+b)/2,h/2-.1,(za+zb)/2),((b-a)/2+.1,h/2,w1+.2),(1,0,0),(0,1,0))
for k in ():                                            # sharpened posts on the banks
    x=-33+k*2.4
    if abs(x)<14.5 or x>27.5 or r.random()<.2: continue
    m.log((x,1.9,-16.6),(x+U(r,-.2,.2),3.9+U(r,-.3,.3),-18.6),.11,DARK,5,0,2.,.02,0)
for g in(1,-1):                                                # the sides of the bridge, with pillars for lamps
    m.box((g*8.8,.45,-13.5),(.45,.75,7.8),STONE,m=2.4,skip='y-'); m.box((g*8.8,1.26,-13.5),(.6,.09,8.1),PLASTER,m=2.,hit=0)
    for z in(-6.2,-13.5,-20.8): pier(m,g*8.8,z,.7,.7,-.2,2.5,cap=None); m.box((g*8.8,2.56,z),(.82,.06,.82),PLASTER,hit=0,m=1.6); m.lantern(g*8.8,2.97,z) if 0 else m.kit('lantern',g*8.8,2.97,z,0,2.1)      # a big lantern stands on each pillar: it was a glowing block in a cage
wagon(m,16.5,-23.4,20,0,2.2,0); m.at()
for x in(-32,-24,-16): ring_of(1,*GX(x,-15.5),5.)
for x in(16,24): ring_of(1,*GX(x,-15),5.)
[ring_of(1,*GX(g*9.,z),1.6) for g in(1,-1) for z in(-7,-13.5,-20)]
#MORE
# ==== the land around: rocks, small hills, groups of trees, bushes ====
def boulder(m,r,x,y,z,R,flat=.7,hit=1):                         # a rock with uneven sides
    n=7; ph=r.uniform(0,6.3,4); yaw=U(r,0,6.3); q=[(0.,1.02),(.45,.9),(.78,.45),(1.,-.1)]
    def f(a,k): rr,h=q[k]; g=1+.2*sin(2*a+ph[0])+.13*sin(3*a+ph[1])+.09*sin(5*a+k*1.7+ph[2]); return A(x+cos(a+yaw)*rr*g*R,y+h*R*flat*(1+.14*sin(a+ph[3])*(k>0)),z+sin(a+yaw)*rr*g*R*.85)
    for k in range(3):
        for i in range(n):
            a,b=2*pi*i/n,2*pi*(i+1)/n; P=[f(a,k),f(b,k),f(b,k+1),f(a,k+1)] if k else [f(a,0),f(b,1),f(a,1)]; rock(m,P,sum(P)/len(P)-A(x,y-.4*R,z),i+k*3)
    if hit: m.solid((x,y+R*flat*.42,z),(R*.8,R*flat*.5,R*.68),(0,-math.degrees(yaw),0))
ROCK=(STONE,.45,.03,.29,.18)                                    # the part of the picture that rocks are painted with, the inside of one block: tile, corner, size
def rock(m,P,n,k=0):
    P=[A(*p) for p in P]; g=np.cross(P[1]-P[0],P[2]-P[0]); 
    if np.dot(g,n)<0: P.reverse()
    t,u0,v0,w,h_=ROCK; T=[(0,0),(1,0),(1,1),(0,1)] if len(P)==4 else [(0,0),(1,0),(.5,1)]; T=T[k%len(T):]+T[:k%len(T)]; m.face(P,[(u0+a*w,v0+b*h_) for a,b in T],t)
for i in range(4):                                              # rocks with bushes between them
    m=new('rocks%d'%i); r=rnd(i+500)
    for k in range([5,7,4,9][i]): a,q=U(r,0,6.3),U(r,0,[3.,5.,2.4,7.][i])*(k>0); boulder(m,r,cos(a)*q,-.25,sin(a)*q,U(r,.5,1.2)*(2.2 if k==0 else 1.)*[1.,1.25,.7,1.5][i],U(r,.6,.9),1)
for i in range(3):                                              # small hills with a rocky side
    m=new('hill%d'%i); r=rnd(i+520); Rk=[13.,18.,24.][i]; h=[4.2,6.5,9.5][i]; n=18; rg=6; ph=r.uniform(0,6,3)
    f=lambda a,q:A(cos(a)*q*Rk*(1+.15*sin(2*a+ph[0])+.08*sin(5*a+ph[1])),h*max(0.,1-q*q)**1.3*(1+.16*sin(3*a+ph[2])*q)-.08,sin(a)*q*Rk*(1+.15*sin(2*a+ph[0])+.08*sin(5*a+ph[1])))
    for a in range(n):
        for q in range(rg): a0,a1=2*pi*a/n,2*pi*(a+1)/n; P=[f(a0,q/rg),f(a1,q/rg),f(a1,(q+1)/rg),f(a0,(q+1)/rg)]; m.face(P if q else P[1:],[(0,0),(1,0),(1,1),(0,1)] if q else [(1,0),(1,1),(0,1)],DIRT)
    for q in(.12,): [m.solid((0,h*(1-q*q)**1.3/2-.2,0),(Rk*q*.92,h*(1-q*q)**1.3/2,Rk*q*.38),(0,t,0)) for t in(0,45,90,135)]      # six layers that follow the slope down to its foot: nobody walks into the side of the hill
    for a in range(n):                                          # the slope itself is solid, piece by piece: you walk up it, and nobody walks into the side of the hill
        for q in range(1,rg):
            a0,a1=2*pi*a/n,2*pi*(a+1)/n; C_=[f(a0,q/rg),f(a1,q/rg),f(a1,(q+1)/rg),f(a0,(q+1)/rg)]; x_=(C_[1]-C_[0]+C_[2]-C_[3])/2; s_=(C_[3]-C_[0]+C_[2]-C_[1])/2; n_=np.cross(x_,s_); n_=unit(n_ if n_[1]>0 else -n_); wx=max(np.linalg.norm(C_[1]-C_[0]),np.linalg.norm(C_[2]-C_[3]))/2; m.raw(sum(C_)/4-n_*.25,(wx,.25,np.linalg.norm(s_)/2+.05),x_,n_)
    for k in range(9+i*4): a,q=(U(r,-.9,.9) if k%3 else U(r,0,6.3)),U(r,.25,1.02); p=f(a,q); boulder(m,r,p[0],p[1]-.4,p[2],U(r,.7,1.7)*(1+.25*i),U(r,.6,1.),k%2==0)
LEAF=[(.005,.02,.82,.565),(.375,.655,.85,.985)]                # where the two big bushes are in the picture of the leaves: x0, y0, x1, y1
def leafcard(m,c,ex,ey,k,n):
    x0,y0,x1,y1=LEAF[k]; P=[c-ex-ey,c-ex+ey,c+ex+ey,c+ex-ey]; T=[(x0,y0),(x0,y1),(x1,y1),(x1,y0)]
    for side in(1,-1):
        Q,Z=(P,T) if side>0 else (P[::-1],T[::-1]); a=len(m.v); [(m.v.append(p),m.n.append(n),m.u.append(t)) for p,t in zip(Q,Z)]; m.t+=[a,a+1,a+2,a,a+2,a+3]
WOODS=4; WPT=[]
def crown(m,r,spine,H,pine):                                    # the leaves of one tree: real shapes. spine(t): where the trunk is at the part t of its height
    if pine:
        for j in range(4): t=j/3; R=H*(.2*(1-t)+.075); m.kit('tier',*spine(min(.97,.36+.17*j)),U(r,0,360),(R,H*(.3-.03*j),R))
        return
    top=spine(.86); m.kit('crown%d'%int(r.integers(0,3)),*top,U(r,0,360),(H*.24,H*.19,H*.24))
    for q in range(3):
        a=q*2.094+U(r,-.4,.4); t=.56+.08*q; s=H*U(r,.14,.18); b=spine(t); c_=b+A(cos(a),0,sin(a))*H*.17+A(0,H*.03,0)
        m.log(b-A(0,s*.5,0),c_,.1,DARK,4,0,3.,.04,0); m.kit('twig%d'%((q+int(H))%3),*c_,U(r,0,360),(s*1.15,s*.85,s*1.15),rot=(U(r,-15,15),U(r,0,360),U(r,-15,15)))
for i in range(WOODS):                                          # dark, crooked trees of the moor: trunk and leaves are one model
    m=new('wood%d'%i); r=rnd(i+540); pts=[]
    while len(pts)<8:
        p=(U(r,-17,17),U(r,-17,17))
        if math.hypot(*p)<18 and all(math.hypot(p[0]-q[0],p[1]-q[1])>7 for q in pts): pts.append(p)
    WPT.append(pts)
    for k,(x,z) in enumerate(pts):
        H=U(r,10,23); a0=U(r,0,6.3); w=H*.024+.12; P=[A(x,-.4,z)]+[A(x+cos(a0+q)*H*.05*q,H*[.3,.62,.97][q-1],z+sin(a0+q)*H*.05*q) for q in(1,2,3)]
        for q in range(3): m.log(P[q],P[q+1],w*[1,.75,.5][q],LOG,7,1,4.,w*[.75,.5,.15][q],0)
        for q in range(4): a=q*1.57+U(r,-.4,.4); m.log((x+cos(a)*w*2.8,-.1,z+sin(a)*w*2.8),(x,w*2.2,z),w*.3,LOG,5,0,2.,w*.42,0)
        pine=k%2==0; spine=lambda t:P[1]+(P[2]-P[1])*(t-.3)/.32 if t<.62 else P[2]+(P[3]-P[2])*(t-.62)/.35
        crown(m,r,spine,H,pine)
for i in range(2):
    l=new('shrub%d'%i); r=rnd(i+560)
    for q in range(4): a=q*1.6; s=U(r,.55,1.05); l.kit('crown%d'%(q%3),cos(a)*U(r,.6,1.9),s*.38,sin(a)*U(r,.6,1.9),U(r,0,360),(s,s*.62,s))

# ==== layout 0: the old keep. The castle of the game itself, lived in and mended by the last people who were there ====
# Nothing is put down by eye: a thing only gets a place where the triangles of the castle leave it room, where a floor carries it, and where doors and stairs stay free.
OLD=[t for k,t in FACTS['level7']['tris'].items()]+[FACTS['level7']['coll']['UtgardTower_Baked/Staricase_Collider']]; OLD=np.concatenate(OLD); GR_=.1
def dots(T,box,st=.05):                                         # points all over some triangles, as far as they are inside a box: x0, x1, y0, y1, z0, z1. One triangle after the other: the big ones have millions
    lo,hi=A(*box[::2]),A(*box[1::2])
    for t in T:
        Q=[t[0],t[1],t[2]]
        for k in range(3):                                      # cut it at the box first
            n=np.zeros(3); n[k]=1; Q=clip(Q,n,hi[k]) if Q else Q; Q=clip(Q,-n,-lo[k]) if Q else Q
        for u,v in zip(Q[1:],Q[2:]):
            a,b=u-Q[0],v-Q[0]; n=int(max(np.linalg.norm(a),np.linalg.norm(b),np.linalg.norm(b-a))/st)+1; g=(np.arange(n+1)/n).astype('f4'); i,j=np.meshgrid(g,g); k=i+j<=1.00001; yield (Q[0]+a*i[k][:,None]+b*j[k][:,None]).astype('f4')
class Room:                                                     # one floor of the castle, as a picture with squares of 10 cm
    def __init__(s,m,x0,x1,z0,z1,y,high=2.1,keep=()):
        s.m,s.x0,s.z0,s.y=m,x0,z0,y; W_,H_=int((x1-x0)/GR_)+1,int((z1-z0)/GR_)+1; q=OLD[(OLD[:,:,0].max(1)>x0)&(OLD[:,:,0].min(1)<x1)&(OLD[:,:,2].max(1)>z0)&(OLD[:,:,2].min(1)<z1)&(OLD[:,:,1].max(1)>y-.2)&(OLD[:,:,1].min(1)<y+high)]; 
        s.fl=np.full((H_,W_),np.nan); s.ob=np.zeros((H_,W_),bool)
        if y<.5: s.fl[:]=0.
        for P in dots(q,(x0,x1,y-.2,y+high,z0,z1),.07):
            i,k=((P[:,0]-x0)/GR_).astype(int),((P[:,2]-z0)/GR_).astype(int); g=(i>=0)&(i<W_)&(k>=0)&(k<H_); P,i,k=P[g],i[g],k[g]
            if y>=.5: a=abs(P[:,1]-y)<.13; s.fl[k[a],i[a]]=P[a,1]
            b=(P[:,1]>y+.16)&(P[:,1]<y+high); s.ob[k[b],i[b]]=1
        s.stone=s.ob.copy(); s.keep=np.zeros_like(s.ob); zz,xx=np.mgrid[0:H_,0:W_]; s.xx,s.zz=x0+(xx+.5)*GR_,z0+(zz+.5)*GR_
        for a,b,r in keep: s.keep|=np.hypot(s.xx-a,s.zz-b)<r
        if y<.5:                                                # down here the walls are hollow: nothing goes in there
            for P in dots(FACTS['level7']['tris']['UtgardTower_Baked/CastleRuinsTop'],(x0,x1,8.,12.,z0,z1),.07): i,k=((P[:,0]-x0)/GR_).astype(int),((P[:,2]-z0)/GR_).astype(int); g=(i>=0)&(i<W_)&(k>=0)&(k<H_); s.keep[k[g],i[g]]=1
        s.n=0
    def cells(s,x,z,yaw,hx,z0,z1):                              # the squares under a rectangle: hx to both sides, from z0 (its back) to z1
        a,b=np.meshgrid(np.arange(-hx+.05,hx,.1),np.arange(z0+.05,z1,.1)); c,d=cos(RA(yaw)),sin(RA(yaw)); i=((x+a*c+b*d-s.x0)/GR_).astype(int).ravel(); k=((z-a*d+b*c-s.z0)/GR_).astype(int).ravel(); g=(i>=0)&(k>=0)&(i<s.ob.shape[1])&(k<s.ob.shape[0]); return k[g],i[g],bool(g.all())
    def fits(s,x,z,yaw,hx,z0,z1,front=0.):
        k,i,al=s.cells(x,z,yaw,hx,z0,z1)
        if not al or s.ob[k,i].any() or s.keep[k,i].any(): return None
        f=s.fl[k,i]
        if np.isnan(f).mean()>.02 or np.nanmax(f)-np.nanmin(f)>.07: return None
        if front: k,i,al=s.cells(x,z,yaw,hx*.8,z1,z1+front); 
        if front and (not al or s.ob[k,i].mean()>.02 or np.isnan(s.fl[k,i]).mean()>.05): return None
        return float(np.nanmin(f))
    def take(s,x,z,yaw,hx,z0,z1): k,i,_=s.cells(x,z,yaw,hx+.1,z0-.05,z1+.1); s.ob[k,i]=1
    def wall(s,f,hx,deep,near,front=.6,tries=None):             # with its back to a wall, as near to a point as it goes; f draws it, looking to +z from its back
        zz,xx=np.nonzero(~s.ob&~np.isnan(s.fl)); d=np.hypot(s.xx[zz,xx]-near[0],s.zz[zz,xx]-near[1]); o=np.argsort(d)[:14000]
        for j in o:
            x,z=s.xx[zz[j],xx[j]],s.zz[zz[j],xx[j]]
            if not s.near_stone(zz[j],xx[j]): continue
            for yaw in s.turns(x,z):
                k,i,al=s.cells(x,z,yaw,hx*.9,-.42,-.02)
                if not al or s.stone[k,i].reshape(4,-1).any(0).mean()<.8: continue
                y=s.fits(x,z,yaw,hx,.04,deep,front)
                if y is None: continue
                with s.m.sub(x,y,z,yaw): f(s.m)
                s.take(x,z,yaw,hx,0,deep); s.n+=1; return x,y,z,yaw
        print('! no place at a wall for',getattr(f,'__name__','?'),'near',near,'at',s.y); return None
    def near_stone(s,k,i): a=s.stone[max(0,k-2):k+3,max(0,i-2):i+3]; return a.any()
    def turns(s,x,z):                                           # the directions that look away from the stone next to it
        k,i=int((z-s.z0)/GR_),int((x-s.x0)/GR_); a=s.stone[max(0,k-9):k+10,max(0,i-9):i+10]; kk,ii=np.nonzero(a); dx,dz=i-(ii+max(0,i-9)),k-(kk+max(0,k-9)); w=1/(np.hypot(dx,dz)+.5)**3; t=math.degrees(math.atan2((dx*w).sum(),(dz*w).sum())); return [t+q for q in(0,4,-4,8,-8,13,-13,20,-20)]
    def free(s,f,hx,hz,near,yaw=0.,clear=.0,spin=0,rng=6.):     # anywhere on the floor, its middle as near to a point as it goes
        zz,xx=np.nonzero(~s.ob&~np.isnan(s.fl)); d=np.hypot(s.xx[zz,xx]-near[0],s.zz[zz,xx]-near[1]); o=np.argsort(d); o=o[d[o]<rng][::3]
        for j in o:
            x,z=s.xx[zz[j],xx[j]],s.zz[zz[j],xx[j]]
            for t in((yaw,) if not spin else (yaw,yaw+90,yaw+45,yaw-45)):
                y=s.fits(x,z,t,hx+clear,-hz-clear,hz+clear)
                if y is None: continue
                with s.m.sub(x,y,z,t): f(s.m)
                s.take(x,z,t,hx,-hz,hz); s.n+=1; return x,y,z,t
        print('! no place for',getattr(f,'__name__','?'),'near',near,'at',s.y); return None
    def high(s,f,near,up,wide=.35,tall=.6):                     # at a wall over the heads: lamps, cloths, pictures. up: how high over the floor
        T=OLD[(OLD[:,:,0].max(1)>near[0]-9)&(OLD[:,:,0].min(1)<near[0]+9)&(OLD[:,:,2].max(1)>near[1]-9)&(OLD[:,:,2].min(1)<near[1]+9)&(OLD[:,:,1].max(1)>s.y+up-tall)&(OLD[:,:,1].min(1)<s.y+up+tall)]; S=np.zeros_like(s.ob)
        for P in dots(T,(near[0]-9,near[0]+9,s.y+up-tall,s.y+up+tall,near[1]-9,near[1]+9),.07): i,k=((P[:,0]-s.x0)/GR_).astype(int),((P[:,2]-s.z0)/GR_).astype(int); g=(i>=0)&(k>=0)&(i<S.shape[1])&(k<S.shape[0]); S[k[g],i[g]]=1
        keep_=s.stone; s.stone=S; zz,xx=np.nonzero(~S&~np.isnan(s.fl)); d=np.hypot(s.xx[zz,xx]-near[0],s.zz[zz,xx]-near[1]); done=None
        for j in np.argsort(d)[:9000]:
            x,z=s.xx[zz[j],xx[j]],s.zz[zz[j],xx[j]]
            if not s.near_stone(zz[j],xx[j]): continue
            for yaw in s.turns(x,z)[:5]:
                k,i,al=s.cells(x,z,yaw,wide,-.25,-.0); q,p_,al2=s.cells(x,z,yaw,wide+.1,.1,.75)
                if al and al2 and S[k,i].reshape(-1,max(1,len(np.arange(-wide+.05,wide,.1)))).any(0).all() and not S[q,p_].any(): done=(x,s.y+up,z,yaw); break
            if done: break
        s.stone=keep_
        if done is None: print('! no place up at a wall near',near,'at',s.y); return
        with s.m.sub(*done): f(s.m)
        s.n+=1
def fire(m): fireplace(m,1.05,1.75,.7,1.5,1)
def fire_cold(m): fireplace(m,1.,1.6,.65,1.3,0)
def bed_(k,w=.5): return lambda m:bed1(m,0,1.08,0,k,w)
def lamp_(m): wallamp(m,0,0,0)
def cloth_(w,h): return lambda m:drape(m,0,0,.09,w,h,0,CLOTH,1,1)
def picture_(m): pictureframe(m,0,0,.05,.55,.42,0,PAPER,3)
def dining(L,k=1): return lambda m:longtable(m,L,.55,1,rnd(k),.6)
def desk_(m): desk(m,0,.45,0,1)
def seat(m): chair(m,0,0,0,0,1)
def bench_(m): m.bench(0,.25,.9,.18)
def cask(m): kegs(m,0,.55,0,2,2)
def ladder_wall(m): [m.log((g*.24,0,.75),(g*.24,3.4,.1),.04,PLANK,5,0) for g in(1,-1)]; [m.log((-.24,.35*i,.75-.0669*i),(.24,.35*i,.75-.0669*i),.025,PLANK,4,0,ends=0) for i in range(1,9)]
def crates_(m): m.crate(-.45,0,.5,.42,5); m.crate(.5,0,.45,.36,-9); m.crate(-.4,.84,.48,.3,25)
def tub(m): m.log((0,0,0),(0,.55,0),.5,PLANK,12,1); m.log((0,.12,0),(0,.17,0),.52,METAL,12,0,ends=0); water(m,0,.5,0,.44); m.box((0,.56,0),(.5,.02,.1),PLANK,hit=0)
def brazier(m): m.log((0,.62,0),(0,.9,0),.24,METAL,9,1,1.,.36); [m.log((cos(a)*.34,0,sin(a)*.34),(cos(a)*.2,.66,sin(a)*.2),.025,METAL,4,0) for a in(.5,2.6,4.7)]; m.log((0,.88,0),(0,.93,0),.3,DARK,9,0,1.); m.kit('hearth',0,.9,0,0,(.56,.62,.56))
def firewood(m): [m.log((-1.+j*.3+.15*(q%2),.15+q*.26,.12),(-1.+j*.3+.15*(q%2),.15+q*.26,1.),.14,LOG,6,0) for q in range(4) for j in range(7-q%2)]; m.solid((0,.55,.55),(1.05,.55,.45))
def horsebox(m): m.box((0,.35,.35),(1.1,.3,.3),DARK,m=1.6,skip='y-'); m.box((0,.67,.35),(.98,.04,.22),ROPE,hit=0,m=1.,skip='y-')
def straw(m): m.box((0,.32,0),(.75,.32,.5),ROPE,hit=1,m=1.2,skip='y-'); m.box((.1,.9,.05),(.7,.28,.45),ROPE,(0,9,0),1,1.2,skip='y-')
def cart(l=1): return lambda m:wagon(m,0,0,0,0,1.9,l)
def workbench(m): m.box((0,.86,.4),(1.2,.05,.38),PLANK,m=1.8); [m.box((g*1.05,.41,.4),(.07,.41,.32),DARK,hit=0,skip='y-') for g in(1,-1)]; m.box((.2,.93,.4),(.6,.02,.05),PLANK,(0,12,0),0); m.box((-.6,.94,.35),(.1,.04,.05),METAL,(0,40,0),0); m.log((-.85,.91,.5),(-.85,1.06,.5),.07,METAL,7,0,1.); m.box((0,1.55,.05),(1.1,.4,.03),DARK,hit=0,m=1.6); [m.box((-.8+.4*k,1.5,.1),(.03,.22,.012),METAL,(0,0,6*(k%2)),0,1.) for k in range(5)]
def small_tent(m): tent(m,0,0,0)
def campfire_(m): campfire(m,0,0,1,1.)
def shed_(w=2.6,d=1.8,h=2.5):                                   # a lean-to against a wall: posts in front, slates over it
    def f(m):
        [m.log((x,-.05,d*2-.15),(x,h,d*2-.15),.11,DARK,7) for x in(-w+.15,0,w-.15)]; m.log((-w,h,d*2-.15),(w,h,d*2-.15),.1,DARK,6,0); m.log((-w,h+.95,.12),(w,h+.95,.12),.09,DARK,6,0); [m.log((-w+.2+k*(2*w-.4)/4,h+.05,d*2+.1),(-w+.2+k*(2*w-.4)/4,h+1.,.1),.06,PLANK,5,0) for k in range(5)]; m.plate([(-w-.2,h+.02,d*2+.35),(w+.2,h+.02,d*2+.35),(w+.2,h+1.14,.06),(-w-.2,h+1.14,.06)],.09,SLATE,DARK,DARK,2.,1); m.box((-w+.07,(h)/2,d),(.05,h/2,d-.2),PLANK,m=2.,up=1,skip='y-')
    return f
def rails_gap(m,a,b): m.rail(a,b,1.05,1.6)
D1=(37.55,176.05)                                               # the middle of the big tower
# the big tower: a hall, a room to sleep, a room for books, and the top
m=new('o_hall',*D1); r=rnd(200); q=Room(m,26,50,164,188,10.26,2.3,keep=((45.3,169.5,3.2),(40.5,167.4,2.6),(47.,175.5,3.),(33.5,169,1.5)))
q.wall(fire,1.75,1.1,(29.3,177.),1.); q.wall(cask,1.05,1.15,(30.2,172.),.6); q.wall(shelfful,1.2,.55,(31.,182.5)); q.wall(racks,1.0,.4,(35.8,168.)); q.wall(boxes,1.,1.05,(44.,181.5),.4)
q.free(dining(2.1,201),2.15,1.15,(37.3,177.),25,.15,1); q.free(seat,.32,.32,(32.4,176.4),-60); q.free(seat,.32,.32,(32.6,178.4),-110); q.free(lambda m:m.barrel(0,0,0,.36,.9),.4,.4,(33.4,181.6)); q.free(lambda m:sacks(m,0,0,0,2),.55,.35,(43.,182.4),40)
[q.high(lamp_,n,2.4) for n in((29.5,174.),(33.5,184.),(43.,169.),(45.6,179.))]; q.high(cloth_(.55,2.4),(30.4,180.5),4.6,.5,1.8); q.high(cloth_(.55,2.4),(36.,167.8),5.2,.5,1.8); q.high(picture_,(31.6,170.4),2.)
m=new('o_sleep',*D1); q=Room(m,26,50,164,188,28.63,2.2,keep=((37.5,185.,1.7),(44.,184.,1.5),(33.,168.5,1.5)))
for k,n in enumerate(((30.,176.),(30.6,172.6),(31.5,180.),(36.,168.6),(40.,168.8))): q.wall(bed_((0,1,2,0,1)[k]),.56,2.15,n,.4)
q.wall(cupboard,.72,.7,(33.6,182.6)); q.wall(stove,.45,1.1,(43.4,171.4),.7); q.wall(lambda m:washstand(m,0,.3,0),.4,.6,(29.4,178.)); [q.free(lambda m,k=k:chest(m,0,0,0,k%2),.5,.32,n,a) for k,(n,a) in enumerate((((33.4,175.4),-80),((36.6,172.4),10),((33.6,178.8),-120)))]
q.free(lambda m:(m.table(0,0,.6,.45),mug(m,.2,.86,.1),mug(m,-.2,.86,-.1,1),candle(m,0,.86,.2)),.65,.5,(38.6,177.4),20); q.free(lambda m:stool(m,0,0),.2,.2,(39.8,177.6)); q.free(lambda m:stool(m,0,0),.2,.2,(37.4,177.)); q.free(lambda m:rug(m,0,0,1.5,.9),1.5,.9,(35.8,175.6),15,0,1); [q.high(lamp_,n,2.) for n in((29.6,174.4),(35.,184.),(41.6,169.6))]; q.high(cloth_(.5,1.9),(32.,170.2),4.,.45,1.6)
m=new('o_study',*D1); q=Room(m,26,50,164,188,47.12,2.2,keep=((37.8,186.,2.4),(37.5,183.5,1.4)))
for k,n in enumerate(((30.,176.),(31.,172.8),(33.4,182.))): q.wall(lambda m,k=k:bookcase(m,0,.24,0,1.05,2.4,k+3),1.1,.48,n,.6)
q.wall(works,.8,1.45,(43.6,180.4),.3); q.wall(maps,.95,.95,(45.2,177.),.5); q.free(lambda m:(m.table(0,0,1.2,.7),m.box((0,.862,0),(.8,.008,.5),PAPER,(0,6,0),0,0,skip='y-'),candle(m,1.,.86,.4),[m.box((-.9,.9+.07*k,-.3),(.17,.033,.12),[FLAG,DARK,METAL][k%3],(0,k*23,0),0,.9) for k in range(4)]),1.25,.75,(37.8,177.),25,.2,1); q.free(seat,.32,.32,(38.,175.2),0); q.free(seat,.32,.32,(38.2,178.8),180); q.free(lambda m:lampstand(m,0,0),.22,.22,(34.4,178.2)); q.wall(trunks,1.,.75,(41.,183.),.4); [q.high(lamp_,n,2.1) for n in((29.8,174.4),(44.6,178.6),(35.6,184.2))]
m=new('o_top',*D1); q=Room(m,26,50,164,188,65.1,1.4,keep=((38.2,176.8,3.6),(40.2,169.1,2.4),(39.2,173.,1.6)))
q.free(brazier,.4,.4,(43.6,180.),0); q.free(lambda m:m.crate(0,0,0,.42,0),.45,.45,(33.6,182.4),30); q.free(lambda m:m.crate(0,0,0,.34,0),.36,.36,(34.8,183.2),10); q.free(lambda m:m.barrel(0,0,0,.36,.95),.4,.4,(43.6,173.6)); q.free(lambda m:(m.bench(0,0,1.1,.2)),1.1,.22,(37.6,184.),0,0,1); q.free(lambda m:coil(m,0,0,0,.3,4),.32,.32,(44.8,176.6))
# the small tower: stores, a room for arrows and ropes, and the room of the one who watched
D2=(37.9,213.3); m=new('o_small',*D2)
q=Room(m,30,46,205,221,17.44,2.2); [q.wall(f,w,d,n,.5) for f,w,d,n in((cask,1.05,1.15,(35.,215.)),(shelfful,1.2,.55,(37.6,217.4)),(boxes,1.,1.05,(40.8,215.)),(drums,1.05,.95,(39.,209.6)))]; q.free(lambda m:sacks(m,0,0,0,3),.8,.35,(36.4,210.6),20); q.high(lamp_,(41.6,213.),2.2); q.high(lamp_,(34.2,212.4),2.2)
q=Room(m,30,46,205,221,30.94,2.2); [q.wall(f,w,d,n,.5) for f,w,d,n in((racks,1.,.4,(34.6,213.3)),(coils,1.2,.85,(38.,217.4)),(workbench,1.25,.85,(41.2,213.)))]; q.free(lambda m:m.crate(0,0,0,.4,0),.42,.42,(36.4,210.4),15); q.high(lamp_,(39.6,216.8),2.2); q.high(lamp_,(35.6,209.6),2.2)
q=Room(m,30,46,205,221,44.44,2.2,keep=((37.8,209.6,1.7),)); [q.wall(f,w,d,n,.4) for f,w,d,n in((bed_(1),.56,2.15,(35.,214.6)),(desk_,.8,.9,(40.8,214.8)),(trunks,1.,.75,(38.,217.4)))]; q.free(seat,.32,.32,(39.6,213.6),110); q.high(lamp_,(41.4,212.2),2.); q.high(picture_,(35.2,216.),1.9)
# the wide walks at 10 m: a small camp of the people who mended the place. West, north, east
PATHS=[v for k,v in FACTS['level7']['paths'].items() if '#' not in k]
m=new('o_west',33,128); r=rnd(210); q=Room(m,18,47,70,164,10.26,2.6,keep=((46.,150.,4.),(38.,164.,3.),(24.,150.,1.5)))
q.wall(shed_(2.8,1.9),3.,4.1,(24.,122.),.6); q.wall(shed_(2.3,1.6,2.4),2.5,3.5,(22.,96.),.6); q.wall(workbench,1.25,.9,(21.,108.),.8); q.wall(firewood,1.1,1.05,(27.5,150.),.6); q.wall(ladder_wall,.4,.85,(31.6,125.),.5)
q.free(small_tent,3.,2.6,(27.,142.),70,.2,1); q.free(campfire_,1.3,1.3,(33.,150.),0,.3); q.free(cart(),1.3,2.3,(35.6,142.),30,.2,1); q.free(dining(1.9,211),2.,1.15,(38.,121.),10,.2,1); q.free(brazier,.4,.4,(34.4,126.)); q.free(tub,.55,.55,(26.4,102.))
[q.wall(f,w,d,n,.4) for f,w,d,n in((crates_,.95,1.,(20.4,116.)),(drums,1.05,.95,(28.4,88.)),(boxes,1.,1.05,(20.6,82.)),(bench_,.95,.5,(28.,96.)),(coils,1.2,.85,(43.6,132.)),(drums,1.05,.95,(44.,118.)),(bench_,.95,.5,(30.,106.)))]
def washing(m):                                                # a line between two posts, with cloths on it
    [m.log((g*2.6,0,0),(g*2.6,2.2,0),.06,LOG,5,1) for g in(1,-1)]; m.log((-2.6,2.12,0),(2.6,2.12,0),.014,ROPE,4,0); [m.box((-1.9+k*.95,1.62,0),(.36,.48,.012),[CANVAS,FLAG,CANVAS,CANVAS,FLAG][k],hit=0,m=1.4) for k in range(5)]
q.free(washing,2.75,.35,(24.8,92.),90,.1,1); [q.high(lamp_,n,2.) for n in((36.4,113.4),(31.,130.))]
m=new('o_north',84,172); q=Room(m,46,120,156,189,10.26,2.6,keep=((49.,170.,3.),(48.,160.,3.),(47.,184.,2.)))
q.wall(shed_(3.,1.9),3.2,4.1,(66.,187.),.6); q.wall(shed_(2.4,1.6,2.4),2.6,3.5,(104.,187.),.6); q.wall(firewood,1.1,1.05,(74.,187.),.5); q.wall(horsebox,1.15,.7,(98.,187.),.6); q.wall(workbench,1.25,.9,(82.,187.),.8)
q.free(small_tent,3.,2.6,(88.,166.),20,.2,1); q.free(small_tent,3.,2.6,(97.,170.),-60,.2,1); q.free(campfire_,1.3,1.3,(91.,173.),0,.3); q.free(cart(),1.3,2.3,(58.,176.),50,.2,1); q.free(washing,2.75,.35,(80.,176.),20,.1,1); q.free(dining(1.8,212),1.9,1.15,(70.,174.),-10,.2,1); q.free(straw,.9,.65,(101.6,180.),15); q.free(tub,.55,.55,(62.,163.)); q.free(brazier,.4,.4,(76.,162.))
[q.wall(f,w,d,n,.4) for f,w,d,n in((crates_,.95,1.,(56.,187.)),(boxes,1.,1.05,(90.,157.)),(drums,1.05,.95,(112.,187.)),(bench_,.95,.5,(76.,157.)),(coils,1.2,.85,(118.,176.)),(crates_,.95,1.,(108.,158.)))]
m=new('o_east',115,104); q=Room(m,102,121,28,158,10.26,2.6)
[q.wall(f,w,d,n,.4) for f,w,d,n in((shed_(2.3,1.5,2.4),2.5,3.3,(119.,128.)),(drums,1.05,.95,(119.,116.)),(firewood,1.1,1.05,(119.,106.)),(crates_,.95,1.,(119.,90.)),(workbench,1.25,.9,(119.,78.)),(bench_,.95,.5,(111.,140.)),(boxes,1.,1.05,(119.,66.)),(coils,1.2,.85,(111.,124.)),(drums,1.05,.95,(118.,146.)))]
q.free(brazier,.4,.4,(114.6,98.)); q.free(small_tent,2.9,2.5,(115.,70.),90,.1,1); q.free(brazier,.4,.4,(112.,58.))
m=new('o_bridge',37.7,197); q=Room(m,33,43,185,208,47.13,2.2,keep=((37.7,186.,1.4),(37.7,207.,1.2)))
q.wall(bench_,.95,.5,(39.6,196.),.4); q.wall(drums,1.05,.95,(36.,201.),.3); q.free(brazier,.4,.4,(39.,191.)); 
# under the roof beside the court: stalls, straw, carts, a smith's corner. Only between the pillars
m=new('o_barn',101,95); q=Room(m,92.4,110,75,115,0.,2.6,keep=((103.3,102.,2.6),(93.,95.,1.)))
def stall(m): m.box((-1.6,.75,1.5),(.06,.75,1.4),PLANK,m=1.8,skip='y-'); m.box((1.6,.75,1.5),(.06,.75,1.4),PLANK,m=1.8,skip='y-'); m.box((0,.5,.4),(1.2,.3,.3),DARK,m=1.6); m.box((0,.82,.4),(1.05,.04,.22),ROPE,hit=0,m=1.,skip='y-'); m.box((.2,.07,1.9),(1.1,.06,.8),ROPE,(0,17,0),0,1.2,skip='y-'); [m.box((g*.95,1.15,2.86),(.5,.05,.04),LOG,hit=0) for g in(1,-1)]
def forge(m): m.box((0,.5,.55),(.95,.5,.5),STONE,m=1.5,skip='y-'); m.box((0,1.03,.55),(.7,.035,.36),DARK,hit=0,skip='y-'); m.kit('embers',0,1.06,.55,0,(.8,1.,.55)); [m.log((g*.85,1.,.12),(g*.85,2.2,.12),.05,METAL,5,0) for g in(1,-1)]; m.poly([(-1.,2.1,1.05),(1.,2.1,1.05),(.3,2.55,.2),(-.3,2.55,.2)],METAL,(0,.85,.45),1.6); m.poly([(-1.,2.08,1.05),(1.,2.08,1.05),(.3,2.53,.2),(-.3,2.53,.2)],DARK,(0,-.85,-.45),1.6)
for n in((108.6,82.),(108.6,86.),(108.6,90.)): q.wall(stall,1.7,3.,n,.8)
q.wall(forge,1.05,1.1,(108.6,108.),1.); q.free(lambda m:(m.log((0,0,0),(0,.55,0),.3,LOG,9),m.box((0,.67,0),(.5,.12,.15),METAL),m.box((.46,.74,0),(.17,.06,.09),METAL,hit=0)),.55,.35,(105.6,107.6),30); q.wall(workbench,1.25,.9,(108.6,103.5),.8); q.free(cart(),1.3,2.3,(98.6,82.),80,.3,1); q.free(straw,.9,.65,(103.6,79.6),10); q.free(straw,.9,.65,(98.,91.4),75); q.wall(drums,1.05,.95,(108.6,97.),.5); q.free(lambda m:m.crate(0,0,0,.45,0),.48,.48,(97.6,107.),20); q.free(lambda m:sacks(m,0,0,0,3),.8,.35,(99.,109.6),70)
# in the court, close to the walls: the middle belongs to the big ones
m=new('o_court',60,118); r=rnd(214); BIG=((66.6,115.7,20.),(80.,130.,17.),(72.8,96.9,18.)); q=Room(m,28,112,38,157,0.,2.6,keep=BIG+tuple((float(c[0]),float(c[2]),3.4) for P_ in PATHS for c in P_[::4])+((103.3,102.,3.),))
CO=[]
def court(f,w,d,n,front=.4,cr=2.2): 
    p=q.wall(f,w,d,n,front)
    if p: CO.append((p[0]+sin(RA(p[3]))*d/2,p[2]+cos(RA(p[3]))*d/2,cr))
court(shed_(2.8,1.9),3.,4.1,(32.,88.),.6,3.6); court(firewood,1.1,1.05,(32.,97.)); court(horsebox,1.15,.7,(31.6,103.)); court(crates_,.95,1.,(108.6,70.)); court(shed_(2.6,1.8,2.6),2.8,3.9,(108.6,122.),.6,3.4); court(drums,1.05,.95,(108.6,130.)); court(bench_,.95,.5,(108.6,136.)); court(boxes,1.,1.05,(108.6,144.)); court(coils,1.2,.85,(96.,154.)); court(crates_,.95,1.,(90.,154.)); court(racks,1.,.4,(32.,80.)); court(bench_,.95,.5,(32.,110.))
[q.high(lamp_,n,3.) for n in((31.2,92.),(108.8,126.),(96.,154.6),(108.8,66.))]
p=q.free(lambda m:well(m,0,0),1.8,1.8,(98.,142.),0,.5,0,14.); CO+=[(p[0],p[2],2.6)] if p else []
p=q.free(cart(),1.3,2.3,(40.,78.),20,.3,1); CO+=[(p[0],p[2],3.)] if p else []
def scaffold(m):                                                # the wall here was being mended: planks on poles in three rows, a hoist, stones and lime still ready
    X=(-3.4,0,3.4)
    for x in X: [m.log((x,-.1,z),(x,9.6 if z>1 else 9.2,z),.1,LOG,6,1) for z in(.35,1.9)]; [m.log((x,y,.25),(x,y,2.05),.06,DARK,5,0) for y in(2.6,5.2,7.8)]
    for k,y in enumerate((2.7,5.3,7.9)): m.box((0,y,1.12),(3.6,.05,.74),PLANK,m=2.); m.log((-3.6,y+1.,1.92),(3.6,y+1.,1.92),.05,LOG,5,0); a=-1 if k%2 else 1; m.log((a*3.4,y-2.5,1.98),(-a*.1,y,1.98),.05,LOG,5,0)
    [ (m.log((g*.22+a*2.5,y0-.0,.55),(g*.22+a*2.5,y0+2.6,1.1),.035,PLANK,4,0)) for a,y0 in((1,.1),(-1,2.75),(1,5.35)) for g in(1,-1)]; [m.log((-.22+a*2.5,y0+.32*i,.55+.0677*i),(.22+a*2.5,y0+.32*i,.55+.0677*i),.022,PLANK,4,0,ends=0) for a,y0 in((1,.1),(-1,2.75),(1,5.35)) for i in range(1,8)]
    [m.box((-1.6+.5*(k%4),7.95+.17+.34*(k//4),1.0),(.23,.16,.2),STONE,(0,k*5,0),0,1.4) for k in range(6)]; m.log((2.2,7.95,1.3),(2.2,8.3,1.3),.2,PLANK,8,0,1.,.24); m.log((3.4,9.5,1.9),(3.4,9.5,3.6),.08,LOG,5,0); m.log((3.4,9.5,3.4),(3.4,1.4,3.4),.018,ROPE,4,0); m.log((3.4,.95,3.4),(3.4,1.4,3.4),.2,PLANK,8,0,1.,.25)
court(scaffold,3.8,2.2,(103.5,153.5),.3,3.4)
for c in CO: ring_of(0,*c)
# outside, around the walls: sheds, a wood yard, a fenced field, stones, the graves of two dogs
q=None
def fence0(m,a,b,h=1.25,step=2.6):
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); n=max(1,round(L/step)); d=(b-a)/L
    for k in range(n+1): p=a+(b-a)*k/n; m.log(p-A(0,.2,0),p+A(0,h+.08*(k%3),0),.09,DARK,5,0)
    for y in(h*.45,h*.88):
        for k in range(n):
            if (k*7+int(y*10))%6==5: continue                  # here one has fallen down
            p,e=a+(b-a)*k/n,a+(b-a)*(k+1)/n; m.log(p-d*.12+A(0,y+.05*((k*7)%3-1),0),e+d*.12+A(0,y-.04*((k*5)%3-1),0),.065,LOG,5,0,ends=0)
    m.solid((a+b)/2+A(0,h/2,0),(.08,h/2,L/2),(0,math.degrees(math.atan2(d[0],d[2])),0))
def stonefence(m,r,a,b,h=1.1):                                  # stones laid on each other without lime; it has holes
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); d=(b-a)/L; s_=np.cross(A(0,1,0),d); n=round(L/1.5); H=[h*(1+U(r,-.18,.12))*(.45 if r.random()<.12 else 1) for _ in range(n+1)]; J=[U(r,-.12,.12) for _ in range(n+1)]
    for i in range(n):
        p,e=a+(b-a)*i/n+s_*J[i],a+(b-a)*(i+1)/n+s_*J[i+1]; h0,h1=H[i],H[i+1]; up=A(0,1,0)
        for g in(1,-1): m.poly([p+s_*g*.42-up*.1,e+s_*g*.42-up*.1,e+s_*g*.27+up*h1,p+s_*g*.27+up*h0],STONE,s_*g+up*.1,2.)
        m.poly([p-s_*.27+up*h0,e-s_*.27+up*h1,e+s_*.27+up*h1,p+s_*.27+up*h0],STONE,up,2.)
    for p,g,h_,j in((a,-1,H[0],J[0]),(b,1,H[-1],J[-1])): p=p+s_*j; m.poly([p-s_*.42-A(0,.1,0),p+s_*.42-A(0,.1,0),p+s_*.27+A(0,h_,0),p-s_*.27+A(0,h_,0)],STONE,d*g,2.)
    m.solid((a+b)/2+A(0,h*.45,0),(.36,h*.5,L/2),(0,math.degrees(math.atan2(d[0],d[2])),0))
for i in range(2): m=new('o_stones%d'%i); r=rnd(220+i); L_=[13.,9.][i]; stonefence(m,r,(-L_,0),(L_,0)); rubble(m,r,L_+1.2,0,1.4,6); rubble(m,r,-L_-1.,.4,1.2,5); boulder(m,r,L_*.4,-.2,1.5,.7)
m=new('o_field'); [fence0(m,a,b) for a,b in(((-9,-7),(9,-7)),((9,-7),(9,7)),((9,7),(1.6,7)),((-1.6,7),(-9,7)),((-9,7),(-9,-7)))]; r=rnd(223)
with m.sub(-6.,0,-6.7): horsebox(m)
with m.sub(6.4,0,-4.6,20): straw(m)
wagon(m,4.6,3.6,30,0,2.1,0); well(m,-5.4,3.4)
m=new('o_hut'); r=rnd(224); [m.panel(a,b,o_,.14,0.,2.95,H_,PLANK,PLANK,m=2.,e0=.14,e1=.14,cap=0) for a,b,o_,H_ in(((-3,-2.2),(3,-2.2),(0,-1),((4.4,.45,1.1,1.9,0,'w'),)),((3,-2.2),(3,2.2),(1,0),()),((3,2.2),(-3,2.2),(0,1),((3.6,.7,.0,2.4,0,''),(1.3,.4,1.1,1.9,0,'w'))),((-3,2.2),(-3,-2.2),(-1,0),()))]
for a,b,o_ in(((-3,-2.2),(3,-2.2),(0,0,-1)),((3,-2.2),(3,2.2),(1,0,0)),((-3,2.2),(-3,-2.2),(-1,0,0))): wall_beams(m,a,b,o_,0.,2.95,((4.4,.45,1.1,1.9),) if o_[2] else (),2.,.09)
roof(m,-3.,3.,-2.2,2.2,2.95,1.9,.45,cols=2,ends=3,etile=PLANK,eth=.14); m.box((0,-.02,0),(2.86,.06,2.06),PLANK,m=2.,skip='y-')
with m.sub(-1.6,.04,-1.98,0): bench_(m)
with m.sub(1.9,.04,1.0,180): bed1(m,0,0,0,1,.42)
with m.sub(0,.0,2.2,0): m.box((1.9,.4,.45),(.8,.4,.3),DARK,m=1.6,skip='y-')
m.crate(-3.9,0,.4,.42,12); m.barrel(-3.8,0,-1.2,.38,.95); m.lantern(0,1.95,0); m.room(0,.06,.6,1,'hut')
m=new('o_wood'); r=rnd(225)
for a,b in((-3.4,-1.),(2.6,1.6)): [m.log((a-2.6,.2+j*.38,b+(k+j*.5)*.45-.8),(a+2.6,.2+j*.38,b+(k+j*.5)*.45-.8),.22,LOG,7,0) for j in range(3) for k in range(4-j)]; m.solid((a,.6,b),(2.6,.6,1.))
m.log((-.6,-.1,3.6),(-.6,.55,3.6),.4,LOG,9); m.log((-.6,.52,3.6),(-.1,1.4,3.8),.035,PLANK,5,0); m.box((-.56,.62,3.6),(.15,.09,.03),METAL,(0,0,30),0); broken_planks(m,r,2.,-3.,6)
m=new('o_dogs'); [m.box((k*1.5,.35,0),(.34,.42,.09),STONE,(4*k-2,0,3-5*k),1,1.2,skip='y-') for k in(0,1)]; [m.box((k*1.5,.04,.7),(.32,.06,.5),DIRT,(0,k*3,0),0,1.4,skip='y-') for k in(0,1)]; m.log((0,.1,.35),(.25,.13,.3),.03,PLANK,5,0); m.log((1.5,.1,.4),(1.68,.12,.5),.05,CLOTH,6,0)
m=new('lamp'); m.log((0,-.3,0),(0,3.1,0),.09,DARK,6); m.log((0,2.9,0),(.75,3.05,0),.05,DARK,5,0); m.lantern(.7,2.6,0); m.box((0,.15,0),(.22,.2,.22),STONE,m=1.2,skip='y-')

# ==== where everything stands ====
M[:]=[m for m in M if m.name not in('o_west','o_north','o_east','o_dogs')]      # the walks on the walls stay free: carts and tents up there looked like a mistake
places=[[],[]]; refills=[[],[]]; WAYS=([[],[],[],[]],[[],[],[],[]])
ID={m.name:i for i,m in enumerate(M)}
for m in M:
    if m.home!=(0.,0.): h=A(m.home[0],0,m.home[1]); m.v=[p-h for p in m.v]; m.full=[(k,c-h,R_,g) for k,c,R_,g in m.full]; m.lamps=[(q[0]-h,*q[1:]) for q in m.lamps]; m.b=[(b[0]-h[0],b[1],b[2]-h[2],*b[3:]) for b in m.b]; m.marks=[(q[0]-h[0],q[1],q[2]-h[2],*q[3:]) for q in m.marks]; places[1 if not m.name.startswith('o_') else 0].append((ID[m.name],m.home[0],0.,m.home[1],0.))
def put(l,name,x,z,yaw=0.,y=0.): 
    if name not in ID: return
    places[l].append((ID[name],float(x),float(y),float(z),float(yaw)))
# ---- the ways: flat stripes and yards of earth, softer at their edges ----
def way(l,pts,half,fade=2.):
    GV,GU,GC,GT=WAYS[l]; P=[A(p[0],0,p[1]) for p in pts]; C=[]
    for i in range(len(P)-1):
        p0,p1,p2,p3=P[max(0,i-1)],P[i],P[i+1],P[min(len(P)-1,i+2)]; k=max(2,int(np.linalg.norm(p2-p1)/6))
        for t in np.linspace(0,1,k,endpoint=False): C.append(.5*(2*p1+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3))
    C.append(P[-1]); s=0; a0=len(GV)
    for i,c in enumerate(C):
        d=C[min(i+1,len(C)-1)]-C[max(i-1,0)]; d/=np.linalg.norm(d); sd=A(d[2],0,-d[0]); s+=np.linalg.norm(c-C[i-1]) if i else 0; wob=1+.12*sin(s*.31)+.08*sin(s*.83+1)
        for o,al,u in((-half-fade,.0,.0),(-half,1.,.14),(half,1.,.86),(half+fade,.0,1.)): e=.0 if i in(0,len(C)-1) else 1.; GV.append(c+sd*o*wob); GU.append((u,s/(half*2.2))); GC.append(al*e)
        if i:
            for k in range(3): p=a0+(i-1)*4+k; GT.extend([p,p+4,p+5,p,p+5,p+1])
def yard(l,x,z,rx,rz,turn=0,al=.9):
    GV,GU,GC,GT=WAYS[l]; c=2.2; nx,nz=math.ceil(rx/c)+1,math.ceil(rz/c)+1; a0=len(GV); q=euler(0,turn); w=2*nx+1
    for k in range(-nz,nz+1):
        for i in range(-nx,nx+1): p=A(i*c,0,k*c); d=math.hypot(p[0]/rx,p[2]/rz)*(1+.08*sin(i*.5+x)+.08*sin(k*.62+z)); GV.append(A(x,0,z)+q@p); GU.append((.41 if i%2 else .59,k*.18+.03*i+.10*sin(i*.31)+.06*sin(k*.23+i*.17))); GC.append(al*max(0,min(1,(1.12-d)/.3)))
    for k in range(2*nz):
        for i in range(2*nx):
            a=a0+k*w+i
            if max(GC[a],GC[a+1],GC[a+w],GC[a+w+1])>.01: GT.extend([a,a+w,a+w+1,a,a+w+1,a+1])
#PLACES
way(0,[(64,60),(66,38),(66,10),(60,-14),(38,-46),(30,-90),(44,-140)],3.2); way(1,[(64.5,56),(65,40),(66,12),(60,-14),(38,-46),(30,-90),(44,-140)],3.6)
for l in(0,1): way(l,[(66,10),(20,-4),(-30,-2),(-76,30),(-92,86),(-88,150),(-60,196)],2.2); way(l,[(60,-14),(110,-14),(160,20),(186,70),(192,130),(180,190),(150,232)],2.2); way(l,[(-88,150),(-130,170),(-190,160)],2.)
yard(1,64,30,13,16); yard(0,72,60,20,24); yard(0,74,112,26,34)
for x,z,t in((44,20,30),(150,196,200),(-40,120,90)): refills[1].append((float(x),0.,float(z),float(t)))
for l in(0,1):
    for x,z,t in((75.,26.,0),(57.,4.,200),(45.,-34.,60),(38.,-72.,200),(6.,-1.,90),(-48.,18.,60),(-80.,62.,0),(-95.,118.,180),(-78.,176.,40),(100.,-19.,90),(140.,0.,90),(178.,44.,60),(195.,100.,0),(188.,160.,0),(160.,216.,-60)): put(l,'lamp',x,z,t)
for x,z,t in((44,20,30),(-40,120,90)): refills[0].append((float(x),0.,float(z),float(t)))
# ---- the land: the same for both ----
SPAWNS=[(-32.4,165.5),(170.4,-62.3),(171.9,85.5),(132.8,251.8),(-51.5,31.7),(190.8,195.1),(72.8,96.9),(52.5,251.2),(16.9,28.2)]
SHEL=np.concatenate([SHE+(np.roll(SHE,-1,0)-SHE)*t for t in np.linspace(0,1,6,endpoint=False)])
TREES=[(float(t[0]),float(t[2]),.9*float(t[3]),95.) for t in FACTS['level7']['trees']]; REF=[(q[0],q[2]) for q in FACTS['level7']['refills'] if q[1]<5]
WALKS=np.concatenate([v[::3,[0,2]] for k,v in FACTS['level7']['paths'].items() if '#' not in k])
def open_land(x,z,need,she=15.):                                # nobody walks here
    return np.hypot(WALKS[:,0]-x,WALKS[:,1]-z).min()>need+5 and np.hypot(SHEL[:,0]-x,SHEL[:,1]-z).min()>need+she and all(math.hypot(x-a,z-b)>need+12 for a,b in SPAWNS) and all(math.hypot(x-a,z-b)>need+8 for a,b in REF) and all(math.hypot(x-t[0],z-t[1])>need+4 for t in TREES) and math.hypot(x+77,z-249)>need+48
# More refilling stations for Greywatch, our own: five out on the moor beside the ways, three in the yard. Each on free ground, away from where titans walk and begin.
for x,z,t in((118,-4,90),(196,116,0),(-96,96,180),(-52,204,40),(26,-96,200)):
    ok=[(x+dx,z+dz) for q_ in range(0,13,2) for dx in(-q_,0,q_) for dz in(-q_,0,q_) if open_land(x+dx,z+dz,3.,10.)]
    if ok: refills[1].append((float(ok[0][0]),0.,float(ok[0][1]),float(t)))
    else: print('! no free place for a refilling station near',x,z)
STUFF=[(34,150),(57,152),(49.4,112),(49.6,92),(88,152),(92.6,79),(52,60),(77,60),(50,100),(92.4,88),(66,156),(98,126),(28,160),(86,149),(20.4,152.6)]      # the well, the wagon, benches, lamp posts, the firewood
cand=[(x,z) for x in np.arange(10,125,2.) for z in np.arange(66,190,2.) if inside(x,z,7.) and not built(x,z,5.) and all(math.hypot(x-a,z-b)>5 for a,b in STUFF) and abs(x-66)>9]      # not on the way from the gate through the middle
got=[]
for _ in range(3):
    if not cand: break
    p=max(cand,key=lambda p:min([math.hypot(p[0]-q[0],p[1]-q[1]) for q in got]+[math.hypot(p[0]-66,p[1]-112)*1.5+40])); got.append(p); cand=[q for q in cand if math.hypot(q[0]-p[0],q[1]-p[1])>30]
for x,z in got: refills[1].append((float(x),.09,float(z),float(math.degrees(math.atan2(66-x,108-z)))))
print('refilling stations in Greywatch:',[(round(q[0]),round(q[2])) for q in refills[1]])
for l in(0,1):
    r=rnd(900); taken=[(68.,115.,96.)]+[(q[0],q[2],6.) for q in refills[l]]; gp=np.array(WAYS[l][0]); gp=gp[np.array(WAYS[l][2])>.3] if len(gp) else np.array([[1e5,0,0]]); road=lambda x,z:np.hypot(gp[:,0]-x,gp[:,2]-z).min()
    def some(names,count,need,R0,R1,circ=None,gap=.8):
        n=0
        for _ in range(9000):
            if n>=count: break
            a,q=U(r,0,6.3),math.sqrt(U(r,R0*R0,R1*R1)); x,z=68+cos(a)*q,115+sin(a)*q
            if not open_land(x,z,need) or any(math.hypot(x-t[0],z-t[1])<(need+t[2])*gap for t in taken) or road(x,z)<need*.8+3: continue
            nm=names[n%len(names)]; yaw=U(r,0,360); put(l,nm,x,z,yaw); taken.append((x,z,need)); n+=1
            if nm.startswith('wood'):
                e=euler(0,yaw)
                for a_,b_ in WPT[int(nm[4:])]: p=e@A(a_,0,b_); CIRC[l].append((x+p[0],z+p[2],1.2,40.))
            elif circ: CIRC[l].append((x,z,circ,12.))
        return n
    print('land:',some(['hill2','hill1'],7,24.,190,330,19.),some(['hill0','hill1'],7,17.,150,320,13.),some(['wood%d'%i for i in range(WOODS)],46 if l else 33,19.,135,330,None,.95),some(['o_field'],2,12.,125,190,10.),some(['o_hut'],2,6.,115,200,4.),some(['o_wood'],2,6.,110,190,4.),some(['o_stones0','o_stones1'],9,13.,110,230,2.),some(['o_dogs'],1,2.5,100,140),some(['rocks%d'%i for i in range(4)],34,6.,110,300,4.),some(['shrub0','shrub1'],50,2.,100,230))
# ---- titans walk around everything in Greywatch that is as high as their knees: circles for all solid parts that have none yet. The gateway stays open ----
def rotq(q,v): u=np.array(q[:3]); return v+2*np.cross(u,np.cross(u,v)+q[3]*v)
def titan_room(l=1,S=1.5):
    cells={}; circ=CIRC[l]
    for i,x,y,z,yaw in places[l]:
        m=M[i]
        if m.name.startswith(('wood','shrub','hill','rocks','lamp','o_','knoll')): continue
        e=euler(0,yaw); o=A(x,y,z)
        for b in m.b:
            ctr,h=np.array(b[:3]),np.array(b[3:6]); P=np.array([ctr+rotq(b[6:10],h*np.array([sx,sy,sz])) for sx in(-1,1) for sy in(-1,1) for sz in(-1,1)])
            if P[:,1].max()+y<1.8 or P[:,1].min()+y>11: continue
            nx,nz=max(1,int(2*h[0]/S)+1),max(1,int(2*h[2]/S)+1)
            for a_ in range(nx+1):
                for b_ in range(nz+1):
                    p=o+e@(ctr+rotq(b[6:10],h*np.array([2*a_/nx-1,0,2*b_/nz-1])))
                    if abs(p[0]-64.3)<7.4 and 37<p[2]<60: continue      # the gateway: 15 m wide, titans come through it
                    cells.setdefault((round(p[0]/S),round(p[2]/S)),m.name)
    C_=np.array(circ)[:,:3]; free=lambda q:(np.hypot(C_[:,0]-q[0]*S,C_[:,1]-q[1]*S)>C_[:,2]+.4).all(); todo={q for q in cells if free(q)}; added={}
    while todo:
        q=max(todo,key=lambda q:sum((q[0]+i,q[1]+k) in todo for i in(-2,-1,0,1,2) for k in(-2,-1,0,1,2))); best=1.2
        for rad in(2.5,4.):
            n_=round(rad/S); disk=[(q[0]+i,q[1]+k) for i in range(-n_,n_+1) for k in range(-n_,n_+1) if i*i+k*k<=n_*n_]
            if sum(d in cells for d in disk)>=.5*len(disk) and not any(abs(d[0]*S-64.3)<7.4+rad and 37-rad<d[1]*S<60+rad for d in [q]): best=rad
        circ.append((q[0]*S,q[1]*S,best,14.)); added[cells[q]]=added.get(cells[q],0)+1; todo={t for t in todo if math.hypot((t[0]-q[0])*S,(t[1]-q[1])*S)>best+.4}
    print('circles for titans added in Greywatch:',added)
titan_room()
# ---- far away: hills and mountains, one row behind the other ----
BV=[]; BC=[]; BT=[]
SUNK=unit(A(-.45,.62,.64)); HAZEK=A(.40,.43,.42)                # the mist of the moor: the feet of the hills stand in it
def ridge(rad,base,high,n,seed,low,top,kind,haze=.7,hazetop=140.,rock=(.25,.26,.29)):
    # The edge of this map is its own: a moor. kind 0: long soft hills of heather. 1: table mountains, flat on top, with a wall of rock and a slope of scree under it. 2: a long far scarp with notches.
    # Flat faces, each of one colour and lit from one side, as the mountains of the camp are made; they stand still around the middle of the map.
    r=np.random.default_rng(seed); ph=r.uniform(0,6.3,9); am=1/np.arange(1,10)**.9; fr=np.array([2,3,5,8,13,21,34,55,89]); nf=5 if kind==0 else 9
    f=lambda a:sum(am[i]*math.sin(fr[i]*a+ph[i]) for i in range(nf))/sum(am[:nf])*1.5
    T=(0,.12,.26,.4,.52,.64,.78,.92,1.); NT=len(T)-1; G=[]; da=2*pi/n; ROCK=A(*rock); C0=A(*low); C1=A(*top); Z=[]
    for k in range(n):
        a0=2*pi*k/n; g=min(1,max(0,.5+.5*f(a0)))
        if kind==0: h=(base+high*g**1.2)*(1+r.uniform(-.03,.03))
        elif kind==1: h=(base+high*(.3+.7*round(g*2.6)/2.6))*(1+r.uniform(-.025,.025))
        else: h=(base+high*(.8+.2*g))*(.5 if math.sin(21*a0+ph[3])+math.sin(34*a0+ph[5])>1.55 else 1)*(1+r.uniform(-.03,.03))
        col=[]
        for j,t in enumerate(T):
            a=a0+da*(.5*(j%2)+r.uniform(-.2,.2)*(j>0))
            if kind==0: back=2.4*(1-t)**1.5
            else: e=.5 if kind==1 else .34; back=(.1+1.25*(1-t/e)**1.15) if t<e else .1*(1-(t-e)/(.92-e)) if t<.92 else -.5*(t-.92)/.08      # scree, then the wall, then the flat top runs back
            q=rad-h*back+r.uniform(-1,1)*h*.03*(0<j<NT); y=-12 if j==0 else h*min(t/.92,1.)*(1 if kind else 1.) if kind else h*t
            col.append(A(cos(a)*q,y+(r.uniform(-1,1)*h*.012 if 0<j<NT-1 else 0),sin(a)*q))
        G.append(col); Z.append(g)
    def tri(P,t,k):
        a_=len(BV); g=np.cross(P[1]-P[0],P[2]-P[0]); g/=max(1e-9,np.linalg.norm(g)); m_=sum(P)/3; g=g if g@A(m_[0],0,m_[2])<0 else -g; lit=.74+.3*max(0,g@SUNK)+.08*g[1]
        steep=1-abs(g[1]); col=C0+(C1-C0)*t
        if kind==0: w=.5+.5*math.sin(k*.21+seed)*math.sin(k*.047+t*3.); col=col+(A(.33,.24,.31)-col)*.45*max(0,w)      # heather in bloom, in long patches
        else: col=col+(ROCK*(1+.12*math.sin(k*2.39+seed))-col)*min(1,max(0,steep-.45)*3.2)                # the wall is bare rock, in upright streaks
        col=np.clip(col*lit*(1+.04*math.sin(k*12.9898+t*78.233)),0,1); col=col+(HAZEK-col)*haze*max(0,1-max(0,m_[1])/hazetop)**1.5; BV.extend(map(tuple,P)); BC.extend([list(col)]*3); BT.extend([a_,a_+1,a_+2])
    for k in range(n):
        A0,A1=G[k],G[(k+1)%n]
        for j in range(NT):
            t=(T[j]+T[j+1])/2; P=[A0[j],A0[j+1],A1[j+1],A1[j]]
            if j%2: tri([P[0],P[1],P[2]],t,k); tri([P[0],P[2],P[3]],t,k)
            else: tri([P[0],P[1],P[3]],t,k); tri([P[1],P[2],P[3]],t,k)
        if kind==0 and k%3==0:                                  # grey stones stand on the crests of the moor, alone and in pairs
            for q_ in range(1+(k%2)):
                p=A0[NT-1]+(A1[NT-1]-A0[NT-1])*r.uniform(0,1); d=unit(A1[NT-1]-A0[NT-1])*r.uniform(1.2,2.4); hh=r.uniform(5,10); col=np.clip(ROCK*r.uniform(.75,1.),0,1); col=list(col+(HAZEK-col)*haze*.6*max(0,1-p[1]/hazetop)**1.5); a_=len(BV)
                BV.extend([tuple(p-d-A(0,1,0)),tuple(p-d*.6+A(0,hh,0)),tuple(p+d*.7+A(0,hh*.93,0)),tuple(p+d-A(0,1,0))]); BC.extend([col]*4); BT.extend([a_,a_+1,a_+2,a_,a_+2,a_+3])
# No ring of mountains here: the moor is open on all sides and runs out into the mist. Only a few things stand far away, each alone: a tor, low swells of heather with grey stones, dark strips of wood.
def mound(bearing,dist,rx,rz,h,seed,crag=0.,stones=0,haze=.8,hazetop=None,low=(.29,.31,.22),top=(.25,.28,.20),rock=(.27,.28,.32)):
    r=np.random.default_rng(seed); b=math.radians(bearing); ctr=A(sin(b)*dist,0,cos(b)*dist); ax=A(cos(b),0,-sin(b)); ay=A(sin(b),0,cos(b)); n=22 if rx<200 else 34; T=(1.,.82,.62,.42,.24,.1,0.); hazetop=hazetop or max(40,h*1.3)
    ph=r.uniform(0,6.3,6); f=lambda a:1+.22*sum(math.sin((i+2)*a+ph[i])/(i+1) for i in range(6)); G=[]; C0=A(*low); C1=A(*top); ROCK=A(*rock)
    for k in range(n):
        a0=2*pi*k/n; col=[]
        for j,t in enumerate(T):
            a=a0+2*pi/n*(.5*(j%2)+r.uniform(-.2,.2)*(0<j<len(T)-1)); q=t*f(a)*(1+r.uniform(-.06,.06)*(j>0)); y=h*math.cos(pi*t/2)**2*(1+r.uniform(-.1,.1)*(0<j)) if j else -6      # a round back, not a cone
            if crag and t<.3: y+=h*crag*(.3-t)/.3*(.3+.7*r.random())          # a little bare rock on top
            col.append(ctr+ax*math.cos(a)*q*rx+ay*math.sin(a)*q*rz+A(0,y,0))
        G.append(col)
    def tri(P,t,k):
        a_=len(BV); g=np.cross(P[1]-P[0],P[2]-P[0]); g/=max(1e-9,np.linalg.norm(g)); g=g if g[1]>0 else -g; m_=sum(P)/3; lit=.74+.3*max(0,g@SUNK)+.08*g[1]; steep=1-abs(g[1])
        w=.5+.5*math.sin(k*.9+seed)*math.sin(t*5.+seed*.7); col=C0+(C1-C0)*(1-t); col=col+(A(.33,.24,.31)-col)*.4*max(0,w); col=col+(ROCK*(1+.1*math.sin(k*2.39+seed))-col)*min(1,max(0,steep-.3)*2.6+(crag>0)*max(0,.34-t)*3)
        col=np.clip(col*lit*(1+.04*math.sin(k*12.9898+t*78.233)),0,1); col=col+(HAZEK-col)*haze*max(0,1-max(0,m_[1])/hazetop)**1.5; BV.extend(map(tuple,P)); BC.extend([list(col)]*3); BT.extend([a_,a_+1,a_+2])
    for k in range(n):
        A0,A1=G[k],G[(k+1)%n]
        for j in range(len(T)-1):
            t=(T[j]+T[j+1])/2; P=[A0[j],A0[j+1],A1[j+1],A1[j]]
            if j%2: tri([P[0],P[1],P[2]],t,k); tri([P[0],P[2],P[3]],t,k)
            else: tri([P[0],P[1],P[3]],t,k); tri([P[1],P[2],P[3]],t,k)
    for q_ in range(stones):                                    # grey stones stand on it, alone and in pairs
        k=int(r.integers(0,n)); j=int(r.integers(3,6)); p=G[k][j]; d=ax*r.uniform(1.2,2.4); hh=r.uniform(5,10); col=np.clip(ROCK*r.uniform(.75,1.),0,1); col=list(col+(HAZEK-col)*haze*.6*max(0,1-p[1]/hazetop)**1.5); a_=len(BV)
        BV.extend([tuple(p-d-A(0,1,0)),tuple(p-d*.6+A(0,hh,0)),tuple(p+d*.7+A(0,hh*.93,0)),tuple(p+d-A(0,1,0))]); BC.extend([col]*4); BT.extend([a_,a_+1,a_+2,a_,a_+2,a_+3])
def wood(bearing,dist,length,seed,n=40):                        # a dark strip of trees far away
    r=np.random.default_rng(seed); b=math.radians(bearing); ctr=A(sin(b)*dist,0,cos(b)*dist); ax=A(cos(b),0,-sin(b)); ay=A(sin(b),0,cos(b))
    for k in range(n):
        p=ctr+ax*r.uniform(-.5,.5)*length+ay*r.uniform(-30,30); w=r.uniform(6,11); hh=r.uniform(14,24); col=np.clip(A(.16,.21,.15)*r.uniform(.8,1.1),0,1); col=list(col+(HAZEK-col)*.45); a_=len(BV)
        if r.random()<.5: BV.extend([tuple(p-ax*w-A(0,1,0)),tuple(p+A(0,hh,0)),tuple(p+ax*w-A(0,1,0))]); BC.extend([col]*3); BT.extend([a_,a_+1,a_+2])
        else: BV.extend([tuple(p-ax*w*.9-A(0,1,0)),tuple(p-ax*w+A(0,hh*.6,0)),tuple(p+A(0,hh*.9,0)),tuple(p+ax*w+A(0,hh*.55,0)),tuple(p+ax*w*.9-A(0,1,0))]); BC.extend([col]*5); BT.extend([a_,a_+1,a_+2,a_,a_+2,a_+3,a_,a_+3,a_+4])
mound(38,1080,460,280,78,31,.12,3,hazetop=110); mound(52,1240,380,240,56,35,0,0,hazetop=90)      # the highest: a long round hill with a little rock on top, and another behind it
mound(225,1000,330,200,46,32,.1,2); mound(240,1200,300,180,38,33,0,0)      # two in the south-west
for k,(be,di,rx,h) in enumerate(((95,800,460,24),(150,880,560,30),(190,760,340,18),(275,840,520,28),(320,920,600,34),(352,780,380,20),(70,940,420,26),(120,1120,500,34),(300,1160,560,38),(5,1150,520,36),(170,1180,540,36))): mound(be,di,rx,rx*.3,h,40+k,0,2+k%3,.85,max(40,h*1.5))
for k,(be,di,L) in enumerate(((20,700,300),(60,820,360),(110,860,380),(140,720,260),(170,960,340),(215,840,320),(255,740,300),(290,900,380),(335,1010,400),(355,700,240))): wood(be,di,L,60+k,46)

# ==== write ====
def pack(raw): c=zlib.compressobj(9,zlib.DEFLATED,-15); return c.compress(raw)+c.flush()
def wire(m,a,b,q): m.log(tuple(a),tuple(b),q,METAL if q<.02 else DARK,4,0,ends=q>.02)
for m in M:
    if m.name.startswith('leaves'): continue
    if m.lamps and (bad:=hang(m,wire)) and not m.name.startswith('o_'): print('!',m.name,'lanterns in the air at',bad)
    print('%-11s %5d faces moved apart, %5d never seen'%(m.name,*settle(m,(.0,.075) if m.name not in('hill0','hill1','hill2') else None)))
def pieces(v,t,part,most=1.75):                                      # which triangles belong to a thing smaller than this: mugs, books, candles, legs of chairs
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    _,w=np.unique(np.round(v*200).astype(int),axis=0,return_inverse=True); w=w.ravel(); T=w[t]; n=w.max()+1
    k,c=connected_components(coo_matrix((np.ones(len(T)*2),(np.concatenate([T[:,0],T[:,1]]),np.concatenate([T[:,1],T[:,2]]))),shape=(n,n)),directed=False)
    lo=np.full((k,3),1e9); hi=-lo; np.minimum.at(lo,c[w],v); np.maximum.at(hi,c[w],v); n_=part.max()+1; l2=np.full((n_,3),1e9); h2=-l2; np.minimum.at(l2,part,v); np.maximum.at(h2,part,v)      # a stone of a wall is no small thing: the whole piece that it is a part of counts, too
    return ((hi-lo).max(1)<most)[c[T[:,0]]]&((h2-l2).max(1)<most)[part[t[:,0]]]
SMALL=[0,0]
HIDE=[0]
def inside_only(m,v,t):                                         # the triangles of parts that nobody sees from outside: rooms behind walls and glass. They are drawn only when you are near, like the small things. Looked at from some 600 places all around, 9 m and more outside its walls: no part is hidden from nearer than that
    import subprocess
    if m.name.startswith(('o_','hill','rocks','shrub','wood','lamp','ropes','jet','yard','things','steps','wall','ditch')) or len(t)<1500: return np.zeros(len(t),bool)
    lo,hi=v[:,1].min(),v[:,1].max(); x0,x1,z0,z1=v[:,0].min(),v[:,0].max(),v[:,2].min(),v[:,2].max(); mid=np.array([(x0+x1)/2,(lo+hi)/2,(z0+z1)/2]); cams=[]; hx_,hz_=(x1-x0)/2,(z1-z0)/2
    for d,n_,ys in((9.,44,(1.7,.35,.75,1.1)),(28.,28,(1.7,.3,.6,1.,1.5)),(70.,24,(1.7,.5,1.,1.8)),(9.,22,(.15,.5,.9,1.3))):      # all around its outline (a box), d metres outside
        for i,y in enumerate(ys):
            for k in range(n_):
                a_=2*pi*(k+.37*i)/n_; ca,sa=cos(a_),sin(a_); q=min((hx_)/max(abs(ca),1e-6),(hz_)/max(abs(sa),1e-6)); px,pz=ca*q,sa*q; cams.append((mid[0]+px+ca*d*1.1,y if y==1.7 else lo+(hi-lo)*y+(d*.5 if y>1 else 0),mid[2]+pz+sa*d*1.1))
    allt=np.array(m.t).reshape(-1,3); T_=v[allt]
    out=subprocess.run(['/tmp/unseen'],input=struct.pack('<2i',len(allt),len(cams))+T_.astype('<f4').tobytes()+np.array(cams,'<f4').tobytes()+mid.astype('<f4').tobytes(),stdout=subprocess.PIPE,check=True).stdout
    seen=np.frombuffer(out,'<i4'); p=np.array(m.p); s_=np.zeros(p.max()+1,int); np.maximum.at(s_,p[allt[:,0]],seen); small_=pieces(v,t,p)&(s_[p[t[:,0]]]<30); s_=s_>=6      # five dots in the best of all views are a crack, not a view
    res=~s_[p[t[:,0]]]; HIDE[0]+=int(res.sum()); return res|small_      # and tiny things that are a few dots from there
o=struct.pack('<4si',b'DGC1',len(M)); cost=[]
for m in M:
    v=np.array(m.v); nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; u=np.array(m.u); assert len(v)<65000 and np.isfinite(v).all() and len(m.name)<12,(m.name,len(v)); T=(u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int); t=np.array(m.t).reshape(-1,3)
    g=np.isin(T[t[:,0]],[GLOW,WINDOW]) if not m.name.startswith('leaves') else np.zeros(len(t),bool); t=np.concatenate([t[~g],t[g]]).ravel(); glow=int(g.sum()*3); step=max(np.abs(v).max()/32000,.0005)
    small=0
    if not m.name.startswith(('leaves','wood','rocks','hill','lamp')) and len(t)>glow+900: 
        body=t[:len(t)-glow].reshape(-1,3); few=(pieces(v,body,np.array(m.p)) if m.name.startswith('o_') else inside_only(m,v,body))|(np.isin(np.array(m.p)[body[:,0]],list(m.few)) if m.few else False); small=int(few.sum()*3); assert small<3*32000,m.name; t=np.concatenate([body[~few].ravel(),body[few].ravel(),t[len(t)-glow:]]); SMALL[0]+=small//3; SMALL[1]+=len(body)
    q=[np.round(v[:,k]/step).astype(int) for k in range(3)]+[np.round(np.clip(u[:,k],0,1)*65535).astype(int) for k in range(2)]+[t]; raw=b''
    for c in q: d=(np.diff(np.concatenate([[0],c]))&65535).astype('<u2').tobytes(); raw+=d[0::2]+d[1::2]
    raw+=np.round(nn*127).astype('i1').T.tobytes(); b=np.array(m.b,'<f4').reshape(-1,10); raw+=b.tobytes(); z=pack(raw)
    o+=struct.pack('<12s4if2i',m.name.encode(),len(v),len(t),len(b),glow|small//3<<16,step,len(raw),len(z))+z+b'\0'*(-len(z)%4); cost.append((len(v),len(b))); print('%-11s %6d corners %4d boxes %5d KB'%(m.name,len(v),len(b),len(z)//1024),v.min(0).round(1),v.max(0).round(1))
def table(rows,f): return struct.pack('<i',len(rows))+b''.join(struct.pack(f,*r) for r in rows)
REACH=lambda n:170. if n.startswith(('shrub','rocks','lamp')) else 330.
o+=b''.join(struct.pack('<f',REACH(m.name)) for m in M)       # from how far away it is needed. The mist of this map ends at 300
def flat(Q,extra,T): return struct.pack('<2i',len(Q),len(T))+(np.column_stack([np.array(Q),extra]).astype('<f4').tobytes() if len(Q) else b'')+np.array(T,'<i4').tobytes()
for l in(0,1):
    o+=table(places[l],'<i4f')+table(refills[l],'<4f')+table(CIRC[l],'<4f')+table(TREES,'<4f'); GV,GU,GC,GT=WAYS[l]
    gt=np.array(GT,int).reshape(-1,3); gv=np.array(GV); gm=gv[gt].mean(1); key=[(int(a//80),int(b//80)) for a,b in gm[:,[0,2]]]; parts_=sorted(set(key)); ex=np.column_stack([np.array(GU),np.array(GC)])
    o+=struct.pack('<i',len(parts_))                              # the ways in squares of 80 m
    for k in parts_: t=gt[[q==k for q in key]]; u,inv=np.unique(t.ravel(),return_inverse=True); o+=struct.pack('<2f',(k[0]+.5)*80,(k[1]+.5)*80)+flat(gv[u],ex[u],inv)
    print('layout',l,':',len(places[l]),'things,',sum(cost[p[0]][0] for p in places[l]),'corners drawn,',sum(cost[p[0]][1] for p in places[l]),'boxes,',len(refills[l]),'refills,',len(CIRC[l]),'circles,',len(parts_),'squares of ways; without the land',sum(cost[p[0]][0] for p in places[l] if not M[p[0]].name.startswith(('wood','leaves','rocks','hill'))))
o+=flat(BV,np.array(BC),BT)
open(sys.argv[2],'wb').write(o); print('kit:',sorted(((n*len(KIT[k]['t']),n,k) for k,n in USED.items()),reverse=True)[:14]); print('drawn only when you are near: %d of %d triangles; of them seen from nowhere outside: %d'%(*SMALL,HIDE[0])); print(len(M),'models,',sum(c[0] for c in cost),'corners;',len(o)//1024,'KB')
if os.environ.get('KEEPPKL'): pickle.dump(dict(M=[(m.name,np.array(m.v),np.array(m.u),np.array(m.t),np.array(m.n),np.array(m.b),np.array(m.p),m.marks) for m in M],marks=[m.marks for m in M],places=places,refills=refills,circles=CIRC,WAYS=WAYS,BV=BV,BC=BC,BT=BT,W=W,trees=TREES),open(os.environ['KEEPPKL'],'wb'))
