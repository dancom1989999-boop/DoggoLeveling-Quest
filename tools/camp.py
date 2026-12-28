# Foxwood Camp: the better Training map. An own design: a camp in the woods where cadets learn to fight titans. Writes camp.pak, read by both versions.
#   python3 camp.py <facts.pkl: the lines the game's titans walk on this map> <out file> [0 or 1: which one goes into the file for pictures]
# Uses the tools and the picture of forest.py. x is east, z is north. The middle stays an open field: the bosses, the titans and the female titan need it.
import os,sys,re
SRC=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'forest.py')).read().split('\n')
def part(a,b): i=[k for k,l in enumerate(SRC) if l.startswith(a)][0]; j=[k for k,l in enumerate(SRC) if k>i and l.startswith(b)][0]; return '\n'.join(SRC[i:j])
exec(part('import numpy','class Wide')); M=[]; ALL=[]
def new(n): m=Model(n); M.append(m); return m
exec(part('def U(','def well(')); exec(part('def well(','def cottage(')); exec(part('def frame(','@kind'))
R=np.random.default_rng(4711)

# ---- how this camp builds: a foot of stone, dark posts, planks between them ----
def dress(m,a,d,q,holes,L,y):                                    # shutters and bars at a window, a leaf at a door: things from Blender. The outside is where the middle of the house is not
    out=A(d[2],0,-d[0]); out=out if np.dot(out,a+d*L/2)>0 else -out; t=math.degrees(math.atan2(out[0],out[2])); x=euler(0,t)@A(1,0,0); g=1 if np.dot(x,d)>0 else -1; w,h=(q[1]-q[0])/2,q[3]-q[2]; mid=a+d*(q[0]+q[1])/2; k=int(abs(mid[0]*7+mid[2]*13)*10)
    if q[2]>.3:
        c=mid+A(0,y+(q[2]+q[3])/2,0); m.kit('panes',*c,t,(w/.6,h,1.3)); sw=w*.52
        for e in(1,-1):                                         # to the side where there is room
            u=((q[0]+q[1])/2-L/2)*0+(q[1] if e*g>0 else q[0]); lo,hi=(u,u+2*sw+.12) if e*g>0 else (u-2*sw-.12,u)
            if lo<.12 or hi>L-.12 or any(p is not q and p[0]-.12<hi and p[1]+.12>lo for p in holes): continue
            v=(5+(k*(3 if e>0 else 7))%16)*e; o=euler(0,t-v)@A(e*sw,0,0); p=mid+x*e*(w+.09)+out*.15+A(0,y+q[2]-.03,0)+o; m.kit('shutter',*p,t-v,(e*sw/.3,h+.06,1))
    elif q[3]>2 and w<1.1:
        p=mid-x*w+out*.13+A(0,y+q[2]+.02,0); g_=t-(100+k%22); m.kit('door',*p,g_,(2*w/1.5,(q[3]-q[2]-.03)/2.28,1)); o_=euler(0,g_)@A(w,0,0); m.solid(p+o_+A(0,(q[3]-q[2])/2,0),(w,(q[3]-q[2])/2,.05),(0,g_,0))
def planks(m,x0,z0,x1,z1,h,holes=(),y=0.,tile=PLANK,foot=.55):      # a wall; holes: from, to, bottom, top along it
    a,b=A(x0,0,z0),A(x1,0,z1); L=np.linalg.norm(b-a); d=(b-a)/L; yaw=math.degrees(math.atan2(d[0],d[2])); p=0
    def bit(u,v,lo,hi,t,th=.09,hit=1):
        if v-u>.03 and hi-lo>.03: m.box(a+d*(u+v)/2+A(0,y+(lo+hi)/2,0),(th,(hi-lo)/2,(v-u)/2),t,(0,yaw,0),hit,2.2)
    for q in sorted(holes)+[(L,L,0,0)]:
        bit(p,q[0],0,foot,STONE,.2); bit(p,q[0],foot,h,tile)
        if q[1]>q[0]:
            bit(q[0],q[1],0,min(foot,q[2]),STONE,.2); bit(q[0],q[1],foot,q[2],tile); bit(q[0],q[1],q[3],h,tile)
            for e in(q[0],q[1]): bit(e-.07,e+.07,q[2],q[3]+.1,DARK,.15,0)
            bit(q[0]-.15,q[1]+.15,q[3],q[3]+.16,DARK,.16,0)
            dress(m,a,d,q,holes,L,y)
            if q[2]>.3: bit(q[0]-.12,q[1]+.12,q[2]-.1,q[2],DARK,.2,0); m.box(a+d*(q[0]+q[1])/2+A(0,y+(q[2]+q[3])/2,0),(.03,(q[3]-q[2])/2,(q[1]-q[0])/2),WINDOW,(0,yaw,0),1,0)
        p=q[1]
    n=max(1,round(L/3))
    for k in range(n+1):
        t=L*k/n
        if not any(q[0]-.1<t<q[1]+.1 for q in holes): bit(t-.11,t+.11,0,h,DARK,.17,0)
    bit(0,L,h-.16,h,DARK,.17,0)
def hall(m,hx,hz,h,rise,front=(),back=(),left=(),right=(),over=.9,floor=.12,beams=1,chim=None,tile=SHINGLE,roof=1):      # a house: its long side along x. front looks to +z. holes: middle, half width, bottom, top
    c=lambda w,L:[(L+q[0]-q[1],L+q[0]+q[1],q[2],q[3]) for q in w]
    m.box((0,floor-.3,0),(hx,.3,hz),PLANK,m=2.2)
    planks(m,-hx,hz,hx,hz,h,c(front,hx)); planks(m,-hx,-hz,hx,-hz,h,c(back,hx)); planks(m,-hx,-hz,-hx,hz,h,c(left,hz)); planks(m,hx,-hz,hx,hz,h,c(right,hz))
    if roof: gable(m,-hx,hx,h,hz,rise,tile,over,0,1)
    if beams:
        n=max(2,round(hx*2/4))
        for k in range(1,n): x=-hx+2*hx*k/n; m.log((x,h-.1,-hz),(x,h-.1,hz),.12,DARK,6,0); m.log((x,h-.1,0),(x,h+rise-.1,0),.09,DARK,5,0); [m.log((x,h-.05,g*hz*.52),(x,h+rise*.56,g*.05),.075,DARK,5,0) for g in(1,-1)]      # a beam across, a post to the ridge, and two struts
    if chim: x,z=chim; m.box((x,(h+rise+1.3)/2,z),(.6,(h+rise+1.3)/2,.6),STONE,m=2.,up=1); m.box((x,h+rise+1.35,z),(.75,.1,.75),STONE)
DOOR=lambda x,w=.75:(x,w,.0,2.3)
WIN=lambda x,w=.6:(x,w,1.1,2.1)
def steps(m,x,z,w=1.2,out=1): m.box((x,.0,z+.35*out),(w,.1,.45),STONE,m=2.)
def dummy(m,x,z,turn=0,h=2.3,k=0):                              # a post in the shape of somebody, wrapped in sacks
    m.at(x,0,z,turn); m.log((0,-.2,0),(0,h,0),.1,DARK,6); m.log((-.75,h*.72,0),(.75,h*.72,0),.08,LOG,6,0); m.log((0,h*.38,0),(0,h*.8,0),.27,CANVAS,8,1,1.); m.log((0,h*.86,0),(0,h*1.02,0),.17,CANVAS,8,0,1.)
    for y in(.42,.58,.74): m.log((0,h*y-.03,0),(0,h*y+.03,0),.29,ROPE,8,0,1.)
    if k: m.box((0,h*.6,.27),(.16,.16,.02),FLAG,hit=0,m=1.)
    m.at()
def target(m,x,y,z,s=1.,turn=0):                                # what the cadets have to cut: a padded back, held by a frame of beams
    m.at(x,y,z,turn); m.box((0,0,0),(1.5*s,.9*s,.35*s),CANVAS,m=2.); m.box((0,.1*s,.36*s),(.55*s,.3*s,.06*s),FLAG,hit=0,m=1.2)
    for a in(-1,0,1): m.log((a*1.1*s,-.93*s,0),(a*1.1*s,.93*s,0),.38*s,ROPE,8,0,1.) if a else None
    m.at()
def fence(m,a,b,h=1.35,step=2.6,last=1):
    a,b=A(a[0],0,a[1]),A(b[0],0,b[1]); L=np.linalg.norm(b-a); n=max(1,round(L/step)); d=(b-a)/L
    for k in range(n+last): p=a+(b-a)*k/n; m.log(p-A(0,.2,0),p+A(0,h+.08*(k%3),0),.1,DARK,5,0)
    for y in(h*.45,h*.88):
        for k in range(n): p,q=a+(b-a)*k/n,a+(b-a)*(k+1)/n; m.log(p-d*.15+A(0,y+.05*((k*7)%3-1),0),q+d*.15+A(0,y-.04*((k*5)%3-1),0),.075,LOG,5,0)
    m.solid((a+b)/2+A(0,h/2,0),(.08,h/2,L/2),(0,math.degrees(math.atan2(d[0],d[2])),0))

# ---- the houses ----
OUT={}                                                        # name: how much room it needs, circles that titans walk around: x, z, r
def done(m,need,circ,ref=()): OUT[m.name]=(need,circ,ref)
for i in range(4):                                              # where the cadets sleep: four, each lived in differently
    m=new('barrack%d'%i); r=np.random.default_rng(i+20); hx=9.
    hall(m,hx,4.2,3.,2.5,[DOOR(-3 if i%2 else 3)]+[WIN(x) for x in((-6.5,.5,3.5,6.8) if i%2 else(-6.8,-3.5,-.5,6.5))],[WIN(x) for x in(-6,-2,2,6)],[WIN(0)],[DOOR(0)] if i%2 else [WIN(0)],chim=(hx-1.2 if i%2==0 else -hx+1.2,-3.4))
    dx=-3 if i%2 else 3; steps(m,dx,4.3)
    for k,x in enumerate((-4.4,-1.6,1.6,4.4,7.2) if i%2 else(-7.2,-4.4,-1.6,1.2,4.2)): m.bed(x,-3.3,.12); 
    for x in((1.6,4.4,7.) if i%2 else(-7.2,-4.4,-1.4)): m.bed(x,3.3,.12,side=-1)
    m.table(0,0,1.7,.5,.78,PLANK,.12); m.bench(0,.95,1.6,.17,.12); m.bench(0,-.95,1.6,.17,.12); m.lantern(-.8,1.12,0); m.box((.6,.94,.1),(.32,.012,.22),PAPER,(0,20,0),0,0)
    for x in(-5,0,5): m.lantern(x,2.35,0)
    clutter(m,r,[(-7.8 if i%2 else 7.6,1.4)],.12); m.shelf(-6.,-.2,90,.9,1.8,.12)
    m.box((dx,2.75,4.75),(1.3,.05,.6),SHINGLE,(18,0,0),0); m.lantern(dx+1.1,2.2,4.5); m.banner(5.15 if i%2 else -5.15,2.95,4.45,0,.45,1.5); clutter(m,r,[(-hx+.9 if i%2==0 else hx-.9,5.),(hx+1.,U(r,-2,2)*.2-2.9)]); m.bench(0,5.1,1.2,.2)
    if i==1: [m.log((x,0,6.6),(x,2.,6.6),.06,LOG,5,0) for x in(-8,0)]; m.log((-8,1.9,6.6),(0,1.9,6.6),.02,ROPE,4,0); [m.box((x,1.45,6.6),(.42,.42,.015),[CANVAS,FLAG][k%2],hit=0,m=1.5) for k,x in enumerate((-7,-5.6,-4.2,-2.6,-1.2))]
    m.room(0,.14,1.6,1,'barrack'); done(m,11,[(-5,0,6),(5,0,6),(0,0,6)])
