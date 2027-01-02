from field import *
def make():
    s=Arena('paint',7); B,M,O=read('paint'); T=(1.,1.,1.); RED=(.80,.20,.17); BLU=(.20,.40,.82); free=blocked(B)
    s.rect(-40,40,-26,26,0,'field',(1.05,1.05,.95),1.4); palisade(s,40,26,3.6,8.,(1.05,.98,.9)); drums(s,B)
    for b in B:
        h=b.half
        if b.skip or b.c=='none' or b.name!='-' or b.c in('@p_ground','@p_fence'): continue
        red=b.at[0]>0
        if b.c=='@p_wood': boardwall(s,b,(1.15,1.05,.95),rag=.10 if b.at[1]<2 and h[1]<1 else 0)
        elif b.c=='@p_crate': s.crate(b.at,h,b.R,(1.15,1.08,1.),kind=int(s.r.random()*2))
        elif b.c=='8F6231': deck(s,b,(1.1,1.02,.92))
        elif b.c=='5E3F1E': log_post(s,b,.17)
        elif b.c in('D63C3A','306CD6') and h[1]<.1 and h[2]>3: trim(s,b,rgb(b.c)*1.05)
        elif b.c in('D63C3A','306CD6'): c=rgb(b.c); s.tube(b.at-[0,.05,0],b.at+[0,.07,0],2.1,2.05,24,'plain',(.92,.92,.9),cell=9); s.tube(b.at,b.at+[0,.085,0],1.75,None,24,'plain',c,cell=9); s.tube(b.at,b.at+[0,.095,0],.7,None,20,'plain',(.95,.95,.92),cell=9)
        elif b.c=='141824': board(s,b)
        elif b.c=='F28A2E': s.wood(b.at,h+[.1,.04,.05],b.R,'beam',(1.3,1.1,.8),'x')
        else: print('?',b)
    for x in(-4.0,4.0): s.tube((x,0,26.05),(x,7.2,26.05),.16,.13,8,'beam')
    # the house in the middle: corner posts, a sign, a roof of cloth on poles
    for x in(-4.25,4.25):
        for z in(-4.5,4.5): s.tube((x,0,z),(x,5.3,z),.13,.10,8,'beam')
    for q in(-1,1): 
        G=[[np.array([x,5.25+.55*(1-abs(x)/4.25)-.16*math.sin(math.pi*t),q*4.5*t]) for x in np.linspace(-4.25,4.25,7)] for t in np.linspace(0,1,5)]; s.sheet(G,'cloth',(.52,.58,.36) ,tile=2.)
    for q,c in((1,'D63C3A'),(-1,'306CD6')):
        s.flag((q*33,3.2,8.2),1.9,1.1,c,turn=20,pole=3.2); s.flag((q*33,3.2,-8.2),1.9,1.1,c,turn=-10,pole=3.2); s.flag((q*17-q*2.5,2.4,q*19.4),1.6,.9,c,pole=3.,turn=40)
        s.banner((q*33-q*.28,2.9,0),2.4,2.2,c,'F4F6FA',yaw(-90*q),'disc')
        # tyres, spools, bags: only where the old map had nothing to bump into at hip height, so they stay at the fence
        for x,z,k in((38.9,12,3),(38.8,13.1,2),(38.9,-9.,4),(38.9,-16.5,2),(30,25.2,3),(20.6,25.2,2),(8.5,25.2,4),(-12,25.2,3)): s.tyres((q*x,0,q*z),k)
        for x,z in((38.6,5.),(24.5,24.9),(-4.,24.9)): s.spool((q*x,0,q*z),.75,.85,s.r.random()*90)
        for x,z in((12.5,25.),(34,25.)): s.sandbags((q*x,.36,q*z),(1.5,.36,.28),0)
        s.kit('table',(q*36.5,0,q*18.5),90); [s.kit('bench',(q*(36.5+d),0,q*18.5),90) for d in(-1.1,1.1)]; s.kit('box',(q*36.5,.9,q*18.2),20)
        bunting(s,(q*33,3.3,16),(q*33,3.3,26),10); bunting(s,(q*33,3.3,-26),(q*33,3.3,-16),10); bunting(s,(q*33,3.3,8),(q*33,3.3,16),8)
    bunting(s,(4.25,5.2,4.5),(14.5,3.2,14.5),16); bunting(s,(-4.25,5.2,-4.5),(-14.5,3.2,-14.5),16)
    # splashes of paint on walls and ground
    cols=[rgb(c) for c in('F2C230','3FB868','F28A2E','A85CE0','FF5FA2','35C5E8')]
    def splash(at,R,r,c):
        n=11; a=np.arange(n)*6.283/n+s.r.random(); q=r*(.55+.7*s.r.random(n)); V=[np.array([math.cos(x)*y,math.sin(x)*y,0]) for x,y in zip(a,q)]
        for i in range(0,n,1): p=np.array([[0,0,0],V[i],V[(i+1)%n],V[(i+1)%n]]); s.quad(at+p@R.T,'plain',c,9)
    W=[b for b in B if b.c=='@p_wood' and b.half[1]>.5]
    for b in W:
        for q in(-1,1):
            for _ in range(2):
                th=0 if b.half[0]<b.half[2] else 2; lo=2-th; c=np.zeros(3); c[lo]=s.r.uniform(-.8,.8)*b.half[lo]; c[1]=s.r.uniform(-.7,.7)*b.half[1]; c[th]=q*(b.half[th]*.72+.03); R=b.R@(yaw(90*q) if th==0 else yaw(0 if q>0 else 180)); splash(b.at+b.R@c,R,.10+.16*s.r.random(),cols[int(s.r.random()*6)])
    for _ in range(70): x,z=s.r.uniform(-38,38),s.r.uniform(-24,24); free(x,z) or splash(np.array([x,.012+.004*s.r.random(),z]),euler(-90,0,0),.12+.25*s.r.random(),cols[int(s.r.random()*6)])
    grass(s,650,39.5,25.5,free,(1.,1.,.9)); [s.rock((x,.0,z),.12+.16*s.r.random(),(.95,.92,.85),sub=1,mat='plain') for x,z in((s.r.uniform(-39,39),s.r.uniform(-25,25)) for _ in range(40)) if not free(x,z)]
    s.land(40.4,26.4,26.,'grass',(1.05,1.05,.9),5.,8); s.woods(40.4,26.4,44,4,21,9,16,tint=(.95,1.02,.75))
    dome(s,(.20,.46,.86),(.82,.91,1.),(.62,.76,.88),clouds=12)
    return s,dict(sun=(.42,.80,-.45),sunc=(2.0,1.85,1.5),sky=(.50,.62,.85),low=(.50,.56,.42))
VIEWS=[((36,1.7,-4),(0,2,4)),((-10,1.7,20),(6,2.4,-4)),((2,4.3,0),(30,1,10)),((-62,45,-62),(0,0,0))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_paint.jpg')
