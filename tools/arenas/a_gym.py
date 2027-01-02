from field import *
STL=(.62,.66,.74)
def truss(s,a,b,d=1.1,n=12,c=STL,r=.075):
    """A roof girder from a to b, d deep, made of round steel."""
    a,b=np.asarray(a,float),np.asarray(b,float); u=np.array([0,-d,0]); 
    for q in(-.18,.18):
        w=np.cross(b-a,[0,1,0]); w=w/np.linalg.norm(w)*q; s.tube(a+w,b+w,r,None,6,'steel',c,cap=False,cell=4)
    s.tube(a+u,b+u,r*1.15,None,6,'steel',c,cap=False,cell=4)
    for k in range(n):
        p,q=a+(b-a)*k/n,a+(b-a)*(k+1)/n; m=(p+q)/2+u; s.tube(p,m,r*.55,None,5,'steel',c,cap=False,cell=9); s.tube(m,q,r*.55,None,5,'steel',c,cap=False,cell=9)
def shell(s,hx,hz,H,wall,stripe,roof=(.52,.56,.64),pad=None,windows=True,lamps=(1.,.96,.88),power=34.,sky=(.72,.86,1.),free=()):
    """A sports hall: block walls with a painted band, high windows, steel girders, lamps."""
    for sd in range(4):
        L,d=(hx,hz) if sd%2==0 else (hz,hx); R=yaw(sd*90); f=lambda x,y,z:R@[x,y,z+d]
        s.box(f(0,H/2,.3),(L+.3,H/2,.3),R,'cinder',wall,0,1.5,skip='-y+y-x+x'); s.box(f(0,2.55,-.012),(L,.14,.012),R,'plain',stripe,0,3.); s.box(f(0,2.95,-.012),(L,.05,.012),R,'plain',stripe,0,3.); s.box(f(0,.11,-.02),(L,.11,.03),R,'plain',(.20,.22,.28),0,3.)
        n=int(round(L*2/8)); 
        for k in range(n+1):
            x=-L+2*L*k/n
            if sd in free and abs(x)<6: continue
            s.box(f(x,H/2,-.16),(.20,H/2,.20),R,'steel',STL,.02,2.,skip='-y+y'); s.box(f(x,.14,-.16),(.3,.14,.3),R,'steel',np.array(STL)*.8,.02,9)
        if windows:
            for k in range(n):
                x0,x1=-L+2*L*(k+.13)/n,-L+2*L*(k+.87)/n; y0,y1=H-5.2,H-1.9; s.box(f((x0+x1)/2,(y0+y1)/2,-.03),((x1-x0)/2+.12,(y1-y0)/2+.12,.05),R,'steel',(.85,.88,.92),.02,9); p=[f(x0,y0,-.09),f(x1,y0,-.09),f(x1,y1,-.09),f(x0,y1,-.09)][::-1]; s.quad(p,'sky',np.array([sky]*2+[np.array(sky)*[.86,.93,1.]]*2),999,np.zeros((4,2))+.5,1.); m=max(2,round((x1-x0)/1.4))
                for j in range(1,m): x=x0+(x1-x0)*j/m; s.box(f(x,(y0+y1)/2,-.10),(.04,(y1-y0)/2,.03),R,'steel',(.85,.88,.92),0,9)
                s.box(f((x0+x1)/2,(y0+y1)/2,-.10),((x1-x0)/2,.04,.03),R,'steel',(.85,.88,.92),0,9); s.lamp(f((x0+x1)/2,(y0+y1)/2,-2.2),sky,6.)
    s.quad([(-hx-.3,H,-hz-.3),(hx+.3,H,-hz-.3),(hx+.3,H,hz+.3),(-hx-.3,H,hz+.3)],'steel',roof,3.) ; q=s.q['steel'][-1]
    if np.cross(q[0][1]-q[0][0],q[0][3]-q[0][0])[1]>0: s.q['steel'][-1]=(q[0][::-1],q[1][::-1],q[2],q[3],q[4])
    for x in np.arange(-hx+4,hx,8.): truss(s,(x,H-.15,-hz),(x,H-.15,hz),1.15,14)
    for z in np.arange(-hz+2.,hz,4.): s.box((0,H-.1,z),(hx,.06,.05),I3,'steel',STL,0,4.)
    for x in np.arange(-hx+8,hx-4,8.):
        for z in((-hz*.55,0,hz*.55)): s.lathe((x,H-2.0,z),[(.55,0),(.50,.12),(.22,.42),(.08,.55),(.05,1.9)],14,'steel',(.30,.33,.40)); s.tube((x,H-1.985,z),(x,H-1.99,z),.48,None,14,'plain',(1.5,1.45,1.3),cap=True,cell=9); s.lamp((x,H-2.6,z),lamps,power)
        for z in((-hz*.55,0,hz*.55)): 
            for k in range(14): a0,a1=k*.4488,(k+1)*.4488; c=np.array([x,H-2.0,z]); s.quad([c,c+[math.cos(a0)*.5,0,math.sin(a0)*.5],c+[math.cos(a1)*.5,0,math.sin(a1)*.5],c+[math.cos(a1)*.5,0,math.sin(a1)*.5]],'sky',(1.5,1.45,1.3),9,np.zeros((4,2))+.5,1.)