m=new('mess'); hx,hz=11.,6.                                     # where they eat
hall(m,hx,hz,3.6,3.4,[DOOR(0,1.2)]+[WIN(x,.8) for x in(-8,-4.5,4.5,8)],[WIN(x,.8) for x in(-4,0,4)]+[DOOR(8.5)],[WIN(-3),WIN(3)],[WIN(3)],chim=(9.6,-4.6)); steps(m,0,6.1,1.8); steps(m,8.5,-6.1,1.2,-1)
rm=np.random.default_rng(31); T=.95                                # how high a table top is
for k,(x,z) in enumerate((x,z) for x in(-7.5,-2.5,2.5) for z in(-2.6,1.8)):      # six long tables, each laid a little differently
    m.table(x,z,2.,.5,.78,PLANK,.12); m.bench(x,z+.95,1.9,.18,.12); m.bench(x,z-.95,1.9,.18,.12)
    m.lantern(x,T+.19,z) if k%2==0 else [m.kit('candle',x+a,T,z+.05*a) for a in(-.5,.5)]
    for i,a in enumerate((-1.55,-.95,.95,1.55)):
        for g in(1,-1):
            if rm.random()<.72: m.kit('plate',x+a,T,z+g*.27,rm.uniform(0,360)); m.kit('mug',x+a+.2*g,T,z+g*.2,rm.uniform(0,360),tiles={'PLANK':['PLANK','DARK','METAL'][int(rm.integers(0,3))]})
    m.kit('bread',x-.3+.6*(k%2),T,z+.02,k*50,(1.3,1,.8)); m.kit('bowl',x+.25-.5*(k%2),T,z-.05); m.kit('jug',x+(1.2 if k%3 else -1.2),T,z+.03,k*70) if k%2 else None
m.box((-2.,.128,-.4),(7.6,.006,.62),FLAG,hit=0,m=1.4)                                                  # a runner down the middle
# the kitchen behind a counter: a hearth with a cauldron over the fire, pots on a rail, shelves that are full
m.box((6.4,.7,-2.2),(.12,.58,3.6),PLANK); m.box((6.4,1.32,-2.2),(.36,.045,3.72),DARK); [m.box((6.26,.7,z),(.035,.58,.07),DARK,hit=0) for z in(-5.6,-4.,-2.2,-.4,1.2)]; [m.box((6.26,y,-2.2),(.03,.05,3.55),DARK,hit=0) for y in(.2,1.18)]
for z in(-5.55,1.15): m.log((6.4,1.36,z),(6.4,3.42,z),.08,DARK,6,0)
m.log((6.4,2.25,-5.55),(6.4,2.25,1.15),.035,METAL,5,0); [m.kit('pot',6.4,2.25-.69*s_-.0,z,90+k*23,s_) for k,(z,s_) in enumerate(((-4.6,.5),(-3.9,.38),(-3.1,.55),(-.9,.42),(-.2,.5),(.5,.36)))]
m.kit('bread',6.38,1.365,-1.6,20,(1.4,1,.9)); m.kit('bread',6.42,1.365,-1.15,-30); [m.kit('bowl',6.4,1.365+.045*k,-2.5,k*40) for k in range(4)]; [m.kit('plate',6.42,1.365+.018*k,.2,k*25) for k in range(6)]; m.kit('jug',6.4,1.365,-4.9,40,1.15); [m.kit('mug',6.4+.11*(k%2),1.365,-5.25+.16*k,k*80) for k in range(3)]
m.box((9.6,.3,-3.0),(.95,.3,1.0),STONE,m=1.6); [m.box((9.6+g*.82,.78,-3.0),(.13,.18,1.0),STONE,m=1.4) for g in(1,-1)]; m.kit('fire',9.6,.6,-3.05,0,.5); m.kit('pot',9.6,1.12,-3.05,90,1.25); m.log((9.6,2.0,-3.95),(9.6,2.0,-3.05),.03,METAL,5,0); m.log((9.6,1.98,-3.05),(9.6,2.0,-3.05),.03,METAL,5,0) if 0 else None
m.shelf(10.6,1.4,-90,1.5,2.2,.12,0)
for k in range(3):
    y=.12+2.2*k/3+.03+(.03 if k==0 else 0)
    for i in range(6): z=.15+.5*i; q=(k*3+i)%5; m.kit(['jug','bowl','bread','mug','plate'][q],10.56,y,z,i*60+k*20,1.1 if q<3 else 1.2)
[m.kit('sack',10.3-.55*k,.12,4.2+.25*(k%2),k*70,1.15,rot=(0,0,(-12,8,-70)[k])) for k in range(3)]
for k in range(4): m.barrel(8.2+k*.85,.12,5.2,.36,.95)
m.kit('barrel',7.3,.12+.42,-5.2,0,(.95,1.1,.95),rot=(90,0,0)); [m.box((7.3,.12+.07,-5.2+g*.3),(.38,.07,.06),DARK,hit=0) for g in(1,-1)]; m.solid((7.3,.5,-5.2),(.45,.42,.55))      # a keg on its side
for x in(-7.333,7.333): m.lantern(x,2.7,0)                                 # each under a beam: it hangs from that
for x in(-3.667,3.667): m.kit('wheel',x,2.43,0,x*9,1.05); m.solid((x,2.5,0),(.7,.1,.7))
for x in(-2,2): m.banner(x,3.25,-5.9,0,.5,1.7)
for a in(1,-1): m.banner(a*2.4,3.4,6.3,0,.7,2.2); m.torch(a*1.9,0,7.2)
m.table(-6,9.4,1.6,.6); m.bench(-6,10.4,1.5,.18); m.bench(-6,8.4,1.5,.18); clutter(m,np.random.default_rng(3),[(9.8,7.2),(6.8,7.),(-11.9,-3),(3,-7.3)]); m.room(0,.14,3.9,1,'mess'); done(m,14,[(-6,0,8),(6,0,8),(0,0,8),(-6,9.4,2.5)])
m=new('office'); hx,hz=7.,5.                                    # the house of the instructors: two floors, and a bell on the roof
hall(m,hx,hz,3.2,.01,[DOOR(0,.9),WIN(-4.5,.8),WIN(4.5,.8)],[WIN(-4),WIN(4)],[WIN(0,.8)],[WIN(0,.8)],beams=0,over=.05,tile=PLANK,roof=0); steps(m,0,5.1,1.6)
planks(m,-hx-.5,hz+.5,hx+.5,hz+.5,3.,[(1.4,2.8,.9,2.1),(6.8,8.2,.0,2.3),(12.2,13.6,.9,2.1)],3.35,CANVAS,.02); planks(m,-hx-.5,-hz-.5,hx+.5,-hz-.5,3.,[(3,4.4,.9,2.1),(10.6,12,.9,2.1)],3.35,CANVAS,.02)
for g in(1,-1): planks(m,g*(hx+.5),-hz-.5,g*(hx+.5),hz+.5,3.,[(4.6,6.4,.9,2.1)],3.35,CANVAS,.02)
m.box((-2.2,3.25,0),(5.3,.1,5.5),PLANK,m=2.2); m.box((5.3,3.25,3.3),(2.2,.1,2.2),PLANK,m=2.2); m.box((6.9,3.25,-2.2),(.6,.1,3.3),PLANK,m=2.2); m.box((4.7,3.25,-5.2),(1.6,.1,.3),PLANK,m=2.2)
stairs(m,(4.6,.12,-3.8),(4.6,3.35,1.1),.85); m.rail((3.25,3.35,-5.3),(3.25,3.35,1.0)); m.rail((6.2,3.35,-5.3),(6.2,3.35,1.0)); 
gable(m,-hx-.5,hx+.5,6.35,hz+.5,3.6,SHINGLE,.9,0,1)
m.box((0,3.3,6.6),(2.6,.1,1.2),PLANK,m=2.); m.rail((-2.5,3.4,7.7),(2.5,3.4,7.7)); [m.log((a*2.4,0,7.6),(a*2.4,3.3,7.6),.14,DARK,7) for a in(1,-1)]; [m.rail((a*2.5,3.4,5.6),(a*2.5,3.4,7.7),1.1,1.) for a in(1,-1)]
for a in(1,-1):
    for b in(1,-1): m.log((a*.9,9.4,b*.9),(a*.9,12.2,b*.9),.11,DARK,6)
cone(m,0,11.58,0,1.9,1.9,SHINGLE,4); m.log((-1,11.95,0),(1,11.95,0),.09,DARK,6,0); [m.log((a,11.95,-1),(a,11.95,1),.09,DARK,6,0) for a in(-.9,.9)]; m.log((0,11.9,0),(0,11.5,0),.05,ROPE,5,0); m.kit('bell',0,10.55,0,0,.95); m.solid((0,11.,0),(.3,.4,.3))
m.table(-3.6,-1.4,1.3,.7,.8,DARK,.12); m.box((-3.6,.95,-1.4),(.6,.012,.42),PAPER,(0,8,0),0,0); m.bench(-3.6,-2.6,.9,.2,.12); m.lantern(-2.6,1.15,-1.7); m.shelf(-5.9,2.6,90,1.6,2.3,.12); m.shelf(-2,-4.6,0,1.6,2.3,.12); m.box((-6.85,2.,-1.5),(.03,.7,1.),PAPER,(0,0,0),0,0); m.lantern(0,2.6,1.5)
m.table(-4,1.,1.4,.7,.8,DARK,3.35); m.box((-4,4.18,1.),(.9,.012,.6),PAPER,(0,-12,0),0,0); m.bed(-5.6,-4.3,3.35,0); m.shelf(1.,-5.1,0,1.4,2.2,3.35); m.lantern(-1,5.8,0); m.lantern(-3.2,4.39,1.3); m.blades(5.9,3.35,4.9,180,6)
for a in(1,-1): m.banner(a*1.7,3.05,5.25,0,.6,1.9); m.torch(a*3.,0,7.9)
m.room(0,.14,2.6,1,'office'); m.room(-1.5,3.4,2.6,1,'office up'); done(m,12,[(-3,0,8),(3,0,8),(0,6.5,4)])
m=new('stable'); hx,hz=10.,4.5                                  # open on one side
m.box((0,-.17,0),(hx,.2,hz),DIRT,m=2.4); planks(m,-hx,-hz,hx,-hz,3.2,[(3,4.2,1.3,2.2),(9.4,10.6,1.3,2.2),(15.8,17,1.3,2.2)]); planks(m,-hx,-hz,-hx,hz,3.2); planks(m,hx,-hz,hx,hz,3.2); gable(m,-hx,hx,3.2,hz,2.8,THATCH,1.1,0,1)
for x in(-10,-6,-2,2,6,10): m.log((x,0,hz),(x,3.2,hz),.16,DARK,7); m.log((x,0,.4),(x,3.4,.4),.12,DARK,6)
for x in(-6,-2,2,6): m.box((x,.8,-2.),(.06,.75,2.4),PLANK)
for k,x in enumerate((-8,-4,0,4,8)): m.box((x,.5,.45),(1.92,.08,.06),LOG,hit=0); m.box((x,1.1,.45),(1.92,.08,.06),LOG); m.box((x,.45,-4.),(1.2,.35,.35),DARK); m.box((x,.75,-4.),(1.05,.12,.26),THATCH,hit=0); m.box((x+.4,.08,-1.8),(1.,.07,1.3),THATCH,(0,k*25,0),0)
for x,z,s,t in((8.6,3,.7,12),(7.3,3.1,.55,40),(8.5,3,.5,70)): m.box((x,.05+s*(1 if t<60 else 2.9),z),(s*1.2,s,s*.8),THATCH,(0,t,0))
for x in(-8.6,-7.6): m.barrel(x,0,3.4,.4,1.)
wagon(m,-14.5,1.5,80,0,2.2,1); m.lantern(-4,2.6,4.3); m.lantern(4,2.6,4.3); fence(m,(-8,6.5),(-8,16)); fence(m,(-8,16),(10,16)); fence(m,(10,16),(10,6.5)); m.box((1,.35,14.6),(1.8,.35,.45),DARK); m.box((1,.62,14.6),(1.6,.04,.32),WINDOW,hit=0,m=0); m.room(-4,.05,2.4,1,'stable'); done(m,20,[(-5,0,7),(5,0,7),(0,0,7),(-14.5,1.5,3.5)])
m=new('smithy'); hx,hz=6.,4.5                                   # where blades and gas are made ready
hall(m,hx,hz,3.4,2.8,[DOOR(-2.5,1.1),WIN(2.5,1.)],[WIN(-3),WIN(2)],[WIN(0)],[],chim=(5.1,-1.2)); steps(m,-2.5,4.6,1.6)
m.box((4.9,.65,-1.2),(.95,.55,1.2),STONE,m=1.6); m.box((4.85,1.24,-1.2),(.65,.06,.85),GLOW,hit=0,m=0); m.log((2.6,.12,-1.2),(2.6,.75,-1.2),.28,LOG,9); m.box((2.6,.9,-1.2),(.5,.14,.17),METAL); m.box((3.05,.98,-1.2),(.18,.07,.1),METAL,hit=0)
for z,t in((-3.9,0),): m.blades(-3.8,.12,z,t,9); m.blades(-.6,.12,z,t,9)
m.table(-4.8,.6,.6,1.6,.85,DARK,.12); [m.log((-4.9,1.,-.6+k*.55),(-4.9,1.45,-.6+k*.55),.13,METAL,9,0) for k in range(5)]
for k in range(6): m.log((1.6+k*.42,.12,3.9),(1.6+k*.42,1.1,3.9),.17,METAL,9,0)
m.solid((2.65,.6,3.9),(1.25,.5,.2)); m.lantern(0,2.8,0); m.lantern(-3.6,2.3,4.8); clutter(m,np.random.default_rng(9),[(4.6,5.8),(-5.4,5.9),(7.2,1.6)]); m.log((0,-.1,7),(0,.55,7),.4,LOG,10); m.room(-1,.14,1.4,1,'smithy'); done(m,10,[(-2,0,6),(2,0,6)],[(8.6,0,3.4,90)])
for i in range(3):                                              # sheds full of things
    m=new('shed%d'%i); r=np.random.default_rng(i+60); hx,hz=[(4.,3.),(5.,2.8),(3.4,3.4)][i]
    hall(m,hx,hz,2.7,[1.9,1.6,2.6][i],[DOOR(0,1.)],[WIN(0)] if i!=1 else [],[],[],tile=[SHINGLE,THATCH,SHINGLE][i],beams=0,over=.3); steps(m,0,hz+.1,1.3)
    clutter(m,r,[(-hx+1.,-hz+1.),(hx-1.2,-hz+1.),(-hx+1.,.6),(hx-1.,.9)],.12); m.shelf(0,-hz+.3,0,1.1,2.1,.12,0); [m.box((-.8+.4*k,.295+.7*(k%3),-hz+.35),(.13,.15,.12),[ROPE,METAL,CANVAS][k%3],hit=0) for k in range(5)]
    m.lantern(0,2.2,0); clutter(m,r,[(-hx-1.1,0),(hx+1.2,-1),(hx-.8,hz+1.3)]); m.room(0,.14,.8,1,'shed'); done(m,7,[(0,0,5.5)])
