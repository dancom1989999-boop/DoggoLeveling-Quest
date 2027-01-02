from field import *
import zlib
SL=(.92,.90,.94); SD=(.74,.72,.77); ST=(1.05,1.05,1.10); ST2=(1.22,1.22,1.28); IR=(.6,.6,.68)
def bones(s,at,n,r,seed=0):
    at=np.asarray(at,float); c=(.93,.89,.78)
    for _ in range(n):
        a=s.r.random()*6.28; q=r*s.r.random()**.6; p=at+[math.cos(a)*q,.05+.28*(1-q/r)*s.r.random(),math.sin(a)*q]; b=s.r.random()*6.28; d=np.array([math.cos(b),.25*s.r.normal(),math.sin(b)])*.22; s.tube(p-d,p+d,.028,None,5,'plain',c,cap=False,cell=9); [s.ball(e,.045,'plain',c,0,0.) for e in(p-d,p+d)]
def skull(s,at,r,turn):
    at=np.asarray(at,float); R=yaw(turn); c=(.95,.91,.80); s.ball(at+[0,r,0],r,'plain',c,1,0.,squash=(.92,.95,1.05)); s.box(at+R@np.array([0,.38*r,.62*r]),(.45*r,.30*r,.34*r),R,'plain',c,.05*r,9); [s.ball(at+R@np.array([q*.36*r,.95*r,.80*r]),.25*r,'plain',(.05,.04,.05),0,0.) for q in(-1,1)]
def carpet(s,x0,x1,z0,z1,y,c,gold=(.95,.72,.28)):
    s.rect(x0,x1,z0,z1,y,'cloth',c,1.2); w=.14; d=.28
    for a,b,e,f in((x0+d,x0+d+w,z0+d,z1-d),(x1-d-w,x1-d,z0+d,z1-d),(x0+d,x1-d,z0+d,z0+d+w),(x0+d,x1-d,z1-d-w,z1-d)): s.rect(a,b,e,f,y+.008,'cloth',gold,1.5)
    for a in np.arange(x0+.1,x1,.2): [s.rect(a-.03,a+.03,z-(.0 if q>0 else .14),z+(.14 if q>0 else 0),y,'cloth',gold,9) for q,z in((-1,z0),(1,z1))]
