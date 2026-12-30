# The shapes of the 14 blades of the shop: blades.bin. Each has the length and the place of the game's own blade, so that it sits in the handle the same way,
# and is there four times, as in the game: whole (39), without its root (337), the stub that stays after it broke (45) and the end that breaks off (336).
# Hits are worked out by the game with its own boxes: the shape changes nothing about them.
#   python3 blades.py <out file> [<folder with b_*.jpg> <picture to look at>]
import sys,math,struct,numpy as np
Z0,Z1=5.084,-7.85; LEN=Z0-Z1; X0=-1.595; TOP,BOT=.107,-.678                # t: 0 in the handle, 1 at the tip. The sharp side is the lower one
CUTS=[('whole',5.2,-9),('partial',4.367,-9),('stub',4.367,.354),('end',1.159,-9)]
sm=lambda a,b,x:(lambda q:q*q*(3-2*q))(min(1,max(0,(x-a)/(b-a))))
class S:
    def __init__(s): s.v=[]; s.t=[]
    def tri(s,a,b,c):
        k=len(s.v); s.v+=[a,b,c]; s.t.append((k,k+1,k+2))
    def quad(s,a,b,c,d): s.tri(a,b,c); s.tri(a,c,d)
    # a blade: for each t the back, the sharp side, half its thickness, how wide the two bevels are, and how far it leans to the side
    def strip(s,T,f):
        R=[]
        for t in T:
            top,bot,th,b1,b2,x=(f(t)+(0,))[:6]; h=top-bot; z=Z0-t*LEN
            R.append([(X0+x,top,z),(X0+x+th,top-h*b1,z),(X0+x+th,bot+h*b2,z),(X0+x,bot,z),(X0+x-th,bot+h*b2,z),(X0+x-th,top-h*b1,z)])
        for a,b in zip(R,R[1:]):
            for i in range(6): j=(i+1)%6; s.quad(a[i],a[j],b[j],b[i])
        for q,rev in((R[0],1),(R[-1],0)):
            for i in range(1,5): s.tri(*((q[0],q[i+1],q[i]) if not rev else (q[0],q[i],q[i+1])))
    # a long crystal: from p, along d
    def shard(s,p,d,l,r,n=5,back=.25,flat=.45,turn=0):
        d=np.array(d,float); d/=np.linalg.norm(d); a=np.cross(d,[1,0,0]); a/=np.linalg.norm(a); b=np.array([1.,0,0])*flat; p=np.array(p,float); top=p+d*l; end=p-d*l*back; w=[p+d*l*.25+(a*math.cos(q*2*math.pi/n+turn)+b*math.sin(q*2*math.pi/n+turn))*r for q in range(n)]
        for i in range(n): j=(i+1)%n; s.tri(tuple(w[i]),tuple(top),tuple(w[j])); s.tri(tuple(w[j]),tuple(end),tuple(w[i]))
def mesh(s):
    v=np.array(s.v).reshape(-1,3,3); vol=np.einsum('ij,ij->i',v[:,0],np.cross(v[:,1],v[:,2])).sum(); return v
saw=lambda t,n:(t*n)%1
lin=lambda n,a=0.,b=1.: np.linspace(a,b,n)
def teeth(n,a=.1,b=1.,e=.004): return sorted({0,.03,.06,*[a+(b-a)*(i+k)/n for i in range(n) for k in(0,.5,1-e*n)],1})
root=lambda t,v,own:own+(v-own)*sm(.045,.13,t)            # the first bit is as in the game, so that it fits the handle
D={}
def blade(k,T,f,*extra):
    s=S(); 
    def g(t):
        r=(f(t)+(0,))[:6]; return (root(t,r[0],TOP),root(t,r[1],BOT),root(t,r[2],.022),r[3],r[4],r[5]*sm(.05,.2,t))
    s.strip(T,g); [e(s) for e in extra]; D[k]=mesh(s)