m=new('wash'); m.box((0,-.12,0),(5,.17,3),STONE,m=2.2)                 # water, tubs and clothes that dry
for x in(-5,0,5):
    for z in(-3,3): m.log((x,0,z),(x,2.8,z),.13,DARK,7)
gable(m,-5,5,2.8,3,1.5,SHINGLE,.6); m.box((0,.45,-1.6),(4.2,.4,.5),STONE,m=1.8); m.box((0,.82,-1.6),(3.9,.04,.36),WINDOW,hit=0,m=0)
for x in(-3,-1,1,3): m.log((x,0.05,.6),(x,.6,.6),.45,PLANK,10,1); m.log((x,.58,.6),(x,.62,.6),.38,WINDOW,10,0)
for z in(5.5,8.):
    for x in(-5,1): m.log((x,0,z),(x,2.1,z),.07,LOG,5,0)
    m.log((-5,2.,z),(1,2.,z),.02,ROPE,4,0); [m.box((-4.2+k*1.15,1.5,z),(.45,.48,.015),[CANVAS,FLAG,CANVAS,ROPE][(k+int(z))%4],hit=0,m=1.6) for k in range(5)]
well(m,8.6,1.) ; done(m,10,[(0,0,6),(8.6,1,2.5)]); m.room(0,.1,1.9,0,'wash')
m=new('parade')                                                # the platform in front of the place where they line up
m.box((0,.6,0),(4.2,.12,2.6),PLANK,m=2.2); [m.log((x,0,z),(x,.55,z),.14,DARK,6) for x in(-3.8,0,3.8) for z in(-2.2,2.2)]; [m.box((x,.32,z),(.04 if abs(x)>4 else 4.1,.28,2.5 if abs(x)>4 else .04),DARK) for x,z in((4.15,0),(-4.15,0),(0,-2.55),(0,2.55))]
stairs(m,(0,0,-4.6),(0,.72,-2.6),1.); m.rail((-4.1,.72,-2.5),(-1.3,.72,-2.5)); m.rail((1.3,.72,-2.5),(4.1,.72,-2.5)); m.box((0,1.25,1.7),(.5,.55,.3),DARK); m.box((0,1.84,1.65),(.55,.05,.38),PLANK,(-12,0,0),0); m.box((0,1.9,1.62),(.3,.01,.22),PAPER,(-12,0,0),0,0)
for a in(1,-1): m.log((a*6.4,0,0),(a*6.4,11 if a>0 else 9,0),.17,LOG,8); m.banner(a*6.4+1.3,10.6 if a>0 else 8.6,0,0,1.25,3.4); m.box((a*6.4,.3,0),(.6,.35,.6),STONE); m.torch(a*4.8,0,2.6)
done(m,9,[(0,0,5),(6.4,0,2),(-6.4,0,2)])
m=new('gate')                                                  # the way in
for a in(1,-1):                                                 # two towers of stone with a deck on each, and a walk from one to the other
    m.box((a*6.2,2.6,0),(1.1,2.9,1.1),STONE,m=2.4,up=1); m.box((a*6.2,.15,0),(1.3,.35,1.3),STONE,m=2.4); m.box((a*6.2,5.42,0),(1.24,.1,1.24),STONE,m=2.4); m.box((a*6.2,5.6,0),(1.4,.09,1.4),PLANK,m=2.2)
    [m.log((a*6.2+x,5.6,z),(a*6.2+x,8.15,z),.11,DARK,6) for x in(-1.1,1.1) for z in(-1.1,1.1)]; [m.log((a*6.2-1.3,8.05,z),(a*6.2+1.3,8.05,z),.1,DARK,6,0) for z in(-1.1,1.1)]; [m.log((a*6.2+x,8.05,-1.3),(a*6.2+x,8.05,1.3),.1,DARK,6,0) for x in(-1.1,1.1)]
    cone(m,a*6.2,7.36,0,2.5,1.9,SHINGLE,4); m.lantern(a*6.2,7.05,0); m.banner(a*6.2,5.1,1.11,0,.6,2.6); m.torch(a*5.4,0,2.0); fence(m,(a*7.4,0),(a*16,0),1.7)
    m.rail((a*6.2-1.1,5.69,1.25),(a*6.2+1.1,5.69,1.25),1.05,1.1); m.rail((a*7.45,5.69,-1.1),(a*7.45,5.69,1.1),1.05,1.1); m.rail((a*6.2-1.1,5.69,-1.25),(a*6.2+1.1,5.69,-1.25),1.05,1.1) if a>0 else None
    for z in(-.62,.62): m.log((a*5.05,3.7,z),(a*3.3,5.2,z),.11,DARK,6,0)                                       # they carry the beams of the walk
    m.kit('leaf',a*5.0,.1,1.0,-78 if a<0 else 78,(1 if a<0 else -1,1,1)); m.solid((a*(5.0-2.3*math.sin(math.radians(12))),1.75,1.0+2.3*math.cos(math.radians(12))),(.07,1.6,2.3),(0,-a*12,0))
for z in(-.62,.62): m.log((-5.3,5.33,z),(5.3,5.33,z),.17,LOG,8); m.rail((-4.85,5.69,z*1.25),(4.85,5.69,z*1.25),1.05,1.6)
m.box((0,5.6,0),(4.9,.06,.86),PLANK,m=2.2)
m.box((0,4.35,.72),(1.75,.38,.05),PLANK); [m.box((0,4.35+y,.76),(1.82,.05,.06),DARK,hit=0) for y in(-.4,.4)]; [m.log((x,4.72,.72),(x,5.2,.66),.022,ROPE,5,0) for x in(-1.4,1.4)]; m.kit('crest',0,4.36,.84,0,.95)
for g in(1,-1): m.log((-6.2+g*.28,0,-1.75),(-6.2+g*.28,6.7,-1.42),.05,DARK,5,0)
[m.log((-6.48,.35+.36*k,-1.733+.0177*k),(-5.92,.35+.36*k,-1.733+.0177*k),.03,LOG,4,0) for k in range(16)]; m.solid((-6.2,2.85,-1.6),(.34,2.85,.05),(3,0,0))
m.at(11.2,0,-3.7); hall(m,1.9,1.7,2.55,1.35,[WIN(0,.62)],[WIN(.1,.5)],[DOOR(.1,.62)],[],over=.55,beams=0); m.box((-2.35,.0,.1),(.45,.1,.8),STONE,m=2.)      # where the guard sits: a small house, its door to the way
m.table(1.05,.75,.6,.4,.78,PLANK,.12); m.kit('stool',.3,.12,.9); m.kit('mug',1.2,.95,.8,30); m.lantern(0,2.2,0); m.blades(1.55,.12,-.75,-90,4); m.shelf(-.2,-1.42,0,.8,1.9,.12,0); m.bench(0,2.05,.8,.17); m.barrel(2.35,0,-.6,.34,.9); m.crate(2.4,0,.4,.32,12); m.room(-.6,.14,0,1,'guard'); m.at()
done(m,17,[(6.2,0,2.5),(-6.2,0,2.5),(11,-3.4,3)])
for i in range(3):                                              # high seats at the edge
    m=new('watch%d'%i); P=[11.,14.,9.][i]; frame(m,P,2.9,2.,3.2,steps=5 if i!=2 else 4); deck(m,P,2.7); gable(m,-2.5,2.5,P+3.1,2.4,1.6,[SHINGLE,THATCH,SHINGLE][i],.7); ladder(m,0,0,P+1.,4.2,2.8); m.solid((0,P/2,3.4),(.5,P/2,.06),(-math.degrees(math.atan(1.4/P)),0,0)); m.lantern(0,P+2.6,0); m.bench(0,-2.,1.4,.18,P); m.crate(1.9,P,1.6,.35,10); m.banner(0,P-.1,-2.75,180,.8,3.); clutter(m,np.random.default_rng(i),[(4.4,-2),(-4.6,1)]); m.room(1.4,P+.02,0,0,'watch'); done(m,7,[(0,0,4.5)])

