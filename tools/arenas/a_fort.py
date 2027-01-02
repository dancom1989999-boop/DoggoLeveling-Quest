from field import *
def cactus(s,at,h=2.4):
    at=np.asarray(at,float); c=(.45,.66,.34); s.tube(at-[0,.1,0],at+[0,h,0],.2,.17,9,'cloth',c,cap=False,bump=.07); s.ball(at+[0,h,0],.175,'cloth',c,1,0.); a=s.r.random()*6.28
    for k in range(2): d=np.array([math.cos(a+k*2.9),0,math.sin(a+k*2.9)]); y=h*(.38+.2*k); e=at+[0,y,0]+d*.55; s.tube(at+[0,y,0],e,.12,.12,7,'cloth',c,cap=False); s.ball(e,.125,'cloth',c,1,0.); s.tube(e,e+[0,h*.34,0],.12,.11,7,'cloth',c,cap=False); s.ball(e+[0,h*.34,0],.115,'cloth',c,1,0.)
def mesa(s,at,r,h,seed):
    r_=np.random.default_rng(seed); n=18; an=np.arange(n+1)*2*math.pi/n; w=1+.12*np.sin(an*2+r_.random()*6)+.09*np.sin(an*5+r_.random()*6)+.05*r_.normal(size=n+1); w[-1]=w[0]; prof=[(1.45,-.12),(1.18,.10),(1.02,.30),(.99,.52),(.90,.55),(.88,.80),(.80,.83),(.78,1.)]; cols=[(1.15,.66,.42),(1.05,.56,.36),(1.2,.70,.44),(.95,.50,.34),(1.25,.78,.50),(1.05,.58,.37),(1.2,.74,.47)]; at=np.asarray(at,float); P=np.array([[[math.cos(a)*r*q*ww,y*h,math.sin(a)*r*q*ww] for a,ww in zip(an,w)] for q,y in prof])
    for i in range(len(prof)-1):
        for k in range(n):
            p=np.array([P[i,k+1],P[i,k],P[i+1,k],P[i+1,k+1]]); u=np.array([[k+1,0],[k,0],[k,1],[k+1,1]])*[r*.35/3.2,np.linalg.norm(P[i+1,k]-P[i,k])/3.2]+[0,i*.37]; s.quad(at+p,'rock',cols[i],9,u)
    for k in range(n): s.flat(at+np.array([[0,h*1.03,0],P[-1,k],P[-1,k+1],P[-1,k+1]]),'sand',(1.1,.80,.58),9)
