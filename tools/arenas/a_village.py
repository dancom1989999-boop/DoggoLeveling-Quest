from field import *
sys.path.insert(0,'/root/x/quest/tools'); import village as V
TB=(1.05,.88,.74)
def house(s,i,x,z,w,d,h,f):
    """One of the houses you can walk into: the same walls, door and window as the boxes of village.py, but built like a real one."""
    wc=((1.02,.94,.80),(.98,.84,.62),(.90,.90,.86),(1.0,.88,.70))[i%4]; roof=('tiles_red','tiles_blue','tiles_red','slate')[(i*3+1)%4]; rt=((1.1,1.,.95),(1.05,1.08,1.2),(.92,.82,.78),(1.2,1.2,1.25))[(i*3+1)%4]; t=.15; wz=d*.18; dx=w*.12*(1 if i%2 else -1); g=.95
    s.rect(x-w/2,x+w/2,z-d/2,z+d/2,.125,'floor',(1.25,1.1,.95),1.2)
    def wall(cx,cz,hw,ax,y0,y1):                                # a piece of wall: hw half its length, ax 0 = runs along x
        if hw<.03 or y1-y0<.03: return
        hh=(hw,(y1-y0)/2,t) if ax==0 else (t,(y1-y0)/2,hw); s.box((cx,(y0+y1)/2,cz),hh,I3,'plain',wc,0,1.3,skip='-y' if y0<.1 else '')
        if y0<.1: s.box((cx,.22,cz),(hh[0]+.06,.22,hh[2]+.06),I3,'wall',(1.02,.98,.90),.04,2.,skip='-y')
    def post(px,pz,y0,y1): s.box((px,(y0+y1)/2,pz),(.11,(y1-y0)/2,.11) if 0 else (.10+.08*(abs(abs(px-x)-w/2)<.02),(y1-y0)/2,.10+.08*(abs(abs(pz-z)-d/2)<.02)),I3,'grain',np.array(TB)*(.55+.1*s.r.random()),0,2.,skip='-y+y')
    def rail(ax,cx,cz,hw,y): s.box((cx,y,cz),(hw,.09,.19) if ax==0 else (.19,.09,hw),I3,'grain',np.array(TB)*.58,0,2.5)
    wall(x-w/2,z,d/2,1,0,h); wall(x,z-f*d/2,w/2,0,0,h)
    for q in(1,-1): wall(x+w/2,z+q*(d/4+wz/2),d/4-wz/2,1,0,h)
    wall(x+w/2,z,wz,1,0,1.1); wall(x+w/2,z,wz,1,2.2,h)
    l0,l1,r0,r1=x-w/2,x+dx-g,x+dx+g,x+w/2; zf=z+f*d/2; wall((l0+l1)/2,zf,(l1-l0)/2,0,0,h); wall((r0+r1)/2,zf,(r1-r0)/2,0,0,h); wall(x+dx,zf,g,0,2.5,h)
    for px in np.linspace(x-w/2,x+w/2,5):
        post(px,z-f*d/2,.44,h)
        if abs(px-(x+dx))>g+.15: post(px,zf,.44,h)
    for pz in np.linspace(z-d/2,z+d/2,5):
        post(x-w/2,pz,.44,h); (abs(pz-z)>wz+.1 or abs(pz-z)<.01) and abs(pz-z)>.02 and post(x+w/2,pz,.44,h)
    rail(0,x,z-f*d/2,w/2+.15,h*.52); rail(0,x,z-f*d/2,w/2+.15,h-.08); rail(0,x,zf,w/2+.15,h-.08); rail(1,x-w/2,z,d/2+.15,h*.52); rail(1,x-w/2,z,d/2+.15,h-.08); rail(1,x+w/2,z,d/2+.15,h-.08)
    for a,b in((l0,l1),(r0,r1)): (b-a)>.9 and rail(0,(a+b)/2,zf,(b-a)/2,h*.52)
    for q in(1,-1): post(x+w/2,z+q*wz,1.1,2.2); s.planks((x+w/2+.26,1.65,z+q*(wz+.36)),(.03,.55,.30),I3,'grain',(((.48,.70,.46),(.45,.58,.80),(.80,.42,.34))[i%3]),'y','z',.15)        # window with shutters
    rail(1,x+w/2,z,wz+.1,1.1); rail(1,x+w/2,z,wz+.1,2.2); s.box((x+w/2+.33,1.0,z),(.16,.11,wz*.95),I3,'grain',np.array(TB)*.8,.02,9); [s.ball((x+w/2+.33+s.r.normal(0,.04),1.16,zz),.12,'leaves' if k%2 else 'plain',(1.,1.2,.8) if k%2 else rgb(('E8483E','F4C542','F4F6FA')[i%3]),0,.1) for k,zz in enumerate(np.arange(z-wz*.85,z+wz*.87,.15))]
    # the door stands open
    for q in(1,-1): s.box((x+dx+q*(g+.07),1.25,zf+f*.03),(.09,1.25,.22),I3,'grain',np.array(TB)*.6,.02,2.)
    s.box((x+dx,2.55,zf+f*.03),(g+.16,.09,.22),I3,'grain',np.array(TB)*.6,.02,2.); sd=1 if i%2 else -1; c=(x+dx+sd*(g+.95),1.24,zf+f*.24); s.planks(c,(.86,1.18,.045),I3,'grain',((.62,.42,.28),(.35,.50,.36),(.34,.44,.60))[i%3],'y','x',.24); [s.box((c[0],y,c[2]+f*.055),(.80,.04,.015),I3,'iron',(.8,.8,.9),0,9) for y in(.6,1.9)]; s.box((x+dx,.07,zf+f*.55),(g+.1,.07,.42),I3,'wall',(1.1,1.05,.96),.03,9,skip='-y'); s.kit('lantern',(x+dx-sd*(g+.45),1.95,zf+f*.34),0,1.); s.lamp((x+dx-sd*(g+.45),1.9,zf+f*.8),power=1.5)
    # roof and gables
    a=34; run=d/2+.5; rise=run*math.tan(math.radians(a)); top=h+rise-.3+.10; lo=h-.3; X0,X1=x-w/2-.45,x+w/2+.45; L=run/math.cos(math.radians(a))
    for q in(1,-1):
        p=np.array([(X0,lo+.10,z+q*run),(X1,lo+.10,z+q*run),(X1,top+.0,z),(X0,top+.0,z)]); u=np.array([[0,0],[X1-X0,0],[X1-X0,L],[0,L]])/TILE[roof]; 
        if q<0: p,u=p[[1,0,3,2]],u[[1,0,3,2]]
        s.quad(p,roof,rt,1.6,u); s.quad(p[::-1]-[0,.16,0],'board',(.9,.75,.62),1.6)
        for xx in(X0,X1): s.beam((xx,lo+.0,z+q*run),(xx,top-.08,z),.05,.12,tint=(1.1,.95,.85))
        s.beam((X0,lo+.02,z+q*run),(X1,lo+.02,z+q*run),.06,.07,tint=(1.1,.95,.85),cell=3.)
        for xx in(x-w/2,x+w/2):
            for sg in(1,-1):
                P=np.array([(xx+sg*t,h-.02,z-d/2*(q>0)*0),(xx+sg*t,h-.02,z+q*d/2),(xx+sg*t,top-.20,z),(xx+sg*t,top-.20,z)]); n=np.cross(P[1]-P[0],P[2]-P[0]); s.quad(P if n[0]*sg>0 else P[[0,2,1,1]],'plain',wc,9)
            s.beam((xx,h,z+q*d/2*.96),(xx,top-.25,z),.19,.09,tint=(1.1,.95,.85)) 
    s.beam((X0,top+.02,z),(X1,top+.02,z),.10,.09,tint=(1.2,1.,.9),cell=3.)
    for k in(-.3,.3): s.box((x+w*k,h-.02,z),(.10,.11,d/2),I3,'grain',np.array(TB)*.55,0,2.)
    s.box((x-w*.3,top-.1,z-f*d*.2),(.36,1.1,.36),I3,'brick' if i%2 else 'cobble',(1.1,1.,.9),.03,9); s.box((x-w*.3,top+1.05,z-f*d*.2),(.44,.08,.44),I3,'wall',(1.1,1.05,.95),.03,9)
    # inside
    bx,bz=x-w/2+1.2,z-f*(d/2-1.5); c=rgb(('C8505A','4A7DB8','74B068')[i%3]); s.box((bx,.34,bz),(.78,.22,1.18),I3,'grain',np.array(TB)*.75,.03,2.); s.pillow((bx,.66,bz+f*.1),(.74,.16,1.0),I3,c,tile=1.,n=5); s.pillow((bx,.78,bz-f*.85),(.52,.11,.22),I3,(.97,.95,.90),n=5); s.box((bx,.7,bz-f*1.18),(.80,.62,.05),I3,'grain',np.array(TB)*.7,.03,2.)
    tx,tz=x+w*.2,z-f*d*.15; s.box((tx,.85,tz),(.85,.045,.55),I3,'grain',np.array(TB)*1.05,.02,2.); [s.box((tx+a*.72,.48,tz+b*.42),(.05,.34,.05),I3,'grain',np.array(TB)*.8,0,9) for a in(-1,1) for b in(-1,1)]; s.kit('candle',(tx,.9,tz),0,1.5); s.kit('mug',(tx+.4,.9,tz+.2),60,1.4); s.kit('bread',(tx-.4,.9,tz-.1),0,1.3); s.lamp((tx,1.55,tz),power=5.5); s.kit('stool',(tx+.2,.12,tz+f*.85),0,1.2)
    s.kit('shelf',(x+w*.22,.10,z-f*(d/2-.40)),0 if f>0 else 180,.8)