# ---- where they train ----
for i in range(4):                                              # tall frames to swing through, with decks to land on and padded backs to cut
    m=new('swing%d'%i); r=np.random.default_rng(i+80); H=[24.,30.,20.,27.][i]; w=[13.,10.,16.,11.][i]; d=[7.,9.,6.,12.][i]
    for sx in(1,-1):
        for sz in(1,-1): m.log((sx*w,-.6,sz*d),(sx*w*.9,H+2.,sz*d*.86),.62,LOG,9,1,5.,.44); m.box((sx*w,.4,sz*d),(1.3,.7,1.3),STONE,m=2.2)
    for k,y in enumerate(np.linspace(H*.32,H,4 if i%2 else 3)):
        q=1-.1*y/H; qz=1-.14*y/H
        for sz in(1,-1): m.log((-w*q-1.6,y,sz*d*qz),(w*q+1.6,y,sz*d*qz),.34,DARK if k%2 else LOG,8,1,4.)
        for sx in(1,-1): m.log((sx*w*q,y+.5,-d*qz-1.4),(sx*w*q,y+.5,d*qz+1.4),.3,LOG,8,1,4.)
        if k: y0=np.linspace(H*.32,H,4 if i%2 else 3)[k-1]; [m.log((sx*w*(1-.1*y0/H),y0,sz*d*(1-.14*y0/H)),(-sx*w*q,y,sz*d*qz),.17,ROPE,5,0,3.) for sx,sz in((1,1),(-1,-1))]
    y=H*.32+.45; m.box((0,y,0),(w*.55,.14,d*.955),PLANK,m=2.4); m.rail((-w*.55,y+.1,-d*.85),(-w*.55,y+.1,d*.85)); m.rail((w*.55,y+.1,-d*.85),(w*.55,y+.1,d*.85)); ladder(m,0,0,y+.9,d*.955+1.9,d*.955+.42); m.solid((0,y/2,d*.955+1.2),(.5,y/2,.06),(-math.degrees(math.atan(1.48/(y+.9))),0,0)); m.torch(w*.5,y+.14,d*.8)
    m.box(((-1)**i*w*.5,H+.45,0),(3.2,.14,d*.86),PLANK,m=2.4)
    for k in range(3): x=(k-1)*w*.52; ys=np.linspace(H*.32,H,4 if i%2 else 3); y1=ys[1+(k+i)%(len(ys)-1)]; y1=ys[-2] if y1==ys[-1] and (k-1)*(-1)**i>0 else y1; yy=y1-.67; e=d*(1-.14*y1/H)+.7; m.log((x,yy+1.2,-e),(x,yy+1.2,e),.2,DARK,6,1); tu=90*(k%2)+U(r,-20,20); [(lambda o:m.log((x,yy+1.2,o[2]),(x+o[0],yy+.72,o[2]),.03,ROPE,4,0))(euler(0,tu)@A(a,0,0)) for a in(-.9,.9)]; target(m,x,yy,0,.85,tu)
    ys=np.linspace(H*.32,H,4 if i%2 else 3)
    for y_ in ys:                                               # a short brace under every beam where it meets a post
        for sx in(1,-1):
            for sz in(1,-1):
                px,pz=sx*w*(1-.1*y_/H),sz*d*(1-.14*y_/H); lo=lambda dy:(sx*w*(1-.1*(y_-dy)/H),y_-dy,sz*d*(1-.14*(y_-dy)/H))
                m.log(lo(2.6),(px-sx*2.6,y_-.1,pz),.16,DARK,5,0); m.log(lo(2.1),(px,y_+.4,pz-sz*2.6),.16,DARK,5,0)
    for x in np.arange(-w*.55+.9,w*.55,2.1): m.log((x,y-.26,-d*.93),(x,y-.26,d*.93),.12,DARK,5,0)          # the deck lies on joists
    for g in(1,-1):                                             # rails at its ends, open where the ladder comes up
        if g>0: m.rail((-w*.55,y+.1,d*.9),(-.75,y+.1,d*.9)); m.rail((.75,y+.1,d*.9),(w*.55,y+.1,d*.9))
        else: m.rail((-w*.55,y+.1,-d*.9),(w*.55,y+.1,-d*.9))
    m.torch(-w*.5,y+.14,-d*.8)
    px=(-1)**i*w*.5; hz=d*.86                                    # the high deck: rails along it and a roof over it
    for g in(1,-1): m.rail((px+g*3.1,H+.55,-hz+.3),(px+g*3.1,H+.55,hz-.3)); [m.log((px+g*2.9,H+.5,sz*(hz-.5)),(px+g*2.9,H+3.25,sz*(hz-.5)),.13,DARK,6,0) for sz in(1,-1)]; m.log((px+g*2.9,H+3.2,-hz+.2),(px+g*2.9,H+3.2,hz-.2),.12,DARK,6,0)
    [m.log((px-3.1,H+3.2,sz*(hz-.5)),(px+3.1,H+3.2,sz*(hz-.5)),.12,DARK,6,0) for sz in(1,-1)]
    m.at(px,0,0,90); gable(m,-hz+.1,hz-.1,H+3.3,3.0,1.5,[SHINGLE,THATCH][i%2],.5); m.at(); m.lantern(px,H+2.75,0); m.log((px-2.9,H+3.2,0),(px+2.9,H+3.2,0),.1,DARK,5,0)
    nx=-w*.55; top=A(nx,y+.1,0); foot=A(nx-3.4,.05,0)           # a net of rope from the ground to the deck
    for z_ in np.linspace(-3,3,7): m.log(foot+A(0,0,z_),top+A(0,0,z_),.035,ROPE,4,0,1.)
    for t_ in np.linspace(0,1,9): p_=foot+(top-foot)*t_; m.log(p_+A(0,0,-3),p_+A(0,0,3),.035,ROPE,4,0,1.)
    for z_ in(-3.1,3.1): m.log(foot+A(0,-.3,z_),foot+A(0,.5,z_),.09,DARK,5,0)
    m.log(top+A(0,-.05,-3.2),top+A(0,-.05,3.2),.09,DARK,5,0); m.solid((foot+top)/2,(np.linalg.norm(top-foot)/2,.05,3.),(0,0,math.degrees(math.atan2(top[1]-foot[1],top[0]-foot[0]))))
    for k_,x_ in enumerate((-w*.3,w*.34)):                      # ropes to climb, with knots
        z_=-d*(1-.14)*1.; m.log((x_,H,z_),(x_,2.2,z_),.045,ROPE,5,0,1.); [m.kit('rock0',x_,q_,z_,0,(.09,.07,.09),tiles={'STONE':'ROPE'}) for q_ in np.arange(3.,H-1,2.4)]
    m.banner(w*.9+1.,H+1.6,d*.86,0,.9,3.4); clutter(m,r,[(w+2.4,0),(-w-2.2,d*.4)]); m.room(0,y+.16,0,0,'swing deck'); done(m,max(w,d)+3,[(sx*w,sz*d,2.) for sx in(1,-1) for sz in(1,-1)])
m=new('bridges')                                               # three high posts with hanging bridges between them
Ps=[(-14,8,9.),(6,8,13.),(6,-12,17.)]                           # in a corner: every bridge leaves through the middle of a side, between two legs
GAPS=[{(1,0)},{(-1,0),(0,-1)},{(0,1)}]                          # where a bridge comes in; the first one has its ladder at +z
for k,(x,z,P) in enumerate(Ps):
    frame(m,P,2.5,1.9,2.6,x,z,5); deck(m,P,2.5,None,x,z,2); m.lantern(x,P+2.2,z); m.log((x-2.1,P+2.55,z),(x+2.1,P+2.55,z),.11,DARK,6,0); [m.log((x+a*1.92,P+2.55,z-2.1),(x+a*1.92,P+2.55,z+2.1),.11,DARK,6,0) for a in(1,-1)]; [m.log((x-2.1,P+2.55,z+a*1.92),(x+2.1,P+2.55,z+a*1.92),.11,DARK,6,0) for a in(1,-1)]
    for sx,sz in((1,0),(-1,0),(0,1),(0,-1)):                    # a rail on every side, open where a bridge or the ladder is
        e=A(sx,0,sz)*2.5; t=A(-sz,0,sx); o=A(x,P,z)+e; g=1.02 if (sx,sz) in GAPS[k] else .62 if k==0 and (sx,sz)==(0,1) else 0
        if g: m.rail(o-t*2.5,o-t*g); m.rail(o+t*g,o+t*2.5)
        else: m.rail(o-t*2.5,o+t*2.5)
    [m.log((x+a*.7,P+2.55,z),(x+a*.55,P+3.3,z),.07,DARK,5,0) for a in(1,-1)]; m.log((x-.75,P+3.3,z),(x+.75,P+3.3,z),.07,DARK,5,0); [m.log((x+a*.4,P+3.3,z),(x+a*.4,P+2.95,z),.02,ROPE,4,0) for a in(1,-1)]; target(m,x,P+2.62+.0,z,.36,90*k)      # what they cut hangs in a frame
ladder(m,-14,0,9.9,8+4.2,8+2.6); m.solid((-14,4.8,8+3.5),(.5,4.8,.06),(-9,0,0))
for a,b in((0,1),(1,2)): p,q=A(Ps[a][0],Ps[a][2],Ps[a][1]),A(Ps[b][0],Ps[b][2],Ps[b][1]); f=(q-p)*A(1,0,1); f/=np.linalg.norm(f); bridge(m,p+f*2.5,q-f*2.5,1.4,.9)
m.room(6,13.1,8,0,'bridge deck'); done(m,24,[(x,z,4) for x,z,_ in Ps])
m=new('beams')                                                 # first part of the course: beams, posts and swinging logs
for k in range(3): z=-6+k*6; y=[.7,1.3,2.][k]; m.log((-9,y,z),(9,y,z),.19,LOG,8); [m.log((x,0,z-.35),(x,y,z),.1,DARK,6,0) for x in(-8,0,8)]; [m.log((x,0,z+.35),(x,y,z),.1,DARK,6,0) for x in(-8,0,8)]
for k in range(9): x=-8+k*2; y=.5+.35*(k%4); m.log((x,-.2,3-(k%2)*1.1),(x,y,3-(k%2)*1.1),.3,LOG,9)
for x in(-5,0,5): m.log((x-1.4,0,-3),(x-1.4,3.6,-3),.12,DARK,6); m.log((x+1.4,0,-3),(x+1.4,3.6,-3),.12,DARK,6); m.log((x-1.6,3.5,-3),(x+1.6,3.5,-3),.12,LOG,6); m.log((x,.9,-3.9),(x,.9,-2.1),.24,LOG,8); [m.log((x,3.5,-3+a*.05),(x,1.1,-3+a*.7),.03,ROPE,4,0) for a in(1,-1)]
for a in(1,-1): m.log((a*11,0,-8),(a*11,2.6,-8),.09,DARK,5); m.log((a*11,0,8),(a*11,2.6,8),.09,DARK,5); m.banner(a*11,2.7,-8,90,.4,1.2)
done(m,13,[(-6,0,5),(6,0,5),(0,0,6)]); m.room(0,.02,-.6,0,'beams')
m=new('walls')                                                 # walls to get over, each higher
for k,(z,h) in enumerate(((-9,1.8),(-3,2.8),(3.5,4.2),(11,6.5))):
    w=4.5+k*.4; m.box((0,h/2,z),(w,h/2,.13),PLANK if k%2 else DARK,m=2.2); [m.log((x,0,z-.9-h*.15),(x,h*.85,z-.1),.12,LOG,6,1) for x in(-w*.8,0,w*.8)]; [m.log((x,0,z),(x,h+.25,z),.16,DARK,7,0) for x in(-w,w)]; m.log((-w,h+.05,z),(w,h+.05,z),.13,LOG,7)
    if k>1:
        for x in(-2.4,0,2.4): m.log((x,h,z+.2),(x,.4,z+.35),.05,ROPE,5,0,1.); [m.log((x,y-.05,z+.22),(x,y+.05,z+.22),.1,ROPE,6,0,1.) for y in np.arange(.9,h,.8)]
    if k==3: [m.box((x,1.+.9*j,z-.22),(.18,.06,.12),DARK,hit=0) for j in range(6) for x in((-3+j%2*.7),(3-j%2*.7))]; m.box((0,h-.9,z-1.1),(w,.09,1.),PLANK,m=2.); [m.log((x,0,z-2),(x,h-.9,z-2),.13,DARK,6) for x in(-w*.9,0,w*.9)]
