# Houses for the game, made room by room with gamekit.py: thick walls with real openings, stairs, floors, roofs and furniture. Front (the door) looks to -y, middle at 0,0.
import math,numpy as np
from gamekit import *
TYPES={1:(9.8,20.6,3,14.),2:(9.8,16.2,2,9.4),3:(9.8,16.,3,14.),5:(9.8,16.,3,14.),6:(9.8,16.,3,14.),7:(9.8,20.4,2,9.4),8:(9.8,16.,3,14.),9:(9.4,12.6,4,18.),10:(9.4,12.6,4,18.),11:(9.4,12.6,4,18.),12:(9.4,12.6,4,18.)}
class Room:
    """a room that knows what is taken"""
    def __init__(s,k,x0,y0,x1,y1,z,top): s.k=k; s.b=(x0,y0,x1,y1); s.z=z; s.top=top; s.no=[]; s.high=[]
    def free(s,q,tall): return q[0]>=s.b[0]-.001 and q[1]>=s.b[1]-.001 and q[2]<=s.b[2]+.001 and q[3]<=s.b[3]+.001 and not any(q[0]<o[2] and q[2]>o[0] and q[1]<o[3] and q[3]>o[1] for o in s.no+(s.high if tall else []))
    def wall(s,w,d,tall=False,sides='NSEW',gap=.03,tries=60):
        """a place with its back to a wall: middle and direction"""
        r=s.k.r; x0,y0,x1,y1=s.b
        for _ in range(tries):
            f=sides[r.integers(len(sides))]
            if f in 'NS':
                if x1-x0<w+.1: continue
                x=r.uniform(x0+w/2+.05,x1-w/2-.05); y=(y1-d/2-gap) if f=='N' else (y0+d/2+gap); q=(x-w/2,y-d/2,x+w/2,y+d/2); a=0. if f=='N' else math.pi
            else:
                if y1-y0<w+.1: continue
                y=r.uniform(y0+w/2+.05,y1-w/2-.05); x=(x1-d/2-gap) if f=='E' else (x0+d/2+gap); q=(x-d/2,y-w/2,x+d/2,y+w/2); a=-math.pi/2 if f=='E' else math.pi/2
            if s.free(q,tall): s.no.append((q[0]-.12,q[1]-.12,q[2]+.12,q[3]+.12)); return V(x,y,s.z),a
        return None
    def mid(s,w,d,tries=60):
        r=s.k.r; x0,y0,x1,y1=s.b
        for _ in range(tries):
            if x1-x0<w+.8 or y1-y0<d+.8: return None
            x,y=r.uniform(x0+w/2+.4,x1-w/2-.4),r.uniform(y0+d/2+.4,y1-d/2-.4); q=(x-w/2,y-d/2,x+w/2,y+d/2)
            if s.free(q,False): s.no.append(q); return V(x,y,s.z)
        return None
def table_set(k,R,n=4):
    c=R.mid(2.4,2.9)
    if c is None: return
    L=2.0; k.table(c,0.,L,1.1); t=c+Z*.95
    for i in(-.5,.5): k.chair(c+V(i,-1.0+.2,0),math.pi+k.r.uniform(-.15,.15)); k.chair(c+V(i,1.0-.2,0),k.r.uniform(-.15,.15)); [k.plate(t+V(i,j*.33,0),k.r.random()<.6) for j in(-1,1)]; k.mug(t+V(i+.28,.2,0))
    k.candle(t); 
    if k.r.random()<.7: k.turned(t+V(.0,.3,0),[(0,.09),(.14,.13),(.26,.07),(.3,.09)],(.34,.42,.44),9)
def kitchen(k,R):
    q=R.wall(2.3,.95,True,'NEW' if k.r.random()<.5 else 'EWNS')
    if q: 
        k.hearth(q[0],q[1],R.top); f=k.P_(q[0],q[1],0,-1.); R.no.append((f[0]-.9,f[1]-.9,f[0]+.9,f[1]+.9))
    table_set(k,R)
    for w in('jars','jars'):
        q=R.wall(1.7,.38,True)
        if q: k.shelf(q[0],q[1],1.7,2.3,w)
    q=R.wall(1.9,.75)
    if q: k.table(q[0],q[1],1.9,.75,.95); t=q[0]+Z*.95; k.turned(t,[(0,.14),(.1,.2),(.16,.21)],(.6,.42,.3),10); k.plate(k.P_(t,q[1],.6,0),True); k.box(k.P_(t,q[1],-.6,0),(.4,.25,.04),'floor',a=q[1])
    for i in range(int(k.r.integers(1,3))):
        q=R.wall(.85,.85)
        if q: k.barrel(q[0])
    q=R.wall(.8,.8)
    if q: k.sack(q[0])
def living(k,R):
    c=R.mid(2.6,1.9)
    if c is not None: k.rug(c,0.,2.8,2.1); k.table(c+Z*.03,0.,1.3,.8,.6); k.candle(c+V(.2,0,.63)); k.box(c+V(-.25,.05,.63),(.3,.22,.05),(.42,.13,.1),a=.3)
    for w,h in((1.7,'books'),(1.7,'books')):
        q=R.wall(w,.38,True)
        if q: k.shelf(q[0],q[1],w,2.5,h)
    q=R.wall(1.9,.42)
    if q: k.bench(q[0],q[1])
    q=R.wall(1.24,.66)
    if q: k.chest(q[0],q[1])
def bedroom(k,R,beds=1):
    for i in range(beds):
        q=R.wall(1.5,2.4)
        if q: k.bed(q[0],q[1])
    q=R.wall(1.6,.68,True)
    if q: k.wardrobe(q[0],q[1])
    q=R.wall(1.24,.66)
    if q: k.chest(q[0],q[1])
    q=R.wall(1.3,1.5)
    if q: a=q[1]; k.table(k.P_(q[0],a,0,.4),a,1.3,.65,.9); k.chair(k.P_(q[0],a,0,-.22),a+math.pi); k.candle(k.P_(q[0],a,.4,.4,.9)); k.box(k.P_(q[0],a,-.1,.38,.9),(.34,.24,.05),(.16,.2,.36),a=a+.2)
    if k.r.random()<.6:
        q=R.wall(1.7,.38,True)
        if q: k.shelf(q[0],q[1],1.7,2.5,'books')
    c=R.mid(2.,1.4)
    if c is not None: k.rug(c,0.,2.,1.4)
def store(k,R,n=5):
    for i in range(n):
        q=R.wall(1.,1.); 
        if not q: continue
        t=k.r.random()
        if t<.4: s=k.r.uniform(.75,.95); k.crate(q[0],q[1]+k.r.uniform(-.1,.1),s); k.r.random()<.5 and k.crate(q[0]+Z*(s+.005),q[1]+k.r.uniform(-.3,.3),s*.7)
        elif t<.75: k.barrel(q[0])
        else: k.sack(q[0]); 
    q=R.wall(1.7,.38,True)
    if q: k.shelf(q[0],q[1],1.7,2.3,'jars')
    q=R.wall(2.,.8)
    if q: k.table(q[0],q[1],2.,.8,1.); k.box(k.P_(q[0],q[1],.5,0,1.),(.3,.08,.08),'iron',a=q[1]+.5); k.box(k.P_(q[0],q[1],-.4,.1,1.),(.6,.16,.05),'floor',a=q[1]-.2)