P=lambda t,y,x=0:(X0+x,y,Z0-t*LEN)
# ice: broken edges and shards that grow out of the back
r=np.random.default_rng(3); I=[(t,r.uniform(-.05,.16),r.uniform(-.16,.06)) for t in np.linspace(.12,.9,17)]
def ice(t):
    a=min(I,key=lambda q:abs(q[0]-t)); e=1-sm(.86,1,t); return (TOP+a[1]*e-.55*(1-e),BOT+a[2]*e+.02*(1-e),.05*e+.006,.3,.38)
blade('ice',sorted({0,.03,.07,*[q[0] for q in I],*[q[0]+.022 for q in I],.95,1}),ice,*[lambda s,t=t,l=l,y=y,a=a:s.shard(P(t,y),(0,a,-1),l,.13) for t,l,y,a in((.17,1.5,.05,.55),(.24,1.1,.08,.85),(.42,1.3,.08,.5),(.6,1.0,.1,.6),(.74,.9,.08,.45),(.33,.9,-.6,-.6),(.66,.8,-.6,-.5))])
# fire: a flame blade, waves on both sides that grow towards the tip
blade('fire',lin(110),lambda t:((lambda w,e:(TOP+.02+w-.42*(1-e),BOT+w*1.15+.32*(1-e)-.05*e,.036*e+.004,.4,.4))(math.sin(t*2*math.pi*6.5)*(.05+.10*t),1-sm(.83,1,t))),
    *[lambda s,t=t,q=q:s.shard(P(t,TOP+.02),(0,.55,-1),.8,.09,4,.3,.35) for t,q in((.14,0),(.29,0),(.445,0),(.6,0),(.75,0))])
