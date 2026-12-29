# The big lodge of the Titan Forest: the hall ("lodge": x, z in steps of 1.27 m, class Wide) and its two wings ("wings", in metres). Read by forest.py.
# The floor is at 0, the ground 1.27 below. x: left and right, z: + is the front. Players begin in the hall: keep its middle free and its floor where it is.
S=1.27
def l_real(m,f):                                                # f draws in metres
    c,m.sc=getattr(m,'sc',1.),1.
    try: return f()
    finally: m.sc=c
def l_cut(m,v0,t0,cuts):                                        # what was drawn since corner v0 and triangle t0 ends at the planes n*p <= d
    V=[(m.v[i],m.n[i],m.u[i],m.p[i]) for i in range(v0,len(m.v))]; T=[[V[i-v0] for i in m.t[k:k+3]] for k in range(t0,len(m.t),3)]; del m.v[v0:],m.n[v0:],m.u[v0:],m.p[v0:],m.t[t0:]
    for P in T:
        for n,d in cuts:
            o=[]
            for a,b in zip(P,P[1:]+P[:1]):
                x,y=np.dot(n,a[0])-d,np.dot(n,b[0])-d
                if x<=1e-7: o.append(a)
                if x*y<-1e-12: q=x/(x-y); o.append((a[0]+(b[0]-a[0])*q,a[1],tuple(np.array(a[2])+(np.array(b[2])-np.array(a[2]))*q),a[3]))
            P=o
            if len(P)<3: break
        if len(P)<3: continue
        f=len(m.v)
        for q in P: m.v.append(q[0]); m.n.append(q[1]); m.u.append(q[2]); m.p.append(q[3])
        for i in range(1,len(P)-1): m.t+=[f,f+i,f+i+1]
def l_roof(m,p,e,f,cuts,th=.16,rows=7,tile=SHINGLE):             # a roof that ends where it meets another one
    v0,t0,b0=len(m.v),len(m.t),len(m.b); m.slab(p,e,f,th,tile,DARK,2.4); q=m.b[b0][6:]; del m.b[b0:]; l_cut(m,v0,t0,cuts); p,e,f=A(*p),A(*e),A(*f); L=np.linalg.norm(e); F=np.linalg.norm(f)
    for k in range(rows):
        s0,s1=0.,1.; c=p+f*(k+.5)/rows
        for n,d in cuts:
            a,b=np.dot(n,c)-d,np.dot(n,e)
            if abs(b)<1e-9:
                if a>0: s1=-1
            elif b>0: s1=min(s1,-a/b)
            else: s0=max(s0,-a/b)
        if (s1-s0)*L>.2: m.b.append((*(c+e*(s0+s1)/2),L*(s1-s0)/2,th/2,F/rows/2,*q))
def l_hearth(m,x,y,z,yaw,w,h,top,deep=.45):                     # a fireplace of rough stones, its back at x, z; the wall over it goes up to top
    def f():
        m.at(x,y,z,yaw)
        for g in(1,-1): m.box((g*(w+.27),h/2,deep),(.27,h/2,deep),STONE,m=1.6,up=1); m.box((g*(w+.27),h-.12,deep*2+.04),(.33,.12,.1),STONE,hit=0)
        m.box((0,h+.16,deep+.05),(w+.72,.16,deep+.12),DARK,m=2.2); m.box((0,(h+.32+top)/2,.36),(w+.3,(top-h-.32)/2,.36),STONE,m=1.6,up=1); m.box((0,h/2,.05),(w,h/2,.05),STONE,m=1.6,up=1); m.box((0,.05,deep+.4),(w+.7,.05,deep+.45),STONE,m=1.6)
        for g in(1,-1): m.box((g*w*.5,.24,deep),(.03,.13,.3),METAL,hit=0)
        m.kit('hearth',0,.1,deep,8,(w*1.2,min(1.1,h*.55),.8)); m.kit('candle',-w-.4,h+.32,deep); m.kit('candle',w+.35,h+.32,deep+.1); m.kit('jug',w*.45,h+.32,deep); m.box((0,h+.95,.74),(.5,.42,.03),DARK,hit=0); m.box((0,h+.95,.76),(.42,.34,.03),PAPER,hit=0,m=0,up=1); m.at()
    l_real(m,f)
def l_stack(m,x,z,hx,hz,y0,y1):                                  # a chimney with a cap of two courses and its pots
    m.box((x,(y0+y1)/2,z),(hx,(y1-y0)/2,hz),STONE,m=1.6,up=1); m.box((x,y1-.42,z),(hx+.09,.08,hz+.09),STONE,m=1.6); m.box((x,y1+.08,z),(hx+.14,.1,hz+.14),STONE,m=1.6)
    for g in(1,-1): m.log((x,y1+.15,z+g*hz*.45),(x,y1+.62,z+g*hz*.45),.19,ROPE,8,0,r2=.15)