def study(k,R):
    q=R.wall(2.0,1.9,True,'N') or R.wall(2.0,1.9)
    if q: a=q[1]; d=k.P_(q[0],a,0,.45); k.table(d,a,2.,.95,.95); k.chair(k.P_(q[0],a,.1,-.35),a+math.pi); t=d+Z*.95; k.candle(k.P_(t,a,.8,.2)); [k.box(k.P_(t,a,-.3+i*.02,.05,i*.062),(.4,.28,.06),((.42,.13,.1),(.16,.2,.36),(.3,.2,.13))[i],a=a+.1*i) for i in range(3)]; k.box(k.P_(t,a,.3,-.1),(.3,.22,.01),(.88,.84,.72),a=a-.1); k.bx(d,a,.75,-.3,.45,.38,.35,.4,'floor'); k.bx(d,a,.75,-.49,.6,.08,.03,.03,'iron')
    for w in('books','books','books','jars','jars'):
        q=R.wall(1.7,.38,True)
        if q: k.shelf(q[0],q[1],1.7,2.6,w)
    q=R.wall(1.24,.66)
    if q: k.chest(q[0],q[1])
    c=R.mid(2.2,1.5)
    if c is not None: k.rug(c,0.,2.2,1.5)
WIN=(1.25,1.8,1.15)                                      # wide, high, above the floor
def window(k,p,u,n,out_beam,shut,flowers,th=.35):
    """p: middle of the lower edge on the outside of the wall"""
    w,h,_=WIN; a=math.atan2(u[1],u[0]); m='dark' if out_beam else 'timber'; W=lambda x,z,o:p+u*x+n*o+Z*z; b=lambda x,z,o,sx,sy,sz,mm,**q:k.box(W(x,z,o),(sx,sy,sz),mm,a=a,**q)
    for i in(-1,1): b(i*(w/2+.06),-.02,.02,.14,.16,h+.04,m); b(i*(w/2-.03),0,-th/2,.06,.1,h,'timber')
    b(0,h,.03,w+.42,.2,.16,m); b(0,-.14,.07,w+.42,.3,.12,'wall'); b(0,0,-th/2,w-.12,.1,.06,'timber'); b(0,h-.06,-th/2,w-.12,.1,.06,'timber'); b(0,.06,-th/2,.05,.05,h-.12,'timber'); b(0,h*.58,-th/2,w-.12,.05,.05,'timber')
    if shut:
        for i in(-1,1): x=i*(w/2+.13+w/4+.03); b(x,-.02,.045,w/2+.02,.05,h+.04,'planks',along=Z); [b(x,z,.085,w/2-.06,.035,.11,'timber') for z in(.25,h-.4)]
    if flowers:
        b(0,-.02,.33,w,.24,.2,'planks'); r=k.r
        for i in range(6): c=((.8,.25,.25),(.9,.75,.3),(.85,.6,.75),(.3,.5,.22))[r.integers(4)]; x=-w/2+.12+i*(w-.24)/5; b(x,.16,.33+r.uniform(-.04,.04),.15,.15,.09,(.25,.42,.18)); b(x,.24,.33+r.uniform(-.04,.04),.09,.09,.09,c)
def doorway(k,p,u,n,w,h,th,open_=True,m='dark',leaf='planks',hinge=1):
    """p: middle on the floor, on the outside of the wall"""
    a=math.atan2(u[1],u[0]); W=lambda x,z,o:p+u*x+n*o+Z*z
    for i in(-1,1): k.box(W(i*(w/2+.08),0,-th/2),(.18,th+.12,h),m,a=a,along=Z)
    k.box(W(0,h,-th/2),(w+.5,th+.14,.2),m,a=a)
    if leaf:                                             # the leaf stands open, inside
        g=a+hinge*math.radians(100 if open_ else 0); hp=W(hinge*(w/2-.03),.03,-th-.08); d=V(-math.cos(g)*hinge,-math.sin(g)*hinge,0); c=hp+d*(w/2-.03); k.box(c,(w-.06,.07,h-.06),leaf,a=g,along=Z); [k.box(c+Z*z,(w-.16,.12,.14),'timber',a=g) for z in(.35,h-.55)]; k.box(c+d*(w/2-.16)+Z*1.2,(.05,.2,.16),'iron',a=g)
