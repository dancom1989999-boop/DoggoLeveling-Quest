from field import *
from a_gym import disc
def make():
    """The lobby: a big wooden hall with a fire, soft seats, a wall for your trophies, a window on the mountains and a shooting range."""
    s=Arena('lobby',37); B,M,O=read('lobby'); WA=(1.05,.92,.78); BE=(1.0,.82,.64); GO=(1.,.78,.28)
    for k in range(40): z=-22+1.1*k; s.rect(-28,28,z,min(22,z+1.1),0,'pine',np.array((.86,.72,.58))*(.9+.2*s.r.random()),1.5,tile=2.2)
    for sd in range(4):
        L,d=(28,22) if sd%2==0 else (22,28); R=yaw(sd*90); f=lambda x,y,z:R@[x,y,z+d]
        s.box(f(0,4.5,.3),(L+.3,4.5,.3),R,'plain',(1.0,.91,.76),0,1.4,skip='-y+y-x+x'); s.box(f(0,.75,-.03),(L,.75,.05),R,'board',WA,0,1.5,skip='-y',turn=1); s.box(f(0,1.54,-.06),(L,.06,.10),R,'grain',BE,.02,3.); s.box(f(0,.12,-.07),(L,.12,.06),R,'grain',(.7,.55,.42),.02,3.); s.box(f(0,8.65,-.1),(L,.22,.2),R,'beam',(1.3,1.1,.95),.02,3.)
        n=int(round(L/4)); [s.box(f(-L+2*L*k/n,4.5,-.1),(.17,4.5,.17),R,'beam',(1.3,1.1,.95),.02,2.,skip='-y+y') for k in range(n+1)]
    s.quad([(-28.3,9,-22.3),(28.3,9,-22.3),(28.3,9,22.3),(-28.3,9,22.3)],'board',(.85,.72,.60),2.5)
    for x in range(-24,25,8):
        s.box((x,8.72,0),(.24,.28,22),I3,'beam',(1.35,1.15,1.),.03,2.); [s.beam((x,7.1,q*21.8),(x,8.5,q*19.9),.14,.14,tint=(1.35,1.15,1.)) for q in(-1,1)]
        for z in(-14,-4,6) if True else ():
            c=np.array([x,7.3,z]); s.tube(c+[0,.2,0],c+[0,1.3,0],.02,None,4,'iron'); s.lathe(c,[(.62,-.05),(.70,-.05),(.70,.05),(.62,.05),(.62,-.05)],16,'iron',(.8,.75,.7)); [s.beam(c-[math.cos(a)*.65,0,math.sin(a)*.65],c+[math.cos(a)*.65,0,math.sin(a)*.65],.03,.03,mat='iron',cell=9) for a in(0,1.571)]; [s.kit('candle',c+[math.cos(a)*.66,.04,math.sin(a)*.66],0,1.3) for a in np.arange(6)*1.047]; s.lamp(c+[0,-.5,0],(1.,.80,.54),13.)
    # the carpet with the seats around a low table
    s.rect(-9,9,-16,-4,.022,'cloth',(.50,.13,.17),1.2); [s.rect(a,b,c_,d_,.03,'cloth',GO,2.) for a,b,c_,d_ in((-8.6,-8.45,-15.6,-4.4),(8.45,8.6,-15.6,-4.4),(-8.6,8.6,-15.6,-15.45),(-8.6,8.6,-4.55,-4.4))]; s.rect(-7.9,7.9,-14.9,-5.1,.028,'cloth',(.62,.20,.22),1.2)
    for b in B:
        h=b.half
        if b.c in('3E5B8A','4E8B6A'):
            c=rgb(b.c)*1.25
            if h[1]<.4: s.box(b.at-[0,.06,0],(h[0],.17,h[2]),b.R,'cloth',c*.8,.06,2.,skip='-y'); [s.pillow(b.at+b.R@[q*h[0]*.485,.17,.06],(h[0]*.47,.14,h[2]*.86),b.R,c,tile=1.,n=5) for q in(-1,1)]; [s.box(b.at+b.R@[q*(h[0]+.12),.12,0],(.15,.36,h[2]),b.R,'cloth',c*.9,.09,2.,skip='-y') for q in(-1,1)]; [s.tube(b.at+b.R@[qx*h[0]*.9,-h[1]-.05,qz*.45],b.at+b.R@[qx*h[0]*.9,-.2,qz*.45],.04,None,6,'grain') for qx in(-1,1) for qz in(-1,1)]
            else: [s.pillow(b.at+b.R@[q*h[0]*.485,-.02,.02],(h[0]*.48,h[1]*.95,.17),b.R,c*.95,tile=1.,n=5) for q in(-1,1)]; s.pillow(b.at+b.R@[h[0]*.72,-.12,.28],(.24,.22,.09),b.R@euler(-18,12,0),GO,n=5)
        if b.c=='FFFFFF' : pass
    s.kit('table',(0,-.38,-10),0,1.) if 0 else s.box((0,.36,-10),(1.6,.05,1.),I3,'pine',(.95,.78,.60),.03,1.5); [s.tube((x,0,z),(x,.34,z),.06,.05,7,'grain',BE) for x in(-1.4,1.4) for z in(-10.8,-9.2)]; s.kit('bowl',(.5,.41,-10.1),0,1.8); s.kit('mug',(-.6,.41,-9.8),40,1.4); s.kit('mug',(-.9,.41,-10.2),140,1.4); s.kit('candle',(0,.41,-10.3),0,1.6); s.lamp((0,1.,-10.3),power=1.)
    # the fireplace at the end of the carpet
    c=np.array([0,0,-21.5]); s.box(c+[0,1.9,0],(2.5,1.9,.55),I3,'cobble',(1.1,1.02,.95),.08,1.,skip='-y'); s.box(c+[0,6.3,-.1],(1.6,2.7,.4),I3,'cobble',(1.1,1.02,.95),.08,1.5); s.box(c+[0,3.75,.1],(2.9,.14,.72),I3,'grain',(.95,.75,.55),.04,2.); s.arch(c+[0,.2,.56],2.1,1.9,.12,I3,'wall',(1.15,1.05,.95),.3,9,inside=(.07,.05,.05)); s.box(c+[0,.1,1.1],(2.2,.10,.6),I3,'cobble',(1.,.95,.9),.04,1.5,skip='-y'); s.kit('embers',c+[0,.2,.95],0,1.5); s.lamp(c+[0,1.1,1.6],(1.,.55,.22),26.); [s.kit('log%d'%k,c+[-.0,.28+.12*k,.95+.1*k],8*k,.26) for k in range(2)]
    [s.kit('jug',c+[x,3.9,.1],x*50,1.6) for x in(-2.2,1.9)]; s.kit('crest',c+[0,5.8,.36],0,2.); [s.kit('sword',c+[q*.9,5.0,.4],0,1.4,R=euler(0,0,q*-32)) for q in(-1,1)]
    # the pedestals for trophies and a shelf of light above them
    for i in range(10):
        z=-17+i*2.6; s.box((-26.6,.07,z),(.82,.07,.82),I3,'wall',(1.2,1.12,1.0),.03,9,skip='-y'); s.box((-26.6,.58,z),(.60,.46,.60),I3,'plain',(.97,.93,.86),.04,2.); s.box((-26.6,1.09,z),(.76,.07,.76),I3,'plain',GO,.03,9); s.lamp((-25.6,3.3,z),(1.,.86,.60),2.6)
    s.box((-27.75,3.6,-5.3),(.07,.55,12.7),I3,'grain',(.45,.36,.30),.02,2.); [s.box((-27.72,3.6+q*.58,-5.3),(.10,.05,12.8),I3,'plain',GO,.02,4.) for q in(-1,1)]
    # the range
    s.planks((3,.52,4.98),(14.5,.50,.30),I3,'grain',(.95,.78,.60),'y','x',.3); s.box((3,1.13,5),(14.75,.05,.52),I3,'pine',(1.05,.9,.74),.03,2.); s.box((3,.08,4.64),(14.6,.08,.06),I3,'grain',(.6,.48,.38),0,3.)
    for k in range(5): x=-10.5+k*6.75; s.box((x,2.6,5),(.09,2.6,.11),I3,'grain',(.85,.68,.52),.02,2.); [s.box((x+q*.15,1.9,5),(.03,.7,.46),I3,'grain',(.95,.78,.6),0,2.) for q in(0,)]
    s.box((3,5.15,5),(14.6,.14,.14),I3,'grain',(.85,.68,.52),.02,3.); 
    for k in range(4): x=-7.1+6.75*k; s.box((x,4.6,5),(1.2,.36,.04),I3,'grain',(1.1,.9,.7),.02,2.); [s.tube((x+d,4.95,5),(x+d,5.05,5),.015,None,4,'iron') for d in(-.9,.9)]; disc_=[(.27,(.95,.93,.88)),(.19,(.85,.20,.16)),(.10,(.95,.93,.88)),(.045,(.85,.2,.16))]; [s.tube((x,4.6,4.955),(x,4.6,4.945-.004*i),r,None,16,'plain',c_,cell=9) for i,(r,c_) in enumerate(disc_)]
    s.rect(-11.5,17.5,5.35,21.6,.018,'grass',(.95,1.05,.85),1.2)
    for q in(-1,1): s.planks((3+q*14.6,2.,13.4),(.10,2.,8.2),I3,'grain',(.85,.70,.55),'z','y',.3); s.box((3+q*14.6,4.06,13.4),(.16,.06,8.3),I3,'grain',BE,.02,3.)
    # painted hills behind the targets
    for k,(z,c,a,w) in enumerate(((21.55,(.52,.72,.95),5.2,0),(21.45,(.48,.62,.78),2.6,.55),(21.35,(.38,.58,.44),1.8,.9),(21.25,(.34,.52,.28),1.,1.4))):
        n=40
        for i in range(n):
            x0,x1=-11.4+28.8*i/n,-11.4+28.8*(i+1)/n; y=lambda x:min(8.5,7.9 if k==0 else a+1.1*a*.5*(math.sin(x*w+k*2)+.5*math.sin(x*w*2.3+k))+.6); s.quad([(x0,0,z),(x1,0,z),(x1,y(x1),z),(x0,y(x0),z)][::-1],'plain',np.array(c)*1.05,3.)
    for x,h,z in((-10,3.,20.6),(-4.5,2.4,20.8),(8.,2.7,20.7),(15.8,3.2,20.5)): s.tree((x,0,z),h,'pine',tint=(.8,1.,.7))
    for x in(-6.,3.,12.): [s.sandbags((x,.28,16.4),(1.5,.28,.26),0,(1.,.84,.60))]
    for m in M:
        if m[1]==0: x,y,z=m[3:]; s.tube((x,0,z+.1),(x,y,z+.1),.05,.04,7,'steel',(.55,.58,.64),cell=9); s.tube((x,0,z+.1),(x,.06,z+.1),.32,.26,10,'steel',(.4,.42,.48),cell=9)
    [s.lamp((x,6.5,12.),(1.,.95,.85),14.) for x in(-7,0,7,14)]
    # pot plants, a bar with stools, a big window on the hills
    for x,z in((24,-18),(-20,-19),(24,2)):
        s.lathe((x,0,z),[(.36,0),(.46,.25),(.52,.72),(.58,.74),(.58,.84),(.50,.84),(.46,.76),(0,.76)],14,'plain',(.78,.42,.28)); 
        for k in range(16): a=k*2.4; l=.7+.5*s.r.random(); d=np.array([math.cos(a),0,math.sin(a)]); w=np.array([-d[2],0,d[0]]); P=[np.array([x,.78,z])+d*l*t*.85+[0,l*1.35*t*(1.25-t*.75),0] for t in(0,.45,1.)]; W_=[.03,.15,.0]; [ (s.quad([P[i]-w*W_[i],P[i]+w*W_[i],P[i+1]+w*W_[i+1],P[i+1]-w*W_[i+1]],'leaves',(1.,1.25,.8),9),s.quad([P[i]+w*W_[i],P[i]-w*W_[i],P[i+1]-w*W_[i+1],P[i+1]+w*W_[i+1]],'leaves',(.8,1.05,.65),9)) for i in range(2)]
    X0,X1=12.,24.; z=-21.86; s.box((18,2.9,z-.05),(6.2,1.75,.10),I3,'grain',BE,.03,3.)
    for i in range(16):                                         # what you see through it
        for k,(c,a,w_) in enumerate((((.50,.74,1.),9,0),((.70,.80,.95),3.6,.9),((.45,.62,.70),3.,1.5),((.36,.58,.32),2.1,1.1))):
            x0,x1=X0+12*i/16,X0+12*(i+1)/16; y=lambda x:min(4.45,a+(.55*math.sin(x*w_+k)+.25*math.sin(x*w_*2.7) if k else 0)); s.quad([(x0,1.35,z+.06+.004*k),(x1,1.35,z+.06+.004*k),(x1,max(1.36,y(x1)),z+.06+.004*k),(x0,max(1.36,y(x0)),z+.06+.004*k)],'sky',np.array(c),99,np.zeros((4,2))+.5,1.)
    [s.box((x,2.9,z+.12),(.06,1.6,.05),I3,'grain',BE,0,3.) for x in(15.,18.,21.)]; s.box((18,2.9,z+.12),(6.,.05,.05),I3,'grain',BE,0,3.); s.box((18,1.25,z+.25),(6.4,.08,.3),I3,'grain',BE,.02,3.); [s.lamp((x,2.9,-20.4),(.75,.88,1.),9.) for x in(14.,18.,22.)]; [s.banner((x,4.9,z+.35),1.1,3.5,'8E2F3A','E9B93A',I3,'stripe',rag=False,wave=.14) for x in(11.3,24.7)]
    s.box((26.2,1.,-9),(.38,1.,4.2),I3,'grain',(.90,.72,.55),.03,1.5,skip='-y') if 0 else None
    for z_ in(-13.,-9.,13.): s.kit('shelf',(27.6,0,z_),-90,1.3)
    for z_ in(8.5,17.5): s.banner((27.75,7.2,z_),1.7,3.6,'2F5FC0','E9B93A',yaw(-90),'cross')
    for x in(-18.,-10.,): s.banner((x,7.2,21.75),1.7,3.6,'C8352F','E9B93A',yaw(180),'disc')
    for x,z_ in((-23,14),(-23,17.5),(-18,16)): s.kit('table',(x,0,z_),x*3,1.1); [s.kit('chair',(x+d,0,z_+e),t,1.) for d,e,t in((-.5,1.1,180),(.6,-1.1,0))]; s.kit('mug',(x+.3,.9,z_),0,1.3); s.kit('candle',(x-.2,.9,z_),0,1.3); s.lamp((x-.2,1.5,z_),power=1.6)
    for x in(-13.,13.5): s.kit('barrel',(x,0,-20.7),x,1.1); s.kit('barrel',(x*1.09,0,-20.9),x*3,1.0)
    return s,dict(sun=(0,1,0),sunc=(0,0,0),sky=(.25,.23,.2),low=(.2,.18,.15),base=.10,soft=1,reach=70)
VIEWS=[((12,1.7,-3),(-6,1.8,-17)),((6,1.7,1),(1,2.4,14)),((-12,1.7,-3),(-27,2.2,-9)),((-14,1.7,10),(18,2.6,-14))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_lobby.jpg')