def make():
    """A village with fields, a red barn, a hedge maze, a wood yard, a look-out tower and a market around a well."""
    s=Arena('village',43); B,M,O=read('village'); free=blocked(B,.3); ST=(1.05,1.0,.92)
    HB=set()
    for i,(x,z,w,d,h,f) in enumerate(V.houses):
        house(s,i,x,z,w,d,h,f)
        for b in B:
            if abs(b.at[0]-x)<w/2+.7 and abs(b.at[2]-z)<d/2+.75 and b.at[1]>.055: HB.add(id(b))
    n=0; s.rect(-75,75,-55,55,0,'field',(1.03,1.06,.88),2.1)
    def way(P,wd,mat='earth',t=(1.02,.95,.85),y=.02):
        P=[np.array(p,float) for p in P]; out=[]
        for a,b in zip(P[:-1],P[1:]):
            n=max(1,int(np.linalg.norm(b-a)/2.5))
            for k in range(n): out.append(a+(b-a)*k/n)
        out.append(P[-1]); E=[]
        for k,p in enumerate(out): d=out[min(k+1,len(out)-1)]-out[max(k-1,0)]; d/=np.linalg.norm(d); nn=np.array([-d[1],d[0]]); j=wd*(1+.10*s.r.normal()); E.append((p-nn*j,p+nn*wd*(1+.10*s.r.normal())))
        for (a,b),(c,e) in zip(E[:-1],E[1:]): s.flat([(a[0],y,a[1]),(b[0],y,b[1]),(e[0],y,e[1]),(c[0],y,c[1])],mat,t,2.)
    way([(-62,0),(62,0)],2.1); way([(0,-50),(0,50)],2.1,y=.026)
    for i,(x,z,w,d,h,f) in enumerate(V.houses): dx=w*.12*(1 if i%2 else -1); zf=z+f*(d/2+.5); T=[(x+dx,zf),(x+dx,zf+f*2.5),(0 if abs(x)<16 else x+dx*.5,zf+f*3.6 if abs(x)<16 else (1.5 if z>0 else -1.5))]; way(T,.75,y=.015+.0005*i)
    s.rect(-9,9,-9,9,.035,'cobble',(1.12,1.05,.95),1.5); [s.box((q*9.1,.04,0) if k else (0,.04,q*9.1),(.16,.08,9.2) if k else (9.2,.08,.16),I3,'wall',ST,.03,3.) for q in(-1,1) for k in(0,1)]
    # the wall around the village
    for sd in range(4):
        L,d=(75,55) if sd%2==0 else (55,75); R=yaw(sd*90); f=lambda x,y,z:R@[x,y,z+d]; s.box(f(0,1.45,.35),(L+.6,1.45,.35),R,'cobble',ST,0,3.,skip='-y-x+x'); s.box(f(0,2.98,.35),(L+.7,.10,.5),R,'wall',(1.12,1.06,.98),.04,5.); k=int(L/7.5)
        for j in range(-k,k+1): x=j*L/k; s.box(f(x,1.75,.3),(.48,1.75,.52),R,'wall',(1.12,1.06,.98),.05,2.,skip='-y'); s.box(f(x,3.58,.3),(.6,.11,.64),R,'wall',ST,.04,9); s.ball(f(x,3.95,.3),.3,'plain',(.84,.78,.68),1,0.) if j%2 else None
    boxes=[b for b in B if id(b) not in HB]
    for b in boxes:
        h=b.half; x,y,z=b.at
        if b.c in('none','@p_ground','@p_fence','C2AA7C','A9A294'): continue
        if b.c in('D63C3A','306CD6') : c=rgb(b.c); s.rect(x-h[0],x+h[0],z-h[2],z+h[2],.045,'cloth',c,2.); [s.rect(x-h[0]+.15,x+h[0]-.15,zz-.12,zz+.12,.052,'cloth',(.96,.95,.9),9) for zz in np.arange(-13,13.5,2.)]
        elif b.c=='8F9299' and h[1]>2: s.box(b.at,h,b.R,'cobble',ST,0,2.,skip='-y'); [s.box((x,h[1],zz),(h[0]+.12,h[1],.35),I3,'wall',(1.12,1.06,.98),.05,2.,skip='-y') for zz in np.linspace(z-h[2]+.35,z+h[2]-.35,max(2,int(h[2]/2.6)))]
        elif b.c=='6E7178': s.box(b.at,h+[.05,.02,.05],b.R,'wall',ST,.04,4.)
        elif b.c=='8F9299' and h[0]==1.3: s.tube((0,0,0),(0,1.,0),1.32,1.25,16,'cobble',ST,cap=False); s.lathe((0,1.,0),[(1.3,-.02),(1.42,0),(1.42,.14),(.98,.14),(.96,-.3)],16,'wall',(1.12,1.06,.98)); s.tube((0,.68,0),(0,.70,0),.98,None,16,'plain',(.14,.34,.52),cell=9)
        elif b.c=='8F9299': s.box(b.at-[0,.06,0],h-[0,.06,0],b.R,'cobble',ST,.06,1.5,skip='-y'); s.box(b.at+[0,h[1]-.06,0],(h[0]+.05,.08,h[2]+.05),b.R,'wall',(1.1,1.04,.96),.03,3.)
        elif b.c=='2F6FA8': pass
        elif b.c=='9A3F35':
            th=0 if h[0]<h[2] else 2; lo=2-th; n=max(1,int(round(h[lo]*2/.32))); w_=2*h[lo]/n
            for k in range(n): c=np.zeros(3); c[lo]=-h[lo]+w_*(k+.5); hh=h.copy(); hh[lo]=w_/2-.008; s.box(b.at+c,hh,I3,'grain',np.array((1.0,.42,.35))*(.82+.34*s.r.random()),0,1.8,turn=1,skip='-y' if y-h[1]<.05 else '')
        elif b.c=='E8E2D4' and h[0]>5: s.box(b.at,h,b.R,'grain',(1.5,1.9,2.6),0,3.)
        elif b.c=='5B4236':
            s.box(b.at,h,b.R,'slate',(1.25,1.05,.95),.02,1.6)
        elif b.c in('8A7450','6B4F35') and h[1]<=.13 and h[0]*h[2]>1.: deck(s,b,(1.2,1.05,.9))
        elif b.c=='D9B24A' and y<4: s.box(b.at,h,b.R,'straw',(1.25,1.05,.62),.10,1.,skip=''); [s.box(b.at+b.R@[q*h[0]*.5,0,0],(.035,h[1]+.012,h[2]+.012),b.R,'plain',(.50,.34,.18),0,9) for q in(-1,1)]
        elif b.c in('7A5B3A','8A6A45','6E5032'):                # trunks, lying
            m=max(1,int(round(h[2]/.40))); 
            for k in range(m): r=h[1]*.98; zz=(-h[2]+h[2]*2*(k+.5)/m); a,c=b.at+b.R@[-h[0],0,zz],b.at+b.R@[h[0],0,zz]; s.tube(a,c,r,r*.94,10,'beam',(1.35,1.15,1.),cap=False,cell=2.,bump=.05); [(s.tube(e,e+b.R@[q*.01,0,0],r*.93,None,10,'pine',(1.1,.95,.8),cell=9)) for e,q in((a,-1),(c,1))]
        elif b.c in('C9A468','B8935A'): s.planks(b.at,h,b.R,'grain',(1.5,1.35,1.1),'x','z',.28)
        elif b.c=='5F4B33' and h[1]==4.5: s.tube((x,0,z),(x,9.1,z),.36,.30,10,'beam',(1.3,1.1,.95))
        elif b.c=='5F4B33' and h[1]>=1. : s.box(b.at,h,b.R,'grain',(.75,.6,.46),.02,2.)
        elif b.c=='5F4B33': [s.kit('wheel',b.at+b.R@[0,.07,q*1.02],0,.52,R=b.R@euler(90,0,0)) for q in(-1,1)]; s.tube(b.at+b.R@[0,.05,-1.],b.at+b.R@[0,.05,1.],.06,None,7,'grain',cell=9)
        elif b.c=='7A6242': 
            for q in(-1,1): s.planks(b.at+b.R@[0,0,q*(h[2]-.04)],(h[0],h[1],.035),b.R,'grain',(1.05,.9,.75),'x','y',.2); s.planks(b.at+b.R@[q*(h[0]-.04),0,0],(.035,h[1],h[2]),b.R,'grain',(1.05,.9,.75),'z','y',.2)
            s.ball(b.at-[0,.05,0],1.,'straw',(1.3,1.1,.65),2,.10,squash=(1.4,.42,.78)) ; 
            for q in(-.55,.55): s.beam(b.at+b.R@[1.6,-.25,q],b.at+b.R@[3.1,-.75,q*.8],.045,tint=(1.2,1.,.85))
        elif b.c=='8A7450' and h[1]==.5: 
            s.crate(b.at,h,b.R,(1.1,1.,.88)); K=int(abs(x)+2*(z>0))%3
            for k in range(10): q=np.array([x-1.25+.28*k,1.05,z-.25+.5*(k%2)]); s.ball(q,.14,'plain',[(.90,.25,.18),(.95,.60,.15),(.55,.72,.25)][(k//4+(z>0)+(x>0))%3]*np.array(.85+.3*s.r.random()),1,.05)
            [s.kit('bowl' if k else 'bread',(x+.5*k-.2,1.0,z+.1),40*k,1.5) for k in range(3)]
        elif abs(b.turn[0]-10)<.1 and h[0]==1.8:                # the cloth of a stall
            c=rgb(b.c); G=[[b.at+b.R@[xx,.05-.10*math.cos(xx*.87)*(1-t*t),1.2*t] for xx in np.linspace(-1.8,1.8,9)] for t in np.linspace(-1,1,5)]; cc=np.array([[c if (j//1)%2 else np.array([.97,.95,.88]) for j in range(9)] for i in range(5)]); s.sheet(G,'cloth',cols=cc); 
            for t in(-1,1):
                for j in range(8): a,d_=G[0 if t<0 else -1][j],G[0 if t<0 else -1][j+1]; p=np.array([a,d_,(a+d_)/2-[0,.24,0],(a+d_)/2-[0,.24,0]]); cl=c if j%2 else (.97,.95,.88); s.quad(p,'cloth',cl,9); s.quad(p[[1,0,2,2]],'cloth',cl,9)
        elif b.c in('7D4B3A','A5493C','5C6B7C','8E5A3C'):
            if h[0]==1.6: 
                for q in(-1,1): p=np.array([(-1.75,2.85,q*1.35),(1.75,2.85,q*1.35),(1.75,3.75,0),(-1.75,3.75,0)]); u=np.array([[0,0],[3.5,0],[3.5,1.6],[0,1.6]])/2.6; s.quad(p if q>0 else p[[1,0,3,2]],'tiles_red',(1.1,1.,.95),9,u if q>0 else u[[1,0,3,2]]); s.quad((p if q<0 else p[[1,0,3,2]])-[0,.08,0],'board',(.8,.66,.55),9)
                s.tube((-1.15,2.2,0),(1.15,2.2,0),.10,None,8,'grain',cell=9); s.tube((0,2.1,0),(0,1.35,0),.018,None,4,'straw',cell=9); s.lathe((0,1.05,0),[(.15,0),(.2,.3),(.17,.3),(.13,.03)],10,'grain',(1,.85,.7)); s.beam((1.15,2.2,0),(1.45,2.2,0),.04); s.beam((1.45,2.2,0),(1.45,1.85,0),.035)
            elif h[0]==4.2:
                for k in range(4): R=yaw(k*90); p=np.array([b.at+R@[-4.5,-.15,4.5],b.at+R@[4.5,-.15,4.5],b.at+[0,2.4,0],b.at+[0,2.4,0]]); s.quad(p,'tiles_blue',(1.05,1.08,1.2),1.8,np.array([[0,0],[9,0],[4.5,5.1],[4.5,5.1]])/2.6); s.quad(p[[1,0,2,2]]-[0,.1,0],'board',(.8,.66,.55),2.)
                s.flag(b.at+[0,2.3,0],2.,1.1,'E8B23A','F4F6FA',40,2.4)
        elif b.c=='@p_wood': boardwall(s,b,(1.2,1.05,.9),posts=(.85,.7,.58))
        elif b.c in('4E8B3A','3F7430') and b.solid and h[1]>1.:
            s.box(b.at,h-.05,b.R,'leaves',(.92,1.12,.80),.18,.8,skip='-y'); lo=0 if h[0]>h[2] else 2
            for q in np.arange(-h[lo]+.2,h[lo],.42): c=np.zeros(3); c[lo]=q; c[1]=h[1]-.08; c[2-lo]=s.r.normal(0,.12); s.ball(b.at+c,.26+.1*s.r.random(),'leaves',np.array((.98,1.2,.84))*(.85+.3*s.r.random()),0,.18)
        elif b.c=='6B4A2E' and h[1]>1.8: s.tree((x,0,z),h[1]*2+3.6,'oak',1,np.array((.95,1.05,.75))*(.9+.2*s.r.random()))
        elif b.c in('5F9A44','4E8B3A','3F7430'): pass
        elif b.c=='3F86B8': 
            s.tube((x,-.1,z),(x,.035,z),1.,None,24,'plain',(.25,.52,.70),cell=9) if 0 else None; P=[np.array([x+math.cos(a)*(4.4+.5*math.sin(a*3)),.04,z+math.sin(a)*(3.4+.4*math.sin(a*2+1))]) for a in np.arange(28)*6.2832/28]; cc=np.array([x,.04,z])
            for k in range(28): p=np.array([cc,P[k],P[(k+1)%28],P[(k+1)%28]]); s.flat(p,'plain',np.array([(.16,.42,.62),(.40,.70,.78),(.40,.70,.78),(.40,.70,.78)]),9); s.rock(P[k]-[0,.06,0],.26+.2*s.r.random(),(1.,.95,.86),sub=0,mat='plain')
            for k in range(26): a=s.r.random()*6.28; o=np.array([x+math.cos(a)*4.6,0,z+math.sin(a)*3.6]); l=.8+.6*s.r.random(); q=np.array([o+[-.03,0,0],o+[.03,0,0],o+[.05,l,.05],o+[.05,l,.05]]); s.quad(q,'grass',(.9,1.1,.7),9); s.quad(q[[1,0,2,2]],'grass',(.9,1.1,.7),9)
            for k in range(7): a=k*.9; s.flat([np.array([x+math.cos(a)*2.4+math.cos(t)*.28,.055,z+math.sin(a)*1.9+math.sin(t)*.28]) for t in(0,1.6,3.2,4.8)],'leaves',(.9,1.2,.8),9)
        elif b.c in('9A8F7A','E2D2AE','D9C3A0','E6D8BC'): pass
        elif b.c=='A58A62': pass
        elif b.c=='8A7450' or b.c=='5F4B33': s.box(b.at,h,b.R,'grain',(1.,.85,.7),.02,2.)
        else: n+=1; print('?',b) if n<12 else None
    for q in(-1,1): s.box((-47+8*q,2.4,-34),(.01,.01,.01),I3) if 0 else None
    for q in(-1,1):                                            # the gables of the barn, and white frames around the doors
        X=-47+8*q
        for sg in(-1,1):
            P=np.array([(X+sg*.17,4.7,-34-5.4),(X+sg*.17,4.7,-34+5.4),(X+sg*.17,7.95,-34),(X+sg*.17,7.95,-34)]); nn=np.cross(P[1]-P[0],P[2]-P[0]); P=P if nn[0]*sg>0 else P[[1,0,2,2]]; s.quad(P,'grain',(.95,.40,.33),2.,P[:,[1,2]]/1.4)
        for a,b in(((X+q*.22,0,-36.5),(X+q*.22,3.7,-36.5)),((X+q*.22,0,-31.5),(X+q*.22,3.7,-31.5)),((X+q*.22,3.7,-36.6),(X+q*.22,3.7,-31.4)),((X+q*.22,4.75,-39.4),(X+q*.22,4.75,-28.6))): s.beam(a,b,.10,.05,mat='plain',tint=(.95,.92,.84),cell=3.)
        for a,b in(((X+q*.22,5.,-35),(X+q*.22,6.5,-33)),((X+q*.22,5.,-33),(X+q*.22,6.5,-35)),((X+q*.22,5.,-35.1),(X+q*.22,5.,-32.9)),((X+q*.22,6.5,-35.1),(X+q*.22,6.5,-32.9)),((X+q*.22,5.,-35),(X+q*.22,6.5,-35)),((X+q*.22,5.,-33),(X+q*.22,6.5,-33))): s.beam(a,b,.07,.04,mat='plain',tint=(.95,.92,.84),cell=3.)
    for q in(-1,1): s.box((-47,8.4,-34),(8.7,.14,.3),I3,'grain',(1.5,1.9,2.6),0,4.) if q>0 else None
    # fields, fences and flowers outside the paths
    for x0,x1,z0,z1 in((-72,-62,-46,-12),(52,64,20,36)):
        for k,x in enumerate(np.arange(x0+.6,x1,1.2)):
            s.rect(x-.35,x+.35,z0,z1,.012,'earth',(.78,.66,.55),3.)
            for z in np.arange(z0+.5,z1,1.25):
                if free(x,z): continue
                s.ball((x,.10,z),.22,'leaves',(1.1,1.35,.8) if k%2 else (.85,1.15,.85),0,.2,squash=(1.,.8,1.)); k%2==0 and s.ball((x,.24,z),.10,'plain',(.95,.55,.18),0,0.)
    cols=[rgb(c) for c in('F4F6FA','F2C230','E86A8A','8A7BE0')]
    for _ in range(26):
        x,z=s.r.uniform(-70,62),s.r.uniform(-52,52); c=cols[int(s.r.random()*4)]
        for _ in range(9):
            a,b=x+s.r.normal(0,1.),z+s.r.normal(0,1.)
            if free(a,b) or abs(a)<3 or abs(b)<3: continue
            s.tube((a,0,b),(a+.03,.24,b),.008,None,3,'grass',cap=False,cell=9); q=.055; s.flat([(a-q,.25,b),(a,.25,b-q),(a+q,.25,b),(a,.25,b+q)],'plain',c,9)
    grass(s,800,74,54,lambda x,z:free(x,z) or abs(z)<2.6 or abs(x)<2.6 or (abs(x)<9.5 and abs(z)<9.5),(1.05,1.1,.9),.36)
    s.land(75.8,55.8,30.,'grass',(1.03,1.08,.86),7.,61,step=5.); s.woods(75.8,55.8,46,4,25,9,16,tint=(.95,1.05,.78))
    dome(s,(.20,.46,.86),(.82,.91,1.),(.62,.76,.88),r=230.,clouds=13)
    return s,dict(sun=(.48,.74,.42),sunc=(2.15,1.9,1.5),sky=(.50,.62,.85),low=(.55,.56,.44),rays=40)
VIEWS=[((13,1.7,9),(-6,2.2,-3)),((-27,1.7,-22),(-47,3,-34)),((28,1.7,-12),(46,1.8,-34)),((60,46,70),(0,0,0)),((-21,1.5,14.6),(-18,1.3,20)),((40,1.7,24),(48,5,38))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_village.jpg')
