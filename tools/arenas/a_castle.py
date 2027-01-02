from field import *
W=(1.02,.98,.92); W2=(1.16,1.11,1.02)
def merlons(s,at,L,R,tint=W2,step=1.6,th=.35,mat='wall'):
    n=int(round(L/step))
    for k in range(n): x=-L/2+L*(k+.5)/n; s.box(at+R@[x,.42,0],(L/n*.30,.42,th),R,mat,tint,.04,9,skip='-y'); s.box(at+R@[x,.90,0],(L/n*.33,.07,th+.06),R,mat,W,.03,9)
def house(s,at,w,d,h,R,roof='tiles_red',wall=(1.0,.94,.82),seed=0,door=True,win=2,tall=.95):
    """A half timbered house that looks to +z."""
    at=np.asarray(at,float); P=lambda x,y,z:at+R@[x,y,z]; s.box(P(0,.35,0),(w/2+.06,.35,d/2+.06),R,'wall',W,.05,2.,skip='-y'); s.box(P(0,(h+.7)/2,0),(w/2,(h-.7)/2,d/2),R,'plain',wall,0,1.8,skip='-y'); B_=(.9,.78,.66)
    for z in(-d/2,d/2):
        for x in np.linspace(-w/2,w/2,max(3,int(w/1.5)+1)): s.wood(P(x,(h+.7)/2,z),(.09,(h-.7)/2,.07),R,'beam',B_,'y',0,3.)
        for y in(.78,h*.55,h-.08): s.wood(P(0,y,z),(w/2+.08,.09,.085),R,'beam',B_,'x',0,3.)
    for x in(-w/2,w/2):
        for z in np.linspace(-d/2,d/2,max(3,int(d/1.5)+1)): s.wood(P(x,(h+.7)/2,z),(.07,(h-.7)/2,.09),R,'beam',B_,'y',0,3.)
        for y in(.78,h*.55,h-.08): s.wood(P(x,y,0),(.085,.09,d/2+.08),R,'beam',B_,'z',0,3.)
        H=d/2*tall; s.quad([P(x,h,-d/2),P(x,h,d/2),P(x,h+H,0),P(x,h+H,0)][::1 if x<0 else -1],'plain',wall,9); s.beam(P(x*1.01,h,-d/2),P(x*1.01,h+H,0),.08,tint=B_); s.beam(P(x*1.01,h,d/2),P(x*1.01,h+H,0),.08,tint=B_); s.beam(P(x*1.01,h,0),P(x*1.01,h+H,0),.07,tint=B_)
    H=d/2*tall; o=.45; n=5
    for q in(-1,1):
        a=np.array([0,h+H+.10,0]); e=np.array([0,h-o*tall+.06,q*(d/2+o)]); L=np.linalg.norm(e-a); p=np.array([P(-w/2-o,e[1],e[2]),P(w/2+o,e[1],e[2]),P(w/2+o,a[1],0),P(-w/2-o,a[1],0)]); uv=np.array([[0,0],[w+2*o,0],[w+2*o,L],[0,L]])/TILE[roof]+s.r.random(2); tt=(1.1,1.05,1.0)
        if q<0: p=p[[1,0,3,2]]
        s.quad(p,roof,tt,2.5,uv); s.quad(p[::-1]-[0,.10,0],'beam',(.6,.5,.45),9); s.beam(p[0]-[0,.05,0],p[1]-[0,.05,0],.07,tint=B_)
        for x in(-w/2-o,w/2+o): s.beam(P(x,e[1]-.03,e[2]),P(x,a[1]-.03,0),.05,.11,tint=B_)
    s.beam(P(-w/2-o,h+H+.12,0),P(w/2+o,h+H+.12,0),.10,tint=(1.1,.9,.8))
    f=d/2+.05
    if door: x=w*(-.22 if seed%2 else .22); s.planks(P(x,1.05,f+.02),(.5,1.05,.05),R,'grain',(.8,.65,.5),'y','x',.2); [s.wood(P(x+q*.56,1.08,f+.02),(.08,1.1,.09),R,'beam',B_,'y',0,9) for q in(-1,1)]; s.wood(P(x,2.2,f+.02),(.64,.09,.09),R,'beam',B_,'x',0,9); [s.box(P(x,y,f+.085),(.46,.035,.012),R,'iron',(.8,.8,.85),0,9) for y in(.5,1.6)]
    for k in range(win):
        for y in((h*.55+.75,) if h>4 else ()): 
            x=(k-(win-1)/2)*w/win*.9; s.quad([P(x-.42,y-.48,f+.05),P(x+.42,y-.48,f+.05),P(x+.42,y+.48,f+.05),P(x-.42,y+.48,f+.05)],'pane',(1.25,1.15,.9),9,[(0,0),(1,0),(1,1),(0,1)]); [s.planks(P(x+q*.66,y,f+.06),(.2,.5,.025),R,'grain',(.55,.72,.50) if seed%3 else (.60,.45,.68),'y','x',.13) for q in(-1,1)]
            s.box(P(x,y-.62,f+.16),(.46,.09,.14),R,'grain',(.8,.65,.5),0,9); [s.ball(P(x-.36+.18*i,y-.46,f+.18),.12,'leaves' if i%2 else 'cloth',(1,1.1,.7) if i%2 else rgb(('D6453A','F2C230','F4F6FA')[seed%3]),0,.1) for i in range(5)]
    x=w*(.3 if seed%2 else -.3); s.box(P(x,h+H*.75,-d*.2),(.34,H*.75,.34),R,'wall',W,.03,9); s.box(P(x,h+H*1.5+.05,-d*.2),(.42,.08,.42),R,'wall',W2,.03,9)
