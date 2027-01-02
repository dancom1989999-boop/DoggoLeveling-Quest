from a_gym import *
def make(n=1):
    """The sports hall: 1 football, 2 volleyball, 3 bowling."""
    s=Arena('hall%d'%n,30+n); B,M,O=read('hall'); WH=(.96,.96,.94); R_=(.84,.20,.16); BL=(.18,.38,.84); mine=[b for b in B if b.sec==n]
    if n==1:
        for k in range(16): s.rect(-32+4*k,-28+4*k,-21,21,0,'grass',(1.0,1.12,.90) if k%2 else (.80,.94,.72),1.4)
        shell(s,32,21,12,(.98,1.,1.),(.24,.62,.36),free=(0,))
        for a,b in(((-25,-13),(25,-13)),((-25,13),(25,13)),((-25,-13),(-25,13)),((25,-13),(25,13)),((0,-13),(0,13))): line(s,a,b,.11,y=.015)
        arc(s,(0,0),4,0,360,.11,y=.015); disc(s,(0,0),.22,WH,.016)
        for q,c in((1,R_),(-1,BL)):
            [line(s,a,b,.11,y=.015) for a,b in(((q*21,-6),(q*21,6)),((q*21,6),(q*25,6)),((q*21,-6),(q*25,-6)))]; disc(s,(q*18.5,0),.16,WH,.016); arc(s,(q*21,0),2.4,90 if q>0 else -90,270 if q>0 else 90,.11,y=.015); [arc(s,(q*25,z),1.,(90 if z<0 else 180) if q>0 else (0 if z<0 else -90),(180 if z<0 else 270) if q>0 else (90 if z<0 else 0),.11,y=.015) for z in(-13,13)]
            for z in(-3.6,3.6): s.tube((q*25,0,z),(q*25,2.56,z),.085,None,10,'plain',WH,cell=9); s.tube((q*25,2.5,z),(q*26.9,2.45,z),.04,None,6,'plain',(.8,.82,.86),cell=9); s.tube((q*26.9,2.45,z),(q*26.95,0,z),.04,None,6,'plain',(.8,.82,.86),cell=9)
            s.tube((q*25,2.5,-3.68),(q*25,2.5,3.68),.085,None,10,'plain',WH,cell=9); s.tube((q*26.9,2.45,-3.6),(q*26.9,2.45,3.6),.04,None,6,'plain',(.8,.82,.86),cell=9); s.tube((q*26.95,.04,-3.6),(q*26.95,.04,3.6),.04,None,6,'plain',(.8,.82,.86),cell=9)
            net=(.93,.95,.98)                                   # the net: thin strings at the back, the top and the sides
            for z in np.arange(-3.6,3.61,.3): s.tube((q*26.92,0,z),(q*26.9,2.45,z),.008,None,3,'plain',net,cap=False,cell=9); s.tube((q*25.05,2.52,z),(q*26.9,2.45,z),.008,None,3,'plain',net,cap=False,cell=9)
            for y in np.arange(.3,2.4,.3): s.tube((q*26.91,y,-3.6),(q*26.91,y,3.6),.008,None,3,'plain',net,cap=False,cell=9); [s.tube((q*25.05,y,z),(q*26.91,y,z),.008,None,3,'plain',net,cap=False,cell=9) for z in(-3.66,3.66)]
            for x in np.arange(25.3,26.9,.3): s.tube((q*x,2.5,-3.6),(q*x,2.5,3.6),.008,None,3,'plain',net,cap=False,cell=9); [s.tube((q*x,0,z),(q*x,2.5,z),.008,None,3,'plain',net,cap=False,cell=9) for z in(-3.66,3.66)]
            for zz in(9,-9):                                    # boards along the ends, with stripes
                s.box((q*28.5,1.,zz),(.10,1.,9.5),I3,'plain',c,.02,1.5,skip='-y'); s.box((q*28.5,2.03,zz),(.14,.05,9.5),I3,'steel',(.9,.92,.95),.02,4.)
                for z in np.arange(-8.5,9,2.1): p=np.array([(q*28.39,.35,zz+z),(q*28.39,.35,zz+z+.7),(q*28.39,1.65,zz+z+1.3),(q*28.39,1.65,zz+z+.6)]); s.quad(p if q<0 and 0 else (p[::-1] if np.cross(p[1]-p[0],p[3]-p[0])[0]*q>0 else p),'plain',WH,9)
    else:
        s.rect(-32,32,-21,21,0,'parquet' if n==2 else 'panel',(1.02,1.,.96) if n==2 else (.26,.28,.38),1.3)
        shell(s,32,21,12,(1.02,1.,.94) if n==2 else (.42,.40,.58),(.20,.46,.80) if n==2 else (.95,.35,.70),free=(0,),windows=n==2,lamps=(1.,.96,.88) if n==2 else (.85,.70,1.),power=34. if n==2 else 15.)
    if n==2:
        s.rect(-12,12,-7.2,7.2,.004,'plain',(.22,.42,.62),1.2); s.rect(-9,9,-4.5,4.5,.007,'plain',(.93,.55,.24),1.2)
        for a,b in(((-9,-4.5),(9,-4.5)),((-9,4.5),(9,4.5)),((-9,-4.5),(-9,4.5)),((9,-4.5),(9,4.5)),((-3,-4.5),(-3,4.5)),((3,-4.5),(3,4.5)),((0,-4.5),(0,4.5))): line(s,a,b,.07,y=.011)
        for z in(-5,5): s.tube((0,0,z),(0,2.5,z),.08,None,10,'steel',(.88,.90,.94),cell=9); s.box((0,.95,z),(.17,.95,.17),I3,'plain',BL,.06,2.); s.tube((0,.0,z),(0,.06,z),.4,None,14,'steel',(.4,.42,.5),cell=9)
        for x0,c in((0,(.95,.96,.98)),): 
            for y in np.arange(1.26,2.19,.115): s.tube((x0,y,-4.95),(x0,y,4.95),.007,None,3,'plain',(.25,.27,.33),cap=False,cell=9)
            for z in np.arange(-4.9,4.95,.14): s.tube((x0,1.26,z),(x0,2.18,z),.006,None,3,'plain',(.25,.27,.33),cap=False,cell=9)
            s.box((0,2.2,0),(.03,.05,4.95),I3,'cloth',c,0,2.); s.box((0,1.24,0),(.025,.03,4.95),I3,'cloth',c,0,2.); [s.box((0,1.72,z),(.03,.48,.03),I3,'cloth',c,0,9) for z in(-4.5,4.5)]
        for z in(-5,5): [s.tube((.0,2.45,z),(q*1.6,.0,z*1.25),.01,None,3,'plain',(.9,.9,.9),cap=False,cell=9) for q in()]
        at=np.array([-1.,0,-7.6]); [s.tube(at+[x,0,z],at+[x*.5,2.1,z*.5],.035,None,6,'steel',STL,cell=9) for x in(-.4,.4) for z in(-.4,.4)]; s.box(at+[0,2.1,0],(.4,.04,.4),I3,'pine',(1,1,1),.02,9); [s.tube(at+[-.36+.02*k,.3*k,.38-.03*k],at+[.36-.02*k,.3*k,.38-.03*k],.02,None,4,'steel',STL,cell=9) for k in range(1,7)]      # the chair of the referee
    if n==3:
        s.rect(-12,12,-.75,.75,.016,'pine',(1.12,1.05,.98),1.2,tile=.52,uv=None); 
        for q in(-1,1): s.rect(-12,12,min(q*.78,q*1.22),max(q*.78,q*1.22),.022,'plain',(.10,.11,.16),1.5); s.box((0,.2,q*1.4),(12,.2,.14),I3,'pine',(.98,.9,.82),.03,2.); s.box((0,.41,q*1.4),(12,.012,.03),I3,'sky',(.95,.35,.80) if q>0 else (.35,.80,1.),0,2.,glow=1.) ; [s.lamp((x,.9,q*1.5),(.95,.35,.80) if q>0 else (.35,.80,1.),1.1) for x in range(-10,11,4)]
        s.rect(-15.6,-12.1,-3,3,.012,'pine',(.92,.85,.78),1.); s.box((-12.1,.03,0),(.05,.02,.78),I3,'plain',R_,0,9)
        for k in range(5): z=0 if k==2 else (k-2)*.12; x=-9.5+(.56 if k==2 else .28 if k in(1,3) else 0); p=[(x+.3,.03,z),(x,.03,z-.05),(x,.03,z+.05)]; s.flat(np.array(p+p[-1:],float),'plain',R_,9)
        [disc(s,(-11.2+d,z),.03,(.2,.16,.12),.03,8) for d in(0,.5) for z in(-.5,-.3,-.1,.1,.3,.5)]
        # the end with the pins: a dark mouth under a painted board; more lanes next to it, only to look at
        for z in(-9.,-6.,-3.,0,3.,6.,9.):
            if z: s.rect(-12,12,z-.75,z+.75,.016,'pine',(.95,.88,.80),2.5,tile=.52); [s.rect(-12,12,min(z+q*.78,z+q*1.22),max(z+q*.78,z+q*1.22),.022,'plain',(.10,.11,.16),3.) for q in(-1,1)]
            if z:
                for i in range(4):
                    for j in range(i+1): s.lathe((11.+i*.26,.02,z+(j-i/2)*.30),[(.045,0),(.06,.10),(.055,.2),(.028,.28),(.034,.34),(0,.38)],7,'plain',WH,cols=[WH,WH,R_,WH,WH])
            s.box((13.6,1.9,z),(.3,1.9,1.48),I3,'plain',(.07,.07,.11),0,2.,skip='-y'); s.box((13.2,2.35,z),(.14,.75,1.47),I3,'plain',[(.85,.25,.55),(.22,.55,.85),(.95,.62,.20)][int(z/3)%3],.03,2.); [s.ball((13.05,2.35+y,z+d),r,'sky',c,1,0.,glow=1.) for d,y,r,c in((-.95,.25,.14,(1.,.9,.3)),(.95,.25,.14,(.4,1.,.9)),(0,-.35,.10,(1.,.5,.8)))]; [s.lathe((13.04,1.85+.05*abs(d),z+d*.42),[(.10,0),(.14,.25),(.12,.48),(.06,.66),(.08,.82),(0,.92)],8,'plain',WH,cols=[WH,WH,R_,WH,WH]) for d in(-1,0,1)]
        for z in(-7.5,-4.5,4.5,7.5): s.box((0,.14,z),(12,.14,.22),I3,'plain',(.20,.18,.30),.03,3.)
        for z,c in((-10.9,(.95,.35,.80)),(10.9,(.35,.80,1.))): [s.box((x,3.,z*1.9),(3.,.05,.05),I3,'sky',c,0,9,glow=1.) for x in(-20,-8,4,16)]; [s.lamp((x,3.,z*1.8),c,5.) for x in(-20,-8,4,16)]
        # the shelf with balls, sofas and tables
        s.box((-14.5,.45,2.3),(.9,.45,.35),I3,'plain',(.25,.28,.40),.08,2.); [s.ball((-15.1+k*.32,1.02,2.3),.15,'plain',c,1,0.) for k,c in enumerate(((.85,.2,.2),(.2,.5,.9),(.3,.75,.35),(.95,.75,.2),(.6,.3,.8)))]
        for z in(-9,9):
            s.box((-22,.28,z),(1.6,.18,.55),I3,'cloth',(.75,.22,.45),.10,2.); s.box((-22,.72,z+(.5 if z>0 else -.5)),(1.6,.42,.14),I3,'cloth',(.80,.25,.48),.08,2.); s.lathe((-22,0,z*.82),[(.3,0),(.3,.03),(.05,.05),(.05,.68),(.5,.7),(.5,.74),(0,.74)],14,'plain',(.85,.85,.9))
    if n<3: stands(s,[(19.4,.6,.30),(19.95,.97,.30),(20.5,1.42,.30)],18,1,('3E8B5A','F4F6FA','3E8B5A') if n==1 else ('2F6FB8','F4F6FA','F2A23A')); stands(s,[(19.4,.6,.30),(19.95,.97,.30),(20.5,1.42,.30)],18,-1,('3E8B5A','F4F6FA','3E8B5A') if n==1 else ('2F6FB8','F4F6FA','F2A23A'))
    else: [s.box((0,(y)/2,sd*z),(18,y/2,.3),I3,'plain',(.30,.27,.42),.03,2.5,skip='-y') for z,y in((19.4,.6),(19.95,.97),(20.5,1.42)) for sd in(-1,1)]
    for x in(-24.5,24.5): [s.box((x,1.25,z),(1.1,1.25,.05),I3,'steel',(.30,.42,.62),.03,9) for z in(-20.93,20.93)]
    return s,dict(sun=(0,1,0),sunc=(0,0,0),sky=(.3,.32,.36) if n<3 else (.13,.12,.20),low=(.25,.25,.26) if n<3 else (.12,.10,.18),base=.16 if n<3 else .09,soft=1,reach=80)
V={1:[((-14,1.7,-4),(25,2,2)),((20,1.7,10),(-6,2,-14))],2:[((-9,1.7,-3),(5,2.,1)),((6,1.7,12),(-5,2,-9))],3:[((-16,1.7,-2),(8,1.2,1)),((-4,1.7,14),(13,1.5,-2))]}
if __name__=='__main__':
    from PIL import Image
    I=[]
    for k in(1,2,3): run(lambda:make(k),V[k],'/tmp/h%d.jpg'%k); I.append(Image.open('/tmp/h%d.jpg'%k).resize((1600,467)))
    z=Image.new('RGB',(1600,1401)); [z.paste(x,(0,i*467)) for i,x in enumerate(I)]; z.save('/tmp/a_hall.jpg')