def line(s,p,q,w=.05,c=(.95,.95,.93),y=.008):
    p,q=np.array([p[0],0,p[1]],float),np.array([q[0],0,q[1]],float); d=q-p; L=np.linalg.norm(d); d/=L; n=np.array([-d[2],0,d[0]])*w/2; e=d*w/2; s.flat(np.array([p-n-e,q-n+e,q+n+e,p+n-e])+[0,y,0],'plain',c,2.)
def arc(s,c,r,a0,a1,w=.05,col=(.95,.95,.93),y=.008,n=32):
    for k in range(n):
        f=lambda t,q:np.array([c[0]+math.cos(t)*q,y,c[1]+math.sin(t)*q]); t0,t1=[math.radians(a0+(a1-a0)*(k+i)/n) for i in(0,1)]; s.flat([f(t0,r-w/2),f(t0,r+w/2),f(t1,r+w/2),f(t1,r-w/2)],'plain',col,9)
def disc(s,c,r,col,y=.005,n=28,mat='plain'):
    for k in range(n): t0,t1=k*2*math.pi/n,(k+1)*2*math.pi/n; f=lambda t:np.array([c[0]+math.cos(t)*r,y,c[1]+math.sin(t)*r]); s.flat([(c[0],y,c[1]),f(t0),f(t1),f(t1)],mat,col,9)