def turret(s,at,r,h,roof='tiles_blue',flag=None,cone=1.25,n=16,mat='wall',tint=W,rtint=(1.1,1.1,1.25)):
    at=np.asarray(at,float); s.tube(at,at+[0,h,0],r*1.05,r,n,mat,tint,cap=False,cell=3.); s.lathe(at+[0,h-.35,0],[(r,0),(r*1.18,.35),(r*1.18,1.05)],n,mat,W2); s.ring
    for k in range(n//2): a=(k+.5)*4*math.pi/n; s.box(at+[math.cos(a)*r*1.12,h+.98,math.sin(a)*r*1.12],(.14,.28,r*.16),yaw(-math.degrees(a)),mat,W2,.03,9)
    s.tube(at+[0,h+.6,0],at+[0,h+1.9,0],r*.82,None,n,'grain',(.80,.66,.52),cap=False); s.lathe(at+[0,h+1.75,0],[(r*1.22,0),(r*.62,r*cone*.95),(0,r*cone*2.2)],n,roof,rtint); s.lathe(at+[0,h+1.75,0],[(r*.8,0),(r*1.22,0)][::-1],n,'beam',(.6,.5,.4))
    for k in range(4): a=k*math.pi/2+.4; R=yaw(90-math.degrees(a)); p=at+[math.cos(a)*r*.83,h+1.2,math.sin(a)*r*.83]; s.box(p,(.16,.32,.03),R,'plain',(.10,.09,.10),0,9)
    s.ball(at+[0,h+1.75+r*cone*2.2,0],.12,'plain',rgb('FFC83D'),1,0.)
    if flag: s.flag(at+[0,h+1.7+r*cone*2.2,0],1.9,1.,flag,'F0C244',s.r.random()*60,2.3)
def make():
    """A yard inside a castle: thick walls, round towers, a keep behind the crystal, the town's roofs and hills over the walls."""
    s=Arena('castle',17); B,M,O=read('castle'); free=blocked(B)
    s.rect(-24,24,-24,24,0,'field',(1.0,1.05,.85),1.2)
    ways=[(-3.2,3.2,-23,19),(-21,21,1.8,6.2)]
    for x0,x1,z0,z1 in ways: s.rect(x0,x1,z0,z1,.03 if x1<5 else .025,'cobble',(1.1,1.04,.94),1.2)
    for x0,x1,z0,z1 in ways:
        if x1<5: [s.box((x,.05,z),(.16,.07,.75),I3,'wall',W2,.03,9,vary=.1) for x in(x0,x1) for z in np.arange(z0+.8,z1,1.6) if not 1.5<z<6.5]
        else: [s.box((x,.05,z),(.75,.07,.16),I3,'wall',W2,.03,9,vary=.1) for z in(z0,z1) for x in np.arange(x0+.8,x1,1.6) if abs(x)>3.9]
    for sd in range(4):
        R=yaw(sd*90); f=lambda x,y,z:R@[x,y,z+24.]; Rw=yaw(sd*90+180)
        s.box(f(0,2.5,.6),(24.5,2.5,.6),R,'wall',W,0,1.3,skip='-y+y'); s.box(f(0,5.0,.9),(24.5,.12,1.3),R,'wall',W2,.05,2.5); s.box(f(0,.3,-.03),(24.,.3,.1),R,'wall',W2,.05,2.); merlons(s,f(0,5.1,-.1),47.,R); merlons(s,f(0,5.1,2.),47.,R)
        for x in np.arange(-20,21,2.): s.box(f(x,4.66,-.16),(.16,.22,.18),R,'wall',W2,.04,9)
        for x in(-18,-6,6,18):
            if sd in(0,2) or abs(x)==18: s.box(f(x,1.9,-.02),(.5,1.9,.26),R,'wall',W2,.05,2.); s.box(f(x,3.95,-.02),(.6,.14,.36),R,'wall',W,.04,9); s.torch(f(x,1.6,-.34),sd*90+180,5.5)
    for b in B:
        h=b.half
        if b.c=='none' or b.skip: continue
        if b.c=='2A2D36':                                       # the gates the monsters come through
            i=0 if h[0]<h[2] else 2; R=yaw(180) if i==2 and b.at[2]>0 else yaw(-90 if b.at[0]>0 else 90) if i==0 else I3; p=b.at*[1,0,1]; s.arch(p,2.7,3.5,.26,R,'wall',W2,.45,11); s.bars(p+R@[0,1.5,.14],2.7,2.0,R,.3); s.lamp(p+R@[0,1.2,.9],(.55,.30,1.),2.2)
        elif b.c=='A39C8C' and h[0]>1.5 and h[1]>3:             # corner towers
            c='C8352F' if b.at[0]>0 else '2F63CC'; turret(s,b.at*[1,0,1],2.1,8.2,'tiles_red' if b.at[0]>0 else 'tiles_blue',c,rtint=(1.15,1.05,1.) if b.at[0]>0 else (1.05,1.1,1.3))
        elif b.c=='A39C8C' and h[0]>5:                          # the keep's front
            s.box(b.at,h,b.R,'wall',W,.06,1.2,skip='-y'); s.box(b.at+[0,h[1]+.05,0],h*[1,0,1]+[.1,.12,.1],b.R,'wall',W2,.05,2.); s.arch((0,0,-22.78),2.5,3.3,.18,I3,'wall',W2,.42,11); s.planks((0,1.2,-22.72),(1.2,1.2,.05),I3,'grain',(.85,.68,.5),'y','x',.26); [s.box((0,y,-22.64),(1.18,.06,.02),I3,'iron',(.9,.9,1.),0,9) for y in(.5,1.5,2.3)]
            merlons(s,np.array([0,5.3,-22.95]),11.,I3)
        elif b.c=='A39C8C' and h[1]<.2: s.tube((0,0,-11),(0,.15,-11),3.3,3.3,28,'wall',W,cell=9); s.tube((0,.1,-11),(0,.3,-11),2.55,2.5,28,'wall',W2,cell=9); s.ring; [s.column((math.cos(a)*2.95,.15,-11+math.sin(a)*2.95),.95,.10,'wall',W2,7,False) for a in np.arange(8)*math.pi/4+.39]
        elif b.c=='F4F6FA' : s.tube((0,.28,-11),(0,.52,-11),1.45,1.3,20,'plain',(.96,.95,.92),cell=9); s.tube((0,.5,-11),(0,.60,-11),1.15,1.1,20,'plain',(.98,.78,.28),cell=9); s.lamp((0,2.2,-11),(.45,.85,1.),7.)
        elif b.c=='A39C8C' and h[0]>.75 and h[1]>.8: s.box(b.at,h*[.92,1,.92],b.R,'wall',W,.07,1.5,skip='-y'); s.box(b.at*[1,0,1]+[0,.12,0],(.92,.12,.92),I3,'wall',W2,.05,9); s.box(b.at+[0,h[1]+.1,0],(.95,.12,.95),I3,'wall',W2,.05,9); s.lathe(b.at+[0,h[1]+.2,0],[(.3,0),(.62,.22),(.66,.34),(.52,.32)],14,'iron',(.8,.8,.85)); s.kit('embers',b.at+[0,h[1]+.30,0],b.at[0]*20,1.1); s.lamp(b.at+[0,h[1]+.95,0],power=10.)
        elif b.c in('8A5A2E','6B4A2E') and h[1]==h[0] and h[0]>.3: s.crate(b.at,h,b.R,(1.1,1.,.9),kind=int(s.r.random()*2))
        elif b.c in('B3A583','FFC83D','8E8778','6B4A2E','D63C3A','306CD6','A39C8C','FF9A2E','7C8A5A'): pass
        else: print('?',b)
    for x in(-4.05,4.05): s.banner((x,4.75,-22.68),1.5,3.2,'C8352F','F0C244',I3,'cross')
    for x in(-9,9): s.banner((x,4.5,23.86),1.5,3.,'C8352F' if x>0 else '2F63CC','F0C244',yaw(180),'disc')
    # life in the yard: barrels, sacks and racks that stand close to the walls
    for x,z in((-21.,-17.5),(20.8,-18.2),(-20.9,12.),(21,13.2)): s.barrel((x,0,z),.95,x*7); s.barrel((x,0,z+.95),.85,x*17); s.kit('sack',(x+.2,0,z-.85),z*20,1.1)
    for z in(-3.5,): s.kit('rack',(-23.3,0,z),90,1.); s.kit('rack',(23.3,0,z),-90,1.)
    for x in(-15.,15.): s.kit('bench',(x,0,22.9),0,1.); s.kit('wheel',(x*1.12,.85,23.35),0,.85,R=euler(78,0,0))
    # behind the walls
    s.box((0,6.5,-29.5),(7.5,6.5,4.5),I3,'wall',W,.06,2.5,skip='-y'); merlons(s,np.array([0,13.,-25.2]),15.,I3); merlons(s,np.array([0,13.,-33.8]),15.,I3); [merlons(s,np.array([x,13.,-29.5]),9.,yaw(90)) for x in(-7.3,7.3)]
    for x in(-7.5,7.5): turret(s,(x,0,-25.2),1.5,15.,'tiles_blue','C8352F' if x>0 else '2F63CC',1.35)
    turret(s,(0,13,-30),2.6,6.5,'tiles_blue','E8B23A',1.3)
    for x in(-4.5,0,4.5):
        for y in(7.,10.): s.arch((x,y,-24.99),1.1,1.9,.12,I3,'wall',W2,.22,7,inside=(.95,.70,.32) if (x+y)%2 else(.12,.12,.16)); 
    s.land(25.6,25.6,34.,'grass',(1.,1.05,.85),7.,41); k=0
    for a in range(0,360,20):
        x,z=math.sin(math.radians(a)),math.cos(math.radians(a))
        if z<-.55 : continue
        m=max(abs(x),abs(z))/25.6; d=9+5*s.r.random(); w=(x/m+x*d,z/m+z*d); k+=1; house(s,(w[0],s.height(*w)-.6,w[1]),6+2*s.r.random(),5+s.r.random(),5+1.6*s.r.random(),yaw(a+180+s.r.normal(0,12)),'tiles_red' if k%3 else 'tiles_blue',((1.,.94,.82),(.98,.86,.66),(.92,.92,.88))[k%3],k)
    s.woods(25.6,25.6,26,17,30,8,13,tint=(.95,1.02,.75))
    dome(s,(.22,.46,.86),(.80,.90,1.),(.66,.78,.90),clouds=12)
    return s,dict(sun=(.50,.62,.45),sunc=(2.2,1.85,1.4),sky=(.50,.60,.84),low=(.58,.56,.46))
VIEWS=[((0,1.7,19),(0,3.5,-14)),((-14,1.7,-16),(10,3,14)),((3,1.7,-5),(-1,2.6,-20)),((46,44,52),(0,0,-4))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_castle.jpg')
