from core import *
def pol(r,a,y=0.): a=math.radians(a); return np.array([math.sin(a)*r,y,math.cos(a)*r])
def person(s,at,turn,c,up=0.):
    R=yaw(turn); c=np.array(c); sk=np.array([.86,.66,.50])*(.55+.5*s.r.random()); hair=np.array([.22,.15,.10])*(.5+1.6*s.r.random()); h=.9+.15*s.r.random(); at=np.asarray(at,float)
    s.lathe(at,[(.24,0),(.24,.45*h),(.08,.64*h)],5,'cloth',c,R=R); s.lathe(at+[0,.62*h,0],[(.05,0),(.125,.09),(.11,.2),(0,.27)],5,'plain',sk,R=R,cols=[sk,sk,hair])
    for q in(-1,1):
        a=at+R@np.array([q*.15,.57*h,.02]); e=at+R@np.array([q*.27,(.34+(.66 if up>.5 else 0))*h,.14]); n=R@np.array([0,0,.055]); s.quad([a-n,a+n,e+n,e-n][::q],'cloth',[c,c,sk,sk],9); s.quad([a-n,a+n,e+n,e-n][::-q],'cloth',[c,c,sk,sk],9)
def make():
    s=Arena('colosseum',5); B,M,O=read('colosseum'); W=(1.12,1.04,.88); W2=(1.02,.94,.79); D=(.80,.73,.62)
    # sand, with a paved edge
    n=40
    for r0,r1 in((0,5),(5,10),(10,15),(15,20),(20,25.6)):
        for k in range(n):
            a,b=k*9,(k+1)*9; p=np.array([pol(r0,a),pol(r0,b),pol(r1,b),pol(r1,a)]); s.flat(p,'sand',(1.02,.96,.88),1.5)
    s.ring([(25.6,.0),(25.6,.05)],40,'wall',D); s.ring([(25.6,.05),(28.6,.05)],40,'cobble',(1.05,.98,.84),cell=1.5)
    # the wall around it: 20 sides, every other one with a gate
    for a in range(20):
        t=a*18; R=yaw(t+180); c=pol(28.58,t); w=4.56; gate=a%2==0 and a%5!=0
        s.box(c+R@[0,2.5,-.3],(w,2.5,.3),R,'wall',W,0,1.2,skip='-z+y'); s.box(c+R@[0,.28,.06],(w+.03,.28,.14),R,'wall',D,.05,2.); s.box(c+R@[0,4.78,.04],(w+.04,.22,.18),R,'wall',(1.2,1.12,.96),.05,2.); s.box(c+R@[0,4.46,0],(w+.03,.10,.10),R,'wall',W2,.03,2.)
        for q in(-1,): s.box(c+R@[q*w,2.5,.10],(.36,2.28,.20),R@yaw(9*-q),'wall',(1.16,1.08,.92),.05,1.5); s.box(c+R@[q*w,.5,.14],(.46,.5,.26),R@yaw(9*-q),'wall',D,.05,2.); s.box(c+R@[q*w,4.62,.14],(.48,.2,.30),R@yaw(9*-q),'wall',W,.05,2.)
        if gate: s.arch(c+R@[0,0,.0],2.5,3.7,.20,R,'wall',(1.18,1.10,.95),.42,11); s.bars(c+R@[0,0,.13],2.5,3.7,R,.28,(.55,.55,.62)); [s.torch(c+R@[q*2.35,1.2,.30],t+180,5.) for q in(-1,1)]
        elif a%5: s.banner(c+R@[0,4.3,.2],1.9,3.1,'B5302E' if a<10 else '2F5FC0','E9B93A',R,'disc' if a%2 else 'cross')
        else:
            col='C8352F' if t<180 else '2F63CC'; s.banner(c+R@[0,4.3,.22],3.,3.5,col,'F0C244',R,'cross')
    # rows of seats with stairs, people, and an arcade on top
    r,y=29.2,5.; steps=[(28.58,5.)]; rows=[]
    s.ring([(28.45,5.0),(29.7,5.0)],40,'wall',(1.1,1.02,.88)); s.ring([(29.25,5.0),(29.25,5.75)],40,'wall',W); s.ring([(29.25,5.75),(29.5,5.75)],40,'plain',(1.02,.93,.78)); s.ring([(29.5,5.75),(29.5,5.0)],40,'wall',W2)
    r,y=30.4,5.; 
    for k in range(7): s.ring([(r,y),(r,y+.62),(r+1.15,y+.62)],40,'plain',cols=[(.72,.65,.53),(.98,.90,.75) if k%2 else (.93,.85,.70)],cell=3.); rows.append((r+.55,y+.62)); r+=1.15; y+=.62
    s.ring([(29.5,5.0),(30.4,5.0)],40,'cobble',(1,.94,.82))
    for a in range(10):
        t=a*36+9
        for k in range(7):
            for j in range(2): c=pol(30.4+1.15*k+.30+.56*j-.28,t,5.+.62*k+.31*(j)+.155); s.box(c+[0,0,0],(.72,.165,.30),yaw(t),'wall',(1.12,1.04,.9),.02,9,skip='-y')
    togas=[rgb(x) for x in('E9E2D0','D8CDB2','B5443A','3F63A8','C99A3B','7B8F4B','8A5A8C','D0C6B8','A8623A','EFEAE0','5A7F9A')]
    for k,(rr,yy) in enumerate(rows):
        m=int(rr*6.28/.95)
        for i in range(m):
            t=i*360/m+s.r.normal(0,.3)
            if abs((t-9+18)%36-18)<1.9 or s.r.random()>.33 or k==6: continue
            person(s,pol(rr-.12,t,yy-.02),t+180,togas[int(s.r.random()*11)]*(.75+.3*s.r.random()),s.r.random()*.7)
    R0=r; s.ring([(R0,y),(R0+3.6,y)],40,'cobble',(1,.94,.82)); s.ring([(R0+3.6,y),(R0+3.6,y+5.6)],40,'wall',(.9,.8,.66),cell=3)
    for a in range(40):
        t=a*9; R=yaw(t+180); s.column(pol(R0+.5,t,y),3.7,.26,'wall',(1.15,1.07,.92),8,False)
        c0,c1=pol(R0+.5,t,0),pol(R0+.5,t+9,0); mid=(c0+c1)/2; wd=np.linalg.norm(c1-c0); Rm=yaw(t+4.5+180); rad=wd/2-.34
        for i in range(8):                                     # round heads between the columns
            f=lambda q,o:mid+Rm@[math.cos(q)*o,0,0]+[0,y+3.7+math.sin(q)*o*.72,0]; a0,a1=math.pi*i/8,math.pi*(i+1)/8; z=Rm@[0,0,.28]; tp=lambda q:mid+Rm@[math.cos(q)*wd/2,0,0]+[0,y+5.35,0]; A,B_=f(a0,rad),f(a1,rad)
            s.quad([A+z,np.r_[tp(a0)]+z,tp(a1)+z,B_+z],'wall',W,9); s.quad([A-z,A+z,B_+z,B_-z],'wall',W2,9)
        s.box(mid+[0,y+5.55,0],(wd/2+.05,.2,.5),Rm,'wall',(1.2,1.12,.96),.05,9); s.box(mid+[0,y+6.0,0],(wd/2+.03,.28,.36),Rm,'wall',W,.04,9)
        if a%4==2: s.flag(pol(R0+.5,t,y+6.2),1.9,1.0,'C8352F' if a<20 else '2F63CC','F0C244',t+70,3.2)
    s.ring([(R0,y+5.75),(R0+3.6,y+5.75)],40,'wall',W); s.ring([(R0+.1,y+5.3),(R0+3.6,y+5.3)],40,'board',(.7,.6,.5),down=True)
    # the outside
    O_=R0+4.1; s.ring([(O_,-.4),(O_,y+5.8)],60,'wall',W,cell=4.,out=True); s.ring([(O_,y+.4),(O_+.3,y+.5),(O_+.3,y+1.),(O_,y+1.1)],60,'wall',W2,out=True)
    # columns, one of them broken, and ivy
    for a in range(8):
        t=a*45+22.5; c=pol(17,t); s.column(c,7.45,.80,'wall',(1.17,1.09,.94),16)
        R=yaw(t+180); col='C8352F' if c[0]>0 else '2F63CC'; s.banner(c+R@[0,6.3,.90],1.0,2.7,col,'F0C244',R,'stripe',pole=True)
    # the hill in the middle
    for t in(0,45): s.box((0,.5,0),(4.4,.5,4.4),yaw(t),'wall',(1.18,1.1,.95) if t else W,.05,1.2,skip='-y',topmat='cobble',toptint=(1.15,1.08,.94))
    for k in range(32):
        a0,a1=k*11.25,(k+1)*11.25; 
        for r0,r1,cc,yy in((0,1.3,(.95,.72,.25),1.045),(1.3,2.,(.80,.20,.16),1.045),(2.,3.3,(1.05,.98,.84),1.04),(3.3,3.75,(.95,.72,.25),1.045)):
            p=np.array([pol(r0,a0,yy),pol(r0,a1,yy),pol(r1,a1,yy),pol(r1,a0,yy)]); s.flat(p,'plain',cc,9)
    for b in B:
        if b.c=='B59C70' and abs(b.turn[0])+abs(b.turn[2])>0 and b.half[1]<.15: s.box(b.at,b.half,b.R,'wall',W,.03,1.,skip='-y',topmat='cobble',toptint=(1.1,1.02,.88)); [s.box(b.at+b.R@[q*1.5,.06,0],(.13,.18,2.1),b.R,'wall',(1.2,1.1,.95),.03,9) for q in(-1,1)]
        if b.c=='9A8F7A': s.box(b.at,b.half*[1.0,1.,1.0],b.R,'wall',(1.08,1.,.86),.09,.8,skip='-y'); [s.rock(b.at+b.R@[s.r.normal(0,.9)*b.half[0]*1.3,-b.half[1]+.08,(1 if s.r.random()<.5 else -1)*b.half[2]*1.25],.16+.14*s.r.random(),(1.1,1.,.84),sub=0,mat='plain') for _ in range(5)]
        if b.c=='AFA48E': s.box(b.at,b.half,b.R,'wall',(1.2,1.12,.96),.08,.8)
    for q,c in((1,(.80,.17,.14)),(-1,(.16,.36,.80))):          # where each side starts
        s.rect(q*21.8,q*26.2,-5,5,.022,'cloth',c,1.); [s.rect(q*a,q*c_,b0,d,.03,'cloth',(.95,.72,.26),2.) for a,c_,b0,d in((22.,22.15,-4.8,4.8),(25.85,26.,-4.8,4.8),(22.,26.,4.65,4.8),(22.,26.,-4.8,-4.65))]
        for z in(-6.2,6.2): s.kit('rack',(q*27.6,0.05,z),-90*q,.9); 
        for z in(-3.2,): s.barrel((q*27.5,.05,z),.9,40*z); 
    for k in range(46): a=s.r.random()*360; r_=s.r.uniform(8,27); s.rock(pol(r_,a,.02),.05+.10*s.r.random()**2,(1.1,1.,.82),sub=0,mat='plain')
    s.land(O_+.1,O_+.1,20.,'grass',(1.,1.,.85),3.,4,round_=True); s.woods(O_,O_,18,5,16,7,12,tint=(.95,1.,.75))
    dome(s,(.16,.40,.84),(.90,.92,.96),(.72,.80,.90),clouds=10)
    return s,dict(sun=(.5,.72,-.38),sunc=(2.1,1.9,1.5),sky=(.52,.62,.82),low=(.62,.58,.5))
VIEWS=[((-21,1.7,3),(6,2.6,-2)),((10,1.7,-22),(-6,4,12)),((0,2.7,0),(20,4,12)),((-70,40,-70),(0,0,0))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_colosseum.jpg')