done(m,15,[(0,-9,5),(0,-2,5),(0,4,5),(0,11,6)]); m.room(0,.02,7,0,'walls')
m=new('net')                                                   # a net to climb, and one to crawl under
for a in(1,-1): m.log((a*5,-.4,0),(a*5,9.2,0),.26,LOG,8); m.log((a*5,7,0),(a*5,0,-4.4),.14,DARK,6,1)
m.log((-5.6,9,0),(5.6,9,0),.22,LOG,8); m.log((-5,.25,3.6),(5,.25,3.6),.14,LOG,6)
for x in np.linspace(-4.6,4.6,11): m.log((x,8.9,.1),(x,.3,3.6),.035,ROPE,4,0,1.)
for t in np.linspace(.06,.96,12): m.log((-4.8,.3+8.6*t,3.6-3.5*t),(4.8,.3+8.6*t,3.6-3.5*t),.035,ROPE,4,0,1.)
m.solid((0,4.6,1.85),(4.8,4.65,.05),(-22,0,0)); m.box((0,8.6,-1.3),(4.8,.1,1.2),PLANK,m=2.); target(m,0,9.41,-.9,.8)
for x in np.arange(-4,4.1,2): [m.log((x,0,z),(x,.85,z),.07,DARK,5,0) for z in(7,10,13,16)]
for z in np.arange(7,16.1,1): m.log((-4,.8,z),(4,.8,z),.025,ROPE,4,0,1.)
for x in np.arange(-4,4.1,1): m.log((x,.8,7),(x,.8,16),.025,ROPE,4,0,1.)
m.box((0,.03,11.5),(4.2,.04,4.8),DIRT,hit=0,m=2.4); done(m,17,[(5,0,2),(-5,0,2),(0,1.5,5),(0,11.5,5.5)])
m=new('rings')                                                 # ropes and bars over a sand pit, and a tower with a bell at the end of the course
for x in(-10,-3.4,3.2): [m.log((x,0,z),(x,4.4,z),.17,DARK,7) for z in(-2.2,2.2)]; m.log((x,4.3,-2.6),(x,4.3,2.6),.15,LOG,7)
for z in(-1.8,1.8): m.log((-10.4,4.4,z),(3.6,4.4,z),.13,LOG,7)
for k in range(11): m.log((-9.5+k*.6,4.4,-1.8),(-9.5+k*.6,4.4,1.8),.05,METAL,6,0)
for k in range(5): x=-2.4+k*1.2; m.log((x,4.4,-1.8),(x,4.4,1.8),.07,DARK,6,0); m.log((x,4.4,0),(x,1.1,0),.05,ROPE,5,0,1.); m.log((x,1.2,0),(x,.95,0),.11,ROPE,6,0,1.)
m.box((-3.4,.05,0),(7.4,.06,2.9),CANVAS,hit=0,m=3.); [m.log((-10.9,.16,z),(4.1,.16,z),.17,LOG,6,0) for z in(-3,3)]
frame(m,7.,2.2,1.8,3.,10,0,4); deck(m,7.,2.3,None,10,0); cone(m,10,9.9,0,3.2,2.2,SHINGLE,4); ladder(m,10,0,8.,3.8,2.4); m.solid((10,3.9,3.1),(.5,3.9,.06),(-10,0,0)); m.log((7.78,9.93,0),(12.22,9.93,0),.09,DARK,6,0); m.log((10,9.85,0),(10,9.2,0),.03,ROPE,4,0); m.log((10,9.2,0),(10,8.5,0),.2,METAL,10,1,1.,.45); m.room(10.8,7.02,1,0,'bell tower'); done(m,15,[(-7,0,4),(0,0,4),(10,0,4)])
m=new('sparring')                                              # a round place for fights without weapons
for k in range(18):
    a,b=2*math.pi*k/18,2*math.pi*(k+1)/18
    if k in(4,13): continue
    m.log((math.cos(a)*7,.1,math.sin(a)*7),(math.cos(b)*7,.1,math.sin(b)*7),.17,LOG,6,0)
m.log((0,-.02,0),(0,.05,0),6.8,DIRT,18,0,2.)
for k in range(5): a=k*1.25+.3; dummy(m,math.cos(a)*10.4,math.sin(a)*10.4,-math.degrees(a)-90,2.2,k%2)
for a in(200,250): q=math.radians(a); m.at(math.cos(q)*9.4,0,math.sin(q)*9.4,-a+90); m.bench(0,0,1.6,.2); m.at()
m.blades(3.4,0,-9.6,0,6); done(m,12,[(0,0,11.5)])
def backstop(m,r):                                              # behind the dummies: a wall of pointed trunks, so that no blade flies on. Painted rings to aim at, straw at its foot
    for k in range(37):
        x=-11.1+k*.617; h=3.+U(r,0,.5)+.35*(k%6==0); w=.3+U(r,-.03,.03); z=-8+U(r,-.05,.05); m.log((x,-.3,z),(x,h-.55,z),w,LOG,6,0,2.6,w*.92,0,turn=U(r,0,360)); m.log((x,h-.55,z),(x,h,z),w*.92,LOG,6,0,2.6,.04,0)
    m.solid((0,1.6,-8),(11.3,1.6,.36))
    for y in(1.,2.5): m.log((-11.2,y,-8.36),(11.2,y,-8.36),.11,DARK,6,0)                     # two rails hold them, and struts from behind
    for x in range(-10,11,4): m.log((x,2.5,-8.45),(x,-.2,-10.2),.13,DARK,6,0)
    for g in(-1,1):                                             # a high post at each end with a lantern, and the flag of the camp in the middle
        m.log((g*11.9,-.3,-7.7),(g*11.9,4.9,-7.7),.17,DARK,7); m.log((g*11.9,4.6,-7.7),(g*10.9,4.6,-7.7),.07,DARK,5,0); m.kit('lantern',g*10.95,4.02,-7.7,0,1.5)
    m.log((0,-.3,-8.5),(0,6.2,-8.5),.16,DARK,7,0); m.log((-.65,5.9,-8.5),(.65,5.9,-8.5),.06,DARK,5,0); m.box((0,4.9,-8.5),(.48,.95,.02),FLAG,hit=0,m=1.9)
    for k,x in enumerate((-7.2,0,7.2)):                         # round boards with rings
        m.box((x,2.05,-7.56),(.82,.82,.07),PLANK,hit=0,m=1.64); m.box((x,2.05,-7.48),(.7,.7,.012),RINGS,hit=0,m=1.4); [m.log((x+g*.5,2.9,-7.6),(x+g*.5,3.05,-7.72),.03,ROPE,4,0,1.) for g in(-1,1)]
    for k,(x,y,t) in enumerate(((-10.2,0,5),(-9.1,0,-8),(-9.7,.62,12),(3.6,0,-6),(4.7,0,4),(10.,0,95))):       # bales of straw
        m.at(x,y,-6.9+.05*(k%3),t); m.box((0,.31,0),(.52,.31,.36),THATCH,m=1.3); [m.box((g*.28,.31,0),(.02,.317,.367),ROPE,hit=0,m=1.) for g in(-1,1)]; m.at()
    for k in range(7): x=-10.8+k*3.6; m.log((x,.03,-6.2),(x,.03,4.6),.085,LOG,5,0,3.,.07)      # a lane for each
    for k in range(6): x,z=-9+k*3.6,-4+3.4*(k%2); [m.kit('rock%d'%((k+q)%3),x+math.cos(q*2.1+k)*.3,0,z+math.sin(q*2.1+k)*.3,k*50+q*90,(.28,.2,.28)) for q in range(3)]      # stones hold each post
for i in range(2):                                              # rows of dummies, and a wall of targets
    m=new('range%d'%i); r=np.random.default_rng(i+5)
    if i==0: [dummy(m,-9+k*3.6,-4+3.4*(k%2),U(r,-15,15),2.3,1) for k in range(6)]; backstop(m,r); m.blades(-7,0,7.4,180,8); m.blades(-3,0,7.4,180,8); m.table(4,7.4,1.8,.5); m.bench(4,8.4,1.6,.18); fence(m,(-11,5.6),(11,5.6),1.)
    else:
        for k in range(4): x=-9+k*6; h=[5.5,8.,6.5,9.5][k]; [m.log((x+a*1.7,0,0),(x+a*1.5,h+1.2,0),.22,LOG,8) for a in(1,-1)]; m.log((x-2.1,h+1.1,0),(x+2.1,h+1.1,0),.2,DARK,7); target(m,x,h-.3,0,.9); [m.log((x+a*1.6,h*.9,0),(x+a*1.6,0,-3.2),.12,DARK,6,1) for a in(1,-1)]
        fence(m,(-11,8),(11,8),1.); m.crate(8,0,6,.45,20); m.blades(2,0,6.6,180,6)
    m.torch(-10.6,0,6.4) if i==0 else m.torch(10.6,0,7); done(m,14,[(-7,-3 if i==0 else 0,4.5),(0,-3 if i==0 else 0,5),(7,-3 if i==0 else 0,4.5)])
m=new('tents'); r=np.random.default_rng(77)                     # a night outside is training, too
for k,(x,z,t) in enumerate(((-7,-3,20),(-3,5.5,100),(6,4.5,200),(7,-4,300),(0,-8.5,265))): tent(m,x,z,t)
campfire(m,0,0,1,1.); [(m.at(math.cos(a)*3.2,0,math.sin(a)*3.2,-math.degrees(a)+90),m.log((-.9,.22,0),(.9,.22,0),.22,LOG,7),m.at()) for a in(.4,2.,3.6,5.2)]; clutter(m,r,[(-11,2),(10.6,1),(2,10)]); wagon(m,12.5,-9,30,1); done(m,16,[(0,0,11),(12.5,-9,4)])
m=new('woodyard'); r=np.random.default_rng(78)                  # they build everything themselves
for a,b in((-6,0),(-6,4.4),(5,-5)): [m.kit('log%d'%((k+q*2)%3),a+((k*7+q*3)%5-2)*.05,.26+q*.45,b+(k+q*.5)*.525-1,180*((k+q)%2),(1,(-1)**k,1)) for q in range(3) for k in range(5-q)]; m.solid((a,.7,b),(3.2,.7,1.2))
m.kit('horse',2.75,0,3); m.kit('log1',2.9,.99,3,0,(.78,.77,.77)); m.solid((2.9,.99,3),(2.5,.2,.2)); m.kit('saw',4.55,1.12,3,90); m.kit('chips',4.55,0,3)      # sawn half through
m.kit('stump',8,0,1); m.solid((8,.3,1),(.4,.31,.4)); m.kit('axe',8.02,.585,1.0,-25,1.15,rot=(0,0,32)); m.kit('chips',8,0,1,70)
for q in range(4):                                              # boards that dry: with sticks between the layers
    [m.box((-.9+.02*((q+k)%3),.12+.12*q,-6.5+.36*k),(1.9,.035,.165),PLANK,(0,0,0),0) for k in range(4)]; [m.box((x-.9,.06+.12*q,-5.96),(.04,.025,.72),DARK,(0,0,0),0) for x in(-1.5,0,1.5)]
