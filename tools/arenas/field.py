from core import *
WOODC={'B59C70','8F6231','E2D2AE'}; POST={'5E3F1E','8A7450'}
def small(b): return sorted(b.half)[0]
def boardwall(s,b,tint=(1,1,1),trim=None,posts=(.75,.65,.55),rag=.0,mat='grain'):
    """A thin wall made of upright boards between posts, with two cross boards on each side."""
    h=b.half; th=0 if h[0]<h[2] else 2; lo=2-th; ax='xyz'[lo]; n=max(1,round(h[lo]*2/.26)); w=h[lo]*2/n
    for k in range(n):
        c=np.zeros(3); c[lo]=-h[lo]+w*(k+.5); d=s.r.random()*rag; hh=np.zeros(3); hh[lo]=w/2-.006; hh[1]=h[1]-d/2; hh[th]=min(.035,h[th]*.5); c[1]=-d/2; c[th]=s.r.normal(0,.006); s.wood(b.at+b.R@c,hh,b.R,mat,tint,'y',0,1.6,.22)
    for q in(-1,1):
        for y in((-.55,.55) if h[1]>.5 else (0.,)):
            c=np.zeros(3); c[1]=y*h[1]; c[th]=q*(h[th]*.5+.02); hh=np.zeros(3); hh[lo]=h[lo]; hh[1]=min(.07,h[1]*.3); hh[th]=max(h[th]*.22,.018); s.wood(b.at+b.R@c,hh,b.R,mat,np.array(posts),ax,0,1.6)
    for q in(-1,1): c=np.zeros(3); c[lo]=q*(h[lo]-.05); hh=np.zeros(3); hh[lo]=.06; hh[1]=h[1]+(.06 if not trim else 0); hh[th]=max(h[th],.06); s.wood(b.at+b.R@c,hh,b.R,'grain',posts,'y',.015,2.)
def deck(s,b,tint=(1,1,1),rails=True,under=True):
    h=b.half; lo='x' if h[0]>h[2] else 'z'; tilt=abs(b.turn[0])+abs(b.turn[2])>2; run='x' if abs(b.turn[2])>2 else 'z' if abs(b.turn[0])>2 else None
    along=lo if run is None else ('z' if run=='x' else 'x'); s.planks(b.at+b.R@[0,h[1]*.3,0],(h[0],h[1]*.7,h[2]),b.R,'grain',tint,along,width=.28,gap=.014,vary=.2)
    i=0 if (run or lo)=='x' else 2; o=2-i
    for q in(-.8,0,.8) if h[o]>1.5 else (-.8,.8):
        c=np.zeros(3); c[1]=-h[1]-.05; c[o]=q*h[o]; hh=np.zeros(3); hh[i]=h[i]-.03; hh[1]=.09; hh[o]=.07; s.wood(b.at+b.R@c,hh,b.R,'beam',(.9,.8,.7),'xyz'[i],.015,2.)
    if run:                                                    # cleats, so nobody slips
        for k in range(int(h[i]*2/.45)): c=np.zeros(3); c[1]=h[1]+.012; c[i]=-h[i]+.25+k*.45; hh=np.zeros(3); hh[i]=.03; hh[1]=.014; hh[o]=h[o]*.86; s.wood(b.at+b.R@c,hh,b.R,'beam',(.9,.8,.7),'xyz'[o],0,2.)
def log_post(s,b,r=None,tint=(.95,.85,.75),brace=True):
    h=b.half; r=r or min(h[0],h[2])*1.05; s.tube(b.at-[0,h[1],0],b.at+[0,h[1],0],r,r*.94,8,'beam',tint,cell=2.); s.tube(b.at+[0,-h[1],0],b.at+[0,-h[1]+.16,0],r*1.3,r*1.25,8,'iron',(.6,.6,.62)) if r>.2 else None
def trim(s,b,c): s.box(b.at,b.half+np.array([.01,.0,.01]),b.R,'plain',c,.02,2.)
def drums(s,B):
    """Three boxes across each other are one barrel."""
    out=[]; used=set()
    for i,b in enumerate(B):
        if b.skip or abs(b.half[0]-.26)>.01 or abs(b.half[2]-.45)>.01 : continue
        b.skip=True
        if b.solid: s.drum(b.at-[0,b.half[1],0],.45,b.half[1]*2,b.c)
