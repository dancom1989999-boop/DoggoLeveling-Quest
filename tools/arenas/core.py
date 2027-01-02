# The arenas of the games, made properly: reads the boxes of an arena (they stay what you bump into) and builds what you see: cut stone, planks, sand, columns, banners, trees and a
# landscape around it, with light worked out beforehand and kept in the corners. One picture (atlas.png) and one mesh for each place. Writes arenas.pak. python3 arenas.py
import numpy as np, math, sys, os, struct, zlib
S='/root/x/quest/src/'
GYM=(32,21); HALF=dict(gym=(32,21),paint=(40,26),flags=(38,24),colosseum=(30,30),fort=(40,26),dungeon=(24,24),zombies=(24,24),castle=(24,24),hall=(32,21),parkour=(44,26),lobby=(28,22),village=(75,55))
def euler(x,y,z):                                            # Unity: z, then x, then y
    x,y,z=[math.radians(v) for v in(x,y,z)]
    X=np.array([[1,0,0],[0,math.cos(x),-math.sin(x)],[0,math.sin(x),math.cos(x)]]); Y=np.array([[math.cos(y),0,math.sin(y)],[0,1,0],[-math.sin(y),0,math.cos(y)]]); Z=np.array([[math.cos(z),-math.sin(z),0],[math.sin(z),math.cos(z),0],[0,0,1]])
    return Y@X@Z
class Box:
    def __init__(s,a,sec): s.at=np.array(list(map(float,a[1:4]))); s.half=np.array(list(map(float,a[4:7]))); s.turn=tuple(map(float,a[7:10])); s.R=euler(*s.turn); s.c=a[10]; s.solid=a[11]=='1'; s.name=a[12]; s.sec=sec; s.skip=False
    def __repr__(s): return 'b %s %s %s %s %s%s'%(s.at,s.half,s.turn,s.c,'solid' if s.solid else '-',' '+s.name if s.name!='-' else '')
def read(kind):
    out=[];sec=0;marks=[];obst=[]
    for l in open(S+kind+'.txt'):
        a=l.split()
        if not a or a[0][0]=='#': continue
        if a[0]=='r': sec=int(a[1])
        elif a[0]=='b': out.append(Box(a,sec))
        elif a[0]=='m': marks.append((sec,int(a[1]),int(a[2]),*map(float,a[3:6])))
        elif a[0]=='o': obst.append((sec,*map(float,a[1:4])))
    return out,marks,obst

# ---- pictures: name -> how many metres one is across ----
MATS=['wall','cobble','tiles_red','tiles_blue','floor','leaves','block','board','beam','slate','mud','iron','straw','ashlar','moor','books','pane','brick','rock','sand','field','grass','earth','parquet','pine','plain','cloth','steel','panel','cinder','melt','grain','sky','atlas']
TILE=dict(wall=3.2,cobble=3.,tiles_red=2.6,tiles_blue=2.6,floor=2.4,leaves=2.2,block=2.6,board=1.6,beam=1.4,grain=1.4,sky=1.,slate=2.,mud=3.,iron=2.,straw=1.2,ashlar=2.8,moor=3.5,books=1.6,pane=1.,brick=1.9,rock=3.2,sand=4.5,field=9.,grass=4.5,earth=4.,parquet=3.2,pine=1.5,plain=3.,cloth=1.2,steel=2.5,panel=2.4,cinder=1.6,melt=7.)
BEND={'cloth','leaves','melt'}
def rgb(h): h=int(h,16) if isinstance(h,str) else h; return np.array([h>>16&255,h>>8&255,h&255],float)/255
I3=np.eye(3); rot=lambda *a:euler(*a)
def yaw(t): return euler(0,t,0)
def dome(s,top,mid,low,r=170.,y=-8.,clouds=0,cloudc=(1.,1.,1.),stars=0,moon=None,below=None,seed=3,flat=.9):
    """The sky around an arena: seen from inside only. Colours from the top, at the edge, and below it."""
    top,mid,low=[np.array(x,float) for x in(top,mid,low)]; n=32; E=[-90,-45,-20,-7,0,4,10,20,35,55,75,90]; P=lambda e,a,q=r:np.array([math.cos(math.radians(e))*math.sin(a)*q,y+math.sin(math.radians(e))*q,math.cos(math.radians(e))*math.cos(a)*q])
    def c(e):
        if e<=0: return low+(mid-low)*math.exp(e/9.)
        f=1-(1-min(1,e/62.))**1.9; return mid+(top-mid)*f
    for e0,e1 in zip(E[:-1],E[1:]):
        for k in range(n):
            a0,a1=k*2*math.pi/n,(k+1)*2*math.pi/n; q=np.array([P(e0,a0),P(e0,a1),P(e1,a1),P(e1,a0)]); 
            if np.cross(q[2]-q[0],q[3]-q[1])@(q.mean(0)-[0,y,0])>0: q=q[::-1]; cc=np.array([c(e1),c(e1),c(e0),c(e0)])
            else: cc=np.array([c(e0),c(e0),c(e1),c(e1)])
            s.quad(q,'sky',cc,999,np.zeros((4,2))+.5,1.)
    rr=np.random.default_rng(seed)
    for _ in range(stars):
        e,a=math.degrees(math.asin(rr.uniform(.08,1))),rr.random()*6.28; d=P(e,a,r*.97); z=.16+.38*rr.random()**3; u=np.cross(d-[0,y,0],[0,1,.01]); u/=np.linalg.norm(u); v=np.cross(u,d-[0,y,0]); v/=np.linalg.norm(v); q=np.array([d-u*z,d-v*z,d+u*z,d+v*z]); q=q if np.cross(q[1]-q[0],q[3]-q[0])@d<0 else q[::-1]; s.quad(q,'sky',np.array([.85,.92,1.])*(.5+.6*rr.random()),9,np.zeros((4,2))+.5,1.)
    if moon:
        e,a,z,mc=moon; d=P(e,math.radians(a),r*.95); w=d-[0,y,0]; w/=np.linalg.norm(w); u=np.cross(w,[0,1,0]); u/=np.linalg.norm(u); v=np.cross(u,w); m=28
        for q0,q1,c0,c1 in((0,z,1.,1.),(z,z*1.25,.55,.28),(z*1.25,z*2.6,.28,.0)):
            for k in range(m):
                a0,a1=k*6.2832/m,(k+1)*6.2832/m; f=lambda q,t,o:d-w*o+(u*math.cos(t)+v*math.sin(t))*q; q=np.array([f(q0,a0,.5),f(q1,a0,.5),f(q1,a1,.5),f(q0,a1,.5)]); bg=c(e); mm=np.array(mc); k0,k1=bg+(mm-bg)*c0,bg+(mm-bg)*c1; C=np.array([k0,k1,k1,k0]); n_=np.cross(q[2]-q[0],q[3]-q[1]); 
                if n_@w>0: q,C=q[::-1],C[::-1]
                s.quad(q,'sky',C,999,np.zeros((4,2))+.5,1.)
        for dx,dy,q in((-.35,.25,.22),(.3,.4,.13),(.15,-.3,.28),(-.3,-.35,.12),(.5,-.05,.1)):
            for k in range(10):
                a0,a1=k*.62832,(k+1)*.62832; o=d-w*.9+u*dx*z+v*dy*z; p=np.array([o,o+(u*math.cos(a0)+v*math.sin(a0))*q*z,o+(u*math.cos(a1)+v*math.sin(a1))*q*z,o+(u*math.cos(a1)+v*math.sin(a1))*q*z]); p=p if np.cross(p[1]-p[0],p[2]-p[0])@w<0 else p[[0,2,1,1]]; s.quad(p,'sky',np.array(mc)*.86,9,np.zeros((4,2))+.5,1.)
    cm=np.array(cloudc)
    for i in range(clouds):
        a=(i+rr.random()*.7)*2*math.pi/clouds; e=rr.uniform(7,26); d=P(e,a,r*.86); u=np.array([math.cos(a),0,-math.sin(a)]); V,F=ico(1); L=rr.uniform(9,20)
        for k in range(6):
            x=rr.uniform(-1,1); q=L*(.42-.20*abs(x))*(.8+.4*rr.random()); at=d+u*x*L*1.05+[0,q*.25,0]
            for f in F:
                p=V[f]*q*[1,.62,1]; p[:,1]=np.maximum(p[:,1],-q*.16); 
                if p.mean(0)@(at-[0,y,0])>q*30: continue
                l=np.clip(.80+.24*(p[:,1]/(q*.62)),.6,1.02)[:,None]; Q=np.array([p[0],p[1],p[2],p[2]])+at; C=(cm*l)*.82+c(e)*.18; s.quad(Q if np.cross(p[1]-p[0],p[2]-p[0])@p.mean(0)>0 else Q[[0,2,1,1]],'sky',np.array([C[0],C[1],C[2],C[2]]) if np.cross(p[1]-p[0],p[2]-p[0])@p.mean(0)>0 else np.array([C[0],C[2],C[1],C[1]]),999,np.zeros((4,2))+.5,1.)