def l_stove(m):                                                 # the kitchen stove: stones around a fire that you can see
    def f():
        m.at(14.55,0,1.2*S,-90)
        for g in(1,-1): m.box((g*.78,.45,0),(.32,.45,.55),STONE,m=1.4,up=1)
        m.box((0,.1,0),(.46,.1,.55),STONE,m=1.4); m.box((0,.8,0),(.46,.1,.55),STONE,m=1.4); m.box((0,.45,-.45),(.46,.3,.1),STONE,m=1.4,up=1); m.box((0,.93,0),(1.14,.03,.58),METAL,hit=0); m.kit('embers',0,.2,.05,0,.75); m.log((-.55,.96,.05),(-.55,1.18,.05),.2,METAL,9,0); m.at()
    l_real(m,f)
def l_dress(m,a,b,holes,side,flowers=1):                         # shutters, a sill and a box of green for the windows of a wall from a to b (metres). side: 1 or -1, where outside is
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); d=(b-a)/np.linalg.norm(b-a); o=A(d[2],0,-d[0])*side; yaw=math.degrees(math.atan2(d[0],d[2]))
    def f():
        for i,q in enumerate(h for h in holes if h[2]>.3):
            c=a+d*(q[0]+q[1])/2; w,h=(q[1]-q[0])/2,(q[3]-q[2])/2; y=(q[2]+q[3])/2
            for g in(1,-1):
                p=c+d*g*(w+.1+w*.45)+o*.25+A(0,y,0); m.box(p,(.035,h,w*.45),PLANK,(0,yaw,0),0,1.6,up=1); [m.box(p+o*.045+A(0,j*h*.6,0),(.02,.05,w*.42),DARK,(0,yaw,0),0) for j in(1,-1)]
            m.box(c+o*.3+A(0,q[2]-.06,0),(.16,.05,w+.16),PLANK,(0,yaw,0),0)
            if flowers: m.box(c+o*.36+A(0,q[2]+.08,0),(.11,.1,w*.8),DARK,(0,yaw,0),0); m.box(c+o*.36+A(0,q[2]+.22,0),(.14,.09,w*.76),LEAVES,(0,yaw,0),0,1.)
            for j in(0,): m.box(c+A(0,y,0),(.03,h,.03),DARK,(0,yaw,0),0); m.box(c+A(0,y,0),(.03,.03,w),DARK,(0,yaw,0),0)
    l_real(m,f)
# ---- the lodge: floor at 0, the ground is 1.27 below. x: left and right, z: + is the front ----
m=new('lodge',Wide); m.sc=1.27; H=3.6; G=-1.35
for x0,x1,z0,z1 in((-12,12,-5,4),(-5,5,-9.5,-5),(-12,12,4,7.5)):
    cx,cz,hx,hz=(x0+x1)/2,(z0+z1)/2,(x1-x0)/2,(z1-z0)/2; m.box((cx,-.1,cz),(hx,.1,hz),PLANK,m=2.2)
for x0,z0,x1,z1 in((-12,-5,-5,-5),(5,-5,12,-5),(-5,-9.5,5,-9.5),(-5,-9.5,-5,-5),(5,-9.5,5,-5),(-12,-5,-12,7.5),(12,-5,12,7.5),(-12,7.5,-2.6,7.5),(2.6,7.5,12,7.5),(-2.6,7.5,2.6,7.5)):
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); m.box((a+b)/2+A(0,(G-.2)/2,0),(.24,(-G-.2)/2+.02,L/2+.24),STONE,(0,math.degrees(math.atan2(x1-x0,z1-z0)),0),1,2.2,1)
W=lambda c,w=.75:(c-w,c+w,1,2.2); D=lambda c,w=.8:(c-w,c+w,0,2.35)
m.wall(-12,4,12,4,H,(W(3,.9),W(8.4,.8),(10.3,13.7,0,2.6),W(15.6,.8),W(21,.9)))       # front; measured from x=-12
m.wall(-12,-5,-5,-5,H,(W(2),W(5))); m.wall(5,-5,12,-5,H,(W(3.5),)); m.wall(-5,-5,5,-5,H,(D(5,.9),))
m.wall(-12,-5,-12,4,H,(D(5.3),)); m.wall(12,-5,12,4,H,(D(2.5,.7),))      # the doors to the wings
m.wall(-5,-5,-5,4,H,(D(1.4),)); m.wall(5,-5,5,4,H,(D(2.2),D(6.8))); m.wall(5,-.5,12,-.5,H)
m.wall(-5,-9.5,5,-9.5,H,(W(2.5),W(7.5))); m.wall(-5,-9.5,-5,-5,H,(W(2.2),)); m.wall(5,-9.5,5,-5,H,(W(2.2),))
for x0,x1 in((-12,-5),(5,12)): m.box(((x0+x1)/2,H+.08,-.5),(3.5,.08,4.5),PLANK,m=2.2)                          # upstairs, left and right
m.box((0,H+.08,-3.4),(5,.08,1.6),PLANK,m=2.2)                                                                     # the gallery between them
RZ,RY=-.5,H+5.6
for sg,z1 in((1,4.7),(-1,-5.7)):                                                                                 # the big roof
    y1=RY-(abs(z1-RZ))*(RY-H)/4.75
    if sg>0: m.slab((-12.03,RY,RZ),(24.06,0,0),(0,y1-RY,z1-RZ),.16,SHINGLE,DARK,2.4)
    else:                                                       # at the back the map room has a roof of its own: there the big one ends over the wall between them
        for xa in(-12.03,5.1): m.slab((xa,RY,RZ),(6.93,0,0),(0,y1-RY,z1-RZ),.16,SHINGLE,DARK,2.4)
        m.slab((-5.1,RY,RZ),(10.2,0,0),(0,-4.45*(RY-H)/4.75,-4.45),.16,SHINGLE,DARK,2.4); m.box((0,H+.2,-5),(5,.22,.12),DARK,m=2,hit=0)
    for x in(-12,-8.5,-5,-1.7,1.7,5,8.5,12):
        k=(4.4/5.2 if sg<0 and abs(x)<4 else 1); a,b=A(x,RY-.12,RZ),A(x,y1+.02,z1+(.2 if sg<0 else -.2)); m.log(tuple(a+(b-a)*k),(x,RY-.12,RZ),.1,LOG,6,0)
