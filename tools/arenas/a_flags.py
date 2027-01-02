from field import *
def make():
    """A meadow in autumn with two small stone castles and a stone bridge."""
    s=Arena('flags',11); B,M,O=read('flags'); free=blocked(B); W=(1.05,1.0,.92); W2=(1.18,1.12,1.02)
    s.rect(-38,38,-24,24,0,'field',(1.1,1.03,.85),1.4)
    # a low wall of field stones all around, with a walk of beams above it
    for sd in range(4):
        L=(38 if sd%2==0 else 24)*2; d=(24 if sd%2==0 else 38); R=yaw(sd*90+180); m=int(round(L/6)); f=lambda x,y,z:R@[x,y,-z-d]
        s.box(R@[0,1.7,-d-.3],(L/2+.4,1.7,.3),R,'cobble',(1.0,.96,.90),0,1.5,skip='-y-z'); s.box(R@[0,3.45,-d-.3],(L/2+.4,.1,.42),R,'wall',W2,.05,3.); s.box(R@[0,.2,-d+.05],(L/2,.2,.12),R,'wall',W,.05,3.)
        for k in range(m+1):
            x=-L/2+L*k/m; s.box(R@[x,1.95,-d-.1],(.42,1.95,.42),R,'wall',W2,.05,1.5,skip='-y'); s.box(R@[x,4.,-d-.1],(.54,.14,.54),R,'wall',W,.05,9)
            if k%2==0: s.ball(R@[x,4.42,-d-.1],.33,'plain',(.84,.78,.68),1,0.)
            elif k<m: s.tube(R@[x,4.1,-d-.1],R@[x,5.7,-d-.1],.05,None,6,'iron'); s.kit('lantern',R@[x,5.9,-d-.1],0,1.2)
    drums(s,B); trees=[]
    for b in B:
        h=b.half; red=b.at[0]>0; col=rgb(b.c) if b.c[0] not in '@n' else None
        if b.c=='none' or b.name!='-' or b.c in('@p_ground','@p_fence','F2F4F8','E2D2AE','8E2422','1D4488'): continue
        side=1 if red else -1
        if b.c=='C9B48C' and h[1]>.4: s.box(b.at,h,b.R,'wall',W,.06,1.,skip='-y',topmat='cobble',toptint=(1.1,1.04,.95)); [s.box(b.at+b.R@[q*(h[0]-.0),h[1]-.08,0],(.09,.1,h[2]+.06),b.R,'wall',W2,.03,2.) for q in(-1,1)]; [s.box(b.at+b.R@[0,h[1]-.08,q*h[2]],(h[0]+.06,.1,.09),b.R,'wall',W2,.03,2.) for q in(-1,1)]
        elif b.c=='B59C70' and abs(b.turn[0])+abs(b.turn[2])>2: s.box(b.at,h,b.R,'wall',W,.03,1.,skip='-y',topmat='cobble',toptint=(1.05,1.,.9))
        elif b.c=='B59C70': s.box(b.at,h,b.R,'wall',W,.04,1.,topmat='cobble',toptint=(1.1,1.04,.95))
        elif b.c=='8A7450' and h[1]>2: 
            s.tube(b.at-[0,h[1],0],b.at+[0,h[1]-.1,0],.60,.52,12,'wall',W2,cap=False); at=b.at+[0,h[1]-.1,0]; s.lathe(at,[(.5,-.25),(.74,0),(.74,.42)],12,'wall',W); 
            for k in range(6): a=k*math.pi/3; s.box(at+[math.cos(a)*.66,.55,math.sin(a)*.66],(.10,.16,.15),yaw(-math.degrees(a)),'wall',W2,.02,9)
            s.lathe(at+[0,.95,0],[(.92,0),(.48,.75),(.0,1.75)],12,'tiles_red' if red else 'tiles_blue',(1.15,1.05,1.)if red else (1.05,1.1,1.35)); s.ring; [s.tube(at+[math.cos(a)*.6,.4,math.sin(a)*.6],at+[math.cos(a)*.62,1.05,math.sin(a)*.62],.05,None,5,'beam') for a in np.arange(5)*1.257]
            s.ball(at+[0,2.75,0],.09,'plain',rgb('FFC83D'),1,0.)
        elif b.c=='8A7450' and b.at[1]>1.5: s.box(b.at,h,b.R,'beam')if abs(b.at[2])>23 else None
        elif b.c=='8A7450': s.box(b.at,h*[1.15,1,1.15],b.R,'wall',W2,.05,1.5,skip='-y')
        elif b.c in('D63C3A','306CD6'):
            if b.at[1]<1.1 and h[0]>1: c=col; s.tube(b.at-[0,.03,0],b.at+[0,.06,0],1.6,None,24,'wall',W2,cell=9); s.tube(b.at,b.at+[0,.075,0],1.35,None,24,'plain',c,cell=9); s.tube(b.at,b.at+[0,.085,0],.95,None,24,'plain',(.95,.92,.84),cell=9); s.lathe(b.at+[0,.05,0],[(.5,.0),(.46,.2),(.3,.26),(.0,.26)],14,'wall',W2)
            elif h[1]<.1: s.box(b.at,h+[.02,.02,.0],b.R,'wall',W2,.03,2.) if 'x' else 0
        elif b.c=='@p_wood':
            thin=min(h[0],h[2])<.3
            if not thin: s.crate(b.at,h,b.R,(1.1,1.05,1.),kind=int(s.r.random()*2)); continue
            fort=abs(b.at[0])>26 and b.at[1]>1.2 and h[1]<2 and abs(b.at[2])<7; th=0 if h[0]<h[2] else 2; lo=2-th
            s.box(b.at,h,b.R,'wall' if fort or h[1]<.9 else 'cobble',W,.04,1.,skip='-y'if b.at[1]-h[1]<.1 else '')
            n=max(2,int(h[lo]*2/.9)) if b.at[1]>1.2 else 0                # battlements
            for k in range(n):
                if k%2: continue
                c=np.zeros(3); c[lo]=-h[lo]+h[lo]*2*(k+.5)/n; c[1]=h[1]+.13; hh=np.array([h[th]*1.05]*3); hh[lo]=h[lo]/n; hh[1]=.15; s.box(b.at+b.R@c,hh,b.R,'wall',W2,.03,9)
            if not n: c=np.array([0,h[1]+.04,0.]); hh=h.copy(); hh[1]=.06; hh[th]+=.05; s.box(b.at+b.R@c,hh,b.R,'wall',W2,.03,2.)
            if h[1]>1.1 and not fort: 
                for q in(-1,1): R=b.R@(yaw(90*q) if th==0 else yaw(0 if q>0 else 180)); cc=np.zeros(3); cc[th]=q*(h[th]+.04); cc[1]=h[1]-.35; s.banner(b.at+b.R@cc,1.5,1.45,'C8352F' if red else '2F63CC','F0C244',R,'cross') if h[lo]>2.5 else None
        elif b.c in('7C828E','68707C') and b.solid: s.rock(b.at-[0,.05,0],1.,(1.0,.90,.76),(h[0]*1.12,h[1]*1.25,h[2]*1.12))
        elif b.c=='949AA6': s.rock(b.at,1.,(1.08,.97,.82),(h[0]*1.1,h[1]*1.1,h[2]*1.1))
        elif b.c=='141824': board(s,b)
        elif b.c=='C9B48C': s.wood(b.at,h+[.1,.04,.05],b.R,'beam',(1.3,1.1,.8),'x')
        elif b.c=='E8EAF0': pass
        else: print('?',b)
    for x in(-4.6,4.6):
        for q in(-1,1): s.tube((x,3.4,24.12*q),(x,11.9,24.15*q),.13,None,8,'beam')
    for k in range(25): z=-23.2+k*1.93; s.rect(-.09,.09,z,z+1.1,.014,'plain',(.95,.94,.88),9)
    for q,c in((1,'C8352F'),(-1,'2F63CC')):
        for z in(3.6,0,-3.6): s.banner((q*35.2,3.7,z),2.1,2.2,c,'F0C244',yaw(-90*q),'cross' if z==0 else 'disc')
        for z in(-5.7,5.7): s.flag((q*35.4,6.9,q*z),1.8,.95,c,'F0C244',20,2.2)
        for x,z in((33.6,4.6),(33.5,-4.7)): s.barrel((q*x,1.02,q*z),.8,x*20)
        s.kit('rack',(q*34.95,1.02,2.6),-90*q,.75); s.kit('chest',(q*34.6,1.02,-2.7),-90*q,1.)
        for x in(28.,34.5):
            for z in(-5.35,5.35): s.torch((q*x,1.,z),0,5.,.9) if x<30 else None
        # hay and carts at the fence
        for x,z in((36.6,20.),(20.,-22.8),(6.,22.9)): s.barrel((q*x,0,q*z),.95,x*9); s.barrel((q*(x+.9),0,q*(z+.25)),.85,x*33); s.kit('sack',(q*(x-.8),0,q*z),x*50,1.1)
    for z in(-3.35,3.35): s.box((0,1.16,z*.93),(2.45,1.05,.10),I3,'wall',W,0,1.2) if 0 else None
    for q in(-1,1):                                            # the arch of the bridge and its railing
        for i in range(12):
            a0,a1=math.pi*i/12,math.pi*(i+1)/12; f=lambda a,r,z:np.array([math.cos(a)*r,.9+math.sin(a)*(1.22 if r<2.5 else 1.5),z]); z0,z1=q*3.18,q*2.7; p=np.array([f(a0,2.35,z0),f(a0,2.85,z0),f(a1,2.85,z0),f(a1,2.35,z0)]); p=p if q<0 else p[::-1]; s.quad(p[::-1] if q<0 and 0 else p,'wall',W2,9)
            if 0: pass
    grass(s,800,37.5,23.5,lambda x,z:free(x,z) or abs(x)<.3,(1.15,1.02,.72)); cols=[(.95,.80,.35),(.95,.55,.28),(.80,.35,.25)]
    for _ in range(420):                                       # fallen leaves
        x,z=s.r.uniform(-37,37),s.r.uniform(-23,23)
        if free(x,z): continue
        a=s.r.random()*6.28; r=.05+.05*s.r.random(); d=np.array([math.cos(a)*r,0,math.sin(a)*r]); e=np.array([-d[2],0,d[0]])*.55; o=np.array([x,.02+.01*s.r.random(),z]); s.flat([o-d,o-e,o+d,o+e],'plain',np.array(cols[int(s.r.random()*3)])*(.7+.5*s.r.random()),9)
    s.land(38.7,24.7,26.,'grass',(1.15,1.02,.72),6.,21)
    for k,(t,n) in enumerate((((1.75,1.15,.42),15),((1.9,.85,.40),13),((1.5,1.2,.55),12))): s.woods(38.7,24.7,n,4,20,8,14,('oak',) if k<2 else('oak','pine'),tint=np.array(t)*.80)
    dome(s,(.26,.46,.82),(1.,.88,.70),(.80,.74,.70),clouds=11,cloudc=(1.,.93,.84))
    return s,dict(sun=(-.55,.55,-.45),sunc=(2.3,1.75,1.2),sky=(.52,.60,.80),low=(.60,.52,.40))
VIEWS=[((28,2.8,2),(0,1.5,-3)),((-12,1.7,16),(8,2.,-4)),((18,1.7,4),(31,2.5,-1)),((-60,42,-58),(0,0,0))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_flags.jpg')