def stands(s,rows,hx,side,cols,step=.8):
    """Seats: rows = (z, height) from the front, side = +1 or -1."""
    for i,(z,y,hz) in enumerate(rows):
        s.box((0,y/2,side*z),(hx,y/2,hz),I3,'plain',(.55,.57,.62),.02,2.5,skip='-y'); s.box((0,y-.03,side*(z-hz+.03)),(hx,.035,.04),I3,'steel',(.95,.80,.25),0,4.)
        n=int(2*hx/step/1.0)
        for k in range(n):
            x=-hx+step*(k+.5)+(2*hx-n*step)/2
            if abs(abs(x)-hx*.5)<.55 : continue
            c=np.array(rgb(cols[(k//9+i)%len(cols)]))*(.9+.15*s.r.random()); s.box((x,y+.09,side*(z+.02)),(.30,.035,.20),I3,'plain',c,.015,9,skip='-y'); s.box((x,y+.27,side*(z+.24)),(.30,.20,.03),euler(-12*side,0,0),'plain',c,.015,9)
def make():
    """The basketball hall."""
    s=Arena('gym',23); B,M,O=read('gym'); WH=(.96,.96,.94); R_=(.84,.20,.16); BL=(.18,.38,.84)
    s.rect(-32,32,-21,21,0,'parquet',(1.05,1.,.94),1.3)
    shell(s,32,21,16,(1.02,.99,.92),(.95,.48,.14),free=(0,)); P=(.86,.42,.20)
    # the court: painted keys, rings, the three point line; hoops at x = +-16.6
    X,Z=18.2,10.2
    for a,b in(((-X,-Z),(X,-Z)),((-X,Z),(X,Z)),((-X,-Z),(-X,Z)),((X,-Z),(X,Z)),((0,-Z),(0,Z))): line(s,a,b,.07)
    for x0,x1,z0,z1 in((-32,-X,-21,21),(X,32,-21,21)): s.rect(x0+.3,x1-.3,-12.6,12.6,.004,'plain',(.20,.30,.50) if x0<0 else (.55,.18,.15),1.6)
    disc(s,(0,0),2.1,(.95,.52,.16)); arc(s,(0,0),2.1,0,360,.07); disc(s,(0,0),1.15,WH,.007); disc(s,(0,0),1.0,(.95,.52,.16),.009); [arc(s,(0,0),r,0,360,.05,WH,.010) for r in(.55,)]
    for q,c in((1,R_),(-1,BL)):
        s.rect(q*X,q*(X-5.8),-2.45,2.45,.005,'plain',c,1.2); [line(s,(q*X,z),(q*(X-5.8),z),.07) for z in(-2.45,2.45)]; line(s,(q*(X-5.8),-2.45),(q*(X-5.8),2.45),.07); arc(s,(q*(X-5.8),0),1.8,0,360,.06); hx=q*16.625; arc(s,(hx,0),1.25,90 if q>0 else -90,270 if q>0 else 90,.05); arc(s,(hx,0),8.8,97 if q>0 else -83,263 if q>0 else 83,.08,(1.,.86,.30),n=40)
        for k in range(4): z=2.45; [line(s,(q*(X-2.-k*.9),zz),(q*(X-2.-k*.9),zz+(.2 if zz>0 else -.2)),.06) for zz in(-z,z)]
        # the hoop
        s.box((q*17.06,3.45,0),(.035,.55,.9),I3,'plain',(.97,.98,1.),.01,9); [s.box((q*17.055,y,0),(.05,.035,.94),I3,'plain',c,0,9) for y in(2.9,4.0)]; [s.box((q*17.055,3.45,z),(.05,.58,.035),I3,'plain',c,0,9) for z in(-.9,.9)]; [s.box((q*17.01,y,0),(.016,.025,.31),I3,'plain',c,0,9) for y in(3.18,3.62)]; [s.box((q*17.01,3.4,z),(.016,.24,.025),I3,'plain',c,0,9) for z in(-.29,.29)]
        for z in(-.45,.45): s.tube((q*17.1,3.75,z),(q*19.95,3.55,z*.25),.045,None,6,'steel',(.25,.28,.36),cell=9); s.tube((q*17.1,3.05,z),(q*19.95,3.35,z*.25),.04,None,6,'steel',(.25,.28,.36),cell=9)
        s.box((q*19.975,1.9,0),(.15,1.9,.15),I3,'steel',(.25,.28,.36),.02,2.); s.box((q*19.975,1.,0),(.30,1.,.30),I3,'plain',c,.08,1.5); s.box((q*20.6,.16,0),(1.1,.16,.7),I3,'steel',(.25,.28,.36),.04,2.)
        n=18
        for k in range(n): a0,a1=k*2*math.pi/n,(k+1)*2*math.pi/n; s.tube((hx+math.cos(a0)*.3,3.05,math.sin(a0)*.3),(hx+math.cos(a1)*.3,3.05,math.sin(a1)*.3),.018,None,5,'plain',(1.,.40,.10),cap=False,cell=9)
        for k in range(12):                                     # the net
            for y0,y1,r0,r1,d in((3.04,2.9,.29,.25,.5),(2.9,2.76,.25,.205,.5),(2.76,2.62,.205,.18,.5)):
                for e in(-1,1): a,b=k*.5236,(k+e*d)*.5236; s.tube((hx+math.cos(a)*r0,y0,math.sin(a)*r0),(hx+math.cos(b)*r1,y1,math.sin(b)*r1),.006,None,3,'plain',(1.,1.,1.),cap=False,cell=9)
        disc(s,(q*26,0),2.1,c,.006); arc(s,(q*26,0),1.75,0,360,.14,WH,.008)
        s.box((q*31.85,2.,0),(.1,1.6,9.),I3,'cloth',np.array(c)*.95,.06,1.5); [s.box((q*31.78,2.,z),(.06,1.6,.015),I3,'plain',(.15,.15,.18),0,9) for z in np.arange(-7.5,8,1.5)]     # soft mats on the wall
        for k,z in enumerate((-15.5,15.5)): s.banner((q*31.5,13.2,z),2.4,4.6,'D63C3A' if q>0 else '306CD6','FFD25A',yaw(-90*q),'disc' if k else 'cross')
    stands(s,[(13.5,.44,.42),(14.3,1.32,.42),(15.1,2.2,.42)],17,1,('E07A22','F0A040','E07A22')); stands(s,[(13.5,.44,.42),(14.3,1.32,.42),(15.1,2.2,.42),(15.9,3.08,.42),(16.7,3.96,.42)],17,-1,('E07A22','F0A040','E07A22'))
    for b in B:                                                 # the board with the score
        if b.c=='141824': s.box(b.at,b.half,b.R,'panel',(.09,.11,.16),.02,2.)
        if b.c=='F28A2E' and b.at[1]>7: s.box(b.at,b.half+[.06,.02,.05],b.R,'steel',(.95,.50,.16),.03,9)
        if b.c=='3A4152' and b.at[1]>9: s.box(b.at,b.half,b.R,'steel',(.3,.34,.42),0,9)
    for x in(-8.5,8.5): s.box((x,11.9,20.2),(.06,.06,.9),I3,'steel',STL,0,9)
    for x in(-23.,23.):                                         # benches, a rack with balls, doors
        for z in(-19.8,19.8): s.box((x,.45,z),(2.6,.05,.25),I3,'pine',(1.,.95,.9),.02,2.); [s.box((x+d,.2,z),(.05,.22,.22),I3,'steel',(.3,.33,.4),0,9) for d in(-2,0,2)]
        s.box((x*1.18,1.25,20.93),(1.1,1.25,.05),I3,'steel',(.30,.42,.62),.03,9); s.box((x*1.18,1.25,20.9),(.02,1.22,.06),I3,'plain',(.15,.18,.25),0,9); [s.box((x*1.18+d,1.1,20.86),(.03,.2,.04),I3,'steel',(.9,.9,.95),0,9) for d in(-.15,.15)]
    at=np.array([-27.5,0,19.9]); [s.tube(at+[-1.2,y,z],at+[1.2,y,z],.025,None,5,'steel',STL,cell=9) for y in(.35,.85,1.35) for z in(-.14,.14)]; [s.tube(at+[x,0,0],at+[x,1.6,0],.04,None,6,'steel',STL,cell=9) for x in(-1.25,1.25)]
    for y in(.35,.85,1.35):
        for k in range(7): c=at+[-.98+k*.33,y+.13,0]; s.ball(c,.14,'plain',(.92,.46,.16),1,0.)
    return s,dict(sun=(0,1,0),sunc=(0,0,0),sky=(.3,.32,.36),low=(.25,.25,.26),base=.16,soft=1,reach=80)
VIEWS=[((-9,1.7,-6),(14,2.8,3)),((0,1.7,-10),(-6,6.5,21)),((24,1.7,8),(-4,3,-9)),((10,5,16),(-14,0,-9))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_gym.jpg')