class Arena:
    """Collects sides. Everything is a four sided piece (a triangle has its last corner twice) with a picture place for each corner."""
    def __init__(s,name,seed=1): s.name=name; s.q={}; s.r=np.random.default_rng(seed); s.solid=[]; s.lamps=[]; s.noao=False
    def quad(s,p,mat,tint=(1,1,1),cell=1.,uv=None,glow=0.,tile=None,turn=0,shift=None):
        p=np.asarray(p,float)
        if uv is None:
            t=tile or TILE[mat]; a=p[1]-p[0]; la=np.linalg.norm(a); d=p[3]-p[0]
            if la<1e-9: a=p[2]-p[1]; la=np.linalg.norm(a)
            a=a/max(la,1e-9); n=np.cross(a,d); n/=max(np.linalg.norm(n),1e-9); b=np.cross(n,a); w=p-p[0]; uv=np.c_[w@a,w@b]/t
            if turn: uv=uv[:,::-1]
            uv=uv+(s.r.random(2) if shift is None else np.asarray(shift))
        tint=np.broadcast_to(np.asarray(tint,float),(4,3))
        s.q.setdefault(mat,[]).append((p,np.asarray(uv,float),tint,cell,glow))
    # ---- solids ----
    def box(s,at,half,R=I3,mat='plain',tint=(1,1,1),bevel=.03,cell=1.2,glow=0.,skip='',tile=None,vary=0.,turn=0,shift=None,topmat=None,toptint=None):
        at=np.asarray(at,float); h=np.asarray(half,float); tint=np.asarray(tint,float)*(1+vary*(s.r.random()*2-1)); be=min(bevel,h.min()*.45); be=0 if be<.004 else be; sh=s.r.random(2) if shift is None else np.asarray(shift); t=tile or TILE[mat]
        F=[('+x',0,1,2,1),('-x',0,1,2,-1),('+y',1,0,2,1),('-y',1,0,2,-1),('+z',2,0,1,1),('-z',2,0,1,-1)]
        for name,ax,_,_,sg in F:
            if name in skip: continue
            n=np.zeros(3); n[ax]=sg; u=[np.array([0,0,-sg]),np.array([1,0,0]),np.array([sg,0,0])][ax].astype(float); v=np.cross(n,u); hu,hv=abs(u)@h,abs(v)@h; c=n*h
            P=np.array([c+u*a*(hu-be)+v*b*(hv-be) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))]); m,tt=(topmat or mat,toptint if toptint is not None else tint) if name=='+y' else (mat,tint); tl=tile if tile and m==mat else TILE[m]
            uv=np.c_[P@u,P@v]/tl+sh
            if turn or (ax!=1 and False): uv=uv[:,::-1]
            s.quad(at+P@R.T,m,tt,cell,uv,glow)
            if be and not glow:
                for a,b in((1,0),(0,1)):                                        # the soft edges that belong to this side: shared half and half
                    for q in(-1,1):
                        e=u*a+v*b; w=v*a+u*b; he,hw=(hu,hv) if a else (hv,hu); other=e*q; on=int(np.argmax(abs(other))); nm='+-'[int(other[on]<0)]+'xyz'[on]
                        if nm in skip or (ax,sg)>(on,1 if other[on]>0 else -1): continue
                        A=c+other*(he-be); B=(n*(h[ax]-be))+other*he; W=w*(hw-be); Q=np.array([A-W,A+W,B+W,B-W]); nn=np.cross(Q[1]-Q[0],Q[3]-Q[0])
                        if nn@(n+other)<0: Q=Q[[1,0,3,2]]
                        uq=np.c_[Q@w,[0,0,be,be]]/tl+sh; s.quad(at+Q@R.T,m,np.asarray(tt)*1.06,cell,uq if not turn else uq[:,::-1],glow)
        if be and not glow and h.min()>.12:
            for sx in(-1,1):
                for sy in(-1,1):
                    for sz in(-1,1):
                        sg=np.array([sx,sy,sz],float)
                        if any(('+-'[int(k<0)]+ax) in skip for k,ax in zip(sg,'xyz')): continue
                        K=[sg*(h-be)+np.array(d)*sg*be for d in((1,0,0),(0,1,0),(0,0,1))]; 
                        if np.cross(K[1]-K[0],K[2]-K[0])@sg<0: K=K[::-1]
                        P=np.array(K+[K[2]]); s.quad(at+P@R.T,mat,tint,9,np.c_[P[:,0],P[:,1]]/t+sh)
    def b(s,b,mat,tint=(1,1,1),**k): s.box(b.at,b.half,b.R,mat,tint,**k)
    def planks(s,at,half,R=I3,mat='grain',tint=(1,1,1),along='x',across=None,width=.24,gap=.012,vary=.14,bevel=0,cell=1.5,tile=None,skip='',rag=0.):
        """A box made of boards lying next to each other. along: the way they run, across: the way they are laid."""
        at=np.asarray(at,float); h=np.asarray(half,float); i='xyz'.index(along)
        if across is None: o=[k for k in range(3) if k!=i]; j=o[0] if h[o[0]]>h[o[1]] else o[1]
        else: j='xyz'.index(across)
        n=max(1,int(round(2*h[j]/width))); w=2*h[j]/n
        for k in range(n):
            hh=h.copy(); hh[j]=w/2-gap/2; c=np.zeros(3); c[j]=-h[j]+w*(k+.5)
            if rag: d=s.r.random()*rag; hh[i]-=d/2; c[i]-=d/2
            s.wood(at+R@c,hh,R,mat,tint,along,bevel,cell,vary,tile,skip)
    def wood(s,at,hh,R=I3,mat='beam',tint=(1,1,1),along=None,bevel=.015,cell=1.5,vary=.12,tile=None,skip=''):
        """One board or beam: the grain runs along it."""
        hh=np.asarray(hh,float); i=int(np.argmax(hh)) if along is None else 'xyz'.index(along); M=[np.eye(3),np.array([[0,-1,0],[1,0,0],[0,0,1.]]),np.array([[0,0,-1],[0,1,0],[1,0,0.]])][i]; h2=np.abs(M.T@hh)
        sk=''
        if skip:
            for a in(skip[k:k+2] for k in range(0,len(skip),2)): v=np.zeros(3); v['xyz'.index(a[1])]=1 if a[0]=='+' else -1; v=M.T@v; o=int(np.argmax(abs(v))); sk+='+-'[int(v[o]<0)]+'xyz'[o]
        s.box(at,h2,np.asarray(R)@M,mat,tint,bevel,cell,vary=vary,tile=tile,skip=sk)
    def beam(s,a,b,w,d=None,mat='beam',tint=(1,1,1),**k):
        a,b=np.asarray(a,float),np.asarray(b,float); x=b-a; l=np.linalg.norm(x); x/=l; up=np.array([0,1,0.]) if abs(x[1])<.95 else np.array([0,0,1.]); z=np.cross(x,up); z/=np.linalg.norm(z); y=np.cross(z,x); s.wood((a+b)/2,(l/2,w,d or w),np.c_[x,y,z],mat,tint,'x',**k)
    def tube(s,a,b,r0,r1=None,n=10,mat='beam',tint=(1,1,1),cap=True,cell=1.5,tile=None,glow=0.,uvr=None,bump=0.):
        a,b=np.asarray(a,float),np.asarray(b,float); r1=r0 if r1 is None else r1; x=b-a; l=np.linalg.norm(x); x/=l; q=np.array([1,0,0.]) if abs(x[0])<.8 else np.array([0,0,1.]); u=np.cross(x,q); u/=np.linalg.norm(u); v=np.cross(x,u); t=tile or TILE[mat]; m=max(1,int(math.ceil(l/cell))); sh=s.r.random(2)
        an=np.arange(n+1)*2*math.pi/n; C=np.cos(an)[:,None]*u+np.sin(an)[:,None]*v; rb=1+bump*(s.r.random(n+1)*2-1); rb[-1]=rb[0]; W=round(max(1,2*math.pi*max(r0,r1)/t)) if uvr is None else uvr
        rs=r0+(r1-r0)*np.arange(m+1)/m; P=a+x*(np.arange(m+1)/m*l)[:,None,None]+C[None]*(rs[:,None]*rb[None])[...,None]
        for i in range(m):
            for k in range(n):
                p=np.array([P[i,k+1],P[i,k],P[i+1,k],P[i+1,k+1]]); nn=np.cross(p[1]-p[0],p[3]-p[0]); 
                uv=np.array([[i*l/m/t,(k+1)/n*W],[i*l/m/t,k/n*W],[(i+1)*l/m/t,k/n*W],[(i+1)*l/m/t,(k+1)/n*W]])+sh
                if mat in('wall','block','plain','brick','ashlar','cinder','steel','rock','panel'): uv=uv[:,::-1]
                if nn@(p.mean(0)-(a+x*((i+.5)/m*l)))<0: p,uv=p[::-1],uv[::-1]
                s.quad(p,mat,tint,9,uv,glow)
        if cap:
            for c,r,d,ring in((a,r0,-x,P[0]),(b,r1,x,P[-1])):
                if r<.01: continue
                for k in range(0,n,2):
                    p=np.array([c,ring[k],ring[k+1],ring[(k+2)%n]]); 
                    if np.cross(p[1]-p[0],p[2]-p[0])@d<0: p=p[[0,3,2,1]]
                    s.quad(p,mat,tint,9,np.c_[(p-c)@u,(p-c)@v]/t+sh,glow)
    def lathe(s,at,prof,n=16,mat='plain',tint=(1,1,1),tile=None,glow=0.,R=I3,W=None,cols=None):
        """Turned on a wheel: prof = (radius, height) from the bottom up."""
        at=np.asarray(at,float); t=tile or TILE[mat]; an=np.arange(n+1)*2*math.pi/n; L=0; mx=max(p[0] for p in prof); W=W or max(1,round(2*math.pi*mx/t)); sh=s.r.random(2)
        for j,((r0,y0),(r1,y1)) in enumerate(zip(prof[:-1],prof[1:])):
            d=math.hypot(r1-r0,y1-y0); tt=cols[j] if cols else tint
            for k in range(n):
                f=lambda r,y,a:np.array([math.cos(a)*r,y,math.sin(a)*r]); p=np.array([f(r0,y0,an[k+1]),f(r0,y0,an[k]),f(r1,y1,an[k]),f(r1,y1,an[k+1])]); uv=np.array([[(k+1)/n*W,L/t],[k/n*W,L/t],[k/n*W,(L+d)/t],[(k+1)/n*W,(L+d)/t]])+sh
                s.quad(at+p@R.T,mat,tt,9,uv,glow)
            L+=d
    def ball(s,at,r,mat='leaves',tint=(1,1,1),sub=2,rough=.18,squash=(1,1,1),seed=None,tile=None,glow=0.,flat=None,freq=2.2,shade=0.):
        V,F=ico(sub); at=np.asarray(at,float); rr=np.random.default_rng(s.r.integers(1<<30) if seed is None else seed); K=rr.standard_normal((6,3))*freq; ph=rr.random(6)*6.28; n=(np.sin(V@K.T+ph)*[.5,.5,.4,.3,.3,.2]).sum(1); P=V*(1+rough*n)[:,None]
        if flat is not None: P[:,1]=np.maximum(P[:,1],flat)
        P=P*np.asarray(squash)*r; t=tile or TILE[mat]; yaw_=rr.random()*6.28; cy,sy=math.cos(yaw_),math.sin(yaw_); P=P@np.array([[cy,0,-sy],[0,1,0],[sy,0,cy]]); tint=np.asarray(tint,float)
        for f in F:
            p=P[f]; nn=np.cross(p[1]-p[0],p[2]-p[0])
            if nn@p.mean(0)<0: p=p[::-1]; nn=-nn
            a=np.argmax(abs(nn)); uv=p[:,[[2,1],[0,2],[0,1]][a]]/t; Q=np.array([p[0],p[1],p[2],p[2]]); c=tint*(1+shade*(Q[:,1:2]/(r*squash[1])))
            s.quad(at+Q,mat,c,9,np.vstack([uv,uv[2:]]),glow)
    def ring(s,prof,n,mat,tint=(1,1,1),a0=0.,a1=360.,cell=9,tile=None,cols=None,out=False,down=False):
        """Around the middle: prof = (radius, height) one after the other. Steep parts look to the middle (out: away from it), flat ones up (down: down)."""
        t=tile or TILE[mat]; L=0; pol=lambda r,a,y:np.array([math.sin(math.radians(a))*r,y,math.cos(math.radians(a))*r])
        for j,((r0,y0),(r1,y1)) in enumerate(zip(prof[:-1],prof[1:])):
            d=math.hypot(r1-r0,y1-y0); tt=cols[j] if cols else tint; flat=abs(y1-y0)<abs(r1-r0); R_=max(r0,r1)
            for k in range(n):
                g0,g1=a0+(a1-a0)*k/n,a0+(a1-a0)*(k+1)/n; p=np.array([pol(r0,g0,y0),pol(r0,g1,y0),pol(r1,g1,y1),pol(r1,g0,y1)]); u0,u1=math.radians(g0)*R_/t,math.radians(g1)*R_/t; uv=np.array([[u0,L/t],[u1,L/t],[u1,(L+d)/t],[u0,(L+d)/t]]); nn=np.cross(p[2]-p[0],p[3]-p[1]); m=p.mean(0)
                good=(nn[1]>0)!=down if flat else ((nn[0]*m[0]+nn[2]*m[2])<0)!=out
                if not good: p,uv=p[::-1],uv[::-1]
                s.quad(p,mat,tt,cell,uv)
            L+=d
    def flat(s,p,mat,tint=(1,1,1),cell=1.,uv=None,tile=None,glow=0.):
        """A level piece, seen from above, whichever way round its corners come."""
        p=np.asarray(p,float); uv=p[:,[0,2]]/(tile or TILE[mat]) if uv is None else np.asarray(uv); n=np.cross(p[2]-p[0],p[3]-p[1])
        if n[1]<0: p,uv=p[::-1],uv[::-1]
        s.quad(p,mat,tint,cell,uv,glow)
    def rect(s,x0,x1,z0,z1,y,mat,tint=(1,1,1),cell=1.,**k): s.flat([(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],mat,tint,cell,**k)
    def sheet(s,G,mat,tint=(1,1,1),both=True,uv=None,tile=None,cols=None,glow=0.):
        """A soft surface: corners [row][column]."""
        G=np.asarray(G,float); a,b=G.shape[:2]; t=tile or TILE[mat]
        du=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(G[0],axis=0),axis=1))]); dv=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(G[:,0],axis=0),axis=1))])
        for i in range(a-1):
            for j in range(b-1):
                ix=((i,j),(i,j+1),(i+1,j+1),(i+1,j)); p=np.array([G[k] for k in ix]); u=np.array([(du[q],dv[w]) for w,q in ix])/t if uv is None else np.array([uv[k] for k in ix]); c=tint if cols is None else np.array([cols[k] for k in ix])
                s.quad(p,mat,c,9,u,glow)
                if both: s.quad(p[::-1],mat,c if cols is None else c[::-1],9,u[::-1],glow)
    def kit(s,name,at,turn=0.,size=1.,tint=(1,1,1),R=None,glow=None):
        k=KIT[name]; R=yaw(turn) if R is None else R; P=k['P']@R.T*size+np.asarray(at,float); tt=np.asarray(tint,float)
        for f in k['T']: i=[f[0],f[1],f[2],f[2]]; g=1. if k['glow'][f].max()>.5 and glow is None else (glow or 0.); s.quad(P[i],'atlas',tt,9,k['uv'][i],g)
    # ---- things ----
    def rock(s,at,r,tint=(.62,.62,.60),squash=(1.1,.75,.95),seed=None,sub=2,mat='rock'): s.ball(at,r,mat,tint,sub,.22,squash,seed,flat=-.55,freq=1.9)
    def tree(s,at,h=9.,kind='oak',sub=2,tint=(.9,.95,.75)):
        at=np.asarray(at,float); r=s.r; a=r.random()*6.28
        if kind=='pine':
            s.tube(at-[0,.5,0],at+[0,h*.9,0],h*.028,h*.006,7,'beam',(.8,.7,.6)); n=6
            for k in range(n):
                f=k/(n-1); y=h*(.18+.72*f); rad=h*.24*(1-f*.82); m=11; an=np.arange(m)*2*math.pi/m+r.random()*6; R_=rad*(1+.22*np.where(np.arange(m)%2,1,-1)*.9+r.normal(0,.06,m)); rim=np.c_[np.cos(an)*R_,-rad*.30*(R_/rad)**1.5,np.sin(an)*R_]; top=np.array([0,h*.24*(1-f*.35),0])
                for q in range(m):
                    A,B=rim[q],rim[(q+1)%m]; p=np.array([B,A,top,top])+at+[0,y,0]; c=np.array([tint]*4)*np.array([[.55],[.55],[1.05],[1.05]])*[.55,.75,.6]; s.quad(p,'leaves',c,9,np.array([[q/3+.33,0],[q/3,0],[q/3+.16,.9],[q/3+.16,.9]])); s.quad(np.array([A,B,[0,-.02,0],[0,-.02,0]])+at+[0,y,0],'leaves',np.array(tint)*.35,9)
            return
        lean=np.array([math.cos(a),0,math.sin(a)])*h*.06; top=at+lean+[0,h*.55,0]; s.tube(at-[0,.5,0],at+[0,h*.06,0],h*.065,h*.042,8,'beam',(.75,.66,.56),cap=False); s.tube(at+[0,h*.06,0],top,h*.042,h*.022,8,'beam',(.75,.66,.56),cap=False)
        n=(6 if kind=='oak' else 4) if sub>1 else 4; C=[(top+[0,h*.16,0],h*.24)]
        for k in range(n):
            g=a+k*2*math.pi/n+r.normal(0,.2); e=top+np.array([math.cos(g)*h*.20,h*(.03+.13*r.random()),math.sin(g)*h*.20]); s.tube(at+lean*.7+[0,h*(.34+.03*k),0],e,h*.016,h*.007,5,'beam',(.75,.66,.56),cap=False); C.append((e,h*(.15+.045*r.random())))
        if kind=='dead': return
        for c,q in C: k=.82+.3*r.random(); s.ball(c,q,'leaves',np.array(tint)*k,sub,.20,(1.1,.82,1.1),shade=.28,tile=2.6)
    def bare(s,at,h=7.,tint=(.5,.45,.42)):
        """A tree without leaves."""
        def go(p,d,l,r,n):
            e=p+d*l; s.tube(p,e,r,r*.62,7 if n>2 else 5,'beam',tint,cap=False)
            if n==0: return
            for k in range(3 if n>1 else 2):
                x=s.r.normal(0,1,3); x-=x@d*d; x/=np.linalg.norm(x); dd=d*.72+x*.62+[0,.16,0]; go(p+d*l*(.62+.38*s.r.random()),dd/np.linalg.norm(dd),l*(.55+.2*s.r.random()),r*.58,n-1)
        at=np.asarray(at,float); 
        for k in range(5): g=k*1.257+s.r.random(); s.tube(at+[0,.55,0],at+[math.cos(g)*.8,-.12,math.sin(g)*.8],h*.03,h*.008,5,'beam',tint,cap=False)
        go(at-[0,.3,0],np.array([.04,1,.03])/np.linalg.norm([.04,1,.03]),h*.45,h*.042,3)
    def banner(s,at,w,h,c,c2='FFC83D',R=I3,mark='cross',wave=.10,pole=True,rag=True,tail=.30):
        """A hanging cloth with a trim, a mark and two tails. Looks to +z of R."""
        c,c2=rgb(c) if isinstance(c,(str,int)) else np.array(c),rgb(c2) if isinstance(c2,(str,int)) else np.array(c2); at=np.asarray(at,float); ph=s.r.random()*6.28
        bw=.10
        us=[-1,-1+bw*2/w*1.1,-.5,0,.5,1-bw*2/w*1.1,1]; vs=[0,.04,.2,.4,.6,.8,1-.10/h,1]; f=lambda u,v:np.array([u*w/2,-h*v*(1-tail*(1-abs(u))) if rag else -h*v,wave*v*(math.sin(u*4.2+ph)+.5*math.sin(u*7+v*3+ph))])
        for v0,v1 in zip(vs[:-1],vs[1:]):
            for u0,u1 in zip(us[:-1],us[1:]):
                p=np.array([f(u0,v1),f(u1,v1),f(u1,v0),f(u0,v0)]); ed=u0==-1 or u1==1 or v0==0 or v1==1; cc=c2 if ed else c; uvv=p[:,:2]/1.2; s.quad(at+p@R.T,'cloth',cc,9,uvv); s.quad(at+p[::-1]@R.T,'cloth',cc*.9,9,uvv[::-1])
        k=16 if mark=='disc' else 8; rr=w*.27; cy=.40 if rag else .46; E=[f(0,cy)+[0,0,.02]]
        for i in range(k+1): a_=i*2*math.pi/k; r_=rr*(1 if mark=='disc' or i%2==0 else .34); q=f(math.sin(a_)*r_*2/w,0); E.append(np.array([math.sin(a_)*r_,E[0][1]+math.cos(a_)*r_*1.15,f(math.sin(a_)*r_*2/w,cy-math.cos(a_)*r_/h)[2]+.02]))
        if mark!='stripe':
            for i in range(1,k+1): p=np.array([E[0],E[i+1],E[i],E[i]]); s.quad(at+p@R.T,'cloth',c2*(1 if i%2 else .88),9)
            if mark=='disc':
                for i in range(1,k+1): z=E[0]; p=np.array([z,z+(E[i+1]-z)*.62,z+(E[i]-z)*.62,z+(E[i]-z)*.62])+[0,0,.012]; s.quad(at+p@R.T,'cloth',c,9)
        if pole: s.tube(at+R@[-w/2-.15,.03,0],at+R@[w/2+.15,.03,0],.035,None,7,'beam')
    def flag(s,at,w,h,c,c2='F4F6FA',turn=0.,pole=3.):
        """A flag in the wind on a pole; at = the foot of the pole."""
        at=np.asarray(at,float); R=yaw(turn); s.tube(at,at+[0,pole,0],.045,.03,7,'steel',(.75,.75,.78)); s.ball(at+[0,pole+.05,0],.08,'steel',rgb('FFC83D'),1,0.)
        n,m=12,6; c,c2=rgb(c),rgb(c2); ph=s.r.random()*6
        G=np.array([[(.04+j/n*w,pole-.08-i/m*h-.06*w*(j/n)**2,.13*w*(j/n)*math.sin(j/n*7+ph+i*.15)) for j in range(n+1)] for i in range(m+1)])
        for i in range(m):
            for j in range(n):
                ix=((i,j),(i+1,j),(i+1,j+1),(i,j+1)); p=np.array([G[k] for k in ix]); cc=c2 if i==m//2 or i==m//2-1 else c; uv=np.array([(k[1]/n*w,k[0]/m*h) for k in ix])/1.2; s.quad(at+p@R.T,'cloth',cc,9,uv); s.quad(at+p[::-1]@R.T,'cloth',cc,9,uv[::-1])
    def lamp(s,at,c=(1,.72,.38),power=6.,r=.0): s.lamps.append((np.asarray(at,float),np.asarray(c,float)*power))
    def torch(s,at,turn=0.,power=7.,size=1.): s.kit('torch',at,turn,size) ; s.lamp(np.asarray(at,float)+yaw(turn)@[0,.45*size,.25*size],power=power)
    def sandbags(s,at,half,turn=0.,tint=(.80,.70,.50)):
        """A wall of sandbags as big as this box."""
        R=yaw(turn); hx,hy,hz=half; n=max(1,round(2*hy/.28)); bh=hy/n; 
        for i in range(n):
            m=max(1,round(2*hx/.78)); w=hx*2/m
            for k in range(m+(i%2)):
                x=-hx+w*(k+.5)-(w/2 if i%2 else 0); ww=w
                if i%2 and k==0: x+=w/4; ww=w/2
                if i%2 and k==m: x-=w/4; ww=w/2
                t=np.array(tint)*(.86+.28*s.r.random()); s.pillow(np.asarray(at,float)+R@[x,-hy+bh*(2*i+1),0],(ww/2*.99,bh*1.06,hz*(.94+.1*s.r.random())),R@euler(s.r.normal(0,1.5),s.r.normal(0,2.5),s.r.normal(0,2)),t)
    def pillow(s,at,h,R,tint,mat='cloth',n=4,tile=.5):
        at=np.asarray(at,float); h=np.asarray(h,float); g=np.linspace(-1,1,n); 
        def f(x,y,z): p=np.array([x,y,z]); k=np.abs(p); L=(k**3.2).sum()**(1/3.2); return p/L
        for ax in range(3):
            for sg in(-1,1):
                u,v=[(1,2),(2,0),(0,1)][ax]
                if ax==1 and sg<0: continue
                for i in range(n-1):
                    for j in range(n-1):
                        if n>4 and ax!=1 and False: continue
                        q=[]
                        for a,b in((i,j),(i+1,j),(i+1,j+1),(i,j+1)): p=np.zeros(3); p[ax]=sg; p[u]=g[a]; p[v]=g[b]; q.append(f(*p)*h)
                        q=np.array(q); 
                        if np.cross(q[1]-q[0],q[3]-q[0])@q.mean(0)<0: q=q[::-1]
                        s.quad(at+q@R.T,mat,tint,9,np.c_[q[:,u],q[:,v]]/tile)
    def crate(s,at,h,R=I3,tint=(1,1,1),dark=(.78,.70,.62),kind=0,mat='board'):
        """Boards in a frame, as big as this box."""
        at=np.asarray(at,float); h=np.asarray(h,float); t=min(.13,h.min()*.22); e=.03; k=.86+.25*s.r.random(); tint=np.array(tint)*k; dark=np.array(dark)*k; s.box(at,h-e,R,mat,tint,0,1.5,skip='-y',turn=kind%2)
        for a in(-1,1):
            for b in(-1,1):
                s.wood(at+R@[0,a*(h[1]-t/2),b*(h[2]-t/2)],(h[0],t/2,t/2),R,'grain',dark,'x',0); s.wood(at+R@[a*(h[0]-t/2),0,b*(h[2]-t/2)],(t/2,h[1]-t,t/2),R,'grain',dark,'y',0); s.wood(at+R@[a*(h[0]-t/2),b*(h[1]-t/2),0],(t/2,t/2,h[2]-t),R,'grain',dark,'z',0)
        for a in(-1,1):
            d=math.hypot(h[0]-t,h[1]-t); ang=math.degrees(math.atan2(h[1]-t,h[0]-t)); s.wood(at+R@[0,0,a*(h[2]-e/2-.004)],(d*.97,t*.42,e/2),R@euler(0,0,ang*a),'grain',dark,'x',0); d=math.hypot(h[2]-t,h[1]-t); ang=math.degrees(math.atan2(h[1]-t,h[2]-t)); s.wood(at+R@[a*(h[0]-e/2-.004),0,0],(e/2,t*.42,d*.97),R@euler(ang*a,0,0),'grain',dark,'z',0)
    def drum(s,at,r=.3,h=.88,c='D63C3A'): at=np.asarray(at,float); c=rgb(c); s.lathe(at,[(r*.97,0),(r,.03),(r,h*.32),(r*1.05,h*.34),(r,h*.36),(r,h*.64),(r*1.05,h*.66),(r,h*.68),(r,h-.03),(r*.97,h),(r*.9,h-.02),(0,h-.02)],16,'steel',c)
    def tyres(s,at,n=4,r=.42,lean=0):
        at=np.asarray(at,float)
        for k in range(n): a=s.r.random(2)*.06-.03; s.lathe(at+[a[0],k*.24,a[1]],[(r*.58,.02),(r*.9,0),(r,.05),(r,.19),(r*.9,.24),(r*.58,.22),(r*.55,.12),(r*.58,.02)],16,'plain',(.12,.12,.13))
    def spool(s,at,r=.8,h=.9,turn=0.,tip=False):
        R=yaw(turn)@(euler(90,0,0) if tip else I3); at=np.asarray(at,float); f=lambda y:at+R@[0,y,0]
        for y in(0,h-.09): s.tube(f(y),f(y+.09),r,None,18,'board',(.95,.9,.8),cell=9)
        s.tube(f(.09),f(h-.09),r*.5,None,12,'board',(.7,.62,.52),cap=False)
    def barrel(s,at,size=1.,turn=0.,lying=False): s.kit('barrel',at,turn,size,R=yaw(turn)@euler(0,0,90) if lying else None)
    def arch(s,at,w,h,d,R=I3,mat='wall',tint=(1,1,1),stone=.45,n=11,dark=True,deep=.5,inside=(.10,.10,.12)):
        """A round headed opening put on a wall that looks to +z: cut stones around it, dark behind. w,h: the clear opening, d: how far the stones stand out."""
        at=np.asarray(at,float); r=w/2; y0=h-r; P=lambda x,y,z:at+R@[x,y,z]
        for q in(-1,1):
            k=max(1,round(y0/.55))
            for i in range(k): ww=stone*(1.25 if i%2 else 1.); s.box(P(q*(r+ww/2),y0/k*(i+.5),0),(ww/2,y0/k/2-.012,d*(1 if i%2 else .92)),R,mat,tint,.035,9,vary=.12)
        for i in range(n):
            a0,a1=math.pi*i/n+.012,math.pi*(i+1)/n-.012; o=r+stone*(1.3 if i==n//2 else 1.); c=lambda a,q,z:P(math.cos(a)*q,y0+math.sin(a)*q,z); dd=d*(1.15 if i==n//2 else 1); t=np.array(tint)*(.9+.2*s.r.random())
            f=[c(a0,r,dd),c(a0,o,dd),c(a1,o,dd),c(a1,r,dd)]; g=[c(a0,r,-.05),c(a0,o,-.05),c(a1,o,-.05),c(a1,r,-.05)]; s.quad(f,mat,t,9)
            for u,v in((1,2),(3,0),(0,1),(2,3)): s.quad([f[v],f[u],g[u],g[v]],mat,t*.96,9)
        if dark:
            z=.02; s.quad([P(-r,0,z),P(r,0,z),P(r,y0,z),P(-r,y0,z)],'plain',inside,1.)
            for i in range(n): a0,a1=math.pi*i/n,math.pi*(i+1)/n; s.quad([P(0,y0,z),P(math.cos(a0)*r,y0+math.sin(a0)*r,z),P(math.cos(a1)*r,y0+math.sin(a1)*r,z),P(math.cos(a1)*r,y0+math.sin(a1)*r,z)],'plain',inside,9)
    def bars(s,at,w,h,R=I3,step=.3,tint=(.55,.55,.6)):
        at=np.asarray(at,float); n=int(w/step)
        for i in range(n+1): x=-w/2+w*i/n; y=(h-w/2)+math.sqrt(max(0,(w/2)**2-x*x)); s.tube(at+R@[x,0,0],at+R@[x,y,0],.03,None,6,'iron',tint,cap=False,cell=9)
        for k in range(1,int(h/.6)): s.tube(at+R@[-w/2*(1 if k*.6<h-w/2 else math.sqrt(max(0,1-((k*.6-(h-w/2))/(w/2))**2))),k*.6,0],at+R@[w/2*(1 if k*.6<h-w/2 else math.sqrt(max(0,1-((k*.6-(h-w/2))/(w/2))**2))),k*.6,0],.026,None,6,'iron',tint,cap=False,cell=9)
    def column(s,at,h,r,mat='wall',tint=(1,1,1),n=20,flutes=True,drums=True):
        at=np.asarray(at,float); s.box(at+[0,r*.16,0],(r*1.42,r*.16,r*1.42),I3,mat,tint,.04,9); s.lathe(at+[0,r*.32,0],[(r*1.38,0),(r*1.42,r*.1),(r*1.36,r*.22),(r*1.16,r*.28),(r*1.2,r*.38),(r*1.1,r*.48)],n,mat,tint)
        y=r*.8; top=h-r*.95; m=max(2,round((top-y)/1.1)); an=np.arange(n*2+1)*math.pi/n; fl=1-.07*(np.arange(n*2+1)%2)*(1 if flutes else 0)
        for i in range(m):
            f0,f1=i/m,(i+1)/m; r0,r1=[r*1.0*(1-.14*f**1.6) for f in(f0,f1)]; y0,y1=y+(top-y)*f0,y+(top-y)*f1; t=np.array(tint)*(.92+.14*s.r.random())
            for k in range(n*2):
                p=np.array([[math.cos(an[k+1])*r0*fl[k+1],y0,math.sin(an[k+1])*r0*fl[k+1]],[math.cos(an[k])*r0*fl[k],y0,math.sin(an[k])*r0*fl[k]],[math.cos(an[k])*r1*fl[k],y1,math.sin(an[k])*r1*fl[k]],[math.cos(an[k+1])*r1*fl[k+1],y1,math.sin(an[k+1])*r1*fl[k+1]]]); s.quad(at+p,'plain' if mat=='wall' else mat,t*[.80,.76,.66] if mat=='wall' else t,9,np.array([[(k+1)/n,y0],[k/n,y0],[k/n,y1],[(k+1)/n,y1]])/1.5)
        s.lathe(at+[0,top-.02,0],[(r*.84,0),(r*.98,r*.1),(r*.9,r*.2),(r*1.0,r*.3),(r*1.32,r*.58)],n,mat,tint); s.box(at+[0,h-r*.2,0],(r*1.45,r*.2,r*1.45),I3,mat,tint,.04,9)
    def ground(s,x0,x1,z0,z1,y=0.,mat='grass',tint=(1,1,1),cell=1.,tile=None): s.rect(x0,x1,z0,z1,y,mat,tint,cell,tile=tile)
    def land(s,hx,hz,out=26.,mat='grass',tint=(1,1,1),hill=5.,seed=3,under=True,round_=False,low=-.25,rockmat='rock',rocktint=(.60,.55,.50),step=3.):
        """An island in the sky around the place: meadow that goes up and down, a broken edge, and bare rock hanging below."""
        r=np.random.default_rng(seed); K=r.standard_normal((7,2))*.09; ph=r.random(7)*6.28; am=np.array([1,.8,.7,.6,.5,.4,.3]); N_=lambda x,z:float((np.sin(K@np.array([x,z])+ph)*am).sum()/2)
        per=2*(hx+hz)*2/2; n=int(max(40,(4*(hx+hz)+out*4)/3.4)); rings=int(math.ceil(out/step)); G=[]
        for i in range(rings+1):
            f=i/rings; row=[]
            for k in range(n):
                a=2*math.pi*k/n; cx,cz=math.cos(a),math.sin(a)
                if round_: q=np.array([cx*hx,cz*hz])
                else: m=max(abs(cx)/hx,abs(cz)/hz); q=np.array([cx,cz])/m
                e=q/np.linalg.norm(q) if round_ else np.array([cx,cz]); d=out*f*(1+.22*N_(q[0]*2+50,q[1]*2)*f); w=q+e*d; y=low+(hill*(.35+.5*N_(w[0],w[1]))*min(1,f*2.2) if f>0 else 0); y-= (max(0,f-.72)/.28)**2*hill*.9; row.append((w[0],y,w[1]))
            G.append(row)
        G=np.array(G)
        for i in range(rings):
            for k in range(n):
                j=(k+1)%n; p=np.array([G[i,k],G[i,j],G[i+1,j],G[i+1,k]]); 
                if np.cross(p[1]-p[0],p[2]-p[0])[1]<0: p=p[::-1]
                f=(i+1)/rings; t=np.array(tint)*(1 if f<.95 else .85); s.quad(p,mat,t,9,p[:,[0,2]]/TILE[mat])
        if under:
            deep=[(0,0),(1.5,-.02),(5,.10),(11,.28),(19,.52),(27,.78),(34,1.)]; E=G[-1]; c=E.mean(0); H=[]
            for d,f in deep: H.append(np.array([[E[k,0]*(1-f),E[k,1]-d*(1+.35*N_(E[k,0]*3+d,E[k,2]*3)) if d else E[k,1],E[k,2]*(1-f)] for k in range(n)]))
            for a,b in zip(H[:-1],H[1:]):
                for k in range(n):
                    j=(k+1)%n; p=np.array([a[k],a[j],b[j],b[k]]); nn=np.cross(p[1]-p[0],p[2]-p[0]); o=p.mean(0)-c; 
                    if nn@np.array([o[0],-5,o[2]])<0: p=p[::-1]
                    an=math.atan2(o[2],o[0]); s.quad(p,rockmat,rocktint,9,np.c_[np.arctan2(p[:,2],p[:,0])*12/math.pi*2 if abs(an)<2.9 else p[:,2]/4,p[:,1]/3.5] if False else p[:,[0,1]]/3.5 if abs(o[2])*hx>abs(o[0])*hz else p[:,[2,1]]/3.5)
        s.hgrid=G; s.hhx,s.hhz=hx,hz
        def height(x,z):
            d=np.hypot(G[...,0]-x,G[...,2]-z); i=np.argsort(d.ravel())[:3]; w=1/np.maximum(d.ravel()[i],.05); return float((G[...,1].ravel()[i]*w).sum()/w.sum())
        s.height=height
    def woods(s,hx,hz,n,d0,d1,hmin=7,hmax=13,kinds=('oak','pine'),avoid=None,tint=(.9,.95,.75),sub=1):
        """Trees on the land outside."""
        per=[]; tries=0
        while len(per)<n and tries<n*40:
            tries+=1; a=s.r.random()*6.283; cx,cz=math.cos(a),math.sin(a); m=max(abs(cx)/hx,abs(cz)/hz); q=np.array([cx,cz])/m; d=d0+(d1-d0)*s.r.random()**.8; w=q+np.array([cx,cz])*d
            if any(np.hypot(*(w-p))<4.2 for p in per) or (avoid and avoid(*w)): continue
            per.append(w); h=hmin+(hmax-hmin)*s.r.random(); k=kinds[int(s.r.random()*len(kinds))]; s.tree((w[0],s.height(*w)-.1,w[1]),h,k,sub,np.array(tint)*(.85+.3*s.r.random()))
ICO={}
def ico(n):
    if n in ICO: return ICO[n]
    t=(1+5**.5)/2; V=[np.array(v,float)/math.hypot(1,t) for v in((-1,t,0),(1,t,0),(-1,-t,0),(1,-t,0),(0,-1,t),(0,1,t),(0,-1,-t),(0,1,-t),(t,0,-1),(t,0,1),(-t,0,-1),(-t,0,1))]; F=[(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)]
    for _ in range(n):
        M={}; G=[]
        def mid(a,b):
            k=(min(a,b),max(a,b))
            if k not in M: v=V[a]+V[b]; V.append(v/np.linalg.norm(v)); M[k]=len(V)-1
            return M[k]
        for a,b,c in F: x,y,z=mid(a,b),mid(b,c),mid(c,a); G+=[(a,x,z),(b,y,x),(c,z,y),(x,y,z)]
        F=G
    ICO[n]=(np.array(V),[list(f) for f in F]); return ICO[n]
import pickle
KIT={}
KT=dict(zip('LOG PLANK DARK SHINGLE STONE CANVAS METAL ROPE THATCH PAPER BOOKS GLOW DIRT RINGS WINDOW FLAG'.split(),range(16))); KT['LEAVES']=9
for _n,_v in pickle.load(open('/root/x/quest/tools/kit.pkl','rb')).items():
    _T=np.array([KT.get(t,t) if isinstance(t,str) else t for t in _v['tile']]); _u=np.array(_v['u'],float)
    KIT[_n]=dict(P=np.array(_v['v'],float),uv=np.c_[((_T%4)*512+32+_u[:,0]*448)/2048,1-((_T//4)*512+32+(1-_u[:,1])*448)/2048],T=np.array(_v['t'],int),glow=(_T==KT['GLOW']).astype(float))

# ---- light ----
from embreex import rtcore_scene as rs; from embreex.mesh_construction import TriangleMesh
def cut(ar):
    """All sides in small enough pieces: corners P, uv, tint, glow, picture."""
    P=[];U=[];C=[];G=[];M=[]
    for m,L in ar.q.items():
        mi=MATS.index(m)
        for p,uv,t,cell,g in L:
            e=np.linalg.norm(p-np.roll(p,-1,0),axis=1); a=int(math.ceil(max(e[0],e[2])/cell-.01)); b=int(math.ceil(max(e[1],e[3])/cell-.01)); a,b=max(a,1),max(b,1)
            if a==1 and b==1: P.append(p); U.append(uv); C.append(t); G.append(g); M.append(mi); continue
            s,r=np.meshgrid(np.arange(a+1)/a,np.arange(b+1)/b); s,r=s[...,None],r[...,None]; f=lambda q:(q[0]*(1-s)+q[1]*s)*(1-r)+(q[3]*(1-s)+q[2]*s)*r; X,Y,Z=f(p),f(uv),f(t)
            for W,o in((X,P),(Y,U),(Z,C)): o.extend(np.stack([W[:-1,:-1],W[:-1,1:],W[1:,1:],W[1:,:-1]],2).reshape(-1,4,W.shape[-1]))
            G+= [g]*(a*b); M+=[mi]*(a*b)
    return np.array(P),np.array(U),np.array(C),np.array(G,float),np.array(M)
def smooth(P,limit=.62):
    a=P[:,1]-P[:,0]; n=np.cross(P[:,2]-P[:,0],P[:,3]-P[:,1]); l=np.linalg.norm(n,axis=1); N=n/np.maximum(l,1e-12)[:,None]; c=np.repeat(N,4,0); w=np.repeat(l,4); X=np.round(P.reshape(-1,3)*500).astype(np.int64); k=X[:,0]*73856093^X[:,1]*19349663^X[:,2]*83492791; o=np.argsort(k,kind='stable'); ks=k[o]; cs=c[o]; ws=w[o]; S=cs*ws[:,None]
    for d in range(1,14):
        same=ks[d:]==ks[:-d]; 
        if not same.any(): break
        i=np.nonzero(same)[0]; j=i+d; ok=(cs[i]*cs[j]).sum(1)>limit; i,j=i[ok],j[ok]; np.add.at(S,i,cs[j]*ws[j][:,None]); np.add.at(S,j,cs[i]*ws[i][:,None])
    S/=np.maximum(np.linalg.norm(S,axis=1),1e-12)[:,None]; R=np.empty_like(S); R[o]=S; return N,R,k
ALB=None
def albedo():
    global ALB
    if ALB is None:
        from PIL import Image
        ALB=np.array([(np.asarray(Image.open('/root/ar/tex/%s.png'%m).resize((64,64)),float)/255).__pow__(2.2).mean((0,1)) for m in MATS])
    return ALB
def light(ar,sun=(.45,.75,-.35),sunc=(1.9,1.75,1.45),sky=(.50,.62,.85),low=(.55,.55,.52),base=.03,rays=56,bounce=.9,soft=6,reach=60.,gamma=2.2,top=2.):
    P,U,C,G,M=cut(ar); Nf,Nv,K=smooth(P); n=len(P); tri=np.concatenate([P[:,[0,1,2]],P[:,[0,2,3]]]).astype(np.float32); solid=np.tile(G<=0,2); ids=np.tile(np.arange(n),2)[solid]; S=rs.EmbreeScene(); TriangleMesh(S,tri[solid])
    sun=np.array(sun,float); sun/=np.linalg.norm(sun); sunc=np.array(sunc,float); sky,low=np.array(sky),np.array(low); alb=albedo()[M]*np.clip(C.mean(1),0,1.5)**2.2
    def hit(O,D,far):
        r=np.empty(len(O),np.int32); z=np.empty(len(O),np.float32)
        for a in range(0,len(O),400000): q=S.run(O[a:a+400000].astype(np.float32),D[a:a+400000].astype(np.float32),output=1); r[a:a+400000]=q['primID']; z[a:a+400000]=q['tfar']
        r[z>far]=-1; return r
    def direct(X,N):
        L=np.zeros((len(X),3)); k=N@sun; i=np.nonzero(k>0)[0]
        if sunc.max()>0 and len(i):
            r=np.random.default_rng(1); v=np.zeros(len(i))
            for _ in range(soft): d=sun+r.normal(0,.035,3); d/=np.linalg.norm(d); v+=hit(X[i],np.repeat(d[None],len(i),0),1e9)<0
            L[i]+=(k[i]*v/soft)[:,None]*sunc
        for at,c in ar.lamps:
            d=at-X; z=np.linalg.norm(d,axis=1); c0=c.max(); i=np.nonzero((z<math.sqrt(c0/.012))&((d*N).sum(1)>-.15*z))[0]
            if not len(i): continue
            dd=d[i]/z[i,None]; far=np.maximum(z[i]-.35,.01); r=S.run(X[i].astype(np.float32),dd.astype(np.float32),output=1)['tfar']; kk=np.clip((dd*N[i]).sum(1)*.85+.15,0,1)*(r>far)/(z[i]**2+.35); L[i]+=kk[:,None]*c
        return L
    mid=P.mean(1)+Nf*.03; D1=direct(mid,Nf); q=np.arange(rays)+.5; ph=q*2.399963; rr=np.sqrt(q/rays); H=np.c_[rr*np.cos(ph),rr*np.sin(ph),np.sqrt(1-q/rays)]
    def gather(X,N,src):
        a=np.where(abs(N[:,1:2])<.9,[[0,1.,0]],[[1.,0,0]]); u=np.cross(a,N); u/=np.linalg.norm(u,axis=1)[:,None]; v=np.cross(N,u); o=np.zeros((len(X),3))
        for h in H:
            d=u*h[0]+v*h[1]+N*h[2]; p=hit(X,d,reach); m=p<0; y=np.clip(d[:,1]*.5+.5,0,1)[:,None]; s_=low*(1-np.clip(d[:,1:2]*1.6,0,1))+sky*np.clip(d[:,1:2]*1.6,0,1); s_=np.where(d[:,1:2]<-.02,low*.45,s_); o+=np.where(m[:,None],s_,src[ids[np.maximum(p,0)]])
        return o/rays
    # once around on few rays for what the sides give each other, then all corners
    Rk=H; H=H[::4]; rays=len(H); src=(D1*alb+base)*bounce; A1=gather(mid,Nf,src); src=((D1+A1)*alb+base*.5)*bounce; H=Rk; rays=len(H)
    X=(P*.94+P.mean(1,keepdims=True)*.06).reshape(-1,3); Nc=Nv; X=X+np.repeat(Nf,4,0)*.025; E=direct(X,Nc)+gather(X,Nc,src)+base
    key=K*31+(np.round(Nc@[1.,7.3,53.1]*6)).astype(np.int64); _,inv=np.unique(key,return_inverse=True); inv=inv.reshape(-1); cnt=np.bincount(inv); E=np.stack([np.bincount(inv,E[:,i])/cnt for i in range(3)],1)[inv]
    g=np.repeat(G,4); c=C.reshape(-1,3); E=E/(1+E/4.5); col=c*E**(1/gamma); col=np.where(g[:,None]>0,c*g[:,None],col); return P,U,np.clip(col,0,top).reshape(-1,4,3),M
# ---- a look at it ----
PIX={}
def pix(m):
    from PIL import Image
    if m not in PIX: PIX[m]=np.asarray(Image.open('/root/ar/tex/%s.png'%MATS[m]).resize((1024,1024) if MATS[m]!='atlas' else (2048,2048)).convert('RGB'),float)/255
    return PIX[m]
def show(baked,views,out,w=960,h=560,fov=75,skyc=((.36,.55,.85),(.80,.86,.92)),ss=2):
    from PIL import Image
    P,U,C,M=baked; n=len(P); T=np.concatenate([P[:,[0,1,2]],P[:,[0,2,3]]]).astype(np.float32); S=rs.EmbreeScene(); TriangleMesh(S,T); uu=np.concatenate([U[:,[0,1,2]],U[:,[0,2,3]]]); cc=np.concatenate([C[:,[0,1,2]],C[:,[0,2,3]]]); mm=np.tile(M,2); N=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); ims=[]
    for eye,look in views:
        W,Q=w*ss,h*ss; eye=np.array(eye,float); f=np.array(look,float)-eye; f/=np.linalg.norm(f); r=np.cross([0,1,0],f); r/=np.linalg.norm(r); u=np.cross(f,r); t=math.tan(math.radians(fov/2)); X,Y=np.meshgrid((np.arange(W)+.5)/W*2-1,1-(np.arange(Q)+.5)/Q*2); D=f+X[...,None]*t*r+Y[...,None]*t*h/w*u; D/=np.linalg.norm(D,axis=-1,keepdims=True); D=D.reshape(-1,3); im=np.array(skyc[1])*(1-np.clip(D[:,1:2]*2,0,1))+np.array(skyc[0])*np.clip(D[:,1:2]*2,0,1); O=np.repeat(eye[None],len(D),0); left=np.arange(len(D))
        for _ in range(3):                                                         # sides seen from behind are not drawn
            q=S.run(O[left].astype(np.float32),D[left].astype(np.float32),output=1); i=q['primID']; ok=i>=0; l=left[ok]; i=i[ok]; a,b=q['u'][ok],q['v'][ok]; fr=(N[i]*D[l]).sum(1)<0; z=q['tfar'][ok]; bk=~fr
            if bk.any() and _<2: O[l[bk]]=O[l[bk]]+D[l[bk]]*(z[bk]+.003)[:,None]
            left2=l[bk]; l,i,a,b=l[fr],i[fr],a[fr],b[fr]; k=np.c_[1-a-b,a,b][...,None]; uv=(uu[i]*k).sum(1); co=(cc[i]*k).sum(1); px=np.zeros((len(i),3)); m=mm[i]
            for mi in np.unique(m): I=pix(mi); s=m==mi; z_=I.shape[0]; px[s]=I[((1-uv[s,1])%1*z_).astype(int)%z_,(uv[s,0]%1*z_).astype(int)%z_]
            im[l]=px*co; left=left2
        ims.append(Image.fromarray((np.clip(im,0,1).reshape(Q,W,3)*255).astype(np.uint8)).resize((w,h),Image.BOX))
    c=2 if len(ims)>1 else 1; R=(len(ims)+c-1)//c; s=Image.new('RGB',(w*c,h*R)); [s.paste(x,(i%c*w,i//c*h)) for i,x in enumerate(ims)]; s.save(out,quality=88)

def parts(ar,n=12):
    print(sorted(((m,len(L)) for m,L in ar.q.items()),key=lambda x:-x[1])[:n])
def run(mod,views,out,only=None):
    import time; t=time.time(); s,L=mod(); parts(s); b=light(s,**L); k=np.round(np.concatenate([b[0].reshape(-1,3)*500,b[1].reshape(-1,2)*1000,b[2].reshape(-1,3)*100,np.repeat(b[3],4)[:,None]],1)).astype(np.int64); print('sides',len(b[0]),'corners',len(np.unique(k,axis=0)),'made in',round(time.time()-t),'s'); show(b,views,out); return b