# lava: thick, broken off in blocks
B_=[(.1,.10,-.08),(.2,-.02,.04),(.29,.14,-.14),(.4,.03,-.03),(.5,.16,-.12),(.6,-.03,.05),(.68,.12,-.15),(.79,.02,-.02),(.88,.10,-.1),(1.01,-.1,.1)]
def lava(t): a=next(q for q in B_ if t<=q[0]+1e-6); e=1-sm(.9,1,t); return (TOP+a[1]-.35*(1-e),BOT+a[2]+.05*(1-e),.075*e+.02,.18,.22)
blade('lava',sorted({0,.03,.06,*[q[0] for q in B_[:-1]],*[q[0]+.006 for q in B_[:-1]],.94,1}),lava)
# thunder: a lightning bolt
Zg=[0,.08,.20,.225,.40,.425,.60,.625,.80,.825,1]; Zy=[0,0,.27,-.20,.24,-.22,.24,-.22,.22,-.18,.12]
blade('thunder',sorted({*Zg,.03,.05}),lambda t:(lambda y,e:(TOP-.06+y-.24*(1-e),BOT+.10+y+.26*(1-e),.045*e+.004,.45,.45))(float(np.interp(t,Zg,Zy)),1-sm(.80,1,t)),*[lambda s,t=t,y=y,d=d:s.shard(P(t,y),(0,d,-1),.75,.09,4,.2,.4) for t,y,d in((.21,.34,.9),(.412,-.86,-.9),(.61,.30,.9))])
# toxic: a cleaver that gets wider, with drops hanging from the sharp side
dr=lambda t:sum(a*math.exp(-((t-c)/w)**2) for c,w,a in((.2,.018,.14),(.31,.026,.26),(.43,.016,.12),(.54,.026,.30),(.66,.018,.16),(.77,.028,.26),(.9,.02,.16)))
blade('toxic',lin(120),lambda t:(TOP+.05*t-.12*sm(.93,1,t),BOT-.10*t-dr(t)+.10*sm(.96,1,t),.04+.012*math.sin(t*40),.35,.45),*[lambda s,t=t,y=y,r_=r_:s.shard(P(t,y),(0,-1,0),r_*1.5,r_,7,1.1,.6) for t,y,r_ in((.31,-1.12,.09),(.54,-1.22,.1),(.77,-1.16,.08))])
# shadow: hooked like the wing of a bat
def shad(t): q=saw((t-.1)/.9,4) if t>.1 else 0; e=1-sm(.8,1,t); return (TOP+.02+.14*math.sin(t*3.1)-.34*(1-e),BOT+(.30*(1-q)**1.6 if t>.1 else 0)-.16*e*(q**2)+.30*(1-e),.034*e+.003,.3,.4)
blade('shadow',sorted({*lin(9,0,.1),*[.1+.9*(i+k)/4 for i in range(4) for k in(0,.12,.28,.45,.62,.78,.9,.985)],1}),shad,*[lambda s,t=t:s.shard(P(t,TOP+.1),(0,1,.55),.55,.1,4,.3,.35) for t in(.2,.42,.64)])
# galaxy: a crescent with a ring and small stars
blade('galaxy',lin(70),lambda t:(lambda e,c:(TOP+c-.44*(1-e),BOT+c*1.0-.06*math.sin(t*math.pi)+.16*(1-e),.04*e+.004,.42,.42))(1-sm(.72,1,t),.30*math.sin(t*math.pi)*1.0),*[lambda s,t=t,y=y,r_=r_:(s.shard(P(t,y),(0,1,0),r_*1.6,r_*.5,4,1.6,.8),s.shard(P(t,y),(0,0,1),r_*1.6,r_*.5,4,1.6,.8)) for t,y,r_ in((.16,.5,.14),(.33,.72,.2),(.55,.76,.15),(.74,.60,.11),(.25,-.75,.1),(.66,-.62,.12))])
# gold: a royal sword, straight with a waist, a wide point and small wings near the handle
def gold(t): e=1-sm(.86,1,t); w=.10*sm(.70,.82,t)*e; return (TOP-.05*sm(.12,.3,t)+w-.335*(1-e),BOT+.05*sm(.12,.3,t)-w+.335*(1-e),.05*e+.004,.44,.44)
blade('gold',sorted({*lin(8,0,.14),*lin(8,.14,.68),*lin(26,.68,1)}),gold,*[lambda s,t=t,y=y,d=d,l=l:s.shard(P(t,y),d,l,.12,4,.35,.5) for t,y,d,l in((.13,.1,(0,1,-.9),.75),(.13,-.67,(0,-1,-.9),.75),(.165,.08,(0,1,-1.8),.6),(.165,-.65,(0,-1,-1.8),.6),(.72,.13,(0,1,.35),.32),(.72,-.70,(0,-1,.35),.32))])
# crystal: a six-sided stone, with others along it
def crys(t): e=1-sm(.88,1,t); k=.06*(1 if int(t*9)%2 else -1); return (TOP+.02+k*.6-.38*(1-e),BOT-.02+k*.6+.38*(1-e),.10*e+.004,.27,.27)
blade('crystal',sorted({0,.04,.07,*[i/9 for i in range(1,9)],*[i/9+.02 for i in range(1,9)],.94,1}),crys,*[lambda s,t=t,y=y,d=d,l=l:s.shard(P(t,y),d,l,.14,6,.2,.75) for t,y,d,l in((.15,.05,(0,1,-.7),.75),(.2,-.6,(0,-1,-.8),.8),(.36,.08,(0,1,-1),.6),(.5,-.62,(0,-1,-.7),.7),(.63,.08,(0,1,-.9),.65),(.78,-.6,(0,-1,-1.1),.55))])
# blood: a curved sabre with teeth
blade('blood',teeth(16),lambda t:(lambda e,c,q:(TOP+c-.34*(1-e),BOT+c-.06+(.17*q if .1<t<.9 else 0)+.02*(1-e),.034*e+.004,.25,.5))(1-sm(.78,1,t),.34*t*t-.10*t,saw((t-.1)/.9,16)))
# ocean: waves that break
def oce(t): q=saw((t-.12)/.88,5) if t>.12 else 0; e=1-sm(.86,1,t); return (TOP+(.34*q**2.2 if t>.12 else 0)*e-.02-.36*(1-e),BOT-.05*math.sin(t*2*math.pi*5)*sm(.1,.2,t)+.22*(1-e),.045*e+.004,.4,.4)
blade('ocean',sorted({*lin(8,0,.12),*[.12+.88*(i+k)/5 for i in range(5) for k in(0,.2,.4,.55,.7,.82,.92,.99)],1}),oce,*[lambda s,i=i:s.shard(P(.12+.88*(i+.985)/5,TOP+.26),(0,.35,-1),.34,.09,5,.6,.5) for i in range(4)])
# light: a slim leaf between two feathers of a wing
blade('light',lin(50),lambda t:(lambda w:(-.2855+w,-.2855-w,.045*min(1,w/.2)+.003,.48,.48))(max(.004,(.20+.24*math.sin(min(1,t*1.12)*math.pi)**1.0)*(1-sm(.75,1,t)))),*[lambda s,t=t,y=y,d=d,l=l:s.shard(P(t,y),d,l,.13,4,.15,.3) for t,y,d,l in((.11,.05,(0,.55,-1),2.3),(.11,.08,(0,.85,-1),1.7),(.11,.1,(0,1.3,-1),1.1),(.11,-.62,(0,-.55,-1),2.3),(.11,-.65,(0,-.85,-1),1.7),(.11,-.67,(0,-1.3,-1),1.1))])
# rainbow: a katana
blade('rainbow',lin(56),lambda t:(lambda e,c:(TOP-.05+c-.03*(1-e),BOT+.12+c+.50*(1-e),.036*e+.004,.22,.55))(1-sm(.88,1,t)**1.6,.62*t*t-.16*t))
# candy: a twisted stick with a hook, like a sugar cane
def candy():
    s=S(); n=10; R=[]; T=lin(90)
    for t in T:
        r_=.27 if t>.07 else .24; y=-.2855; z=Z0-t*LEN*.93; k=1.0
        if t>.80: a=(t-.80)/.20*math.pi*1.05; y=-.2855+.62*(1-math.cos(a)); z=Z0-.80*LEN*.93-.62*math.sin(a)*1.55; 
        ax=(lambda a:np.array([0,math.sin(a)*.62,-math.cos(a)*.95]))((t-.80)/.20*math.pi*1.05) if t>.80 else np.array([0,0,-1.]); ax/=np.linalg.norm(ax); up=np.cross(ax,[1,0,0]); c=np.array([X0,y,z]); tw=t*26
        R.append([tuple(c+up*math.cos(q*2*math.pi/n)*r_*(1+.10*math.cos(5*(q*2*math.pi/n)+tw))+np.array([1,0,0])*math.sin(q*2*math.pi/n)*.11*(1+.10*math.cos(5*(q*2*math.pi/n)+tw))) for q in range(n)])
    for a,b in zip(R,R[1:]):
        for i in range(n): j=(i+1)%n; s.quad(a[i],a[j],b[j],b[i])
    for q,rev in((R[0],0),(R[-1],1)):
        for i in range(1,n-1): s.tri(*((q[0],q[i],q[i+1]) if not rev else (q[0],q[i+1],q[i])))
    return s