def make():
    """A frontier fort in red desert: adobe, trunks, sandbags."""
    s=Arena('fort',13); B,M,O=read('fort'); free=blocked(B); AD=(1.0,.80,.60); AD2=(1.12,.92,.70); SA=(1.10,.86,.64)
    s.rect(-40,40,-26,26,0,'sand',SA,1.4); palisade(s,40,26,4.4,8.,(1.5,1.28,1.05),ropes=False)
    def adobe(at,h,R=I3,top=True,beams=None):
        s.box(at,h,R,'plain',AD,.10,1.,skip='-y'); th=0 if h[0]<h[2] else 2; lo=2-th
        if top: hh=h.copy(); hh[1]=.09; hh[th]+=.05; s.box(at+R@[0,h[1]+.02,0],hh,R,'plain',AD2,.06,1.5)
        for q in(-1,1):                                         # patches where the bricks show, and ends of beams
            for _ in range(int(h[lo]*.7)):
                c=np.zeros(3); c[lo]=s.r.uniform(-.8,.8)*h[lo]; c[1]=s.r.uniform(-.8,.5)*h[1]; c[th]=q*(h[th]+.004); n=9; a=np.arange(n)*6.283/n; r=(.22+.3*s.r.random())*(.7+.5*s.r.random(n)); V=[]
                for x,y in zip(a,r): v=c.copy(); v[lo]=np.clip(c[lo]+math.cos(x)*y*1.3,-h[lo]+.05,h[lo]-.05); v[1]=np.clip(c[1]+math.sin(x)*y*.8,-h[1],h[1]-.12); V.append(v)
                for i in range(n):
                    p=np.array([c,V[i],V[(i+1)%n],V[(i+1)%n]]); nn=np.cross(p[1]-p[0],p[2]-p[0])[th]*q; p=p if nn>0 else p[[0,2,1,1]]; s.quad(at+p@R.T,'brick',(1.1,.85,.65),9,np.c_[p[:,lo],p[:,1]]/1.5)
            if h[1]>1.2:
                for x in np.arange(-h[lo]+.6,h[lo]-.3,1.15): a=np.zeros(3); a[lo]=x; a[1]=h[1]-.42; a[th]=q*h[th]; b=a.copy(); b[th]+=q*.28; s.tube(at+R@a,at+R@b,.085,None,7,'grain',(.8,.7,.6),cell=9)
    for b in B:
        h=b.half; red=b.at[0]>0; side=1 if red else -1
        if b.c=='none' or b.c in('@p_ground','@p_fence','E2D2AE'): continue
        if b.c=='C9B48C': adobe(b.at,h,b.R)
        elif b.c=='7C828E': s.sandbags(b.at,h[[2,1,0]],90 if h[0]<h[2] else 0,(1.0,.84,.60))
        elif b.c=='8A7450' and abs(b.at[0])<.1: s.sandbags(b.at,h if h[0]>h[2] else h[[2,1,0]],0 if h[0]>h[2] else 90,(1.0,.84,.60))
        elif b.c=='8A7450': log_post(s,b,min(h[0],h[2])*.9,(1.4,1.2,1.0))
        elif b.c=='B59C70': deck(s,b,(1.25,1.1,.95))
        elif b.c=='@p_wood': boardwall(s,b,(1.25,1.1,.95),posts=(.95,.8,.68),rag=.06)
        elif b.c=='@p_crate': s.crate(b.at,h,b.R,(1.3,1.15,1.),(1.05,.9,.8),kind=int(s.r.random()*2))
        elif b.c in('D63C3A','306CD6'):
            c=rgb(b.c)
            if h[0]>1 and h[2]>5: s.rect(b.at[0]-h[0],b.at[0]+h[0],b.at[2]-h[2],b.at[2]+h[2],.03,'cloth',c*.95,1.); [s.rect(b.at[0]-h[0]+.12,b.at[0]+h[0]-.12,z-.1,z+.1,.036,'cloth',(1.,.88,.62),9) for z in np.arange(-10.4,10.6,1.3)]
            else: s.box(b.at,h+[.01,.01,.0],b.R,'plain',c,.02,2.) if h[2]<10 else None
        else: print('?',b)
    for q,c in((1,'C8352F'),(-1,'2F63CC')):
        for z in(-9.5,9.5): s.banner((q*26.7,2.75,z),2.4,2.2,c,'F4E6C8',yaw(-90*q),'disc' if z*q>0 else 'cross')
        s.flag((q*27,3.3,13.6),1.9,1.,c,'F4E6C8',25,3.2); s.flag((q*27,3.3,-13.6),1.9,1.,c,'F4E6C8',5,3.2)
        for z in(-5.1,5.1): s.tube((q*27,0,z),(q*27,4.7,z),.19,.16,8,'beam',(1.4,1.2,1.))
        s.beam((q*27,4.5,-5.9),(q*27,4.5,5.9),.14,.14,tint=(1.4,1.2,1.)); s.planks((q*27,4.05,0),(.05,.34,2.2),I3,'grain',(1.2,1.05,.9),'z','y',.23); [s.tube((q*27,4.4,z),(q*27,4.38,z*.99),.03,None,5,'straw') for z in(-1.8,1.8)]
        for z in(-12,12):                                       # cloth roofs over the two stands
            zz=q*z; 
            for x in(-2.3,2.3):
                for d in(-2.3,2.3): s.tube((q*32+x,1.6,zz+d),(q*32+x,3.9+(.5 if d*zz>0 else 0),zz+d),.06,None,6,'beam',(1.4,1.2,1.))
            G=[[np.array([q*32+x,3.92+.55*((t+1)/2 if zz>0 else (1-t)/2)-.22*math.cos(x/2.5*1.57)*math.cos(t*1.57),zz+2.45*t]) for x in np.linspace(-2.5,2.5,6)] for t in np.linspace(-1,1,6)]; cc=[[(np.array(rgb(c)) if j%2 else np.array([1.,.92,.74])) for j in range(6)] for i in range(6)]; cc=np.array(cc); s.sheet(G,'cloth',cols=cc,tile=2.)
        for x,z in((38.6,-22),(38.9,-21),(38.7,21.5)): s.barrel((q*x,0,q*z),.95,x*30)
        s.kit('sack',(q*38.5,0,q*23),20,1.2); s.kit('sack',(q*37.8,0,q*23.3),80,1.1); s.kit('wheel',(q*38.9,.85,q*5),0,.85,R=euler(0,0,78*q))
        for x,z in((34,24.6),(17.5,24.6),(6,-24.7),(38.9,-16),(28,-24.8)): cactus(s,(q*x,0,q*z),1.6+1.3*s.r.random())
    # the tower gets a roof and a big flag
    for x in(-3.05,3.05):
        for z in(-3.05,3.05): s.tube((x,2.7,z),(x,6.3,z),.16,.13,8,'beam',(1.4,1.2,1.))
    for i in range(4):
        R=yaw(i*90); a=R@[-3.7,6.1,3.7]; b=R@[3.7,6.1,3.7]; t=np.array([0,8.0,0])
        for k in range(12): u0,u1=k/12,(k+1)/12; p0,p1=a+(b-a)*u0,a+(b-a)*u1; v=.97; q0,q1=p0+(t-p0)*v,p1+(t-p1)*v; tt=np.array([1.25,1.08,.9])*(.8+.4*s.r.random()); s.quad([p0,p1,q1,q0],'straw',tt,1.2); s.quad([p1,p0,q0,q1],'straw',tt*.6,2.)
    s.tube((0,7.9,0),(0,10.4,0),.05,None,6,'beam'); s.flag((0,8.,0),2.2,1.2,'E8B23A','F4E6C8',40,3.)
    for _ in range(90):
        x,z=s.r.uniform(-39,39),s.r.uniform(-25,25)
        if not free(x,z): s.rock((x,0,z),.07+.17*s.r.random()**2,(1.25,.88,.62),sub=0,mat='plain')
    grass(s,220,39,25,free,(1.5,1.1,.62),.42)
    s.land(40.5,26.5,30.,'sand',(1.1,.80,.58),3.,31,rocktint=(1.05,.62,.42))
    for k,(a,d,r,h) in enumerate(((20,22,8,17),(75,20,6,11),(130,23,9,21),(165,18,5,9),(215,22,8,15),(262,20,6,12),(300,23,9,19),(340,19,5,10))): x,z=math.cos(math.radians(a)),math.sin(math.radians(a)); m=max(abs(x)/40.5,abs(z)/26.5); mesa(s,(x/m+x*d*.75,-1.5,z/m+z*d*.75),r*.8,h,k)
    for _ in range(26): a=s.r.random()*6.28; x,z=math.cos(a),math.sin(a); m=max(abs(x)/40.5,abs(z)/26.5); w=(x/m+x*(3+8*s.r.random()),z/m+z*(3+8*s.r.random())); cactus(s,(w[0],s.height(*w)-.1,w[1]),2.5+2.5*s.r.random())
    dome(s,(.20,.42,.78),(1.,.80,.56),(.92,.66,.44),clouds=9,cloudc=(1.,.86,.70))
    return s,dict(sun=(-.60,.62,.40),sunc=(2.4,1.95,1.4),sky=(.50,.60,.82),low=(.72,.55,.38))
VIEWS=[((36,1.7,8),(18,1.6,-3)),((-14,1.7,14),(2,2.6,-2)),((0,4.3,1),(30,1,4)),((-64,44,62),(0,0,0))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_fort.jpg')