m.log((-12.03,RY+.05,RZ),(12.03,RY+.05,RZ),.17,DARK,7,0)
m.slab((-11.84,H+.44,3.85),(23.68,0,0),(0,-1.05,4.25),.14,SHINGLE,DARK,2.4)                                               # the porch
PY=H+.44-1.05*(7.2-3.85)/4.25                                       # the porch roof is this high over its posts
for x in(-11.6,-7,-2.9,2.9,7,11.6): m.log((x,0,7.2),(x,PY-.2,7.2),.15,LOG,8); m.log((x,PY-1.1,7.2),(x+(.8 if x<0 else -.8),PY-.35,7.2),.07,DARK,5,0); m.log((x,H-.1,4.2),(x,PY-.2,7.4),.09,DARK,6,0)
m.log((-12.4,PY-.22,7.2),(12.4,PY-.22,7.2),.13,DARK,7,0)
m.rail((-11.6,0,7.2),(-2.9,0,7.2)); m.rail((2.9,0,7.2),(11.6,0,7.2));
for k in range(6): m.box((0,-.1-(k+.5)*.21,7.7+k*.38),(2.5,.06,.26),PLANK,hit=0); 
m.slab((-2.5,-.02,7.5),(5,0,0),(0,-1.3,2.4),.1,DARK,DARK)
for a in(1,-1): m.log((a*2.6,-1.35,9.8),(a*2.6,-.1,9.8),.1,LOG,6,0); m.log((a*2.6,-.25,9.9),(a*2.6,1.05,7.3),.07,DARK,6,0)
# the pointed ends upstairs: a doorway to the wing on each side
for sg in(1,-1): m.point(sg*12,H,RZ,4.75,RY-H,.09,DARK,2.,(RZ-.95,RZ+.95,H-.01,H+2.9))
# stairs up to the gallery along the left wall
for k in range(14): q=(H+.16)/14; m.box((-4.2,(k+1)*q-.04,3.1-(k+.5)*.35),(.62,.04,.2),PLANK,hit=0); m.box((-4.2,(k+.5)*q-.03,3.1-k*.35),(.6,q/2-.02,.02),DARK,hit=0)
for x in(-4.84,-3.56): m.log((x,.05,3.2),(x,H+.05,-1.8),.1,LOG,6,0)
m.slab((-4.85,0,3.1),(1.3,0,0),(0,H+.16,-4.9),.06,DARK,DARK); m.rail((-3.5,0,3.0),(-3.5,H+.16,-1.8),1,1.6)
m.rail((-3.4,H+.16,-1.85),(4.8,H+.16,-1.85)); m.log((-5,H-.12,-1.85),(5,H-.12,-1.85),.14,DARK,7,0)
for x in(-3.3,3.3): m.log((x,0,-1.9),(x,H,-1.9),.13,LOG,8)
for x0 in(-5,5):                                                                                                 # upstairs is open to the hall, with a railing
    m.rail((x0,H+.16,-1.8),(x0,H+.16,2.9))
