from field import *
ST=(.95,.98,1.05); ST2=(1.10,1.12,1.18); IR=(.55,.57,.65)
def spikes(s,a,b,h=1.2,step=.42):
    a,b=np.asarray(a,float),np.asarray(b,float); n=int(np.linalg.norm(b-a)/step)
    for k in range(n): p=a+(b-a)*(k+.5)/n; s.tube(p,p+[0,h,0],.022,None,4,'iron',IR,cap=False,cell=9); s.tube(p+[0,h,0],p+[0,h+.18,0],.05,.0,4,'iron',IR,cap=False,cell=9)
    for y in(.15,h-.15): s.beam(a+[0,y,0],b+[0,y,0],.02,.03,mat='iron',tint=IR,cell=9)
def stone(s,at,t,k,lean=(0,0)):
    at=np.asarray(at,float); R=euler(lean[0],t,lean[1]); P=lambda x,y,z:at+R@[x,y,z]; c=np.array(ST2)*(.75+.35*s.r.random()); w,h,d=.40,.62,.09
    s.box(P(0,.07,0),(w+.14,.09,d+.12),R,'plain',c*.8,.03,9)
    if k==0: n=8
    elif k==1: n=2
    else: n=3
    V=[(-w,0),(w,0),(w,h)]+[(math.cos(a)*w,h+math.sin(a)*w*(.9 if n>2 else 1.1)) for a in np.linspace(0,math.pi,n+1)[1:-1]]+[(-w,h)]; m=len(V); mid=(0,h*.6)
    for q in(-1,1):
        for i in range(m): a,b=V[i],V[(i+1)%m]; p=np.array([P(*mid,q*d),P(*a,q*d),P(*b,q*d),P(*b,q*d)]); p=p if q>0 else p[[0,2,1,1]]; s.quad(p,'plain',c,9)
    for i in range(m): a,b=V[i],V[(i+1)%m]; s.quad([P(*b,d),P(*a,d),P(*a,-d),P(*b,-d)],'plain',c*.85,9)
    for y,l in((h*.98,.2),(h*.78,.27),(h*.6,.22)): s.box(P(0,y,-d-.004),(l,.022,.012),R,'plain',(.18,.19,.22),0,9)
def pumpkin(s,at,r,turn):
    at=np.asarray(at,float); n=14; an=np.arange(n+1)*2*math.pi/n; prof=[(.25,.02),(.8,.12),(1.,.42),(.9,.72),(.55,.92),(.12,.86)]
    for (r0,y0),(r1,y1) in zip(prof[:-1],prof[1:]):
        for k in range(n): w0,w1=1-.10*(k%2),1-.10*((k+1)%2); f=lambda q,y,a,w:at+np.array([math.cos(a)*q*w,y,math.sin(a)*q*w])*r; s.quad([f(r0,y0,an[k+1],w1),f(r0,y0,an[k],w0),f(r1,y1,an[k],w0),f(r1,y1,an[k+1],w1)],'plain',(.95,.45,.12),9)
    s.tube(at+[0,.85*r,0],at+[.05*r,1.15*r,0],.09*r,.06*r,5,'plain',(.35,.45,.15)); R=yaw(turn); g=(1.,.80,.25)
    for V in([(-.45,.62),(-.15,.62),(-.3,.82)],[(.15,.62),(.45,.62),(.3,.82)],[(-.5,.42),(.5,.42),(.25,.24),(-.25,.24)]):
        p=np.array([at+R@[x*r,y*r,(math.sqrt(max(0,1-x*x))*.98+.03)*r] for x,y in V]); p=np.vstack([p,p[-1:]]) if len(p)==3 else p; n_=np.cross(p[1]-p[0],p[2]-p[0]); p=p if n_@(R@np.array([0,0,1.]))>0 else p[::-1]; s.quad(p,'plain',g,9,glow=1.3)
    s.lamp(at+R@np.array([0,.5*r,r*1.5]),(1,.55,.18),.8)
def door(s,at,w,R):
    s.planks(at+[0,1.6,0],(w,1.6,.09),R,'grain',(.62,.50,.42),'y','x',.3); [s.box(at+np.array([0,y,0])+R@np.array([0,0,q*.11]),(w,.07,.02),R,'iron',IR,0,9) for y in(.6,1.6,2.6) for q in(-1,1)]
    for q in(-1,1):
        p=at+[0,1.6,0]+R@np.array([0,0,q*.15]); s.tube(p,p+R@np.array([0,0,q*.05]),.36,None,16,'plain',(.95,.68,.20),cell=9); s.box(p+R@np.array([0,-.02,q*.07]),(.07,.13,.02),R,'plain',(.1,.08,.06),0,9); s.ball(p+R@np.array([0,.1,q*.06]),.10,'plain',(.1,.08,.06),1,0.)