def face_to(k,q,n,mat,**o): m=np.cross(np.asarray(q[1])-q[0],np.asarray(q[2])-q[0]); k.quad(q if m@n>0 else q[::-1],mat,**o)
def house(shell,ins,t,seed,cellar=False):
    """shell: Kit for the outside, ins: Kit for the rooms"""
    r=np.random.default_rng(seed); W,D,nf,eave=TYPES[t] if not cellar else (10.4,15.8,2,9.4); th=.35; hw,hd=W/2,D/2; k=shell; base=.3
    fl=[base+(eave-base)*i/nf for i in range(nf+1)]
    if cellar: fl=[.05]+[z+4.0 for z in fl]; eave+=4.0
    n=len(fl)-1; style=int(r.integers(3)) if not cellar else 1; ground='rubble' if style!=2 else 'plaster'; up='worn' if style==1 else 'plaster'; frame=style!=2 or r.random()<.4; roof='slate' if r.random()<.25 and not cellar else 'tiles'; FL=1 if cellar else 0
    if cellar: roof='tiles'; up='plaster'
    ring=[(-hw,-hd),(hw,-hd),(hw,hd),(-hw,hd)]; yc=-hd+D*.48; ct=.18; dx=float(-W*.17); dw,dh=1.5,2.9; idx=float(r.uniform(-W*.22,.0)); iw,ih=1.25,2.6
    Ls=min(5.2,hd-yc-ct/2-th-.55-1.05); ys=yc+ct/2+.55
    stair=[(1 if i%2==0 else -1) for i in range(n)]      # on which side they go up
    for i in range(n):
        z0,z1=fl[i],fl[i+1]; m=ground if i<=FL and not(cellar and i==1) else up; low=z0-(.6 if i==0 else 0); sx=stair[i]
        for s in range(4):
            p0,p1=np.array(ring[s]),np.array(ring[(s+1)%4]); L=np.linalg.norm(p1-p0); u=(p1-p0)/L; no=V(u[1],-u[0]); U3=V(u[0],u[1],0); N3=V(no[0],no[1],0); holes=[]; wins=[]; dc=None
            if i==FL and s==0: dc=dx+hw; holes.append((dc-dw/2,dc+dw/2,z0,z0+dh))
            if not(cellar and i==0):
                m_=max(1,int((L-1.6)//2.75)); xs=[L*(j+.5)/m_ for j in range(m_)]
                for x in xs:
                    if dc is not None and abs(x-dc)<dw/2+WIN[0]/2+.75: continue
                    P=p0+u*x
                    if s in(1,3):
                        if abs(P[1]-yc)<WIN[0]/2+.35: continue
                        if (1 if s==1 else -1)==sx and ys-.6<P[1]<ys+Ls+.4: continue
                        if i>0 and (1 if s==1 else -1)==stair[i-1] and ys-.4<P[1]<ys+Ls+.2 and False: continue
                    holes.append((x-WIN[0]/2,x+WIN[0]/2,z0+WIN[2],z0+WIN[2]+WIN[1])); wins.append(x)
            k.wall(p0,p1,low,z1,th,holes,m,'rubble' if cellar and i==0 else 'inside')
            for x in wins: window(k,V(*(p0+u*x),z0+WIN[2]),U3,N3,frame and i>FL,True,r.random()<.35 and i>=1)
            if dc is not None: q=V(*(p0+u*dc),z0); doorway(k,q,U3,N3,dw,dh,th,hinge=-1); k.box(q-Z*(.18)+N3*.45,(dw+.8,.9,.18),'wall',a=0.,solid=True)
            # the beams
            if i>FL or cellar and i==FL:
                a=math.atan2(u[1],u[0]); B=lambda x,z,sx_,sz_:k.box(V(*(p0+u*x),z)+N3*.015,(sx_,.16,sz_),'dark',a=a)
                if s%2==0: B(L/2,z0-.14,L+.3,.3)
                else: B(L/2,z0-.14,L-.17,.3)
                if frame:
                    if s%2==0: [B(x,z0+.16,.3,z1-z0-.3) for x in(.05,L-.05)]
                    else: [B(x,z0+.16,.24,z1-z0-.3) for x in(.22,L-.22)]
                    ed=sorted([.2,L-.2]+[x-WIN[0]/2-.95 for x in wins]+[x+WIN[0]/2+.95 for x in wins]); ps=[]
                    for x in ed[1:-1]:
                        if all(abs(x-q)>.5 for q in ps) and .7<x<L-.7 and (dc is None or abs(x-dc)>dw/2+.5) and all(abs(x-q)>WIN[0]/2+.85 for q in wins): ps.append(x); B(x,z0+.16,.2,z1-z0-.3)
                    full=[.35]+ps+[L-.35]
                    for a_,b_ in zip(full[:-1],full[1:]):
                        if b_-a_<2.4 and not any(a_-.2<q<b_+.2 for q in wins) and (dc is None or not a_-.3<dc<b_+.3) and b_-a_>.6 and r.random()<.7: q0,q1=(a_+.12,b_-.12) if r.random()<.5 else (b_-.12,a_+.12); k.beam(V(*(p0+u*q0),z0+.2)+N3*.005,V(*(p0+u*q1),z1-.2)+N3*.005,.13,.17,'dark',up=N3)
        # the floor
        ho=None
        if i>0: s_=stair[i-1]; xi=hw-th; a_,b_=(xi-1.55,xi) if s_>0 else (-xi,-xi+1.55); ho=(a_,ys+1.5,b_,ys+Ls)
        ins.slab(-hw+th,-hd+th,hw-th,hd-th,z0,.25,ho,'floor' if not(cellar and i==0) else 'shade','planks' if i>0 else None)
        if i>0:
            for q in np.arange(-hd+th+.7,hd-th-.3,1.45):
                if ho and ho[1]-.2<q<ho[3]+.2: a_,b_=((-hw+th,ho[0]-.02) if s_>0 else (ho[2]+.02,hw-th))
                else: a_,b_=-hw+th,hw-th
                if abs(q-yc)>.3: ins.box(V((a_+b_)/2,q,z0-.25-.24),(b_-a_-.01,.2,.235),'dark')
            if ho:                                       # a rail round the opening
                xr=ho[0]-.05 if s_>0 else ho[2]+.05; 
                for (ax,ay),(bx,by) in(((xr,ho[1]-.05),(xr,ho[3])),((xr,ho[1]-.05),(ho[2] if s_>0 else ho[0],ho[1]-.05))): ins.beam(V(ax,ay,z0+1.05),V(bx,by,z0+1.05),.08,.08,'wood'); q=max(2,int(math.hypot(bx-ax,by-ay)/.55)); [ins.beam(V(ax+(bx-ax)*j/q,ay+(by-ay)*j/q,z0),V(ax+(bx-ax)*j/q,ay+(by-ay)*j/q,z0+1.02),.06,.06,'wood') for j in range(q+1)]; ins.solid([V(ax,ay,z0),V(bx,by,z0),V(bx,by,z0+1.1),V(ax,ay,z0+1.1)]); ins.solid([V(ax,ay,z0+1.1),V(bx,by,z0+1.1),V(bx,by,z0),V(ax,ay,z0)])
        zt=z1-.25; rm=[]
        dy=float(r.uniform(-W*.2,.4)); q0,q1=(-hw+th,yc-ct/2),(hw-th,yc-ct/2); lw=W-2*th; dq=dy+lw/2
        ins.wall(q0,q1,z0,zt,ct,[(dq-iw/2,dq+iw/2,z0,z0+ih)],'inside' if not(cellar and i==0) else 'rubble','inside' if not(cellar and i==0) else 'rubble',inset=(0,0)); doorway(ins,V(dy,yc-ct/2,z0),V(1,0,0),V(0,-1,0),iw,ih,ct,m='timber',hinge=1 if r.random()<.5 else -1)
        # the stairs up
        xi=hw-th; x0,x1=(xi-1.5,xi-.05) if sx>0 else (-xi+.05,-xi+1.5); up_=i<n-1 or not cellar
        ins.stairs(x0,x1,ys,ys+Ls,z0,z1,-1 if sx>0 else 1)
        F=Room(ins,-xi,-hd+th,xi,yc-ct/2,z0,zt); G=Room(ins,-xi,yc+ct/2,xi,hd-th,z0,zt)
        for R in(F,G): R.no.append((dy-.95,yc-1.75,dy+.95,yc+1.75))
        G.no.append((min(x0,x1)-.15,ys-1.0,max(x0,x1)+.15,ys+Ls+.1))
        if ho: G.no.append((ho[0]-.4,ho[1]-.4,ho[2]+.4,hd))
        if i==FL: F.no.append((dx-1.6,-hd,dx+1.0,-hd+2.2))
        if not(cellar and i==0):
            for s in range(4):                           # tall things do not stand before windows
                p0,p1=np.array(ring[s]),np.array(ring[(s+1)%4]); L=np.linalg.norm(p1-p0); u=(p1-p0)/L; m_=max(1,int((L-1.6)//2.75))
                for j in range(m_): P=p0+u*(L*(j+.5)/m_); q=(P[0]-.75,P[1]-1.2,P[0]+.75,P[1]+1.2) if s%2==0 else (P[0]-1.2,P[1]-.75,P[0]+1.2,P[1]+.75); F.high.append(q); G.high.append(q)
        if cellar and i==0: study(ins,G); store(ins,F,6)
        elif i==FL: kitchen(ins,F); (store if r.random()<.6 else living)(ins,G)
        elif i%2==0 and r.random()<.5: living(ins,F); bedroom(ins,G)
        else: bedroom(ins,F,2 if D>15 else 1); bedroom(ins,G)
        for R in(F,G): ins.lantern(V((R.b[0]+R.b[2])/2*(0 if R is F else 1)+(-.6*sx if R is G else .3),(R.b[1]+R.b[3])/2,zt-.0),.55)
    # under the roof
    z=eave; rise=hw*1.12; ov=.75; s_=stair[n-1]; xi=hw-th; a_,b_=(xi-1.55,xi) if s_>0 else (-xi,-xi+1.55); ho=(a_,ys+1.5,b_,ys+Ls)
    ins.slab(-hw+th,-hd+th,hw-th,hd-th,z,.25,ho,'floor','planks')
    for q in np.arange(-hd+th+.7,hd-th-.3,1.45):
        a_,b_=((-hw+th,ho[0]-.02) if s_>0 else (ho[2]+.02,hw-th)) if ho[1]-.2<q<ho[3]+.2 else (-hw+th,hw-th)
        if abs(q-yc)>.3: ins.box(V((a_+b_)/2,q,z-.25-.24),(b_-a_-.01,.2,.235),'dark')
    sl=rise/hw; y0,y1=-hd-.55,hd+.55
    for sd in(-1,1):                                     # each side: a thick slab
        T=lambda x,o:V(sd*x,0,z+(hw-x)*sl+o); ex=hw+ov; tk=.26; Q=[]
        A,B=T(ex,.12),T(0,.12+0); A2,B2=A-Z*tk,B-Z*tk
        for a,b,m,f in((A,B,roof,1),(A2,B2,'planks',-1)):
            q=[a+V(0,y0,0),a+V(0,y1,0),b+V(0,y1,0),b+V(0,y0,0)]; q=q if sd*f>0 else q[::-1]; k.quad(q,m,along=V(0,1,0)); k.solid(q)
        face_to(k,[A2+V(0,y0,0),A2+V(0,y1,0),A+V(0,y1,0),A+V(0,y0,0)],V(sd,0,0),'dark')
        for y,f in((y0,-1),(y1,1)): face_to(k,[A2+V(0,y,0),A+V(0,y,0),B+V(0,y,0),B2+V(0,y,0)],V(0,f,0),'dark',along=B-A); k.beam(A+V(-sd*.02,y+f*.05,-.17),B+V(0,y+f*.05,-.17),.10,.38,'dark',up=V(sl*sd,0,1.))      # a board along the edge
        for y in np.arange(-hd+1.,hd-.4,1.9): ins.beam(T(hw-.1,-.27)+V(0,y,0),T(.02,-.27)+V(0,y,0),.16,.22,'dark')
    k.box(V(0,0,z+rise+.02),(.42,y1-y0+.06,.18),roof,along=V(0,1,0))
    for y,f in((-hd,-1),(hd,1)):                         # the gables
        o=V(0,y,0); q=[V(-hw,0,z)+o,V(hw,0,z)+o,V(0,0,z+rise-.02)+o]; q=q if f<0 else q[::-1]; k.quad(q,up,along=V(1,0,0)); k.solid(q); i_=[p-V(0,f*th,0) for p in q][::-1]; ins.quad(i_,'inside',along=V(1,0,0)); ins.solid(i_)
        B=lambda x,zz,w,h:k.box(V(x,y+f*.015,zz),(w,.16,h),'dark'); B(0,z-.14,W+.3,.3)
        if frame: B(0,z+rise*.52,W*.44,.2); [B(x*W,z+.16,.2,rise*.36+(.0 if abs(x)<.2 else -.35)) for x in(-.2,.2)]; [k.beam(V(sd*(hw-.2),y+f*.02,z-.12),V(sd*.05,y+f*.02,z+rise-.5),.15,.2,'dark',up=V(0,1,0)) for sd in(-1,1)]
        k.box(V(0,y+f*.02,z+.75),(1.1,.12,1.4),'glass'); [k.box(V(i*.6,y+f*.05,z+.7),(.13,.16,1.5),'dark') for i in(-1,1)]; [k.box(V(0,y+f*.05,zz),(1.33,.17,.13),'dark') for zz in(.62+z,2.15+z)]; k.box(V(0,y+f*.055,z+.75),(.06,.12,1.4),'timber'); k.box(V(0,y+f*.055,z+1.45),(1.08,.12,.06),'timber')
    cx,cy=float(r.choice([-1,1])*W*.2),float(r.uniform(-.2,.25)*D); roof_cut=lambda sd:(V(sd*sl,0,1.),z+hw*sl); k.cut=roof_cut(np.sign(cx)); k.box(V(cx,cy,z+(hw-abs(cx))*sl-.9),(1.15,.85,3.0+abs(cx)*sl*.4),'brick',solid=True); k.cut=None; ins.box(V(cx,cy,z),(1.05,.8,(hw-abs(cx))*sl-.05),'brick',solid=True); k.box(V(cx,cy,z+(hw-abs(cx))*sl-.5+2.6+abs(cx)*sl*.4),(1.4,1.1,.2),'wall')
    for sd in(-1,1):                                     # windows in the roof
        for y in ((-D*.22,D*.22) if D>15 else (0.,)):
            if abs(y-cy)<1.8 and sd*cx>0 or r.random()<.25: continue
            k.cut=roof_cut(sd)
            x=hw*.62; zb=z+(hw-x)*sl; L=2.0; X=V(sd,0,0); k.box(V(sd*(x-L/2+.55),y,zb-.35),(L,1.6,1.75),up); fx=sd*(x+.55); k.box(V(fx+sd*.01,y,zb+.05),(.1,1.0,1.1),'glass'); [k.box(V(fx+sd*.03,y+j*.56,zb),(.14,.13,1.2),'dark') for j in(-1,1)]; [k.box(V(fx+sd*.03,y,zz),(.15,1.26,.12),'dark') for zz in(zb-.03,zb+1.15)]; k.box(V(fx+sd*.035,y,zb+.05),(.1,.05,1.1),'timber')
            for j in(-1,1):
                a,b=V(0,j*1.05,zb+1.28),V(0,0,zb+2.05); q=[V(fx+sd*.35,y,0)+a,V(sd*(x-L-.4),y,0)+a,V(sd*(x-L-.4),y,0)+b,V(fx+sd*.35,y,0)+b]; q=q if sd*j<0 else q[::-1]; n_=np.cross(q[1]-q[0],q[2]-q[0]); q=q if n_[2]>0 else q[::-1]; k.quad(q,roof,along=X); k.quad([p-Z*.12 for p in q][::-1],'planks',along=X); e=[V(fx+sd*.35,y,0)+a-Z*.12,V(sd*(x-L-.4),y,0)+a-Z*.12,V(sd*(x-L-.4),y,0)+a,V(fx+sd*.35,y,0)+a]; n_=np.cross(e[1]-e[0],e[2]-e[0]); k.quad(e if n_[1]*j>0 else e[::-1],'dark')
                e=[V(fx+sd*.35,y,0)+a-Z*.12,V(fx+sd*.35,y,0)+b-Z*.12,V(fx+sd*.35,y,0)+b,V(fx+sd*.35,y,0)+a]; n_=np.cross(e[1]-e[0],e[2]-e[0]); k.quad(e if n_[0]*sd>0 else e[::-1],'dark')
            q=[V(fx+sd*.02,y-.8,zb+1.4),V(fx+sd*.02,y+.8,zb+1.4),V(fx+sd*.02,y,zb+1.95)]; n_=np.cross(q[1]-q[0],q[2]-q[0]); k.quad(q if n_[0]*sd>0 else q[::-1],up)
    k.cut=None
    A=Room(ins,-hw+th+1.3,-hd+th,hw-th-1.3,hd-th,z,z+2.2); A.no.append((cx-.7,cy-.6,cx+.7,cy+.6)); A.no.append((min(ho[0],ho[2])-.5,ho[1]-.5,max(ho[0],ho[2])+.5,ho[3]+1.4))
    for i in range(6):
        q=A.wall(1.,1.,False,'NS')
        if q: (ins.crate if r.random()<.6 else lambda c,a:ins.barrel(c))(q[0],q[1])
    q=A.wall(1.5,2.4,False,'NS'); q and ins.bed(q[0],q[1]); ins.lantern(V(0,0,z+rise-.4),1.2)
    if cellar:                                           # steps up to the door
        zt=fl[1]; N=round(zt/.27); g=.36; w=1.35; y=-hd-.9; h=zt/N
        for i in range(N): zz=zt-h*(i+1)+0; k.box(V(dx,y-g*(i+.5),0 if i>N-3 else max(0,zz-.5)),(2*w,g+.004*(i%2),zz-(0 if i>N-3 else max(0,zz-.5)) if zz>.02 else .02),'wall',along=V(1,0,0))
        k.box(V(dx,-hd-.45,-.2),(2*w,.9,zt+.02),'wall',solid=True); q=[V(dx-w,y-g*N,.0),V(dx+w,y-g*N,.0),V(dx+w,y,zt),V(dx-w,y,zt)]; k.solid(q)
        for sd in(-1,1):
            x=dx+sd*(w+.16); pr=[V(x,y-g*N,-.2),V(x,y-g*N,.75),V(x,y,zt+.85),V(x,-hd-.02,zt+.85),V(x,-hd-.02,-.2)]
            for o,f in((.16,1),(-.16,-1)): q=[p+V(o,0,0) for p in pr]; n_=np.cross(q[1]-q[0],q[2]-q[0]); q=q if n_[0]*f>0 else q[::-1]; k.quad(q,'rubble'); k.solid(q)
            for a,b in((pr[0],pr[1]),(pr[1],pr[2]),(pr[2],pr[3])): q=[a-V(.16,0,0),a+V(.16,0,0),b+V(.16,0,0),b-V(.16,0,0)]; n_=np.cross(q[1]-q[0],q[2]-q[0]); q=q if n_@V(0,-1,.5)>0 else q[::-1]; k.quad(q,'wall'); k.solid(q)
    return dict(W=W,D=D)
# ---- what stands in the streets ----
def lamp(k): k.box(V(0,0,0),(.5,.5,.35),'wall',solid=True); k.box(V(0,0,.35),(.16,.16,3.9),'dark',along=Z,solid=True); k.box(V(0,.3,4.0),(.1,.75,.1),'dark'); k.beam(V(0,.02,3.5),V(0,.5,4.0),.07,.07,'dark'); k.beam(V(0,.6,4.0),V(0,.6,3.85),.03,.03,'iron'); b=V(0,.6,3.4); k.box(b,(.34,.34,.05),'iron'); k.box(b+Z*.05,(.24,.24,.36),(1.,.86,.5)); [k.box(b+V(i*.14,j*.14,.05),(.03,.03,.36),'iron') for i in(-1,1) for j in(-1,1)]; k.box(b+Z*.41,(.42,.42,.14),'iron',taper=.2)
def barrels(k): [k.barrel(V(*c,0),1.1) for c in((-.95,0),(.05,.1),(1.,.0))]; k.crate(V(0,1.05,0),.2,.95)
def crates(k): k.crate(V(-.75,0,0),.08,1.05); k.crate(V(.5,.1,0),-.1,1.15); k.crate(V(-.6,.05,1.06),.4,.8); k.crate(V(1.55,-.15,0),.3,.75); k.sack(V(1.4,.75,0),1.1)
def woodpile(k):
    for i in range(4):
        for j in range(7-i): k.turned(V(-.75+i*.125+j*.25,-.75,.13+i*.215),[(0,.122),(1.5,.122)],'dark',7,axis=V(0,1,0))
    [k.box(V(i*1.02,0,0),(.1,.12,1.15),'timber',along=Z) for i in(-1,1)]; k.hit(V(0,0,0),0,0,0,0,2.1,1.5,.95)
def bench(k): k.bench(V(0,0,0),0.,2.3); k.box(V(0,.24,.95),(2.3,.06,.2),'floor'); [k.box(V(i*.9,.23,.4),(.1,.08,.75),'wood',along=Z) for i in(-1,1)]
def planter(k):
    k.box(V(0,0,0),(1.9,.65,.55),'planks',solid=True); [k.box(V(i*.96,0,0),(.09,.72,.62),'timber') for i in(-1,1)]; r=k.r
    for i in range(7): x=-.78+i*.26; k.turned(V(x,r.uniform(-.1,.1),.5),[(0,.1),(.16,.19),(.3,.06)],'leaf',6); k.box(V(x,r.uniform(-.12,.12),.78),(.11,.11,.1),((.8,.25,.25),(.9,.75,.3),(.85,.6,.75))[r.integers(3)])
def wheel(k,c,r=.72):
    c=np.asarray(c,float); n=12
    for i in range(n):
        a,b=2*math.pi*i/n,2*math.pi*(i+1)/n; P=lambda t,q,x:c+V(x,math.cos(t)*q,math.sin(t)*q)
        for A,B in((r-.1,r),): k.quad([P(a,B,-.05),P(b,B,-.05),P(b,B,.05),P(a,B,.05)][::-1],'iron'); k.quad([P(a,A,-.05),P(b,A,-.05),P(b,A,.05),P(a,A,.05)],'wood'); k.quad([P(a,A,.05),P(b,A,.05),P(b,B,.05),P(a,B,.05)][::-1],'wood'); k.quad([P(a,A,-.05),P(b,A,-.05),P(b,B,-.05),P(a,B,-.05)],'wood')
    [k.beam(c+V(0,math.cos(t)*(r-.08),math.sin(t)*(r-.08)),c-V(0,math.cos(t)*(r-.08),math.sin(t)*(r-.08)),.06,.07,'wood',up=V(1,0,0)) for t in np.arange(4)*math.pi/4]; k.turned(c-V(.11,0,0),[(0,.1),(.22,.1)],'dark',8,axis=V(1,0,0))
def cart(k):
    [wheel(k,V(i*.98,-.4,.72)) for i in(-1,1)]; k.box(V(0,-.4,.66),(1.8,.12,.12),'dark'); k.box(V(0,-.4,.8),(1.7,2.7,.1),'planks',along=V(0,1,0)); [k.box(V(i*.82,-.4,.9),(.07,2.7,.5),'planks',along=V(0,1,0)) for i in(-1,1)]; [k.box(V(0,-.4+j*1.32,.9),(1.57,.07,.5),'planks') for j in(-1,1)]; [k.beam(V(i*.62,.9,.82),V(i*.5,3.,.5),.09,.1,'wood') for i in(-1,1)]; k.box(V(0,1.6,0),(.1,.1,.72),'wood',along=Z); k.sack(V(-.35,-.9,.9),1.05); k.sack(V(.4,-.2,.9),1.05); k.crate(V(-.3,.2,.9),.1,.7); k.hit(V(0,-.4,0),0,0,0,0,2.1,2.8,1.4)
def ladder(k): [k.beam(V(i*.34,1.5,4.6),V(i*.34,0,0),.08,.1,'wood') for i in(-1,1)]; [k.beam(V(-.33,1.5*f,4.6*f),V(.33,1.5*f,4.6*f),.055,.055,'wood') for f in np.arange(1,13)/13]
def trough(k): k.box(V(0,0,.12),(2.7,.95,.1),'planks'); [k.box(V(0,j*.45,.2),(2.7,.09,.6),'planks') for j in(-1,1)]; [k.box(V(i*1.31,0,.2),(.09,.81,.6),'planks') for i in(-1,1)]; [k.box(V(i*.9,0,0),(.16,1.05,.14),'dark') for i in(-1,1)]; k.box(V(0,0,.6),(2.52,.8,.02),(.16,.3,.4)); k.hit(V(0,0,0),0,0,0,0,2.7,1.,.8)
def stall(col):
    def f(k):
        [k.box(V(i*1.95,j*1.2,0),(.12,.12,3.1 if j<0 else 2.55),'wood',along=Z,solid=True) for i in(-1,1) for j in(-1,1)]; k.box(V(0,-.75,.95),(3.9,1.2,.08),'floor'); k.box(V(0,-1.3,0),(3.78,.07,.95),'planks'); [k.box(V(i*1.86,-.75,0),(.07,1.03,.95),'planks') for i in(-1,1)]; k.hit(V(0,-.75,0),0,0,0,0,3.9,1.2,1.03); n=8
        k.beam(V(-2.1,-1.2,3.1),V(2.1,-1.2,3.1),.1,.1,'wood'); k.beam(V(-2.1,1.2,2.55),V(2.1,1.2,2.55),.1,.1,'wood'); up=V(0,.55,2.4)/math.hypot(.55,2.4)
        for i in range(n):                               # the cloth, in stripes
            x0,x1=-2.2+4.4*i/n,-2.2+4.4*(i+1)/n; c=col if i%2 else (.9,.87,.78); P=lambda x,y,z:V(x,y,z); q=[P(x0,-1.7,3.32),P(x1,-1.7,3.32),P(x1,1.5,2.59),P(x0,1.5,2.59)]; k.quad(q,c); k.quad([p-Z*.05 for p in q][::-1],c); k.quad([P(x0,-1.7,2.97),P(x1,-1.7,2.97),P(x1,-1.7,3.32),P(x0,-1.7,3.32)],c); k.quad([P(x0,-1.69,2.97),P(x1,-1.69,2.97),P(x1,-1.69,3.32),P(x0,-1.69,3.32)][::-1],c)
            for y,d in((1.5,1),): k.quad([P(x0,y,2.35),P(x1,y,2.35),P(x1,y,2.59),P(x0,y,2.59)][::-1],c); k.quad([P(x0,y-.01,2.35),P(x1,y-.01,2.35),P(x1,y-.01,2.59),P(x0,y-.01,2.59)],c)
        r=k.r
        for i in range(4):                               # boxes with fruit
            c=V(-1.4+i*.93,-.8,1.03); k.box(c,(.8,.62,.05),'floor'); [k.box(c+V(0,j*.3,.05),(.8,.04,.17),'floor') for j in(-1,1)]; [k.box(c+V(j*.38,0,.05),(.04,.56,.17),'floor') for j in(-1,1)]; f=((.75,.2,.13),(.85,.55,.15),(.4,.55,.2),(.72,.62,.3),(.55,.3,.16))[r.integers(5)]
            for a in range(3):
                for b in range(2): k.turned(c+V(-.24+a*.24,-.13+b*.26,.07),[(0,.05),(.1,.115),(.2,.05)],f,6)
    return f
def well(k):
    n=12; R=lambda r,z:[V(math.cos(t)*r,math.sin(t)*r,z) for t in np.arange(n)*2*math.pi/n]; a,b,c,d=R(1.3,-.2),R(1.3,1.),R(.95,1.),R(.95,.3)
    for i in range(n): j=(i+1)%n; q=[a[i],a[j],b[j],b[i]]; k.quad(q,'rubble',uv=np.array([[i*.17,0],[i*.17+.17,0],[i*.17+.17,.3],[i*.17,.3]])); k.solid(q); k.quad([b[i],b[j],c[j],c[i]],'wall'); k.solid([b[i],b[j],c[j],c[i]]); k.quad([c[i],c[j],d[j],d[i]],'shade')
    k.quad(d,(.14,.26,.36)); k.solid(d); [k.box(V(i*1.45,0,0),(.2,.2,3.),'dark',along=Z,solid=True) for i in(-1,1)]; k.beam(V(-1.4,0,2.3),V(1.4,0,2.3),.16,.16,'wood'); k.beam(V(.2,0,2.3),V(.2,0,1.5),.03,.03,'wood'); k.turned(V(.2,0,1.18),[(0,.13),(.32,.17)],'planks',8)
    for j in(-1,1): q=[V(-1.9,j*1.35,2.75),V(1.9,j*1.35,2.75),V(1.9,0,3.7),V(-1.9,0,3.7)]; q=q if j<0 else q[::-1]; k.quad(q,'tiles'); k.quad([p-Z*.1 for p in q][::-1],'planks'); e=[q[0]-Z*.1,q[1]-Z*.1,q[1],q[0]] if j<0 else [q[2]-Z*.1,q[3]-Z*.1,q[3],q[2]]; k.beam(V(-1.9,j*1.35,2.7),V(1.9,j*1.35,2.7),.08,.12,'dark')
    [k.beam(V(i*1.8,j*1.3,2.66),V(i*1.8,0,3.58),.1,.12,'dark') for i in(-1,1) for j in(-1,1)]
def fence(k): [k.box(V(i*1.72,0,0),(.13,.13,1.45),'wood',along=Z) for i in(-1,1)]; [k.box(V(0,.05,z),(3.5,.05,.12),'wood') for z in(.35,.98)]; [k.box(V(-1.45+i*.29,-.01,.1),(.16,.045,1.2+.07*(i%2)),'floor',along=Z) for i in range(11)]; k.hit(V(0,0,0),0,0,0,0,3.6,.16,1.3)
def boat(k):
    n=7; S=[]
    for i in range(n): t=i/(n-1)*2-1; w=1.25*(1-abs(t)**2.6)+.06; y=t*3.8; h=.85+.45*t*t; S.append([V(-w,y,h),V(-w*.62,y*.93,.04),V(w*.62,y*.93,.04),V(w,y,h)])
    for A,B in zip(S[:-1],S[1:]):
        for i in range(3): q=[A[i],A[i+1],B[i+1],B[i]]; c=(sum(q)/4)-V(0,0,.8); n_=np.cross(q[1]-q[0],q[2]-q[0]); q=q if n_@c>0 else q[::-1]; k.quad(q,'planks',along=V(0,1,0)); k.quad([p*V(.95,.98,1)+V(0,0,.05) for p in q][::-1],'planks',along=V(0,1,0)); k.solid(q)
        for i in(0,3): k.beam(A[i],B[i],.12,.1,'dark')
    [k.box(V(0,y,.62),(w,.36,.07),'floor') for y,w in((-1.6,2.),(0,2.3),(1.6,2.))]; k.solid([V(-1.1,-2.6,.5),V(1.1,-2.6,.5),V(1.1,2.6,.5),V(-1.1,2.6,.5)]); [k.beam(V(i*.6,-2.,.78),V(i*.75,2.2,.8),.07,.05,'wood') for i in(-1,1)]
PROPS=dict(Lamp=lamp,Barrels=barrels,Crates=crates,Woodpile=woodpile,Bench=bench,Planter=planter,Cart=cart,Ladder=ladder,Trough=trough,Stall_red=stall((.62,.16,.13)),Stall_green=stall((.22,.42,.2)),Stall_blue=stall((.18,.3,.52)),Well=well,Fence=fence,Boat=boat)
def church_inside(k):
    """between the walls of the church: x -6.9 .. 6.9, y -5 .. 21"""
    for y in range(10):
        yy=-4.+y*1.75
        for s in(-1,1): c=V(s*3.6,yy,0); k.box(c+Z*.48,(4.2,.5,.07),'floor'); k.box(c+V(0,-.27,.5),(4.2,.06,.75),'floor'); [k.box(c+V(i*2.05,-.02,0),(.1,.62,1.3),'wood',along=Z) for i in(-1,1)]; k.box(c+V(0,.0,.2),(3.9,.08,.12),'wood'); k.hit(c,0,0,0,0,4.2,.6,.6)
    k.box(V(0,7.5,.002),(1.7,24,.02),(.42,.14,.12)); k.box(V(0,18.2,0),(8.6,4.2,.35),'wall',solid=True); k.box(V(0,18.8,.35),(2.7,1.1,1.05),'wall',solid=True); k.box(V(0,18.8,1.4),(3.0,1.3,.1),(.9,.87,.78)); [k.candle(V(i*1.1,18.8,1.5)) for i in(-1,-.6,.6,1)]; k.box(V(0,20.5,2.4),(.22,.2,2.8),'dark',along=Z); k.box(V(0,20.48,4.1),(1.6,.2,.22),'dark'); k.box(V(-3.3,17.6,.35),(.8,.6,1.25),'floor',solid=True)
    for y in(0,7,14): k.lantern(V(0,y,9.),1.6)
def hq_inside(k):
    """the great hall of the headquarters: x -19.7 .. 19.7, y -21.7 .. 21.7"""
    k.box(V(0,-2,.002),(4.6,38,.02),(.42,.14,.12)); k.box(V(0,-2,.022),(3.9,37.3,.006),(.72,.62,.42)); k.box(V(0,-2,.028),(3.6,37,.006),(.42,.14,.12))
    k.box(V(0,17.5,0),(18,6.4,.5),'wall',solid=True); k.box(V(0,14.0,0),(18.6,.7,.25),'wall',solid=True); k.table(V(0,17.6,.5),0.,7.,1.6,1.); [k.chair(V(x,18.9,.5),0.) for x in(-2.4,-1.2,0,1.2,2.4)]; k.box(V(0,17.6,1.51),(2.6,1.2,.012),(.86,.8,.62)); [k.candle(V(x,17.7,1.5)) for x in(-2.6,2.6)]
    for s in(-1,1):                                      # the pillars are part of the building: x 9.5, every 8 from -16
        for y in(-16.,-8.,0.,8.,16.): k.box(V(s*8.5,y,4.6),(.05,1.3,3.6),(.16,.26,.42)); k.box(V(s*8.47,y,5.6),(.05,.7,1.2),(.8,.72,.5)); k.box(V(s*8.52,y,8.18),(.12,1.6,.1),'dark'); k.box(V(s*8.52,y,4.54),(.08,1.4,.08),'dark')
        for y in(-11.2,-3.7,3.8):                        # tables with benches
            k.table(V(s*5.6,y,0),math.pi/2,5.,1.3,.95); [k.bench(V(s*5.6+j*1.1,y,0),math.pi/2,4.4) for j in(-1,1)]
            for i in range(4): t=V(s*5.6,y-1.8+i*1.2,.95); k.plate(t+V(.3,0,0),True); k.plate(t+V(-.3,.2,0)); k.mug(t+V(.3,.35,0))
            k.candle(V(s*5.6,y,.95)); k.lantern(V(s*5.6,y,8.),1.2)
        a=-s*math.pi/2                                   # along the walls: shelves, blades, chests
        for i,y in enumerate((-16.4,-11.3,-9.4,-6.9,-5.0)+((5.0,10.6,12.5) if s<0 else ())): k.shelf(V(s*19.4,y,0),a,1.8,2.8,'books' if i%3 else 'jars')
        for y in((-13.8,7.8) if s<0 else (-13.8,)):                          # racks with swords
            c=V(s*19.35,y,0); k.bx(c,a,0,0,0,2.4,.6,.2,'wood'); [k.bx(c,a,0,.2,z,2.4,.1,.1,'wood') for z in(.75,1.5)]; [k.bx(c,a,i*1.17,.2,.2,.1,.1,1.5,'wood') for i in(-1,1)]; [k.bx(c,a,-1.+i*.25,.08,.2,.05,.02,1.35,(.72,.75,.78)) for i in range(9)]; [k.bx(c,a,-1.+i*.25,.08,1.55,.05,.06,.25,'dark') for i in range(9)]; k.hit(c,a,0,0,0,2.4,.6,1.8)
        k.barrel(V(s*12.4,-20.9,0),1.1); k.barrel(V(s*13.5,-21.,0),1.1); k.crate(V(s*14.9,-20.9,0),.1,1.1); k.crate(V(s*14.9,-20.9,1.11),.5,.7); k.chest(V(s*8.,-21.2,0),math.pi)
        k.table(V(s*14.2,-8,0),math.pi/2,2.8,1.4); k.box(V(s*14.2,-8,.95),(1.1,2.2,.012),(.86,.8,.62)); [k.chair(V(s*14.2+j*1.05,-8+i,0),-j*math.pi/2) for j in(-1,1) for i in(-.6,.6)]; k.table(V(s*14.2,8,0),math.pi/2,2.8,1.4); [k.chair(V(s*14.2+j*1.05,8+i,0),-j*math.pi/2) for j in(-1,1) for i in(-.6,.6)]; k.candle(V(s*14.2,8,.95)); k.books(V(s*14.2,8.6,.95),0.,-.4,.3,0,0,.3)

def pane(k,p,u,n,w,h,cols=None):
    """a window seen from the inside: light behind glass, in a frame. p: middle of the lower edge, on the wall; n: into the room"""
    p,u,n=V(*p),V(*u),V(*n); a=math.atan2(u[1],u[0]); W=lambda x,z,o:p+u*x+n*o+Z*z
    if cols:                                             # coloured glass
        nx,nz=2,5
        for i in range(nx):
            for j in range(nz): x0,x1=-w/2+w*i/nx,-w/2+w*(i+1)/nx; z0,z1=h*j/nz,h*(j+1)/nz; face_to(k,[W(x0,z0,.03),W(x1,z0,.03),W(x1,z1,.03),W(x0,z1,.03)],n,cols[int(k.r.integers(len(cols)))])
        for j in range(1,nz): k.box(W(0,h*j/nz-.025,.05),(w,.06,.05),'iron',a=a)
    else: face_to(k,[W(-w/2,0,.03),W(w/2,0,.03),W(w/2,h,.03),W(-w/2,h,.03)],n,(.74,.84,.94)); k.box(W(0,h*.6,.05),(w,.06,.07),'dark',a=a)
    k.box(W(0,0,.05),(.07,.07,h),'iron' if cols else 'dark',a=a,along=Z)
    for i in(-1,1): k.box(W(i*(w/2+.09),-.1,.07),(.2,.16,h+.2),'wall' if cols else 'dark',a=a,along=Z)
    k.box(W(0,h,.08),(w+.5,.2,.22),'wall' if cols else 'dark',a=a); k.box(W(0,-.2,.12),(w+.5,.28,.2),'wall',a=a)
def rail(k,pts,z):
    for (ax,ay),(bx,by) in zip(pts[:-1],pts[1:]):
        k.beam(V(ax,ay,z+1.05),V(bx,by,z+1.05),.1,.1,'wood'); q=max(2,int(math.hypot(bx-ax,by-ay)/.6)); [k.beam(V(ax+(bx-ax)*j/q,ay+(by-ay)*j/q,z),V(ax+(bx-ax)*j/q,ay+(by-ay)*j/q,z+1.02),.07,.07,'wood') for j in range(q+1)]; Q=[V(ax,ay,z),V(bx,by,z),V(bx,by,z+1.1),V(ax,ay,z+1.1)]; k.solid(Q); k.solid(Q[::-1])
def hq_floors(k):
    """the two floors above the hall, with stairs you can walk: beds for the soldiers, and the room of the commander"""
    X,Y=19.72,21.72; z1,z2,z3=10.27,17.07,24.07; ho1=(17.55,10.9,X,17.4); ho2=(-X,7.4,-17.55,13.); k.slab(-X,-Y,X,Y,z1,.35,ho1,'floor','planks'); k.slab(-X,-Y,X,Y,z2,.35,ho2,'floor','planks'); k.slab(-X,-Y,X,Y,z3,.3,None,'floor','planks')
    k.stairs(17.75,19.6,4.,17.4,0.,z1,-1); k.stairs(-19.6,-17.75,4.,13.,z1,z2,1); rail(k,[(17.5,17.4),(17.5,10.85),(19.7,10.85)],z1); rail(k,[(-17.5,13.),(-17.5,7.35),(-19.7,7.35)],z2)
    for zz,sp in((z1,2.7),(z2,2.7),(z3,2.7)):
        for y in np.arange(-19.5,20.5,sp):
            if zz==z1 and abs(y-14.)<4: a,b=-X,17.5
            elif zz==z2 and abs(y-10.2)<3.6: a,b=-17.5,X
            else: a,b=-X,X
            k.box(V((a+b)/2,y,zz-.75 if zz<z3 else zz-.7),(b-a-.02,.3,.39),'dark')
    for z,zt in((z1,z2-.35),(z2,z3-.3)):
        for s in(-1,1):
            for y in(-16.,-8.,0.,8.,16.): k.box(V(s*9.5,y,z),(.5,.5,zt-z-.4),'dark',along=Z,solid=True); k.box(V(s*9.5,y,z),(.8,.8,.3),'wall'); [k.beam(V(s*9.5,y+j*.1,zt-1.7),V(s*9.5,y+j*1.3,zt-.45),.2,.22,'dark') for j in(-1,1)]
    k.box(V(0,-2,z1),(3.2,34,.02),(.16,.26,.42)); k.box(V(0,-2,z1+.02),(2.7,33.4,.006),(.24,.36,.52))
    for s in(-1,1):                                      # the soldiers sleep here
        for i in range(8):
            y=-16.4+i*2.7
            if s<0 and y>3.: continue
            k.bed(V(s*18.35,y,z1),-s*math.pi/2); k.chest(V(s*16.3,y,z1),-s*math.pi/2)
        for i in range(7): k.bed(V(s*(4.2+1.*0),-15.8+i*2.7,z1),-s*math.pi/2)
        for y in(-13.,-5.,3.,11.): k.wardrobe(V(s*7.2,y,z1),s*math.pi/2); k.lantern(V(s*12.5,y,z2-.35),1.6)
    k.table(V(12.5,18.6,z1),0.,4.4,1.2); [k.bench(V(12.5,18.6+j*1.1,z1),0.,3.8) for j in(-1,1)]; k.table(V(-10,18.6,z1),0.,4.4,1.2); [k.bench(V(-10,18.6+j*1.1,z1),0.,3.8) for j in(-1,1)]; [k.candle(V(x,18.6,z1+.95)) for x in(12.5,-10.)]
    k.table(V(0,-4,z2),math.pi/2,8.,3.,1.05); k.box(V(0,-4,z2+1.05),(2.6,7.2,.014),(.84,.78,.6)); [k.box(V(*c,z2+1.064),(.5,.04,.012),(.62,.16,.13),a=q) for c,q in(((.3,-5.),.4),((-.4,-3.),1.2),((.5,-2.),2.),((-.2,-6.),.1))]; [k.box(V(x,y,z2+1.064),(.14,.14,.16),(.2,.3,.52) if x>0 else (.62,.16,.13),taper=.4) for x,y in((.8,-5.5),(.6,-4.2),(-.7,-5.),(-.9,-2.6),(.2,-1.6))]; [k.chair(V(j*2.1,y,z2),-j*math.pi/2) for j in(-1,1) for y in(-7.,-5.,-3.,-1.)]; [k.candle(V(j*1.35,-4+j*3.2,z2+1.05)) for j in(-1,1)]
    k.rug(V(0,14,z2),0.,9.,6.); k.table(V(0,15.4,z2),0.,3.4,1.4,1.); k.chair(V(.0,16.7,z2),0.); k.candle(V(1.3,15.5,z2+1.)); k.books(V(-1.,15.6,z2+1.),0.,-.4,.4,0,0,.3); k.box(V(.2,15.1,z2+1.),(.5,.36,.02),(.88,.84,.72),a=.1); [k.chair(V(x,12.6,z2),math.pi) for x in(-1.4,1.4)]
    for s in(-1,1):
        for i,y in enumerate(np.arange(-16.2,17.,3.9)):
            if s<0 and 3.2<y<14.2: continue
            k.shelf(V(s*19.4,float(y),z2),-s*math.pi/2,1.8,2.8,'books' if i%4 else 'jars')
        for y in(-12.,-4.,4.,12.): k.lantern(V(s*6.,y,z3-.3),2.); 
        for y in(-9.,7.): k.table(V(s*13.6,y,z2),math.pi/2,2.6,1.2); k.chair(V(s*12.4,y,z2),-math.pi/2*-s); k.candle(V(s*13.6,y+.9,z2+.95)); k.books(V(s*13.6,y-.8,z2+.95),0.,-.4,.4,0,0,.3)
    L=((V(1,0,0),V(0,1,0),40.,lambda c:(-20+c,-Y+.02)),(V(0,1,0),V(-1,0,0),44.,lambda c:(X-.02,-22+c)),(V(1,0,0),V(0,-1,0),40.,lambda c:(-20+c,Y-.02)),(V(0,1,0),V(1,0,0),44.,lambda c:(-X+.02,-22+c)))
    for u,n,l,f in L:
        for i in range(8):
            c=4.2+(l-8.4)*(i+.5)/8; x,y=f(c)
            if abs(x)>14.2 and abs(y)>17.2: continue
            for z,w,h in((3.07,1.8,4.6),(11.67,1.7,3.2),(18.27,1.7,3.2)):
                if z<4 and abs(c-l/2)<3: continue
                pane(k,(x,y,z),u,n,w,h)
GLASS=[(.75,.2,.18),(.2,.35,.7),(.85,.68,.25),(.25,.55,.32),(.8,.85,.9),(.55,.3,.6)]
def church_more(k):
    for s in(-1,1):
        for i in range(5): pane(k,(s*6.88,-13.2+6.88*(i+.5),3.9),(0,1,0),(-s,0,0),1.7,6.,GLASS)
    k.slab(-4.2,-21.2,4.2,-12.75,0.,.3,None,'wall',None); k.slab(-4.1,-21.1,4.1,-12.95,6.4,.25,None,'floor','planks'); [k.box(V(0,y,5.75),(8.2,.3,.4),'dark') for y in(-19.6,-17.,-14.4)]; k.lantern(V(0,-17.,5.75),.8)
def tower_gables(k,roof):
    """little roofs over the four gables of the church tower, over the ring of the spire"""
    T,c,z0,z1=4.2,V(0,-17.,0),23.9,29.4
    for i in range(4):
        n=V(*((0,-1),(1,0),(0,1),(-1,0))[i],0); u=V(-n[1],n[0],0); P=lambda x,z,d:c+u*x+n*d+Z*z; w=4.75; d1=T+.95
        face_to(k,[P(-w,z0,d1),P(w,z0,d1),P(0,z1,d1)],n,'rubble'); k.solid([P(-w,z0,d1),P(w,z0,d1),P(0,z1,d1)]); face_to(k,[P(-w,z0,T-.1),P(w,z0,T-.1),P(w,z0,d1),P(-w,z0,d1)],V(0,0,-1),'wall'); k.box(P(0,z0-.35,d1-.45),(2*w+.5,1.1,.4),'wall',a=math.atan2(u[1],u[0]))
        for s in(-1,1):
            q=[P(s*(w+.35),z0-.28,d1+.3),P(0,z1+.18,d1+.3),P(0,z1+.18,.8),P(s*(w+.35),z0-.28,.8)]; m=V(0,0,1); face_to(k,q,m,roof,along=n); face_to(k,[p-Z*.16 for p in q],-m,'planks',along=n); face_to(k,[q[0]-Z*.3,q[1]-Z*.3,q[1],q[0]],n,'dark',along=q[1]-q[0])
        a=math.atan2(u[1],u[0]); k.box(P(0,z0+.9,d1+.02),(1.1,.1,2.),'shade',a=a); [k.box(P(0,z0+1.05+j*.32,d1+.07),(1.05,.12,.12),'dark',a=a) for j in range(6)]; [k.box(P(j*.62,z0+.8,d1+.05),(.18,.18,2.2),'wall',a=a) for j in(-1,1)]; k.box(P(0,z0+3.,d1+.05),(1.42,.18,.2),'wall',a=a)
def refill(k):
    """gas and blades. Its front looks to -y"""
    k.box(V(0,0,0),(2.5,1.1,.14),'planks',along=V(1,0,0)); k.box(V(0,.42,.14),(2.4,.1,2.1),'planks',along=V(1,0,0)); [k.box(V(i*1.17,j*.45,.14),(.12,.12,2.5 if j<0 else 2.25),'dark',along=Z) for i in(-1,1) for j in(-1,1)]
    q=[V(-1.45,-.75,2.78),V(1.45,-.75,2.78),V(1.45,.62,2.35),V(-1.45,.62,2.35)]; k.quad(q,'tiles',along=V(1,0,0)); k.quad([p-Z*.09 for p in q][::-1],'planks',along=V(1,0,0)); [k.beam(q[a]-Z*.05,q[b]-Z*.05,.07,.14,'dark') for a,b in((0,1),(1,2),(2,3),(3,0))]
    for i in range(3): c=V(-.92+i*.36,.12,.14); k.turned(c,[(0,.13),(.06,.155),(.95,.155),(1.08,.09),(1.14,.05)],(.62,.66,.7),10); k.turned(c+Z*1.14,[(0,.06),(.1,.06)],(.75,.6,.25),8); k.turned(c+Z*.3,[(0,.162),(.1,.162)],(.2,.45,.7),10)
    k.box(V(.58,.08,.14),(1.02,.5,.5),'floor'); [k.box(V(.58+j*.5,.08,.14),(.07,.54,.54),'iron') for j in(-1,1)]
    for i in range(7): x=.18+i*.135; k.box(V(x,.1,.6),(.03,.07,1.3),(.82,.85,.88),along=Z); k.box(V(x,.1,1.88),(.05,.09,.22),'dark',along=Z)
    k.box(V(0,.35,1.62),(.9,.05,.5),(.16,.3,.5)); k.box(V(0,.32,1.82),(.5,.04,.1),(.92,.92,.9)); k.box(V(0,.32,1.67),(.1,.04,.4),(.92,.92,.9)); k.lantern(V(-.9,-.5,2.62),.12); k.hit(V(0,.42,0),0,0,0,0,2.5,.3,2.4); k.hit(V(0,0,0),0,0,0,0,2.5,1.1,.14)