for z in(-3.4,1.6): m.log((-5,H+1.9,z),(5,H+1.9,z),.13,DARK,7,0)
l_hearth(m,6.13,0,RZ*S,-90,1.05,1.7,4.6); l_real(m,lambda:l_stack(m,5.76,RZ*S,.36,.66,4.6,RY+1.75))      # the fireplace: its stack goes up through the middle of the ridge
# the hall
m.table(1,1.2,1.7,.6); m.bench(1,2.15,1.6,.17); m.bench(1,.25,1.6,.17); m.box((.6,.86,1.2),(.5,.006,.34),PAPER,hit=0,m=0); m.lantern(1.8,1.02,1.3)
m.box((.2,.012,-2.7),(2,.012,1.3),FLAG,hit=0,m=1.6); m.box((0,.012,3),(1.2,.012,.8),FLAG,hit=0,m=1.6)
for x,z in((-2.2,1),(2.2,1),(0,-3)): m.lantern(x,2.75 if z<0 else 4.3,z); 
for x in(-2.2,2.2): m.log((x,4.7,1),(x,5.42,1.6),.02,ROPE,4,0)      # up to the beam across the hall
m.log((0,3.17,-3),(0,H+.01,-3),.012,METAL,4,0)                  # the one under the gallery hangs on a chain
for x in(-5,5): m.log((x,H+.16,1.6),(x,H+3.05,1.6),.1,LOG,6,0)   # posts from the floor upstairs to the rafters carry that beam
m.shelf(-2.6,-4.6); m.shelf(2.9,-4.6); m.banner(-3.9,3.2,3.7,0,.35); m.banner(4.4,3.2,3.7,0,.35)
# left: the bunk room. Four bunk beds, lockers
for z in(-4.3,-2.4,1.9,3.3): m.bed(-10.7,z)
for z in(-1,.2,1.4,2.6): m.box((-5.55,1,z),(.3,1,.5),DARK,m=1.6,up=1); m.box((-5.86,1.05,z+.3),(.02,.07,.03),METAL,hit=0)
m.box((-8.2,.012,-.4),(1.1,.012,2.6),FLAG,hit=0,m=1.6); m.table(-7.2,-4.4,.7,.35); m.lantern(-7.2,1.02,-4.4); m.lantern(-8,2.7,1); m.log((-8,3.12,1),(-8,H+.01,1),.012,METAL,4,0); m.crate(-9,0,3.35,.35,12)
# right, back: the armoury with a second refill station; right, front: the kitchen
m.blades(8.5,.1,-4.72,0,8); m.blades(11.6,.1,-4.4,-90,4); m.blades(6.6,.1,-.82,180,6); m.table(8.6,-2.5,1.1,.5); m.box((8.6,.87,-2.5),(.7,.02,.04),METAL,(0,20,0),0); m.box((8.5,.87,-2.3),(.7,.02,.04),METAL,(0,-12,0),0)
m.crate(11.2,0,-1.3,.42,8); m.crate(11.2,.84,-1.25,.32,30); m.lantern(8.5,2.7,-2.6); m.log((8.5,3.12,-2.6),(8.5,H+.01,-2.6),.012,METAL,4,0); m.barrel(5.75,0,-4.3)
l_stove(m); m.log((11.4,1,1.2),(11.4,3.2,1.2),.12,METAL,8,0)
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
for x,y,z,w,n in((0,0,-2.6,1,'spawn'),(1,0,3,1,'hall'),(-8,0,-1,1,'bunks'),(8.6,0,-1.4,1,'armoury'),(9.6,0,1.9,1,'kitchen'),(-2.6,0,-7,1,'maps'),(0,H+.16,-3.2,1,'gallery'),(-8,H+.16,0,1,'loft left'),(8,H+.16,0,1,'loft right'),(-8,0,5.6,1,'porch')): m.room(x*m.sc,y,z*m.sc,w,n)
# upstairs: more beds, chests, a lookout
for x,z in((-10.3,-2.7),(-7.3,-2.7),(10.3,-2.7),(7.3,-2.7)): m.bed(x,z,H+.16,0)
m.crate(11,H+.16,1.5,.4,20); m.crate(9.9,H+.16,1.9,.35,-10); m.table(7.2,1.9,.8,.5,y=H+.16); m.box((7.2,H+1.02,1.9),(.6,.006,.4),PAPER,hit=0,m=0); m.lantern(7.8,H+1.2,1.9); m.shelf(6.2,.2,90,.9,1.1,H+.16); m.crate(-10.6,H+.16,1.7,.4,5); m.lantern(-8.5,H+2.6,-.5); m.lantern(8.5,H+2.6,-.5); [m.log((x,H+3.02,-.5),(x,RY-.2,-.5),.012,METAL,4,0) for x in(-8.5,8.5)]      # on chains from the ridge
# outside: barrels, firewood, a bench, torches
m.barrel(-10.9,0,4.9); m.barrel(-10,0,4.85,.34,.9); m.bench(-6.5,4.6,1.3,.2); m.bench(6.2,4.6,1.3,.2); m.crate(10.8,0,5,.45,9); m.crate(10.7,.9,5,.32,33)
for r_ in range(4):
    for i in range(7-r_): m.log((-9.6+(i+r_*.5)*.24,-1.15+r_*.24,-5.4),(-9.6+(i+r_*.5)*.24,-1.15+r_*.24,-6.5),.13,LOG,6,0)