def make(doors=False):
    """An old graveyard at night: a full moon, bare trees, crypts, lanterns in the mist and iron fences."""
    s=Arena('zombies',19); B,M,O=read('zombies')
    if doors:
        out={}
        for i,(at,R) in enumerate((((-12.,0,-6.),I3),((12.,0,-6.),I3),((0,0,8.),yaw(90)))): d=Arena('door%d'%i,i); door(d,np.array(at),1.6,R); out[i+1]=d
        return out
    B=[b for b in B if b.sec==0]; free=blocked(B)
    s.rect(-24,24,-24,24,0,'moor',(1.9,2.0,1.9),1.1); path=(1.0,1.0,1.05)
    for x0,x1,z0,z1 in((-1.3,1.3,-22,-7.),(-13,13,-9.5,-7.5),(-13,-11,-7.5,9),(11,13,-7.5,9),(-11,11,7,9)): s.rect(x0,x1,z0,z1,.018+.003*(x1%2),'cobble',path,1.1)
    for sd in range(4):
        R=yaw(sd*90); f=lambda x,y,z:R@[x,y,z+24.]; s.box(f(0,1.35,.35),(24.5,1.35,.35),R,'block',ST2,0,1.3,skip='-y'); s.box(f(0,2.78,.35),(24.6,.10,.48),R,'block',ST,.04,3.)
        for k in range(-5,6): s.box(f(k*4.4,1.9,.3),(.42,1.9,.46),R,'block',ST2,.05,2.,skip='-y'); s.box(f(k*4.4,3.9,.3),(.54,.12,.58),R,'block',ST,.04,9); s.ball(f(k*4.4,4.24,.3),.26,'plain',(.50,.52,.56),1,0.) if k%2 else None
        for k in range(-5,5): spikes(s,f(k*4.4+.45,2.85,.35),f(k*4.4+3.95,2.85,.35),1.15)
    for b in B:
        h=b.half
        if b.c=='none': continue
        if b.c=='6A6C74' and h[1]==2: s.box(b.at-[0,.15,0],h-[0,.15,0],b.R,'block',ST2,0,1.2,skip='-y'); s.box(b.at+[0,1.78,0],h*[1,0,1]+[.1,.12,.1],b.R,'block',ST,.05,2.); i=0 if h[0]>h[2] else 2; n=int(h[i]*2/3.3); [s.box(b.at+np.array([(-h[i]+h[i]*2*(k+.5)/max(1,n)) if i==0 else 0,-.1,(-h[i]+h[i]*2*(k+.5)/max(1,n)) if i==2 else 0]),(.34,1.9,.52) if i==0 else (.52,1.9,.34),I3,'block',ST,.05,2.) for k in range(n)]
        elif b.c=='55575F' and abs(b.at[1]-3.6)<.1 and h.max()<2: s.box(b.at,h,b.R,'block',ST2,.05,2.); i=0 if h[0]>h[2] else 2; [s.box(b.at*[1,0,1]+np.array([q*1.75 if i==0 else 0,2.,q*1.75 if i==2 else 0]),(.24,2.,.62) if i==0 else (.62,2.,.24),I3,'block',ST,.05,2.) for q in(-1,1)]
        elif b.c=='3B2F26' and b.solid: s.bare(b.at*[1,0,1],h[1]*2*1.05,(.62,.58,.60))
        elif b.c=='6B4A2E' and h[0]==4: s.planks(b.at+[0,.5,0],(4.1,.05,.9),I3,'grain',(.75,.65,.58),'x','z',.3); s.planks(b.at-[0,.03,-.0],(3.9,.45,.7),I3,'grain',(.55,.47,.42),'x','y',.3); [s.kit('candle',(x,1.05,-23+.2*math.sin(x*9)),0,1.3) for x in(-3.2,-1.1,1.6,3.4)]; [s.lamp((x,1.5,-22.8),power=1.6) for x in(-2.2,2.5)]
        elif b.c=='55575F' and h[0]==2.4:                       # crypts
            c=b.at*[1,0,1]; s.box(c+[0,1.5,0],(2.4,1.5,2.),I3,'block',ST2,.05,1.2,skip='-y'); s.box(c+[0,.15,-.2],(2.7,.15,2.4),I3,'block',ST,.05,2.); s.box(c+[0,3.1,0],(2.75,.14,2.35),I3,'block',ST,.05,2.); s.arch(c+[0,.3,-2.0],1.3,2.2,.16,yaw(180),'block',ST2,.28,9,inside=(.05,.12,.08)); s.bars(c+[0,.3,-2.1],1.3,2.2,yaw(180),.22,IR); s.lamp(c+[0,1.3,-2.9],(.35,1.,.55),2.6)
            A=c+[0,3.24,0]
            for q in(-1,1): p=np.array([A+[q*2.85,0,-2.4],A+[q*2.85,0,2.4],A+[0,1.3,2.4],A+[0,1.3,-2.4]]); s.quad(p if q<0 else p[::-1],'slate',(1.05,1.05,1.15),1.5); z=-2.25*1; 
            for z in(-2.25,2.25): p=np.array([A+[-2.7,0,z],A+[2.7,0,z],A+[0,1.25,z],A+[0,1.25,z]]); s.quad(p if z>0 else p[[1,0,2,2]],'block',ST2,2.)
            for q in(-1.9,1.9): s.column(c+[q,.3,-2.2],2.7,.19,'block',ST2,8,False); 
            s.ball(A+[0,1.45,-2.2],.22,'plain',(.62,.64,.68),1,0.)
        elif b.c=='1C1A18' and h[1]<.1 : 
            s.box(b.at+[0,-.02,0],h+[.0,.0,.0],I3,'plain',(.05,.05,.06),0,9); 
            for k in range(16): a=k*6.283/16; s.ball(b.at+[math.cos(a)*(h[0]+.18),.0,math.sin(a)*(h[2]+.18)],.17+.12*s.r.random(),'earth',(.45,.38,.34),0,.15,squash=(1.2,.7,1.))
            s.lamp(b.at+[0,.8,0],(.30,.95,.50),1.3)
        elif b.c=='FFE08A': p=b.at*[1,0,1]; s.tube(p,p+[0,.35,0],.13,.08,8,'iron',IR); s.tube(p+[0,.3,0],p+[0,2.75,0],.05,.04,7,'iron',IR,cell=9); s.kit('lantern',p+[0,2.95,0],0,1.35); s.lamp(p+[0,3.0,0],(1,.68,.32),9.)
    R_=np.random.default_rng(5); i=0
    for b in B:
        if b.c=='6A6C74' and abs(b.half[0]-.4)<.01 and abs(b.half[1]-.45)<.01:
            p=b.at*[1,0,1]; stone(s,p,b.turn[1],i%3,(b.turn[0],b.turn[2])); R=yaw(b.turn[1]); i+=1; s.ball(p+R@np.array([0,-.05,-1.]),.95,'earth',(.55,.47,.42),2,.08,squash=(.62,.20,1.05)); 
            if i%3==0: s.kit('candle',p+R@np.array([.3,0,-.35]),0,1.5); s.lamp(p+R@np.array([.3,.45,-.45]),power=.5)
        if b.c=='6A6C74' and b.half[1]==.55 and not b.solid: stone(s,b.at*[1,0,1],90 if b.half[0]<b.half[2] else 0,0,(4,0))
    for x,z,r,t in((-2.6,-10.2,.42,200),(2.9,-10.4,.34,170),(-10.2,-7.9,.38,120),(10.4,-8.1,.45,230),(-3.3,-22.,.36,10),(-21.4,20.6,.4,140),(21.5,20.4,.33,220),(1.9,5.,.36,160)): free(x,z) or pumpkin(s,(x,0,z),r,t)
    grass(s,900,23.5,23.5,lambda x,z:free(x,z),(1.1,1.15,1.0),.42,'moor'); [s.rock((x,0,z),.10+.2*s.r.random(),(.62,.66,.74),sub=1,mat='plain') for x,z in zip(s.r.uniform(-23,23,40),s.r.uniform(-23,23,40)) if not free(x,z)]
    s.land(24.8,24.8,28.,'moor',(1.7,1.8,1.75),6.,51,rocktint=(.50,.54,.66))
    k=0
    while k<16:
        a=s.r.random()*6.28; x,z=math.cos(a),math.sin(a); m=max(abs(x),abs(z))/24.8; d=5+15*s.r.random(); w=(x/m+x*d,z/m+z*d); k+=1; (s.bare((w[0],s.height(*w)-.1,w[1]),9+4*s.r.random(),(.50,.48,.52)) if k%2 else s.tree((w[0],s.height(*w)-.1,w[1]),11+4*s.r.random(),'pine',tint=(.55,.72,.72)))
    # a ruined chapel on the hill behind the crypts
    c=np.array([0,s.height(0,37)-.5,37.]); s.box(c+[0,5,2],(4,5,.5),I3,'block',ST2,.05,2.); s.box(c+[-4,3,-1],(.5,3,3.5),I3,'block',ST2,.05,2.); s.box(c+[4,2,-1],(.5,2,3.5),I3,'block',ST2,.05,2.); s.quad([c+[4,10,1.5],c+[-4,10,1.5],c+[0,14,1.5],c+[0,14,1.5]],'block',ST2,3.); s.arch(c+[0,3.5,1.5],2.6,5,.2,yaw(180),'block',ST2,.4,11,inside=(.30,.42,.60)); turret(s,c+[6,0,2],1.8,13,'slate',None,1.5,12,'block',ST2,(1.,1.,1.1))
    dome(s,(.030,.045,.11),(.22,.28,.42),(.10,.14,.22),stars=420,moon=(33,24,11.,(1.,.97,.86)),clouds=7,cloudc=(.30,.36,.50))
    return s,dict(sun=(.34,.54,.77),sunc=(.42,.55,.86),sky=(.10,.14,.25),low=(.07,.09,.12),base=.012)
from a_castle import turret
VIEWS=[((0,1.7,-20),(3,2.6,6)),((-16,1.7,0),(-10,2.5,22)),((6,1.7,4),(18,3,21)),((-44,34,-44),(0,0,0))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_zombies.jpg')