m.solid((-.9,.26,-5.96),(1.9,.26,.72)); clutter(m,r,[(9,-5),(-1,-9),(9.5,5)]); done(m,12,[(-6,2,5),(5,-5,4),(4,3,3.5)])
m=new('hay')                                                   # a small field with hay
for k in range(9): x,z=(k%3-1)*6+U(R,-1,1),(k//3-1)*6+U(R,-1,1); m.log((x,-.1,z),(x,1.5,z),1.5,THATCH,9,1,1.6,1.1); cone(m,x,1.45,z,1.25,1.1,THATCH,9,THATCH)
fence(m,(-11,-10),(11,-10)); fence(m,(11,-10),(11,10)); fence(m,(-11,-10),(-11,10)); fence(m,(-11,10),(-2,10)); fence(m,(2,10),(11,10)); m.log((9,0,-8),(9,2.2,-8),.03,LOG,5,0); done(m,15,[(0,0,10)])
for i in range(3):                                              # pieces of the fence around it all
    m=new('fence%d'%i); r=np.random.default_rng(i+90); L=[24,18,12][i]; k=[(x,U(r,-.25,.25)) for x in np.linspace(-L,L,round(L/6)*2+1)]; k[0]=(-L,0); k[-1]=(L,0)
    for a,b in zip(k[:-1],k[1:]): fence(m,a,b,1.6,last=0)                  # the next piece brings its post
    if i<2: m.log((k[2][0],0,k[2][1]),(k[2][0],2.6,k[2][1]),.09,DARK,5,0); m.lantern(k[2][0],2.2,k[2][1]+.2)
    done(m,3,[])
for i in range(4):                                              # small hills with rocks: here the ground isn't flat
    m=new('knoll%d'%i); r=np.random.default_rng(i+100); Rk=[9.,12.,7.,10.][i]; h=[2.2,3.2,1.6,2.6][i]; n=14; rg=5; ph=r.uniform(0,6,3)
    f=lambda a,q:A(math.cos(a)*q*Rk*(1+.14*math.sin(2*a+ph[0])+.08*math.sin(5*a+ph[1])),h*(1-q*q)**1.4*(1+.12*math.sin(3*a+ph[2])*q)-.05,math.sin(a)*q*Rk*(1+.14*math.sin(2*a+ph[0])+.08*math.sin(5*a+ph[1])))
    for a in range(n):
        for q in range(rg):
            P=[f(2*math.pi*a/n,q/rg),f(2*math.pi*(a+1)/n,q/rg),f(2*math.pi*(a+1)/n,(q+1)/rg),f(2*math.pi*a/n,(q+1)/rg)]; m.face(P if q else P[1:],[(0,0),(1,0),(1,1),(0,1)] if q else [(1,0),(1,1),(0,1)],DIRT)
    for a in range(10):                                         # you walk on plates that lie on its slope
        for q in range(4):
            a0,a1,q0,q1=2*math.pi*a/10,2*math.pi*(a+1)/10,q/4*.97,(q+1)/4*.97; e0,e1=(f(a0,q0)+f(a1,q0))/2,(f(a0,q1)+f(a1,q1))/2; up=e0-e1; L_=np.linalg.norm(up); zz=up/L_; xx=np.cross(A(0,1,0),zz); xx/=np.linalg.norm(xx); yy=np.cross(zz,xx); w_=np.linalg.norm(f(a0,q1)-f(a1,q1))/2
            m.b.append((*((e0+e1)/2-yy*.12),w_,.12,L_/2+.05,*quat(np.stack([xx,yy,zz],1))))
    rocks(m,r,7+i,Rk*.3,Rk*1.15,.4,1.5); done(m,Rk+1,[(0,0,Rk*.75)])

m=new('lamp'); m.log((0,-.3,0),(0,3.1,0),.09,DARK,6); m.log((0,2.9,0),(.75,3.05,0),.05,DARK,5,0); m.lantern(.7,2.6,0); m.box((0,.15,0),(.22,.2,.22),STONE,m=1.2); done(m,1,[])
m=new('rest'); m.bench(0,0,1.3,.2); m.barrel(2.,0,.1,.36,.95); m.log((-2.1,0,0),(-2.1,2.4,0),.08,DARK,5); [m.box((-2.1+.35*g,2.1-.35*k,.02),(.6,.13,.03),PLANK,(0,0,g*4),0) for k,g in enumerate((1,-1,1))]; done(m,3,[])
m=new('garden')                                                # they grow a part of their food
for k in range(4): m.box((0,.06,-3+k*2),(5.4,.12,.55),DIRT,m=2.); [m.box((x,.3,-3+k*2),(.17,.16,.17),[THATCH,ROPE,CANVAS,THATCH][k],(20,x*77,15),0,.8) for x in np.arange(-4.8,5,.8)]
for a,b in(((-6.2,-4.4),(6.2,-4.4)),((6.2,-4.4),(6.2,4.4)),((-6.2,-4.4),(-6.2,4.4)),((-6.2,4.4),(-1.2,4.4)),((1.2,4.4),(6.2,4.4))): fence(m,a,b,.95,2.2)
m.barrel(-5.4,0,3.6,.38,.9); dummy(m,5.,-3.9,200,2.1); done(m,7.5,[(0,0,5)])
for i in range(3):
    m=new('supply%d'%i); r=np.random.default_rng(i+300); clutter(m,r,[(-2.2,0),(0,.6),(2.3,-.2)]); m.box((0,1.5,-1.6),(3.4,.03,.05),DARK,hit=0)
    [m.log((x,0,-1.6),(x,2.17,-1.6),.08,DARK,5) for x in(-3.3,3.3)]; [m.log((x,0,1.7),(x,1.62,1.7),.08,DARK,5) for x in(-3.3,3.3)]; m.slab((-3.7,2.25,-1.9),(7.4,0,0),(0,-.65,3.9),.05,CANVAS,CANVAS,2.); done(m,4,[(0,0,3.4)])
# ---- the woods: a few groups of trees, used many times. The trunks are one model, the leaves another ----
LEAF=[(.005,.02,.82,.565),(.375,.655,.85,.985)]                # where the two big bushes are in the picture of the leaves: x0, y0, x1, y1
WOODS=4
def leafcard(m,c,ex,ey,k,n):
    x0,y0,x1,y1=LEAF[k]; P=[c-ex-ey,c-ex+ey,c+ex+ey,c+ex-ey]; T=[(x0,y0),(x0,y1),(x1,y1),(x1,y0)]
    for side in(1,-1):
        Q,V=(P,T) if side>0 else (P[::-1],T[::-1]); a=len(m.v); [(m.v.append(p),m.n.append(n),m.u.append(t)) for p,t in zip(Q,V)]; m.t+=[a,a+1,a+2,a,a+2,a+3]
def crown(m,r,spine,H,pine):                                    # the leaves of one tree: real shapes. spine(t): where the trunk is at the part t of its height
    if pine:
        for j in range(4): t=j/3; R=H*(.21*(1-t)+.075); m.kit('tier',*spine(.36+.17*j),U(r,0,360),(R,H*(.3-.03*j),R))
        return
    top=spine(.84); m.kit('crown%d'%int(r.integers(0,3)),*top,U(r,0,360),(H*.25,H*.2,H*.25))
    for q in range(3):
        a=q*2.094+U(r,-.4,.4); t=.56+.07*q; s=H*U(r,.14,.18); b=spine(t); c_=b+A(math.cos(a),0,math.sin(a))*H*.17+A(0,H*.03,0)
        m.log(b-A(0,s*.5,0),c_,.1,DARK,4,0,3.,.04,0); m.kit('twig%d'%((q+int(H))%3),*c_,U(r,0,360),(s*1.15,s*.85,s*1.15),rot=(U(r,-15,15),U(r,0,360),U(r,-15,15)))
for i in range(WOODS):
    m=new('wood%d'%i); r=np.random.default_rng(i+200); pts=[]
    while len(pts)<11:
        p=(U(r,-22,22),U(r,-22,22))
        if math.hypot(*p)<23 and all(math.hypot(p[0]-q[0],p[1]-q[1])>8.5 for q in pts): pts.append(p)
    for k,(x,z) in enumerate(pts):
        H=U(r,15,30); lean=A(U(r,-1.5,1.5),0,U(r,-1.5,1.5)); w=H*.021+.12; m.log((x,-.5,z),A(x,H*.55,z)+lean*.5,w,LOG,8,1,5.,w*.7,0); m.log(A(x,H*.55,z)+lean*.5,A(x,H,z)+lean,w*.7,LOG,7,1,5.,w*.2,0)
        for q in range(4): a=q*1.57+U(r,-.4,.4); m.log((x+math.cos(a)*w*2.6,-.1,z+math.sin(a)*w*2.6),(x,w*2.4,z),w*.3,LOG,5,0,2.,w*.4,0)
        crown(m,r,lambda t:A(x,H*t,z)+lean*t,H,k%3==0)
    done(m,24,[(x,z,1.3) for x,z in pts])

for i in range(2):                                              # bushes: real shapes as well
    l=new('shrub%d'%i); r=np.random.default_rng(i+400)
    for k in range(4): x,z,s=U(r,-3,3),U(r,-3,3),U(r,.6,1.15); l.kit('crown%d'%(k%3),x,s*.38,z,U(r,0,360),(s,s*.62,s))
    done(l,4,[])
def rotq(q,v): u=np.array(q[:3]); return v+2*np.cross(u,np.cross(u,v)+q[3]*v)
def titan_room(m):                                              # circles for all that a titan would walk through: every solid part that stands higher than 1.8 m and begins below 11 m, if no circle has it yet
    need,circ,ref=OUT[m.name]; circ=list(circ); cells=set(); S=1.5
    for b in m.b:
        ctr,h=np.array(b[:3]),np.array(b[3:6]); P=np.array([ctr+rotq(b[6:10],h*np.array([sx,sy,sz])) for sx in(-1,1) for sy in(-1,1) for sz in(-1,1)])
        if P[:,1].max()<1.8 or P[:,1].min()>11: continue
        nx,nz=max(1,int(2*h[0]/S)+1),max(1,int(2*h[2]/S)+1)
        for i in range(nx+1):
            for k in range(nz+1): p=ctr+rotq(b[6:10],h*np.array([2*i/nx-1,0,2*k/nz-1])); cells.add((round(p[0]/S),round(p[2]/S)))
    free=lambda q:all(math.hypot(q[0]*S-a,q[1]*S-b_)>c_+.4 for a,b_,c_ in circ); todo={q for q in cells if free(q)}; added=0
    while todo:
        q=max(todo,key=lambda q:sum((q[0]+i,q[1]+k) in todo for i in(-2,-1,0,1,2) for k in(-2,-1,0,1,2))); best=1.2
        for rad in(2.5,4.,6.):                                  # as big as it may be without reaching far over what stands there
            n_=round(rad/S); disk=[(q[0]+i,q[1]+k) for i in range(-n_,n_+1) for k in range(-n_,n_+1) if i*i+k*k<=n_*n_]
            if sum(d in cells for d in disk)>=.5*len(disk): best=rad
        circ.append((q[0]*S,q[1]*S,best)); added+=1; todo={t for t in todo if math.hypot((t[0]-q[0])*S,(t[1]-q[1])*S)>best+.4}
    for i in range(len(circ)):                                  # no pocket between two of them that a titan (3 m wide to each side) walks into and cannot leave
        for k in range(i):
            a,b=circ[i],circ[k]; d=math.hypot(a[0]-b[0],a[1]-b[1]); g=d-a[2]-b[2]
            if added and .05<g<6.6:
                t=(a[2]+g/2)/d; circ.append((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,g/2+.6)); added+=1
    OUT[m.name]=(need,circ,ref); return added
print('circles for titans added:',{m.name:n for m in M if m.name in OUT and not m.name.startswith(('wood','fence','lamp','rest','shrub','knoll')) and (n:=titan_room(m))})
# ==== where everything stands ====
FACT=pickle.load(open(sys.argv[1],'rb'))
def dense(c): c=np.array(c)[:,[0,2]]; return np.concatenate([c+(np.roll(c,-1,0)-c)*t for t in np.linspace(0,1,4,endpoint=False)])
SHE=np.concatenate([dense(FACT['female']),dense(FACT['female_alone'])])      # her line: in a server and alone. She is 25 m tall
WALK=np.concatenate([dense(c) for c in FACT['patrols']]); START=np.array(FACT['starts'])
HARD=np.array(FACT['trees']+FACT['refills']+FACT['dummies'])
FREE=[('the boss',66.6,138.9,46),('the Armoured Titan',80,130,40),('you',75,0,24)]+[('a new titan',x,z,12) for x,z in FACT['ring']]
ID={m.name:i for i,m in enumerate(M)}; bad=0
def put(name,x,z,yaw,strict=1):
    global bad
    need,circ,ref=OUT[name]; q=euler(0,yaw); spots=[((q@A(a,0,b))[0]+x,(q@A(a,0,b))[2]+z,c) for a,b,c in circ] or [(x,z,1.)]
    for a,b,c in spots:
        she=np.hypot(SHE[:,0]-a,SHE[:,1]-b).min()-c; st=np.hypot(START[:,0]-a,START[:,1]-b).min()-c; hd=np.hypot(HARD[:,0]-a,HARD[:,1]-b).min()-c
        if she<13: print('!',name,'is %.1f m from the line of the female titan'%she); bad+=1
        if st<7: print('!',name,'stands where a titan begins: %.1f'%st); bad+=1
        if hd<1.5 and strict: print('!',name,'stands on something of the game: %.1f'%hd); bad+=1
        for n,fx,fz,fr in FREE:
            if math.hypot(a-fx,b-fz)-c<fr: print('!',name,'is too close to',n,'%.1f'%(math.hypot(a-fx,b-fz)-c)); bad+=1
        circles.append((a,b,c,60. if name.startswith(('swing','wood')) else 14.))
    for t in taken:
        if strict and math.hypot(x-t[0],z-t[1])<(need+t[2])*.82 : print('!',name,'and',t[3],'stand too close: %.1f of %.1f'%(math.hypot(x-t[0],z-t[1]),(need+t[2])*.82)); bad+=1
    taken.append((x,z,need,name)) if strict else None
    places.append((ID[name],x,0.,z,yaw))
    for a,b,c,t in ref: p=q@A(a,b,c); refills.append((x+p[0],b,z+p[2],yaw+t))
# ---- the ways: flat stripes and yards of earth, softer at their edges ----
def way(pts,half,closed=0,fade=2.2):
    P=[A(p[0],0,p[1]) for p in pts]; C=[]
    for i in range(len(P)-1):
        p0,p1,p2,p3=P[max(0,i-1)],P[i],P[i+1],P[min(len(P)-1,i+2)]; k=max(2,int(np.linalg.norm(p2-p1)/6))
        for t in np.linspace(0,1,k,endpoint=False): C.append(.5*(2*p1+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3))
    C.append(P[-1]); s=0; a0=len(GV)
    for i,c in enumerate(C):
        d=C[min(i+1,len(C)-1)]-C[max(i-1,0)]; d/=np.linalg.norm(d); sd=A(d[2],0,-d[0]); s+=np.linalg.norm(c-C[i-1]) if i else 0; wob=1+.12*math.sin(s*.31)+.08*math.sin(s*.83+1)
        for o,al,u in((-half-fade,.0,.0),(-half,1.,.14),(half,1.,.86),(half+fade,.0,1.)): e=.0 if i in(0,len(C)-1) else 1.; GV.append(c+sd*o*wob); GU.append((u,s/(half*2.2))); GC.append(al*e)
        if i: 
            for k in range(3): p=a0+(i-1)*4+k; GT.extend([p,p+4,p+5,p,p+5,p+1])
def yard(x,z,rx,rz,turn=0,al=.9):                               # squares whose picture is mirrored from one to the next, so it has no seams; only the part between the ruts, and aslant: else you see a grid from above
    c=2.2; nx,nz=math.ceil(rx/c)+1,math.ceil(rz/c)+1; a0=len(GV); q=euler(0,turn); w=2*nx+1
    for k in range(-nz,nz+1):
        for i in range(-nx,nx+1): p=A(i*c,0,k*c); d=math.hypot(p[0]/rx,p[2]/rz)*(1+.08*math.sin(i*.5+x)+.08*math.sin(k*.62+z)); GV.append(A(x,0,z)+q@p); GU.append((.41 if i%2 else .59,k*.18+.03*i+.10*math.sin(i*.31)+.06*math.sin(k*.23+i*.17))); GC.append(al*max(0,min(1,(1.12-d)/.3)))
    for k in range(2*nz):
        for i in range(2*nx):
            a=a0+k*w+i
            if max(GC[a],GC[a+1],GC[a+w],GC[a+w+1])>.01: GT.extend([a,a+w,a+w+1,a,a+w+1,a+1])
# ---- the two camps: the whole one, and a small one with the same houses close together ----
def whole():
    global LINE,WOODN,BUSH,SKIP
    # the camp itself, in the west: the parade ground in the middle, houses around it
    put('parade',-186,62,0); put('office',-186,24,0); put('mess',-243,60,90); put('smithy',-120,46,-90)
    for k,x in enumerate((-233,-205,-177,-149)): put('barrack%d'%k,x,124,180)
    put('wash',-262,108,90); put('stable',-262,8,30); put('shed0',-113,82,-90); put('shed1',-128,112,-140); put('shed2',-224,18,20); put('hay',-300,42,90); put('tents',-296,150,0); put('woodyard',-150,10,0)
    put('gate',-112,-30,75); put('watch0',-322,-28,45); put('watch1',-318,196,135); put('watch2',-120,176,200)
    # the field for weapons between camp and woods in the south west, the tall frames in the east, the course in the north
    put('range0',-196,-34,0); put('range1',-150,-52,0); put('sparring',-237,-46,0)
    for (n,x,z,y) in(('swing0',238,24,80),('swing1',276,72,20),('swing2',246,124,95),('swing3',300,136,40),('bridges',262,184,10)): put(n,x,z,y)
    for (n,x,z,y) in(('beams',-22,262,0),('walls',12,272,90),('net',50,276,90),('rings',88,276,0)): put(n,x,z,y)
    for x,z,y in((-268,-12,120),(-100,64,-60),(222,92,200),(120,262,180),(-20,240,0),(-170,-14,30)): refills.append((float(x),0.,float(z),float(y)))
    for k,(x,z,s) in enumerate(((320,30,0),(212,206,1),(150,300,2),(-70,250,3),(-88,-72,0),(150,-70,1),(235,-40,2),(-330,90,3),(-55,300,1),(330,200,2),(-262,190,0),(180,-120,3),(20,350,2),(-20,-110,2),(-215,170,2))): put('knoll%d'%s,x,z,k*50.,1)
    put('garden',-212,-4,90); put('supply0',-140,82,90); put('supply1',246,-6,200); put('supply2',-60,268,160)
    for x,z,y in((-60,-43,0),(-20,-42,0),(-95,-39,0),(-143,-24,20),(-163,0,80),(-180,34,90),(-200,103,0),(-160,102,0),(-130,92,-90),(-232,102,45),(-214,65,0),(-240,30,60),(-119,62,-90),(-168,-28,0),(-276,30,0),(-280,130,45),(110,-20,0),(160,-26,0),(214,8,60),(243,52,60),(254,104,90),(250,150,90),(236,216,120),(150,257,10),(70,262,0),(30,255,0),(-46,240,60),(-100,190,70),(-122,146,90)): places.append((ID['lamp'],x,0.,z,float(y)))
    for x,z,y in((-158,56,-60),(-212,46,90),(-172,-7,40),(-86,-42,0),(214,-10,100),(228,60,70),(110,258,190),(-8,246,10),(-128,132,-90),(-254,118,120),(-222,-26,30),(284,100,0)): put('rest',x,z,y)
    LINE=[(-112,-76),(-342,-62),(-352,60),(-342,212),(-130,206),(-108,320),(190,326),(226,264),(352,226),(356,-8),(262,-66)]
    WOODN,BUSH,SKIP=74,90,((-186,86,54),)
def whole_ways():
    way([(75,0),(44,-24),(0,-34),(-50,-36),(-98,-32),(-126,-27),(-150,-14),(-168,2),(-172,34),(-186,46)],3.4)
    yard(-186,86,50,26); yard(-186,40,17,11); way([(-250,108),(-225,110),(-186,109),(-140,108),(-122,98),(-124,70),(-130,46),(-150,34),(-172,36)],2.4); way([(-222,60),(-200,58),(-186,60)],2.6); way([(-250,20),(-232,34),(-226,56),(-232,84),(-250,104)],2.4)
    way([(-150,-14),(-172,-20),(-196,-20),(-216,-24),(-226,-38)],2.4); yard(-196,-26,16,9); yard(-150,-44,16,9); yard(-237,-46,13,13); way([(-262,24),(-280,36),(-288,44)],2.); way([(-262,120),(-280,138),(-288,146)],2.); yard(-296,150,13,12); way([(-318,186),(-300,164)],1.6); yard(-262,22,13,10,30); yard(-150,10,12,9)
    way([(75,0),(120,-14),(170,-20),(206,-6),(226,18),(250,48),(262,90),(262,124),(262,160),(262,180)],3.); yard(238,24,17,12,80); yard(276,72,14,14); yard(246,124,20,12,95); yard(300,136,16,16); yard(262,184,24,13)
    way([(262,184),(230,214),(190,250),(140,264),(92,268),(50,262),(12,262),(-24,254)],2.8); yard(-22,262,14,12); yard(12,272,16,10); yard(52,276,18,9); yard(88,276,16,8)
    way([(-24,254),(-60,240),(-92,214),(-110,176),(-116,140),(-120,112)],2.6)
def small():                                                    # everything in the west, for a short walk and for slower headsets
    global LINE,WOODN,BUSH,SKIP
    put('gate',-108,-30,75); put('parade',-160,58,0); put('office',-160,20,0); put('barrack0',-180,112,180); put('barrack1',-150,112,180); put('mess',-206,62,90); put('smithy',-112,48,-90); put('shed0',-112,84,-90); put('garden',-202,18,90)
    put('sparring',-166,-22,0); put('range0',-206,-26,0); put('watch0',-228,-52,45); put('watch2',-106,120,200)
    put('swing0',-196,160,90); put('swing2',-140,196,10); put('beams',-112,158,90); put('walls',-172,200,0); put('net',-214,204,90); put('rings',-160,158,0)
    put('supply0',-110,103,90); put('knoll0',-250,100,30); put('knoll2',-255,10,80); put('knoll3',-70,-70,10)
    for x,z,y in((-132,-16,70),(-126,64,-90),(-184,150,30),(-118,180,-90)): refills.append((float(x),0.,float(z),float(y)))
    for x,z,y in((-60,-43,0),(-20,-42,0),(-134,-20,20),(-152,-2,60),(-176,34,90),(-190,94,0),(-134,96,0),(-124,68,-90),(-186,46,0),(-130,142,-90),(-176,176,0),(-184,-8,0),(-128,170,-90)): places.append((ID['lamp'],x,0.,z,float(y)))
    for x,z,y in((-134,52,-60),(-182,40,90),(-146,-10,40),(-86,-42,0),(-128,132,-90),(-160,186.5,0)): put('rest',x,z,y)
    LINE=[(-112,-70),(-262,-66),(-268,60),(-262,226),(-118,226),(-88,160)]; WOODN,BUSH,SKIP=30,40,((-160,82,46),)
def small_ways():
    way([(75,0),(44,-24),(0,-34),(-50,-36),(-96,-32),(-122,-27),(-142,-12),(-146,8),(-148,34),(-158,44)],3.4); yard(-160,82,38,20); yard(-160,37,15,10)
    way([(-196,98),(-176,97),(-140,97),(-122,92),(-122,66),(-130,44),(-146,36)],2.4); way([(-190,62),(-176,60),(-160,60)],2.4); way([(-142,-12),(-160,-12),(-180,-14),(-200,-18)],2.4); yard(-166,-22,13,13); yard(-206,-18,15,9)
    way([(-124,94),(-122,128),(-126,146),(-140,176),(-160,180),(-190,186),(-204,192)],2.6); yard(-112,158,12,14); yard(-160,158,16,7); yard(-196,160,12,17); yard(-140,196,18,11); yard(-172,200,10,14); yard(-206,204,14,9)
def fill():
    global places,LINE
    l=[A(*LINE[0])]                                              # every side as long as whole pieces: 24, 36 and 48 m
    for a,b in zip(LINE[:-1],LINE[1:]): d=A(*b)-l[-1]; n=np.linalg.norm(d); l.append(l[-1]+d/n*max(24,round(n/12)*12))
    LINE=[(float(p[0]),float(p[1])) for p in l]; print('the fence ends %.1f m from its plan'%max(math.hypot(p[0]-q[0],p[1]-q[1]) for p,q in zip(LINE,LINE0)))
    # the fence: around everything, open in the south where the titans come from, and at the gate
    for (ax,az),(bx,bz) in zip(LINE[:-1],LINE[1:]):
        L=round(math.hypot(bx-ax,bz-az)); yaw=math.degrees(math.atan2(-(bz-az),bx-ax)); at=0; l=[48]*(L//48)+{0:[],12:[36,24],24:[24],36:[36]}[L%48]
        if L%48==12: l.remove(48)
        for s in l: t=(at+s/2)/L; at+=s; places.append((ID['fence%d'%{48:0,36:1,24:2}[s]],ax+(bx-ax)*t,0.,az+(bz-az)*t,yaw))
    places.append((ID['lamp'],LINE[-1][0],0.,LINE[-1][1],0.))      # the last post
    # the woods around it
    def inside(x,z):
        c=False; j=len(LINE)-1
        for i in range(len(LINE)):
            (xi,zi),(xj,zj)=LINE[i],LINE[j]
            if (zi>z)!=(zj>z) and x<(xj-xi)*(z-zi)/(zj-zi)+xi: c=not c
            j=i
        return c
    def edge(x,z): return min(np.hypot(*(np.array([x,z])-(np.array(a)+(np.array(b)-a)*t))) for a,b in zip(LINE[:-1],LINE[1:]) for t in np.linspace(0,1,12))
    n=0; stems=[]
    for _ in range(20000):
        x,z=U(R,*XR),U(R,-300,462)
        if inside(x,z) or edge(x,z)<29 or NOW=='small' and edge(x,z)>105 or (-70<x<200 and z<-20 and z>-190) or (x>200 and x<262 and z<-20 and z>-60) or math.hypot(x+112,z+30)<60: continue
        if any(math.hypot(x-t[0],z-t[1])<t[2]*.75+22 for t in taken): continue
        if math.hypot(x-75,z)<150 and z<0: continue
        if np.hypot(SHE[:,0]-x,SHE[:,1]-z).min()<42 or np.hypot(START[:,0]-x,START[:,1]-z).min()<34: continue
        yaw=U(R,0,360); q=euler(0,yaw); s_=[(q@A(a,0,b))[[0,2]]+[x,z] for a,b,_ in OUT['wood%d'%(n%WOODS)][1]]
        if any(math.hypot(*(p-t))<4.5 for p in s_ for t in stems): continue      # no tree in a tree
        stems+=s_; put('wood%d'%(n%WOODS),x,z,yaw); n+=1
        if n>=WOODN: break
    print(n,'groups of trees')

    for _ in range(4000):
        x,z=U(R,-335,350),U(R,-60,320)
        if sum(1 for p in places if p[0] in(ID['shrub0'],ID['shrub1']))>=BUSH: break
        if not inside(x,z) or np.hypot(SHE[:,0]-x,SHE[:,1]-z).min()<9 or math.hypot(x-70,z-136)<44 or any(math.hypot(x-q[0],z-q[1])<q[2] for q in SKIP) or any(math.hypot(x-t[0],z-t[1])<t[2]*.9+3 for t in taken): continue
        places.append((ID['shrub%d'%int(R.integers(0,2))],x,0.,z,U(R,0,360)))
    globals()[NOW+'_ways']()
    gp=np.array(GV)[np.array(GC)>.3]; bush=(ID['shrub0'],ID['shrub1']); places=[p for p in places if p[0] not in bush or np.hypot(gp[:,0]-p[1],gp[:,2]-p[3]).min()>5]
def changed():                                                  # a map that was worked on in Blender (unblend.py): its things stand where they stand there
    global places,circles,refills,taken,bad
    f=os.environ.get('BLEND'+NOW.upper())
    if not f: return
    mine=refills; was=[p for p in places if not M[p[0]].name.startswith(('leaves','wood')) or M[p[0]].name=='woodyard']
    places=[]; circles=[]; refills=[]; taken=[]; b0=bad; [put(M[i].name,x,z,w,0) for i,x,y,z,w in was]; bad=b0; fixed=[r for r in mine if not any(abs(r[0]-q[0])+abs(r[2]-q[2])<.01 for q in refills)]
    places=[]; circles=[]; refills=[]
    for n,x,y,z,w in pickle.load(open(f,'rb')):
        if n.startswith('leaves'): places.append((ID[n],x,y,z,w)); continue
        k,b0=len(places),bad; put(n,x,z,w,0); bad=b0 if n=='lamp' else bad; places[k:]=[(ID[n],x,y,z,w)]
    refills+=fixed
LAYS=[]
for NOW in('whole','small'):
    places=[]; circles=[]; refills=[]; taken=[]; GV=[]; GU=[]; GC=[]; GT=[]; XR=(-462,462) if NOW=='whole' else (-420,-60); globals()[NOW](); LINE0=LINE; fill(); changed(); LAYS.append((places,refills,circles,GV,GU,GC,GT)); print(NOW,len(places),'things')
assert not bad,'%d things stand in the way'%bad
# ---- far away: hills and mountains, one row behind the other ----
BV=[]; BC=[]; BT=[]
SUN_=A(.42,.74,.52)/np.linalg.norm(A(.42,.74,.52))
def ridge(rad,base,high,n,seed,low,top,snow=0,trees=0,rock=0.,haze=.6,hazetop=120.):   # a ring of mountains in flat faces, as everything here is: each face has one colour, lit from one side. trees: firs on its crest. rock: how bare its upper part is
    r=np.random.default_rng(seed); ph=r.uniform(0,6.3,9); am=1/np.arange(1,10)**.85; fr=np.array([2,3,5,8,13,21,34,55,89]); f=lambda a:sum(am[i]*math.sin(fr[i]*a+ph[i]) for i in range(9))/2.2
    T=(0,.1,.22,.36,.5,.64,.78,.9,1.); NT=len(T)-1; G=[]; Hs=[]; da=2*math.pi/n; HAZE=A(.37,.39,.30)      # HAZE: the colour of the game's mist here, in which the trees of the camp fade: the feet of the hills stand in the same
    for k in range(n):
        a0=2*math.pi*k/n; h=(base+high*max(0,.5+.5*f(a0))**1.3)*(1+r.uniform(-1,1)*(.07+.09*(rock>0))); Hs.append(h); col=[]      # a jagged crest: no two tops beside each other are equally high
        for j,t in enumerate(T):                                # it leans back as it rises, with spurs and gullies that run down its side. Every other row is half a step aside: no upright stripes
            a=a0+da*(.5*(j%2)+r.uniform(-.22,.22)*(j>0)); t=min(1,t+r.uniform(-.035,.035)*(0<j<NT))
            spur=sum(am[i]*math.cos(fr[i]*(a+.02*t)+ph[i]*1.7) for i in range(3,8))*.5; q=rad-h*(.75*(1-t)**1.25)+h*.16*spur*math.sin(math.pi*min(1,t*1.15))+r.uniform(-1,1)*h*.05*(0<j<NT)
            col.append(A(math.cos(a)*q,-12 if j==0 else h*t*(1+.05*spur*(j<NT)),math.sin(a)*q))
        G.append(col)
    snowline=base+high*.66; C0=A(*low); C1=A(*top); ROCK=A(.47,.47,.50); SNOW=A(.90,.93,.97)
    def tri(P,t,k):
        a_=len(BV); g=np.cross(P[1]-P[0],P[2]-P[0]); g/=max(1e-9,np.linalg.norm(g)); m_=sum(P)/3; g=g if np.dot(g,A(m_[0],0,m_[2]))<0 else -g; lit=.72+.34*max(0,np.dot(g,SUN_))+.08*g[1]
        col=C0+(C1-C0)*t; steep=1-abs(g[1]); col=col+(ROCK-col)*min(1,rock*max(0,t-.35)*2.2*(.4+steep))
        if snow and m_[1]>snowline+high*.1*math.sin(k*1.7+seed)+high*.06*math.sin(k*.37): col=SNOW*(1 if g[1]>.25 else .9)
        col=np.clip(col*lit*(1+.05*math.sin(k*12.9898+t*78.233)),0,1); col=col+(HAZE-col)*haze*max(0,1-max(0,m_[1])/hazetop)**1.5; BV.extend(map(tuple,P)); BC.extend([list(col)]*3); BT.extend([a_,a_+1,a_+2])
    for k in range(n):
        A0,A1=G[k],G[(k+1)%n]
        for j in range(NT):
            t=(T[j]+T[j+1])/2; P=[A0[j],A0[j+1],A1[j+1],A1[j]]
            if j%2: tri([P[0],P[1],P[2]],t,k); tri([P[0],P[2],P[3]],t,k)
            else: tri([P[0],P[1],P[3]],t,k); tri([P[1],P[2],P[3]],t,k)
        for q in range(trees):                                  # firs stand on the crest, and a few lower down
            t_=r.uniform(0,1); lvl=NT if q==0 else int(r.integers(NT-3,NT)); p=A0[lvl]+(A1[lvl]-A0[lvl])*t_; d=A1[lvl]-A0[lvl]; d=d/np.linalg.norm(d)*r.uniform(2.4,4.2); hh=r.uniform(7,13)*(1 if q==0 else .8); col=np.clip(C1*r.uniform(.52,.7),0,1); col=list(col+(HAZE-col)*haze*.7*max(0,1-p[1]/hazetop)**1.5); a_=len(BV)
            BV.extend([tuple(p-d-A(0,1.5,0)),tuple(p+A(0,hh,0)),tuple(p+d-A(0,1.5,0))]); BC.extend([col]*3); BT.extend([a_,a_+1,a_+2])

ridge(930,150,250,220,1,(.40,.44,.42),(.47,.49,.55),1,0,.9,.75,260); ridge(830,85,150,220,2,(.31,.38,.31),(.40,.43,.44),0,0,.6,.75,190); ridge(720,42,62,230,3,(.24,.34,.22),(.22,.31,.24),0,1,.12,.8,110); ridge(610,24,26,260,4,(.22,.32,.17),(.18,.28,.15),0,2,0.,.85,70)      # far: bare rock and snow. Nearer: wooded hills in the green of the camp's own trees

# ==== write ====
def pack(raw): c=zlib.compressobj(9,zlib.DEFLATED,-15); return c.compress(raw)+c.flush()
o=struct.pack('<4si',b'DGC1',len(M)); total=0
with open(os.environ.get('ROOMS','/tmp/camprooms.bin'),'wb') as f:                                    # for tools/enter.cpp
    for m in M: f.write(struct.pack('<12s2if',m.name.encode(),len(m.b),len(m.marks),0.)+np.array(m.b,'<f4').tobytes()+b''.join(struct.pack('<3fi20s',*q[:4],q[4].encode()) for q in m.marks))
def wire(m,a,b,q): m.log(tuple(a),tuple(b),q,METAL if q<.02 else DARK,4,0,ends=q>.02)
for m in M:
    if not m.name.startswith('leaves'):
        bad=hang(m,wire)
        if bad: print('!',m.name,'lanterns in the air at',bad)
        print('%-10s %5d faces moved apart, %5d never seen'%(m.name,*settle(m,(.0,.075))))
for m in M:
    v=np.array(m.v); nn=np.array(m.n); nn/=np.maximum(np.linalg.norm(nn,axis=1),1e-9)[:,None]; u=np.array(m.u); assert len(v)<65000 and np.isfinite(v).all(),(m.name,len(v)); T=(u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int); t=np.array(m.t).reshape(-1,3)
    g=np.isin(T[t[:,0]],[GLOW,WINDOW]) if not m.name.startswith('leaves') else np.zeros(len(t),bool); f=(np.isin(np.array(m.p)[t[:,0]],list(m.few)) if m.few else np.zeros(len(t),bool))&~g; t=np.concatenate([t[~g&~f],t[f],t[g]]).ravel(); glow=int(g.sum()*3)|int(f.sum())<<16; step=max(np.abs(v).max()/32000,.0005)
    q=[np.round(v[:,k]/step).astype(int) for k in range(3)]+[np.round(np.clip(u[:,k],0,1)*65535).astype(int) for k in range(2)]+[t]; raw=b''
    for c in q: d=(np.diff(np.concatenate([[0],c]))&65535).astype('<u2').tobytes(); raw+=d[0::2]+d[1::2]
    raw+=np.round(nn*127).astype('i1').T.tobytes(); b=np.array(m.b,'<f4').reshape(-1,10); raw+=b.tobytes(); z=pack(raw)
    o+=struct.pack('<12s4if2i',m.name.encode(),len(v),len(t),len(b),glow,step,len(raw),len(z))+z+b'\0'*(-len(z)%4); total+=len(v); print('%-10s %6d corners %4d boxes %5d KB'%(m.name,len(v),len(b),len(z)//1024),v.min(0).round(1),v.max(0).round(1))
def table(rows,f): return struct.pack('<i',len(rows))+b''.join(struct.pack(f,*r) for r in rows)
REACH=lambda n:150. if n.startswith(('lamp','rest','shrub')) else 250. if n.startswith(('fence','knoll','supply')) else 330.
o+=b''.join(struct.pack('<f',REACH(m.name)) for m in M)       # from how far away it is there. The mist of this map ends at 300
def flat(V,extra,T): return struct.pack('<2i',len(V),len(T))+np.column_stack([np.array(V),extra]).astype('<f4').tobytes()+np.array(T,'<i4').tobytes()
for places,refills,circles,GV,GU,GC,GT in LAYS:
    o+=table(places,'<i4f')+table(refills,'<4f')+table(circles,'<4f')+table([],'<4f')                # the last one: nothing yet
    gt=np.array(GT).reshape(-1,3); gv=np.array(GV); gm=gv[gt].mean(1); key=[(int(a//80),int(b//80)) for a,b in gm[:,[0,2]]]; parts_=sorted(set(key)); ex=np.column_stack([np.array(GU),np.array(GC)])
    o+=struct.pack('<i',len(parts_))                              # the ways in squares of 80 m
    for k in parts_: t=gt[[q==k for q in key]]; u,inv=np.unique(t.ravel(),return_inverse=True); o+=struct.pack('<2f',(k[0]+.5)*80,(k[1]+.5)*80)+flat(gv[u],ex[u],inv)
o+=flat(BV,np.array(BC),BT)
open(sys.argv[2],'wb').write(o); print('kit:',sorted(((n*len(KIT[k]['t']),n,k) for k,n in USED.items()),reverse=True)[:14]); print(len(M),'models,',total,'corners;',len(places),'things,',len(refills),'refills,',len(circles),'circles;',len(GV),'ground,',len(BV),'mountains;',len(o)//1024,'KB')
if len(sys.argv)>3: places,refills,circles,GV,GU,GC,GT=LAYS[int(sys.argv[3])]
pickle.dump(dict(M=[(m.name,np.array(m.v),np.array(m.u),np.array(m.t),np.array(m.n),np.array(m.b),np.array(m.p),m.marks) for m in M],places=places,refills=refills,circles=circles,GV=np.array(GV),GU=np.array(GU),GC=np.array(GC),GT=np.array(GT),BV=np.array(BV),BC=np.array(BC),BT=np.array(BT),SHE=SHE,LINE=LINE,OUT=OUT),open(os.environ.get('CAMPPKL','/tmp/camp.pkl'),'wb'))