m.solid((-8.85,-.8,-5.95),(.9,.5,.55)); m.torch(-3,-1.3,10.4); m.torch(3,-1.3,10.4); m.lantern(-1.9,2.6,4.6); m.lantern(1.9,2.6,4.6); m.box((0,3.12,4.6),(2.2,.04,.05),METAL,hit=0); m.banner(-5,PY-.35,7.4,0,.5,1.5); m.banner(5,PY-.35,7.4,0,.5,1.5)
# outside: shutters and flowers, a gable over the way in, a small bell tower on the ridge
for x0,z0,x1,z1,hs,sd in((-12,4,12,4,(W(3,.9),W(8.4,.8),W(15.6,.8),W(21,.9)),-1),(-12,-5,-5,-5,(W(2),W(5)),1),(5,-5,12,-5,(W(3.5),),1),(-5,-9.5,5,-9.5,(W(2.5),W(7.5)),1),(-5,-9.5,-5,-5,(W(2.2),),-1),(5,-9.5,5,-5,(W(2.2),),1)):
    l_dress(m,(x0*S,z0*S),(x1*S,z1*S),[(q[0]*S,q[1]*S,q[2],q[3]) for q in hs],sd)
def l_front():
    PM=(RY-H)/(4.75*S); Q=.76; T=5.75; z0=RZ*S+(RY-T)/PM-.1      # the ridge of the small gable is at T, its slopes fall by Q
    for g in(1,-1): l_roof(m,(0,T,10.95),(0,0,z0-10.95),(g*3.55,-3.55*Q,0),[(A(g*Q,0,-PM),T-RY-PM*RZ*S)],.15,4)
    m.log((0,T+.05,11.05),(0,T+.05,z0+.3),.13,DARK,7,0); m.at(0,0,0,-90); m.point(10.2,3.25,0,3.2,3.2*Q-.02,.06,DARK,2.); m.at()
    for g in(1,-1): m.log((0,T-.02,10.98),(g*3.6,T-3.6*Q-.02,10.98),.1,DARK,6,0); m.log((g*1.5,3.3,10.32),(0,4.6,10.32),.07,LOG,6,0)
    m.log((-3.2,3.28,10.32),(3.2,3.28,10.32),.12,LOG,8,0); m.log((0,3.3,10.32),(0,T-.25,10.32),.09,LOG,6,0); m.kit('crest',0,4.05,10.42)
    for x in(-9.4,9.4):                                            # a window in a small roof of its own; what would be under the big roof is cut off
        v0,t0=len(m.v),len(m.t); lo=[(A(0,-1,-PM),-(RY+PM*RZ*S-.06))]
        m.box((x,5.95,2.4),(1.05,.8,1.05),PLANK,hit=0,m=2.); m.box((x,6.12,3.48),(.72,.5,.03),DARK,hit=0); m.box((x,6.12,3.5),(.6,.4,.04),WINDOW,hit=0,m=0,up=1); m.box((x,6.12,3.55),(.03,.4,.02),DARK,hit=0); m.box((x,6.12,3.55),(.6,.03,.02),DARK,hit=0)
        with_=[A(x-1.05,6.75,3.45),A(x+1.05,6.75,3.45),A(x,7.68,3.45)]; m.face(with_,[(0,0),(1,0),(.5,.5)],PLANK)
        l_cut(m,v0,t0,lo); m.solid((x,6.3,2.75),(1.05,.5,.7))
        for g in(1,-1): l_roof(m,(x,7.78,3.85),(0,0,-3.9),(g*1.45,-1.27,0),lo,.11,2); m.log((x,7.76,3.87),(x+g*1.47,6.47,3.87),.07,DARK,5,0)
    z=RZ*S; m.box((0,RY+.16,z),(1.45,.09,1.45),PLANK,m=2.2)                        # the bell tower
    for gx in(1,-1):
        for gz in(1,-1): m.log((gx*1.25,RY-1.25*PM-.1,z+gz*1.25),(gx*1.25,RY+2.75,z+gz*1.25),.11,LOG,7); m.log((gx*1.25,RY+2.,z+gz*1.25),(gx*.6,RY+2.65,z+gz*1.25),.06,DARK,5,0); m.log((gx*1.25,RY+2.,z+gz*1.25),(gx*1.25,RY+2.65,z+gz*.6),.06,DARK,5,0)
    for a,b in(((-1.25,-1.25),(1.25,-1.25)),((-1.25,1.25),(1.25,1.25))): m.rail((a[0],RY+.25,z+a[1]),(b[0],RY+.25,z+b[1]),.8,1.3)
    for g in(1,-1): m.box((g*1.42,RY-.55,z),(.05,.62,1.42),DARK,hit=0,m=2.); m.box((0,RY-.55,z+g*1.42),(1.42,.62,.05),DARK,hit=0,m=2.); m.log((g*1.25,RY+2.72,z-1.4),(g*1.25,RY+2.72,z+1.4),.09,DARK,6,0); m.log((-1.4,RY+2.72,z+g*1.25),(1.4,RY+2.72,z+g*1.25),.09,DARK,6,0)
    m.log((0,RY+2.75,z),(0,RY+4.3,z),2.15,SHINGLE,4,1,2.2,.04,turn=math.pi/4); m.log((0,RY+4.2,z),(0,RY+5.1,z),.05,METAL,6,0); m.box((.28,RY+4.95,z),(.32,.1,.015),METAL,hit=0); m.log((-1.25,RY+2.55,z),(1.25,RY+2.55,z),.08,DARK,6,0); m.kit('bell',0,RY+1.55,z)