D['candy']=mesh(candy())
# ---- ten more (1.81) ----
E_=lambda t,a: 1-sm(a,1,t)
MID=(TOP+BOT)/2
# bone: a backbone with ribs
def bon(t): q=abs(math.sin((t-.1)*math.pi*11)) if t>.1 else .5; e=E_(t,.90); w=(.20+.17*q**2)*e+.02; return (MID+w,MID-w,(.05+.05*q)*e+.006,.3,.3)
blade('bone',lin(100),bon,*[lambda s,i=i:(s.shard(P(.146+i*.091,TOP-.05),(0,.75,-1),.70-.03*i,.075,5,.2,.6),s.shard(P(.146+i*.091,BOT+.05),(0,-.75,-1),.62-.03*i,.07,5,.2,.6)) for i in range(8)])
# emerald: a row of cut stones
def eme(t): n=6; q=saw((t-.09)/.91,n) if t>.09 else .5; w=(.13+.30*min(1,min(q,1-q)*3.2)) if t>.09 else .39; e=E_(t,.93); return (MID+w*e+.004,MID-w*e-.004,(.03+.10*min(1,min(q,1-q)*3.2))*e+.004,.35,.35)
blade('emerald',sorted({0,.04,.07,*[.09+.91*(i+k)/6 for i in range(6) for k in(0,.03,.31,.5,.69,.97)],1}),eme)
# steel: a broad knife with a clipped point and teeth on its back
def ste(t): q=saw((t-.18)/.42,9) if .18<t<.60 else 0; e=E_(t,.80); return (TOP+.05-.13*q*(1 if .18<t<.6 else 0)-.62*sm(.74,.98,t)**.8,BOT-.12*math.sin(min(1,t)*math.pi*.85)+.06*sm(.92,1,t),.036*e+.004,.22,.5)
blade('steel',sorted({0,.05,.1,.17,*[.18+.42*(i+k)/9 for i in range(9) for k in(0,.92)],.61,*lin(22,.64,1)}),ste)
# neon: two bars of light with rungs between them
def neon():
    s=S()
    for y0,w in((TOP-.05,.075),(BOT+.05,.075)): s.strip(lin(26),lambda t,y0=y0:(lambda k:(k+w,k-w,.045*(1-sm(.96,1,t))+.004,.3,.3))(y0+(MID-y0)*sm(.90,1,t)*.86))
    s.strip([0,.03,.075,.08],lambda t:(TOP-.02,BOT+.02,.03,.3,.3))
    for i in range(7): t=.17+i*.105; s.shard(P(t,BOT+.12),(0,1,-.25 if i%2 else .25),.60,.05,4,.05,.8)
    return s
