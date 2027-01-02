from field import *
def make():
    """Three ways of floating stones over a lake of glowing slime, in a cave full of crystals."""
    s=Arena('parkour',29); B,M,O=read('parkour'); WH=(.97,.95,.90); GO=(1.,.78,.26); SL=(.55,.95,.35)
    nx,nz=44,26                                               # the lake: brighter in the middle, darker at the rim
    f=lambda x,z:np.array(SL)*(1.05-.35*max(abs(x)/48,abs(z)/30)**2)*(.92+.10*math.sin(x*.31+z*.17)+.06*math.sin(z*.5-x*.2))
    for i in range(nx):
        for j in range(nz):
            x0,x1=-48+96*i/nx,-48+96*(i+1)/nx; z0,z1=-30+60*j/nz,-30+60*(j+1)/nz; P=np.array([(x0,.02,z1),(x1,.02,z1),(x1,.02,z0),(x0,.02,z0)]); s.quad(P,'melt',np.array([f(p[0],p[2]) for p in P]),99,P[:,[0,2]]/10.,1.2)
    for x in range(-42,43,7):
        for z in(-24,-16,-8,0,8,16,24): s.lamp((x+1.5*math.sin(z),.9,z),(.48,1.,.30),4.2)
    for _ in range(110):                                        # bubbles
        x,z=s.r.uniform(-43,43),s.r.uniform(-25,25); r=.10+.30*s.r.random()**2; s.ball((x,.0,z),r,'melt',np.array(SL)*1.25,1,0.,flat=-.1,glow=1.5)
    # the walls of the cave
    r=np.random.default_rng(3); n=96; A=np.arange(n+1)*2*math.pi/n; H=[-1.5,0,2,4.5,7.5,11,15,19,22.5,25]; K=[1.02,1.0,1.05,1.10,1.12,1.10,1.02,.84,.52,.0]; N=r.normal(0,1,(len(H),n+1)); N[:,-1]=N[:,0]; G=np.zeros((len(H),n+1,3))
    for i in range(len(H)):
        for k in range(n+1):
            c,d=math.cos(A[k]),math.sin(A[k]); m=(abs(c/46.)**5+abs(d/28.)**5)**(-.2); q=m*K[i]+(.9*N[i,k]+1.5*math.sin(A[k]*9+H[i]*.3) if i<len(H)-1 else 0)*(.45 if i<4 else 1.); q=max(q,m*.995) if i<6 else q; G[i,k]=(c*q,H[i]+(N[i,k]*.5 if i>1 else 0),d*q)
    for i in range(len(H)-1):
        for k in range(n):
            p=np.array([G[i,k],G[i,k+1],G[i+1,k+1],G[i+1,k]]); nn=np.cross(p[2]-p[0],p[3]-p[1]); p=p if nn@(np.array([0,6,0])-p.mean(0))>0 else p[::-1]; u=np.c_[(np.arctan2(p[:,2],p[:,0])%(2*math.pi))*11/3.2 if 0 else (p[:,0] if abs(p.mean(0)[2])/28>abs(p.mean(0)[0])/46 else p[:,2])/3.6,p[:,1]/3.6]; s.quad(p,'rock',(.72,.62,.92),3.,u)
    def crystal(at,h,c,lean=.35,k=5):
        at=np.asarray(at,float); c=np.array(c)
        for i in range(k):
            a=i*6.283/k+s.r.random(); l=h*(1. if i==0 else .35+.45*s.r.random()); d=np.array([math.cos(a)*lean*(i>0),1.,math.sin(a)*lean*(i>0)]); d/=np.linalg.norm(d); w=l*.13; e=at+d*l*.78; s.tube(at-d*.3,e,w*.85,w,6,'plain',c*.72,cap=False,glow=.95); s.tube(e,at+d*l,w,.0,6,'plain',c*1.05,cap=False,glow=1.05)
        s.lamp(at+[0,h*.6,0],c,1.2+h*.8)
    cols=[(.45,.75,1.),(.85,.45,1.),(.40,1.,.85),(1.,.55,.80)]; i=0
    for a in np.arange(0,360,15): x,z=math.cos(math.radians(a)),math.sin(math.radians(a)); m=(abs(x/46.)**5+abs(z/28.)**5)**(-.2); i+=1; crystal((x*m*.985,.2+2.2*(i%3==0),z*m*.985),2.2+2.8*s.r.random(),cols[i%4])
    for _ in range(46):                                         # stone that hangs from above
        x,z=s.r.uniform(-40,40),s.r.uniform(-22,22); h=2.+5*s.r.random(); y=25-12*((x/46)**2+(z/28)**2)*.5-1; y=min(y,21); s.tube((x,y+3,z),(x,y-h,z),.9+.6*s.r.random(),.05,7,'rock',(.62,.54,.80),cap=False,cell=3.,bump=.18)
    # the ways
    way={16:((.62,.95,.50),'grass',(1.05,1.15,.9),'4FB35A'),0:((.70,.88,1.10),'panel',(.62,.86,1.15),'3C8FD6'),-16:((1.10,.72,.62),'panel',(.95,.45,.36),'D6493C')}
    near=lambda z:min((16,0,-16),key=lambda q:abs(z-q))
    for b in B:
        h=b.half
        if b.c in('none','4E2C7A','2C3450','56D6FF','6B3FA0'): continue
        w=near(b.at[2]); st,top,tt,fl=way[w]; x,y,z=b.at
        if b.c in('3E8F4E','2F6C9A','9A3A34') and h[0]<1:       # what carries them
            s.tube((x,-.3,z),(x,b.at[1]+h[1],z),max(h[0],h[2])*1.7,max(h[0],h[2])*.95,8,'rock',np.array(st)*[.95,.95,.95],cap=False,cell=2.5,bump=.12); continue
        if b.c in('3E8F4E','2F6C9A','9A3A34'):                  # where it starts
            s.box(b.at,h,b.R,'wall',np.array(st),.08,1.2,skip='-y'); continue
        if b.c=='FFC83D': continue
        if h[1]<.1 and h[0]>2:
            s.box((x,y-.08,z),(h[0]+.16,.10,h[2]+.16),I3,'wall',WH,.04,2.); s.rect(x-h[0]+.15,x+h[0]-.15,z-h[2]+.15,z+h[2]-.15,y+.032,top,tt,1.)
            for q in(-1,1): s.box((x-1.9,y+1.7,z+q*2.7),(.13,1.7,.13),I3,'wall',WH,.03,9); s.ball((x-1.9,y+3.5,z+q*2.7),.2,'plain',GO,1,0.)
            s.box((x-1.9,y+3.05,z),(.09,.34,2.6),I3,'grain',(1.1,.95,.8),.02,2.); [s.box((x-1.78,y+3.05,z+q*.85),(.02,.2,.26),euler(0,0,0),'plain',rgb(fl),.01,9) for q in(-2,-1,0,1,2)]; s.flag((x-2.2,y,z-2.5),1.3,.8,fl,'F4F6FA',200,3.); continue
        cp=b.c=='F4F6FA'; thin=min(h[0],h[2])<.5 and max(h[0],h[2])>1.5
        if thin:                                                # a beam to walk on
            s.wood(b.at,h,b.R,'grain',np.array((1.15,1.,.85)),'x',.03,2.); [s.box((x+q*(h[0]-.25),y,z),(.10,h[1]+.03,h[2]+.03),I3,'iron',(.9,.9,1.),0,9) for q in(-1,1)]; s.box((x,y+h[1]+.004,z),(h[0]*.98,.006,.03),I3,'sky',rgb(fl)*1.3,0,9,glow=1.,skip='-y') ; continue
        # a stone: flat on top, rough below
        n=14; s.box(b.at+[0,h[1]-.13,0],(h[0],.13,h[2]),I3,'wall',WH if cp else np.array(st)*1.1,.045,1.2)
        mm=np.array([x,y-h[1],z]); 
        for k in range(4): R=yaw(k*90); hx,hz=(h[0],h[2]) if k%2==0 else (h[2],h[0]); a,c_=R@[-hx*.96,0,hz*.96],R@[hx*.96,0,hz*.96]; t0=np.array([0,2*h[1]-.25,0]); dn=np.array([0,-min(.9,.35+.4*max(hx,hz)),0]); m_=(a+c_)/2*.62+dn*.55; q=.35; A,C_=a*q+dn,c_*q+dn; s.quad([mm+a+t0,mm+m_*1.25+[0,.1,0],mm+A,mm+A],'rock',np.array(st)*.9,9); s.quad([mm+c_+t0,mm+C_,mm+m_*1.25+[0,.1,0],mm+m_*1.25+[0,.1,0]],'rock',np.array(st)*.9,9); s.quad([mm+a+t0,mm+c_+t0,mm+m_*1.25+[0,.1,0],mm+m_*1.25+[0,.1,0]],'rock',np.array(st),9); s.quad([mm+m_*1.25+[0,.1,0],mm+C_,mm+A,mm+A],'rock',np.array(st)*.85,9)
        ty=y+h[1]+.006
        s.rect(x-h[0]+.10,x+h[0]-.10,z-h[2]+.10,z+h[2]-.10,ty,top if not cp else 'plain',tt if not cp else WH,9)
        if w==16 and not cp:
            for _ in range(7): a=s.r.random()*6.28; o=np.array([x+math.cos(a)*(h[0]-.07),ty,z+math.sin(a)*(h[2]-.07)*1.]); l=.2+.2*s.r.random(); q=np.array([[-.05,0,0],[.05,0,0],[.02,l,.03],[.02,l,.03]])+o; s.quad(q,'grass',(1.1,1.2,.9),9); s.quad(q[[1,0,2,3]],'grass',(1.1,1.2,.9),9)
        if cp:
            s.rect(x-h[0]*.8,x+h[0]*.8,z-h[2]*.8,z+h[2]*.8,ty+.012,'plain',GO,9); s.rect(x-h[0]*.62,x+h[0]*.62,z-h[2]*.62,z+h[2]*.62,ty+.018,'plain',WH,9)
            for q in(-1,1): s.tube((x+h[0]-.14,ty,z+q*(h[2]-.14)),(x+h[0]-.14,ty+2.5,z+q*(h[2]-.14)),.045,None,7,'plain',GO,cell=9); s.ball((x+h[0]-.14,ty+2.55,z+q*(h[2]-.14)),.10,'sky',np.array([1.,.9,.45]),1,0.,glow=1.2)
            s.banner((x+h[0]-.14,ty+2.45,z),2*h[2]-.45,.55,fl,'F0C244',yaw(-90),'stripe',pole=True,rag=False); s.lamp((x,ty+1.8,z),(1.,.85,.45),2.2)
    return s,dict(sun=(0,1,0),sunc=(0,0,0),sky=(.30,.27,.44),low=(.18,.32,.16),base=.26,soft=1,reach=80)
VIEWS=[((-41,2.9,-16),(-20,2.6,-12)),((-18,5,17),(-2,3.5,6)),((38,6.5,0),(0,2,0)),((-30,9,8),(5,2,-4))]
if __name__=='__main__': run(make,VIEWS,'/tmp/a_parkour.jpg')