l_real(m,l_front)

# ---- the two wings, in metres. The big roof goes on over them, and each has a gable to the front with a balcony ----
m=new('wings'); X0,X1,Z0,Z1=12*S,12*S+9.,-5*S,11.6; RX=(X0+X1)/2; HW=4.5; PM=(RY-H)/(4.75*S); RZr=RZ*S; T=H+HW*PM; VAL=(RY-T)/PM
for sx in(1,-1):
    for y,hy in((-.1,.1),(H+.08,.08)): m.box((sx*RX,y,(Z0+Z1)/2),(HW,hy,(Z1-Z0)/2),PLANK,m=2.2)
    for x0,z0,x1,z1 in((X0,Z0,X1,Z0),(X1,Z0,X1,Z1),(X0,Z1,X1,Z1),(X0,7.5*S,X0,Z1)):
        a,b=A(sx*x0,0,z0),A(sx*x1,0,z1); L=np.linalg.norm(b-a); m.box((a+b)/2+A(0,(G-.2)/2,0),(.27,(-G-.2)/2+.02,L/2+.27),STONE,(0,math.degrees(math.atan2(b[0]-a[0],b[2]-a[2])),0),1,2.2,1)
    WB=(W(2.2,.7),W(6.6,.7)); WO=(W(2.3,.8),W(9.4,.8),W(12.6,.8),W(15.8,.8)); WF=(W(1.6,.7),D(4.5,1.),W(7.4,.7)); WI=(D(1.9,.8),W(4.7,.7))
    for a,b,hs,sd in(((X0,Z0),(X1,Z0),WB,1),((X1,Z0),(X1,Z1),WO,-1),((X0,Z1),(X1,Z1),WF,-1),((X0,4*S),(X0,Z1),WI,1)):
        a,b=(sx*a[0],a[1]),(sx*b[0],b[1]); m.wall(*a,*b,H,hs); l_dress(m,a,b,hs,sd*sx,flowers=a[1]!=Z0)
    # the big roof: over the wing it stops where the front gable rises out of it
    y1=RY-5.2*S*PM; xs,xe=12.*S,X1+1.15
    l_roof(m,(sx*xs,RY,RZr),(sx*(xe-xs),0,0),(0,y1-RY,-5.2*S),[])
    for q0,q1,g in((xs,RX,-1),(RX,xe,1)): l_roof(m,(sx*q0,RY,RZr),(sx*(q1-q0),0,0),(0,y1-RY,5.2*S),[(A(-g*sx,0,1),RZr-g*RX+VAL)])
    for g,w in((-1,HW+.2),(1,HW+.7)): l_roof(m,(sx*RX,T,Z1+.95),(0,0,-(Z1+.95-RZr-VAL+.0)),(g*sx*w,-w*PM,0),[(A(g*sx,0,-1),-(RZr-g*RX+VAL))])
    m.log((sx*(xs-.05),RY+.05,RZr),(sx*(X1+.3),RY+.05,RZr),.17,DARK,7,0); m.log((sx*RX,T+.05,Z1+1.05),(sx*RX,T+.05,RZr+VAL+.2),.15,DARK,7,0)
    for x in(X0+2.2,X0+5.2,X1-.1):                                 # rafters and, under them, the beams of the front gable
        m.log((sx*x,RY-.14,RZr),(sx*x,y1+.05,RZr-5.0*S),.1,LOG,6,0)
    m.log((sx*(X1-.1),RY-.14,RZr),(sx*(X1-.1),y1+.05,RZr+5.*S),.1,LOG,6,0)
    for z in(Z1-.1,8.6,5.6): [m.log((sx*RX,T-.14,z),(sx*(RX+g*(HW-.1)),H+.06,z),.1,LOG,6,0) for g in(1,-1)]; m.log((sx*(RX-1.4),T-1.4*PM-.1,z),(sx*(RX+1.4),T-1.4*PM-.1,z),.09,DARK,6,0)
    for z in(-4.2,-1.6,1.4,4.2,7.,9.6): m.log((sx*(X0+.1),H-.12,z),(sx*(X1-.1),H-.12,z),.12,DARK,6,0)
    # the ends: a wall of boards on the outside with the chimney in its middle, and one to the front with the door to the balcony
    m.point(sx*X1,H,RZr,4.75*S,RY-H,.09,DARK,2.); m.at(sx*RX,0,0,-90); m.point(Z1,H,0,HW,T-H,.09,DARK,2.,(-1.05,1.05,H-.01,H+2.35)); m.at()
    for z in(-3.2,1.9): m.box((sx*X1,H+1.45,z),(.15,.62,.5),DARK,hit=0); m.box((sx*X1,H+1.45,z),(.17,.52,.4),WINDOW,hit=0,m=0,up=1); [m.box((sx*(X1+.17*g),H+1.45,z),(.02,.52,.025),DARK,hit=0) for g in(1,-1)]
    for g in(1,-1): m.box((sx*RX+g*1.95,H+1.15,Z1),(.45,.55,.15),DARK,hit=0); m.box((sx*RX+g*1.95,H+1.15,Z1),(.36,.46,.17),WINDOW,hit=0,m=0,up=1); m.box((sx*RX+g*1.95,H+1.15,Z1+.17),(.025,.46,.02),DARK,hit=0)
    for g in(1,-1): m.log((sx*RX,T-.02,Z1+.95),(sx*RX+g*(HW+.5),T-(HW+.5)*PM-.02,Z1+.95),.12,DARK,6,0)              # the edge of the roof, a cross where the boards meet
    m.log((sx*RX-1.6,T-1.6*PM-.08,Z1+.8),(sx*RX+1.6,T-1.6*PM-.08,Z1+.8),.1,LOG,6,0); m.log((sx*RX,T-1.6*PM-.1,Z1+.8),(sx*RX,T+.75,Z1+.95),.09,LOG,6,0)
    for g,w in((1,5.),(-1,5.)): m.log((sx*(X1+1.15),RY-.02,RZr),(sx*(X1+1.15),RY-w*S*PM-.02,RZr+g*w*S),.12,DARK,6,0)
    # the balcony over the front door, the steps, the stack
    m.box((sx*RX,H+.08,Z1+1.2),(2.6,.08,1.2),PLANK,m=2.2)
    for g in(1,-1): x=sx*RX+g*2.45; m.log((x,-1.4,Z1+2.2),(x,H+1.2,Z1+2.2),.14,LOG,8); m.log((x,H-.95,Z1+2.2),(x-g*.9,H-.05,Z1+2.2),.07,DARK,5,0); m.log((x,H-.95,Z1+2.2),(x,H-.05,Z1+1.2),.07,DARK,5,0); m.rail((x,H+.16,Z1+.1),(x,H+.16,Z1+2.2)); m.lantern(sx*RX+g*1.5,2.25,Z1+.55); m.log((sx*RX+g*1.5,2.67,Z1+.55),(sx*RX+g*1.5,H+.02,Z1+.55),.012,METAL,4,0)
    m.rail((sx*RX-2.45,H+.16,Z1+2.2),(sx*RX+2.45,H+.16,Z1+2.2)); m.log((sx*RX-2.6,H-.1,Z1+2.2),(sx*RX+2.6,H-.1,Z1+2.2),.12,DARK,6,0); m.box((sx*RX,-.06,Z1+.6),(1.7,.06,.6),PLANK,m=2.2)
    for k in range(6): m.box((sx*RX,-.1-(k+.5)*.2,Z1+1.35+k*.33),(1.6,.05,.2),PLANK,hit=0)
    m.slab((sx*RX-1.6,-.02,Z1+1.15),(3.2,0,0),(0,-1.3,2.1),.1,DARK,DARK)
    for g in(1,-1): x=sx*RX+g*1.7; m.log((x,-1.4,Z1+3.2),(x,-.05,Z1+3.2),.09,LOG,6,0); m.log((x,-.15,Z1+3.25),(x,1.,Z1+1.2),.06,DARK,6,0); m.log((x,-1.3,Z1+1.15),(x,1.05,Z1+1.15),.09,LOG,6,0)
    cx=sx*(X1+.66); m.box((cx,(G+4.4)/2,RZr),(.62,(4.4-G)/2,1.35),STONE,m=1.6,up=1); m.box((cx,4.6,RZr),(.6,.22,1.08),STONE,m=1.6,up=1); l_stack(m,cx,RZr,.58,.8,4.7,RY+1.5)
    l_hearth(m,sx*(X1-.17),0,RZr,-90*sx,1.15,1.75,H,.5)
    for z,n in((-.6,0),(4.2,0),(8.4,0)): m.lantern(sx*RX,2.6,z); m.log((sx*RX,3.02,z),(sx*RX,H+.01,z),.012,METAL,4,0)
    for z in(9.6,3.2): m.lantern(sx*RX,H+2.35,z); m.log((sx*RX,H+2.77,z),(sx*RX,T-.1,z),.012,METAL,4,0)
    for x,y,z,w,n in((RX,0,3.,1,'wing'),(RX,0,-4.2,1,'wing back'),(RX,H+.16,2.,0,'wing loft'),(RX,H+.16,Z1+1.3,0,'wing balcony')): m.room(sx*x,y,z,w,n+(' right' if sx>0 else ' left'))