def palisade(s,hx,hz,h,top=None,tint=(1,1,1),step=.56,mat='beam',ropes=True,gate=None):
    """Pointed trunks all around; above them posts with ropes, up to where the unseen wall ends."""
    for sd in range(4):
        L=(hx if sd%2==0 else hz)*2; n=int(L/step); R=yaw(sd*90); d=(hz if sd%2==0 else hx)+.24
        for k in range(n+1):
            x=-L/2+L*k/n; r=step*.53*(.92+.14*s.r.random()); y=h*(1+.05*s.r.normal()); c=R@[x,0,d]; t=np.array(tint)*(.82+.34*s.r.random()); s.tube(c-[0,.1,0],c+[0,y-.35,0],r,r*.95,7,mat,t,cap=False,cell=2.5); s.tube(c+[0,y-.35,0],c+[0,y+.1,0],r*.95,.01,7,'pine',t*.95,cap=False)
        for y in(h*.28,h*.74): s.beam(R@[-L/2,y,d-step*.5],R@[L/2,y,d-step*.5],.07,.10,tint=(.9,.8,.7),cell=3.)
        if top:
            m=int(L/8); P=[R@[-L/2+L*k/m,0,d+.1] for k in range(m+1)]
            for p in P[:-1]: s.tube(p,p+[0,top,0],.10,.07,7,'beam',(.9,.8,.7),cell=3.); s.ball(p+[0,top+.05,0],.13,'plain',(.85,.75,.3),1,0.)
            if ropes:
                for p,q in zip(P[:-1],P[1:]):
                    for y in(top-.2,top-1.1,top-2.):
                        if y<h+.5: continue
                        V=[p+(q-p)*t+[0,y-.35*4*t*(1-t),0] for t in np.linspace(0,1,5)]
                        for a,c in zip(V[:-1],V[1:]): s.tube(a,c,.022,None,4,'straw',(.9,.85,.7),cap=False,cell=9)
def bunting(s,a,b,n=14,drop=.8,cols=('D63C3A','F2C230','3FB868','306CD6','F4F6FA')):
    a,b=np.asarray(a,float),np.asarray(b,float); V=[a+(b-a)*t-[0,drop*4*t*(1-t),0] for t in np.linspace(0,1,n+1)]
    for i,(p,q) in enumerate(zip(V[:-1],V[1:])):
        s.tube(p,q,.012,None,3,'straw',cap=False,cell=9); m=(p+q)/2-[0,.42,0]; x=(q-p)*.36; c=rgb(cols[i%len(cols)]); t=np.array([(p+q)/2-x,(p+q)/2+x,m,m]); s.quad(t,'cloth',c,9); s.quad(t[[1,0,2,3]],'cloth',c,9)
def grass(s,n,hx,hz,keep,tint=(1,1,1),h=.34,mat='grass'):
    """Tufts: a few blades each, none where something stands."""
    k=0
    for _ in range(n*3):
        x,z=s.r.uniform(-hx,hx),s.r.uniform(-hz,hz)
        if keep(x,z): continue
        k+=1
        for j in range(3):
            a=s.r.random()*6.28; l=h*(.6+.7*s.r.random()); d=np.array([math.cos(a),0,math.sin(a)]); w=np.array([-d[2],0,d[0]])*.05; o=np.array([x,0,z])+d*.05; t=o+d*l*.45+[0,l,0]; q=np.array([o-w,o+w,t,t]); c=np.array([[.62],[.62],[1.25],[1.25]])*np.array(tint); s.quad(q,mat,c,9); s.quad(q[[1,0,2,3]],mat,c,9)
        if k>=n: break
def blocked(B,pad=.25):
    S=[(b.at,b.R,b.half) for b in B if b.at[1]-b.half[1]<.3 and b.at[1]+b.half[1]>0.01 and b.half.max()<20]
    def f(x,z):
        for at,R,h in S:
            d=R.T@(np.array([x,at[1],z])-at)
            if abs(d[0])<h[0]+pad and abs(d[2])<h[2]+pad: return True
        return False
    return f
def board(s,b,frame='C9964E'):
    s.box(b.at,b.half,b.R,'panel',(.10,.12,.17),.02,2.)