D['neon']=mesh(neon())
# pixel: steps, like an old game
Px=[(.09,0,0),(.17,.2,.2),(.21,.2,.0),(.33,.0,.0),(.45,.1,.0),(.57,.0,.1),(.69,.1,.1),(.77,.0,.0),(.84,-.1,.0),(.90,-.2,-.1),(.95,-.3,-.2),(1.01,-.34,-.3)]
def pix(t): a=next(q for q in Px if t<=q[0]+1e-6); return (TOP+a[1],BOT-a[2],.07,.04,.04)
blade('pixel',sorted({0,.03,*[q[0] for q in Px[:-1]],*[q[0]+.001 for q in Px[:-1]],1}),pix)
# branch: crooked wood with thorns and leaves
def bra(t): c=.10*math.sin(t*9)+.05*math.sin(t*23); w=.27*(1-.55*t)+.03*math.sin(t*31); e=E_(t,.95); return (MID+c*sm(.1,.2,t)+w*e+.01,MID+c*sm(.1,.2,t)-w*e-.01,(.10*(1-.5*t))*e+.006,.3,.3)
blade('branch',lin(60),bra,*[lambda s,t=t,d=d,l=l:s.shard(P(t,MID+.10*math.sin(t*9)+d*.18),(0,d,-.9),l,.15,4,.12,.12) for t,d,l in((.2,1,.7),(.31,-1,.6),(.42,1,.65),(.53,-1,.7),(.64,1,.55),(.75,-1,.5),(.86,1,.45))])
# reaper: a long hook at the end
def rea(t): e=E_(t,.86); c=-.95*sm(.62,1,t)**2; return (TOP+.03+c*.80-.30*(1-e),BOT+c-.10*math.sin(t*math.pi)+.64*(1-e),.034*e+.003,.25,.5)
blade('reaper',lin(64),rea,*[lambda s,t=t:s.shard(P(t,TOP-.02),(0,1,.5),.42,.10,4,.3,.35) for t in(.18,.30,.42,.54)])
# chainsaw: a bar with teeth all around
def cha(t): e=E_(t,.93); return (TOP-.10-.22*(1-e**.5),BOT+.10+.22*(1-e**.5),.06,.12,.12)
blade('chainsaw',lin(26),cha,*[lambda s,i=i:(s.shard(P(.13+i*.053,TOP-.12),(0,1,-.55),.30,.12,4,.25,.55),s.shard(P(.15+i*.053,BOT+.12),(0,-1,.55),.30,.12,4,.25,.55)) for i in range(16)],lambda s:s.shard(P(.975,MID),(0,0,-1),.30,.14,4,.3,.5))
# feather: a quill with its vanes cut
def fea(t): q=saw((t-.14)/.80,8) if .14<t<.94 else .5; w=.36*math.sin(min(1,max(0,(t-.08)/.92))**.7*math.pi)**.7 if t>.09 else .1; return (MID+w*(1-.28*q*(t>.14))+.03,MID-w*(1-.28*saw(q+.4,1)*(t>.14))-.03,.030,.46,.46)
blade('feather',sorted({*lin(9,0,.14),*[.14+.80*(i+k)/8 for i in range(8) for k in(0,.3,.58,.62,.96)],.95,.97,1}),fea)
# bamboo: joints and small leaves
def bam(t): q=saw((t-.08)/.92,6) if t>.08 else .5; k=max(0,1-min(q,1-q)*22); w=.25+.07*k; e=E_(t,.985); return (MID+w*e+.01,MID-w*e-.01-.25*0,(.15+.03*k)*e+.006,.28,.28)
blade('bamboo',sorted({0,.04,.07,*[.08+.92*(i+k)/6 for i in range(6) for k in(0,.02,.045,.5,.955,.98)],.985,1}),bam,*[lambda s,t=t,d=d:(s.shard(P(t,MID+d*.2),(0,d,-.8),.75,.11,4,.05,.12),s.shard(P(t,MID+d*.2),(0,d,-.25),.55,.10,4,.05,.12)) for t,d in((.235,1),(.39,-1),(.69,1))])
def outward(v):                                            # each closed piece the right way round, seen from outside (the game is left-handed)
    key=lambda p:tuple(np.round(p,5)); par={}
    def f(a):
        while par[a]!=a: a=par[a]
        return a
    for t in v:
        k=[key(p) for p in t]; [par.setdefault(q,q) for q in k]; par[f(k[0])]=f(k[1]); par[f(k[1])]=f(k[2])
    g={}; [g.setdefault(f(key(t[0])),[]).append(i) for i,t in enumerate(v)]; v=v.copy()
    for ix in g.values():
        w=v[ix]; c=w.reshape(-1,3).mean(0); w=w-c
        if np.einsum('ij,ij->i',w[:,0],np.cross(w[:,1],w[:,2])).sum()<0: v[ix]=v[ix][:,[0,2,1]]
    return v