def make(n=1):
    """One room of the dungeon: a vaulted hall of big stones with gates where the monsters come in. n = 1 .. 6, 7 = the shop"""
    s=Arena('dungeon%d'%n,60+n); B,M,O=read('dungeon'); mine=[b for b in B if b.sec==n]
    for i in range(20):                                        # big worn slabs, each of its own shade
        for j in range(20): k=.50+.20*s.r.random(); s.rect(-24+2.4*i,-21.6+2.4*i,-24+2.4*j,-21.6+2.4*j,0,'panel',(k*1.02,k*.98,k*1.02),1.25,uv=np.array([(0,0),(.5,0),(.5,.5),(0,.5)])+[(i%2)*.5,(j%2)*.5])
    for a in(-1,1):                                            # a border of smaller stones
        s.rect(-24,24,a*22.6-.5,a*22.6+.5,.012,'cobble',(.95,.94,.98),1.3); s.rect(a*22.6-.5,a*22.6+.5,-22.1,22.1,.012,'cobble',(.95,.94,.98),1.3)
    G={0:(-12,0,12),1:(-6,),3:(6,)}                            # gates: where on each side (along the wall, seen from inside)
    for sd in range(4):
        R=yaw(sd*90+180); f=lambda x,y,z:R@[x,y,z-24.]
        s.box(f(0,5.5,-.5),(24.5,5.5,.5),R,'block',(1.1,1.06,1.06),0,1.2,skip='-y-z+y'); s.box(f(0,.35,.08),(24,.35,.16),R,'wall',SL,.05,2.5); s.box(f(0,6.9,.05),(24,.14,.22),R,'wall',SL,.05,3.)
        xs=[]
        for x in ((-18,-6,6,18) if sd in(0,2) else (-18,-9,0,12,20) if sd==1 else (-20,-12,0,9,18)): 
            s.box(f(x,3.5,.28),(.55,3.5,.38),R,'wall',SL,.05,1.5,skip='-y'); s.box(f(x,7.05,.34),(.75,.22,.52),R,'wall',SD,.05,2.); s.box(f(x,.55,.34),(.72,.55,.50),R,'wall',SD,.06,2.,skip='-y')
            s.torch(f(x,3.0,.80),sd*90+180,20.,1.15)
            if abs(x)<24:
                P=[f(x,7.2+3.7*math.sin(t),.5+2.9*(1-math.cos(t))) for t in np.linspace(0,1.5708,7)]; [s.beam(a,b,.42,.34,mat='block',tint=ST,cell=9) for a,b in zip(P[:-1],P[1:])]      # ribs
        for x in np.arange(-21,22,6.):                         # blind arches between them; gates in some
            gate={0:(-9,3,15)}.get(99) ; 
        g=[0,-12,12] if sd==0 else [6*(1 if sd==1 else -1)*-1*-1] if sd in(1,3) else []
        for x in g:
            xx=-x if sd==0 else x
            p=f(xx,0,.05) if sd==0 else None
            if sd in(1,3): p=np.array([23.95 if sd==1 else -23.95,0,6.])
            s.arch(p,3.5,4.4,.42,R,'wall',SL,.55,13,inside=(.05,.04,.07)); s.bars(p+R@[0,1.7,.2],3.5,2.7,R,.32,IR); s.lamp(p+R@[0,1.4,1.3],(.62,.30,1.),3.2)
        if sd==2:
            p=f(0,0,.05); s.arch(p,3.3,4.9,.42,R,'wall',SL,.55,13,inside=(.12,.09,.07)); [s.planks(p+R@[q*.82,1.75,.12],(.80,1.75,.07),R,'grain',(.80,.64,.48),'y','x',.27) for q in(-1,1)]; [s.box(p+R@[q*.82,y,.21],(.78,.07,.02),R,'iron',IR,0,9) for y in(.6,1.8,3.) for q in(-1,1)]; [s.ball(p+R@[q*.2,1.7,.28],.09,'iron',IR,1,0.) for q in(-1,1)]
    s.quad([(-24,11,-24),(24,11,-24),(24,11,24),(-24,11,24)],'wall',SD,1.5) if 0 else s.quad([(-24,11,-24),(-24,11,24),(24,11,24),(24,11,-24)][::-1],'block',(.80,.78,.84),2.)
    q=s.q['block'][-1]; nn=np.cross(q[0][1]-q[0][0],q[0][3]-q[0][0]); 
    if nn[1]>0: s.q['block'][-1]=(q[0][::-1],q[1][::-1],q[2],q[3],q[4])
    for x in(-12,0,12): s.box((x,10.7,0),(.5,.32,24),I3,'wall',SL,.05,2.); s.box((0,10.72,x),(24,.30,.5),I3,'wall',SL,.05,2.)
    for x in(-12,0,12):
        for z in(-12,0,12):                                     # a ring of candles hangs from every crossing
            if (x+z)%24: continue
            c=np.array([x,8.3,z]); [s.tube(c+[math.cos(a)*1.1,0,math.sin(a)*1.1],c+[0,2.1,0],.022,None,4,'iron',IR,cap=False,cell=9) for a in np.arange(4)*1.571]; s.lathe(c,[(1.12,-.06),(1.22,-.06),(1.22,.06),(1.12,.06),(1.12,-.06)],20,'iron',IR); [s.kit('candle',c+[math.cos(a)*1.17,.05,math.sin(a)*1.17],0,1.2) for a in np.arange(8)*.785]; s.lamp(c+[0,-.5,0],(1.,.74,.42),20.)
    s.tube((0,-.1,-19),(0,.16,-19),2.75,2.7,24,'wall',SL,cell=9); s.tube((0,.1,-19),(0,.20,-19),2.3,2.28,24,'plain',(.36,.78,.46),cell=9); s.tube((0,.1,-19),(0,.205,-19),1.5,None,24,'plain',(.85,.95,.80),cell=9); s.lamp((0,1.4,-19),(.35,1.,.5),1.6)
    for b in mine:
        h=b.half; f0=b.at*[1,0,1]
        if n==1:
            if h[1]==5.5: s.column(f0,10.6,.98,'wall',SL,14,False)
        elif n==2:
            if b.c=='6E7280': s.box(b.at,h,b.R,'plain',(.60,.62,.68),.05,1.,skip='-y'); s.box(b.at-[0,h[1]-.1,0],h*[1,0,1]+[.09,.1,.09],b.R,'wall',SL,.04,2.); s.box(b.at+[0,.60,0],(.99,.09,1.98),b.R,'plain',(.72,.74,.80),.04,2.); s.box(b.at+[0,.72,0],(.72,.05,1.7),b.R,'plain',(.66,.68,.74),.04,2.); s.tube(b.at+[0,.80,-1.2],b.at+[0,.80,.9],.06,.05,6,'plain',(.85,.87,.92),cell=9); s.box(b.at+[0,.80,.55],(.42,.05,.06),b.R,'plain',(.85,.87,.92),.02,9); s.kit('candle',b.at+[.7,.68,1.6],0,1.4); s.lamp(b.at+[.7,1.4,1.7],power=1.4)
            elif b.c=='5A5E6A': s.box(b.at,h,b.R,'wall',SL,.06,1.2,skip='-y'); s.box(b.at+[0,h[1]+.04,0],h*[1,0,1]+[.06,.08,.07],b.R,'wall',SD,.04,2.)
        elif n==3:
            if b.c=='6E7280' and h[0]==5: s.box(b.at,h,b.R,'wall',SL,.05,1.2,skip='-y'); s.box(b.at-[0,.13,h[2]+.25],(4.,.12,.3),I3,'wall',SD,.04,2.)
            elif b.c=='3A3D48': s.lathe(f0,[(.75,0),(.7,.15),(.42,.3),(.38,.75),(.95,1.2),(1.0,1.4),(.85,1.42),(.8,1.3)],14,'iron',(.9,.9,1.)); s.kit('embers',f0+[0,1.28,0],20,1.7); s.lamp(f0+[0,2.3,0],power=34.)
        elif n==4:
            if b.c=='@p_crate': s.crate(b.at,h,b.R,(1.05,.95,.85),kind=int(s.r.random()*2))
            elif b.c=='6B4A2E': q=1 if b.at[0]>0 else -1; s.planks(b.at+[q*.15,0,0],(.10,1.4,4.),I3,'grain',(.75,.62,.5),'y','z',.3); [s.wood(b.at+[-q*.02,y,0],(.16,.07,4.),I3,'grain',(.95,.8,.65),'z',0,2.) for y in(-.5,.75)]; [s.wood(b.at+[0,0,z],(.22,1.45,.09),I3,'grain',(.6,.5,.42),'y',0,2.) for z in(-4,0,4)]; [s.kit('sword',b.at+[-q*.24,-.85,k*.72],90,1.25,R=euler(0,90,0)@euler(0,0,4*s.r.normal())) for k in range(-5,6) if k]
        elif n==5:
            if b.c=='5A5E6A': s.box(b.at,h,b.R,'wall',SL,.07,1.2,skip='-y'); [s.rock(b.at+b.R@[s.r.uniform(-1,1)*3.3,-.95,q*.75],.18+.22*s.r.random(),(.95,.95,1.),sub=1,mat='plain') for q in(-1,1) for _ in range(5)]
            elif b.c=='6E7280': s.box(b.at,h,b.R,'wall',SD,.08,1.2)
            elif b.c=='D9D2BE': bones(s,f0,46,1.5); [skull(s,f0+[math.cos(a)*.7,.28,math.sin(a)*.7],.22,a*80) for a in(.3,2.2,4.1)]; skull(s,f0+[0,.42,0],.27,s.r.random()*360)
        elif n==6:
            if b.c=='6E7280': s.column(f0,10.6,1.45,'wall',SL,16,False)
            elif b.c=='306CD6' and h[0]<1: pass
    if n==1: carpet(s,-2.1,2.1,-22,22,.03,(.70,.15,.13)); [s.banner((x,7.9,0) if 0 else (x-q*0,6.4,z),1.5,3.2,'B5302E','E9B93A',yaw(90 if x<0 else -90),'cross') for q in(1,) for x in(-8.88,8.88) for z in(-11,0,11)]
    if n==3:
        carpet(s,-2.1,2.1,-13,14.5,.03,(.55,.13,.13)); s.rect(-4.5,4.5,15.9,22.3,.515,'cloth',(.55,.13,.13),1.5); W_=(.95,.74,.50)
        s.planks((0,1.25,20.9),(1.3,.16,.85),I3,'grain',W_,'x','z',.25); s.planks((0,2.9,21.8),(1.35,2.1,.16),I3,'grain',W_,'y','x',.27); [s.wood((q*1.42,2.3,21.75),(.14,1.9,.18),I3,'grain',(.7,.5,.34),'y',.02,2.) for q in(-1,1)]; [s.wood((q*1.35,1.85,20.9),(.13,.12,.85),I3,'grain',(.7,.5,.34),'z',.02,2.) for q in(-1,1)]; [s.tube((q*1.35,.5,20.15),(q*1.35,2.0,20.15),.12,.09,8,'grain',(.7,.5,.34)) for q in(-1,1)]; skull(s,(0,4.75,21.75),.42,180); [s.tube((q*.35,5.35,21.75),(q*1.3,5.95,21.7),.12,.02,7,'plain',(.92,.88,.76)) for q in(-1,1)]; [skull(s,(q*1.35,2.,20.15),.18,180) for q in(-1,1)]
        [s.banner((x,6.6,23.2),2.2,4.,'B5302E','E9B93A',yaw(180),'disc') for x in(-6,6)]; [s.kit('chest',(x,.5,21.5),180,1.4) for x in(-3.2,3.2)]; [s.ball((x+s.r.normal(0,.35),.53,20.7+s.r.normal(0,.25)),.055,'plain',(1.,.78,.25),0,0.) for x in(-3.2,3.2) for _ in range(26)]
    if n==4: [s.barrel((x,0,z),1.,x*9) for x,z in((-21.5,13.5),(-20.6,14.1),(21.6,14.5),(-21.6,-15.5),(20.7,-16.))]; [s.kit('rack',(x,0,23.2),180,1.1) for x in(-6.,6.)]
    if n==5: [skull(s,(x,0,z),.30,t) for x,z,t in((6.,7,30),(-7,5,200),(3,-7.5,120))]; s.tube((0,-.05,0),(0,.02,0),6.9,None,28,'earth',(.55,.48,.45),cell=9) 
    if n==6:
        s.tube((0,-.05,0),(0,.03,0),8.8,None,36,'wall',SL,cell=9); s.tube((0,-.05,0),(0,.045,0),8.2,None,36,'plain',(.20,.22,.30),cell=9); s.tube((0,-.05,0),(0,.06,0),7.6,None,36,'ashlar',(1.2,1.18,1.2),cell=9)
        for q in range(4): R=yaw(q*90); p=[R@[0,.075,0],R@[.55,.075,1.2],R@[0,.075,6.6],R@[-.55,.075,1.2]]; s.flat(p,'plain',(.55,.68,.95),9); p=[R@yaw(45)@[0,.07,0],R@yaw(45)@[.4,.07,1.],R@yaw(45)@[0,.07,4.4],R@yaw(45)@[-.4,.07,1.]]; s.flat(p,'plain',(.85,.87,.95),9)
        [s.banner((x,8.,z+(-1.55 if z<0 else 1.55)),1.7,4.4,'2F5FC0','D5DCEC',yaw(180 if z<0 else 0),'cross') for x in(-13,13) for z in(-10,12)]; [s.banner((x,6.6,23.2),2.2,4.,'2F5FC0','D5DCEC',yaw(180),'disc') for x in(-6,6)]
    if n==7: carpet(s,-7,7,-8,8,.03,(.24,.36,.62)); [s.banner((x,6.6,23.2),2.2,4.,'3E8B5A','E9B93A',yaw(180),'disc') for x in(-6,6)]; [s.kit('shelf',(x,0,23.1),180,1.15) for x in(-6.,6.)]
    [s.rock((x,0,z),.06+.12*s.r.random(),(.85,.85,.92),sub=0,mat='plain') for x,z in zip(s.r.uniform(-22.5,22.5,60),s.r.uniform(-22.5,22.5,60)) if max(abs(x),abs(z))>17]
    return s,dict(sun=(0,1,0),sunc=(0,0,0),sky=(.12,.13,.20),low=(.12,.12,.15),base=.07,soft=1)
VIEWS=[((0,1.7,-19),(0,3.4,12)),((-16,1.7,10),(8,3,-6))]
if __name__=='__main__':
    from PIL import Image
    L=[int(x) for x in sys.argv[1:]] or [1,2,3,4,5,6,7]; I=[]
    for k in L: run(lambda:make(k),VIEWS,'/tmp/d%d.jpg'%k); I.append(Image.open('/tmp/d%d.jpg'%k).resize((1280,373)))
    z=Image.new('RGB',(1280*min(2,len(I)),373*((len(I)+1)//2))); [z.paste(x,(i%2*1280,i//2*373)) for i,x in enumerate(I)]; z.save('/tmp/a_dungeon.jpg')