# left: where everybody eats
for x in(-18.1,-21.4):
    m.table(x,6.6,.55,2.3)
    for g in(1,-1): m.bench(x+g*.92,6.6,.17,2.2)
    for z in(5.,6.,7.1,8.2): [m.kit('plate',x+g*.3,.852,z) for g in(1,-1)]; m.kit('mug',x+.12,.85,z+.35)
    m.kit('bread',x,.852,5.5,20); m.kit('jug',x-.05,.85,7.65); m.kit('candle',x,.85,6.55)
m.box((-22.,.012,RZr),(1.1,.012,1.7),FLAG,hit=0,m=1.6); m.shelf(-17.2,-6.02,0,1.3,2.1,books=0); m.shelf(-22.4,-6.02,0,1.3,2.1,books=0); m.barrel(-19.2,0,-5.85); m.barrel(-20.1,0,-5.8); m.crate(-15.95,0,-5.7,.4,8); m.table(-16.05,-2.8,.45,1.1); m.kit('bread',-16.05,.852,-3.3,60); m.kit('bowl',-16.,.852,-2.4)
for z in(-1.6,.4): m.kit('chair',-21.9,0,z+(.1 if z>0 else -.1),(200 if z>0 else -20))
m.banner(-15.5,3.2,9.7,-90,.45,1.6)
# right: where the gear is looked after. A third refill stands at the back wall
m.blades(19.7,.1,-5.95,0,8); m.blades(22.6,.1,-5.95,0,6); m.table(16.1,8.9,.5,1.5); m.box((16.1,.87,8.6),(.04,.02,.6),METAL,(0,12,0),0); m.box((16.2,.87,9.3),(.04,.02,.5),METAL,(0,-30,0),0); m.kit('saw',15.95,.9,8.) if 'saw' in KIT and 0 else None
m.log((20.7,0,.9),(20.7,.55,.9),.32,LOG,9); m.box((20.7,.62,.9),(.16,.07,.14),METAL,hit=0); m.box((20.7,.76,.9),(.4,.08,.13),METAL); m.log((21.05,.77,.9),(21.42,.8,.9),.1,METAL,7,0,r2=.02)                       # the anvil
m.table(23.4,6.2,.5,1.9); [m.box((23.45,.87,5.+k*.55),(.3,.02,.05),METAL,(0,20*k-30,0),0) for k in range(5)]; m.kit('candle',23.3,.85,7.7); m.bench(22.4,6.2,.17,1.6); m.shelf(23.85,3.2,-90,1.,2.1,books=0)
m.crate(22.9,0,10.6,.5,6); m.crate(23.,1.,10.6,.36,28); m.crate(21.9,0,10.9,.36,-12); m.barrel(16.,0,2.2); m.barrel(16.,0,3.1); m.box((20.2,.012,6.),(1.5,.012,2.6),FLAG,hit=0,m=1.6)
for x in(17.2,18.6): m.kit('chest',x,0,10.9,180); m.solid((x,.35,10.9),(.5,.35,.33))
m.banner(15.5,3.2,9.7,90,.45,1.6)
# upstairs left: beds; right: books and maps
Y=H+.16
for z in(3.3,5.,6.7,8.4): m.bed(-22.1,z,Y,0); m.bed(-17.4,z,Y,0)
m.box((-RX,Y+.012,5.6),(1.1,.012,3.6),FLAG,hit=0,m=1.6); m.crate(-17.,Y,10.6,.4,10); m.crate(-22.5,Y,10.6,.4,-8); m.table(-RX,-4.2,1.2,.5,y=Y); m.kit('candle',-RX,Y+.85,-4.2); m.kit('mug',-RX+.5,Y+.85,-4.)
m.table(RX,5.6,.8,1.7,y=Y); m.box((RX,Y+.86,5.6),(.65,.006,1.3),PAPER,hit=0,m=0); m.kit('candle',RX+.5,Y+.85,6.9); m.kit('chair',RX+1.3,Y,5.4,-90); m.kit('chair',RX-1.3,Y,6.1,90); m.box((RX,Y+.012,5.6),(2.4,.012,2.6),FLAG,hit=0,m=1.6)
for z in(4.4,7.2): m.shelf(22.1,z,-90,1.2,1.3,Y); m.shelf(17.35,z,90,1.2,1.3,Y)
m.shelf(RX-1.6,-4.1,0,1.2,1.4,Y); m.shelf(RX+1.6,-4.1,0,1.2,1.4,Y); m.crate(17.,Y,10.5,.4,6); m.crate(22.5,Y,10.4,.4,-9)