def clip(v,z,keep_low):                                    # cut at z; the open end gets a lid
    o=[]; seg=[]; sg=1 if keep_low else -1; d=lambda p:sg*(z-p[2])
    for t in v:
        q=[]
        for a,b in((t[0],t[1]),(t[1],t[2]),(t[2],t[0])):
            if d(a)>=0: q.append(a)
            if (d(a)>=0)!=(d(b)>=0): k=d(a)/(d(a)-d(b)); q.append(a+(b-a)*k)
        for i in range(1,len(q)-1): o.append([q[0],q[i],q[i+1]])
        e=[p for p in q if abs(p[2]-z)<1e-7]
        if len(e)==2 and len(q)>2: seg.append(e)
    if seg:
        c=np.mean([p for e in seg for p in e],0)
        for a,b in seg:
            n=np.cross(a-c,b-c)[2]; o.append([c,a,b] if (n>0)==keep_low else [c,b,a])
    return np.array(o)
def finish(v):
    n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); a=np.linalg.norm(n,axis=1); v=v[a>1e-7]; n=n[a>1e-7]/a[a>1e-7][:,None]
    # corners in the same place with nearly the same direction are one: smooth along the blade, sharp at its edges
    key=np.round(v.reshape(-1,3),4); N=np.repeat(n,3,0); A=np.repeat(a[a>1e-7],3); at={}; [at.setdefault(tuple(k),[]).append(i) for i,k in enumerate(key)]
    out=np.zeros_like(N)
    for ix in at.values():
        m=N[ix]@N[ix].T>.80
        for r_,i in enumerate(ix): q=(N[ix]*(m[r_]*A[ix])[:,None]).sum(0); out[i]=q/np.linalg.norm(q)
    U={}; idx=[]; V=[]; W=[]
    for p,q in zip(v.reshape(-1,3),out):
        k=(*np.round(p,4),*np.round(q,2)); 
        if k not in U: U[k]=len(V); V.append(p); W.append(q)
        idx.append(U[k])
    return np.array(V),np.array(W),np.array(idx)
IDS=['ice','fire','lava','thunder','toxic','shadow','galaxy','gold','crystal','blood','ocean','light','rainbow','candy','bone','emerald','steel','neon','pixel','branch','reaper','chainsaw','feather','bamboo']
if __name__=='__main__':
    F={}
    with open(sys.argv[1],'wb') as o:
        o.write(struct.pack('<i',len(IDS)))
        for k in IDS:
            v=outward(D[k]); line=[k]
            for nm,hi,lo in CUTS:
                w=v
                if hi<Z0: w=clip(w,hi,True)
                if lo>Z1-.9: w=clip(w,lo,False)
                V,N,T=finish(w); assert len(V)<65000 and abs(V).max()<9.9; line.append((nm,len(V),len(T)//3))
                o.write(struct.pack('<ii',len(V),len(T))+np.round(V/10*32767).astype('<i2').tobytes()+np.round(N*127).astype('i1').tobytes()+T.astype('<u2').tobytes())
                if nm in('whole','stub'): F[k,nm]=(V,N,T)
            print(*line)
    if len(sys.argv)>3:
        from PIL import Image,ImageDraw
        W,H=1500,190; im=Image.new('RGB',(W,H*len(IDS)),(58,60,66)); dr_=ImageDraw.Draw(im)
        for r_,k in enumerate(IDS):
            tex=np.asarray(Image.open(sys.argv[2]+'/b_'+k+'.jpg').convert('RGB'))/255.; a=np.zeros((H,W,3))+np.array([58,60,66])/255.; zb=np.full((H,W),1e9)
            for nm,off in(('whole',0),):
                V,N,T=F[k,nm]; ang=.45; c_,s_=math.cos(ang),math.sin(ang); q=V-np.array([X0,-.2855,0]); x=(Z0-V[:,2])*104+40; sc=104*1.0; y=q[:,1]*c_+q[:,0]*s_*3; zz=q[:,1]*s_-q[:,0]*c_*3; ny=N[:,1]*c_+N[:,0]*s_; nz=-(N[:,1]*s_-N[:,0]*c_); py=H/2-y*sc*.8; uv=np.c_[V[:,1]/LEN*4+.5,(Z0-V[:,2])/LEN*4]
                for t in T.reshape(-1,3):
                    p=np.c_[x[t],py[t]]; lo=np.maximum(np.floor(p.min(0)).astype(int),0); hi=np.minimum(np.ceil(p.max(0)).astype(int)+1,(W,H)); 
                    if (hi<=lo).any(): continue
                    gy,gx=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]+.5; (ax,ay),(bx,by),(cx,cy)=p; de=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
                    if abs(de)<1e-9: continue
                    w0=((by-cy)*(gx-cx)+(cx-bx)*(gy-cy))/de; w1=((cy-ay)*(gx-cx)+(ax-cx)*(gy-cy))/de; w2=1-w0-w1; m=(w0>=-.001)&(w1>=-.001)&(w2>=-.001); yy,xx=np.nonzero(m); B=np.stack([w0[m],w1[m],w2[m]],1); yy+=lo[1]; xx+=lo[0]; z=B@zz[t]; g=z<zb[yy,xx]; yy,xx,B,z=yy[g],xx[g],B[g],z[g]; zb[yy,xx]=z; u=B@uv[t]; nn=B@np.c_[ny[t],nz[t]]; l=.35+.75*np.clip(nn[:,0]*.55+nn[:,1]*.8,0,1); a[yy,xx]=tex[((1-abs((u[:,1]+1)%2-1))*255).astype(int),((u[:,0]%1)*255).astype(int)]*l[:,None]
            im.paste(Image.fromarray(np.uint8(np.clip(a,0,1)*255)),(0,r_*H)); dr_.text((6,r_*H+4),k,fill='white')
        im.save(sys.argv[3])
