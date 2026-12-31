# His moves, written as curves. Metres and seconds; z is ahead. Places are on the ground he started on; 'goes' is taken off at the end.
import sys;from solve import *
FPS=30;Z=(0,0,0)
class Curve:
    def __init__(s,keys): s.t=np.array([k[0] for k in keys],float);s.v=np.array([np.atleast_1d(k[1]) for k in keys],float);s.m=s.slopes()
    def slopes(s):
        n=len(s.t);m=np.zeros_like(s.v)
        if n<3: return m
        h=np.diff(s.t)[:,None];d=np.diff(s.v,axis=0)/h;a,b=d[:-1],d[1:];w1=2*h[1:]+h[:-1];w2=h[1:]+2*h[:-1];ok=a*b>0;m[1:-1][ok]=((w1+w2)/(w1/np.where(ok,a,1)+w2/np.where(ok,b,1)))[ok];return m
    def __call__(s,t):
        if t<=s.t[0]: return s.v[0]
        if t>=s.t[-1]: return s.v[-1]
        i=int(np.searchsorted(s.t,t,'right')-1);h=s.t[i+1]-s.t[i];u=(t-s.t[i])/h;return (2*u**3-3*u**2+1)*s.v[i]+(u**3-2*u**2+u)*h*s.m[i]+(3*u**2-2*u**3)*s.v[i+1]+(u**3-u**2)*h*s.m[i+1]
# ---- how he stands: every channel, right side as R.., left as L.. ----
#  hip place; turn/back/look degrees (lean, yaw, roll); H hand (wrist); E elbow points; F fingers point; N palm looks; g 1 = as F and N say, 0 = straight on from the arm; w wrist bends; c fingers close; o thumb lies flat
#  B ball of the foot; T foot (heel up, yaw, roll); f toes stay flat; K knee points; jaw opens
def st(hip,turn,back,look,H,E=(1,.25,-.75),F=(.12,0,1),N=(0,-1,0),g=1,w=0,c=-5,o=1,B=(.85,.14,-2.2),T=(38,12,0),f=1,K=(.75,.1,1),jaw=0,L=None):
    d=dict(hip=hip,turn=turn,back=back,look=look,jaw=jaw);r=dict(H=H,E=E,F=F,N=N,g=g,w=w,c=c,o=o,B=B,T=T,f=f,K=K);L=L or {}
    for k,v in r.items():
        d['R'+k]=v;q=L.get(k,None)
        if q is None: q=v if np.ndim(v)==0 else ((v[0],-v[1],-v[2]) if k=='T' else (-v[0],v[1],v[2]))
        d['L'+k]=q
    return d
def but(s,**k): d=dict(s);d.update(k);return d
GUARD=st((0,2.80,-1.35),(80,0,0),(12,0,0),(6,0,0),(1.15,.24,1.45),B=(.95,.14,-2.25),T=(40,14,0),K=(.8,.15,1),L=dict(H=(-1.15,.24,1.05),B=(-.95,.14,-1.65)))
REST=st((0,2.35,-1.15),(62,0,0),(34,0,0),(8,0,0),(1.05,.24,.95),E=(1,.3,-.5),B=(1.0,.14,-.75),T=(26,24,0),K=(.9,.5,1),L=dict(H=(-1.05,.24,1.05)))
AIR=st((0,2.6,0),(82,0,0),(-14,0,0),(2,0,0),(1.0,2.6,5.0),E=(1,.2,-.3),F=(.1,-.25,1),N=(0,-1,-.25),g=.6,c=14,o=.5,B=(.70,2.25,-5.35),T=(150,8,0),f=0,K=(.6,-.8,.5),jaw=12)
def pose(d,shift=(0,0,0)):
    s=np.asarray(shift,float);e=lambda k:[d['L'+k],d['R'+k]];one=lambda k:[float(np.ravel(d['L'+k])[0]),float(np.ravel(d['R'+k])[0])]
    return dict(hip=np.asarray(d['hip'],float)-s,turn=d['turn'],back=d['back'],look=d['look'],jaw=float(np.ravel(d['jaw'])[0]),hand=[np.asarray(x,float)-s for x in e('H')],elbow=e('E'),F=e('F'),N=e('N'),grip=one('g'),wrist=one('w'),curl=one('c'),open=one('o'),ball=[np.asarray(x,float)-s for x in e('B')],foot=e('T'),flat=one('f'),knee=e('K'))
def keys(T,start,ways,goes=((0,0),)):
    """Channels start at 'start' and go through the keys given for them: numbers or (time, value)."""
    C={k:Curve([(0,v)]+list(ways.get(k,[])) if not(ways.get(k) and ways[k][0][0]==0) else ways[k]) for k,v in start.items()};bad=set(ways)-set(start);assert not bad,bad
    g=Curve(goes);n=int(round(T*FPS))+1;return [(pose({k:c(i/FPS) for k,c in C.items()},(0,0,g(i/FPS)[0])),(0,g(i/FPS)[0])) for i in range(n)]
def stands(times,**states):
    """Whole stances at certain times, as keys for every channel: times {t: stance}."""
    W={}
    for t,s in sorted(times.items()):
        for k,v in s.items(): W.setdefault(k,[]).append((t,v))
    return W
def loop(T,f):
    n=int(round(T*FPS))+1;return [(pose(f((i%(n-1))/(n-1))),(0,0)) for i in range(n)]
_V=None
def ends():
    """The skin of his hands and feet: it must not go into the floor."""
    global _V
    if _V is None:
        import pickle;V=pickle.load(open('shape.pkl','rb'))['pc'][0];m=V['b'][:,0];b=lambda ns:V[np.isin(m,[B[n] for n in ns])];_V=[(b([S_+x for x in('Hand','Thumb1','Thumb2','Index1','Index2','Middle1','Middle2','Ring1','Ring2','Pinky1','Pinky2')]),b([S_+x for x in('Foot','Toe')])) for S_ in'LR']
    return _V
def onfloor(c,floor=-.035):
    """Hands and feet that would go through the floor are lifted just as much."""
    for _ in range(3):
        k=dict(LAST);G,P=solve(c);low=False
        for s,(h,f) in enumerate(ends()):
            for w,V in(('hand',h),('ball',f)):
                y=skin(V,G,P)[0][:,1].min()
                if y<floor-.004: c[w][s]=np.asarray(c[w][s],float)+[0,floor-y,0];low=True
        if not low: break
        LAST.clear();LAST.update(k)
    else: G,P=solve(c)
    return G,P
def bake(frames,T,lp,wind=0.,hang=None,floor=True):
    Q=[];H=[];D=[];M=[];LAST.clear()
    if lp: solve(dict(frames[-2][0]));solve(dict(frames[0][0]))
    for c,g in frames: G,P=onfloor(c) if floor else solve(c);Q.append(local(G));H.append(P[0]);D.append(g);M.append(max(max(x) for x in c['miss'].values()))
    Q=np.array(Q);H=np.array(H);D=np.array(D,float);hairs(Q,H,D,lp,wind,hang)
    for i in range(1,len(Q)): f=(Q[i]*Q[i-1]).sum(-1)<0;Q[i][f]*=-1
    return dict(q=Q,hip=H,goes=D,ends=T,loop=int(lp),miss=np.array(M))
def hairs(Q,H,D,lp,wind,hang):
    """The mane lags behind the head, like on springs."""
    n=len(Q);hd=B['Head'];GP=[fk(Q[i],H[i]+np.array([D[i][0],0,D[i][1]])) for i in range(n)];rest=dict(HairTop=(0,.35,-1),HairBack=(0,-.35,-1),LHair=(-.55,-.1,-1),RHair=(.55,-.1,-1));dt=1/FPS/4
    for nm,r in rest.items():
        r=unit(r);b=B[nm];tg=np.array([p[b]+rot(g[hd],r)*1.1 for g,p in GP]);x=tg[0].copy();v=np.zeros(3);out=np.zeros((n,3));m=n-1 if lp else n
        for rnd in range(6 if lp else 1):
            for i in range(m):
                a=tg[i];z=tg[(i+1)%m if lp else min(i+1,n-1)]
                for s in range(4):
                    t=a+(z-a)*(s/4);acc=(t-x)*260-v*17+np.array([0,-6.,-wind*3.2]);v=v+acc*dt;x=x+v*dt
                    if s==0: out[i]=x
        if lp: out[-1]=out[0]
        for i in range(n):
            g,p=GP[i];d0=rot(g[hd],r);f=fro(d0,out[i]-p[b]);an=2*np.arccos(np.clip(abs(f[3]),0,1));f=ax(f[:3],np.radians(32)*np.tanh(an/np.radians(32))) if an>1e-5 else f
            if hang is not None: k,e=hang(i/FPS);f=qm(f,part(fro(d0,rot(g[hd],unit(e.get(nm,r)))),k))
            Q[i][b]=qm(con(g[hd]),qm(f,g[hd]))
S=np.sin;TAU=2*np.pi
def add(a,b): return tuple(np.asarray(a,float)+np.asarray(b,float))
def rest(u): a=S(TAU*u);b=S(TAU*u-.7);return but(REST,hip=add(REST['hip'],(0,.05*b,0)),turn=add(REST['turn'],(-1.2*a,0,0)),back=add(REST['back'],(-4*a,0,0)),look=add(REST['look'],(-2.5*b,3*S(TAU*u+1),0)),jaw=2.5+2*a)
def guard(u): a=S(TAU*u);b=S(2*TAU*u-.7);return but(GUARD,hip=add(GUARD['hip'],(.10*a,.06*b,.05*a)),turn=add(GUARD['turn'],(-1.5*b,2*a,0)),back=add(GUARD['back'],(-3*b,-3*a,0)),look=add(GUARD['look'],(-1.5*b,2.5*S(TAU*u+1.2),2*a)),jaw=7+3*b)
def cyc(u,ph,duty,reach,lift):
    """Along the ground and up for one hand or foot: on the ground for 'duty' of the round, evenly backwards; then up and forward."""
    k=(u-ph)%1
    if k<duty: return reach*(.5-k/duty),0.,-1.
    s=(k-duty)/(1-duty);v=-reach/duty*(1-duty);z=(2*s**3-3*s**2+1)*(-reach/2)+(s**3-2*s**2+s)*v+(3*s**2-2*s**3)*(reach/2)+(s**3-s**2)*v;return z,lift*S(np.pi*s)**1.2*(1 if True else 0),s
WALKT,WALKG,WALKD=.9667,4.4,.62
def walk(u):
    d=but(GUARD);R=WALKG*WALKD;a=S(TAU*u)
    d.update(hip=(.09*a,2.92+.06*S(2*TAU*u+.6),-1.4),turn=(80,-5*np.cos(TAU*u),3.5*a),back=(12,10*np.cos(TAU*u),-6*a),look=(4+1.5*S(2*TAU*u),0,0),jaw=5+2*a)
    for sd,s,ph in(('L',-1,.0),('R',1,.5)):                         # hind foot, then the hand of the same side a quarter later
        z,y,k=cyc(u,ph,WALKD,R,.55);h=(0 if k<0 else k);tp=30+22*(k<0)*np.clip((((u-ph)%1)/WALKD-.55)/.45,0,1)**1.5
        if k>=0: tp=52+40*S(np.pi*min(1,h*1.35))**1-22*sst(h,.45,1)
        d[sd+'B']=(s*.80,.14+y,-1.75+z);d[sd+'T']=(tp,s*8,0);d[sd+'f']=1 if k<0 else 1-.6*S(np.pi*h)
        z,y,k=cyc(u,(ph+.27)%1,WALKD,R*.92,.60);h=max(k,0);b=S(np.pi*h)
        d[sd+'H']=(s*(1.0+.12*b),.24+y,1.15+z);d[sd+'F']=(s*.1,-1.3*b*(1-h*.55),1);d[sd+'N']=(0,-1,-1.3*b*(1-h*.55));d[sd+'c']=-5+34*b
    return d
from shape import sst
RUNT,RUNG,RUND=.5333,12.5,.20
def run(u):
    d=but(GUARD);R=RUNG*RUND;c=np.cos(TAU*(u-.33));s2=S(TAU*(u-.33))                            # c 1: stretched out, -1: gathered
    d.update(hip=(0,2.98+.18*np.cos(TAU*(u-.38)),-1.30+.12*c),turn=(82-9*c+6*s2,0,0),back=(17-29*c,0,0),look=(6-3*c,0,0),jaw=10+4*c)
    for sd,s,ph in(('L',-1,.0),('R',1,.075)):
        z,y,k=cyc(u,ph,RUND,R,.70);h=max(k,0);b=S(np.pi*h);d[sd+'B']=(s*.72,.14+y,-1.95+z-1.2*sst(h,.0,.25)*(1-sst(h,.25,.75)));d[sd+'T']=(34+30*sst(((u-ph)%1)/RUND,.3,1) if k<0 else 64+36*S(np.pi*min(1,h*1.15))**1.0*(1-sst(h,.55,1))-30*sst(h,.4,1),s*6,0);d[sd+'f']=1 if k<0 else 1-.9*S(np.pi*h);q=sst(h,0,.12)*(1-sst(h,.75,1)) if k>=0 else 0;d[sd+'K']=(s*(1.2+.4*q),.1-1.2*q,1)
        z,y,k=cyc(u,ph+.47,RUND,R,1.05);h=max(k,0);b=S(np.pi*h);d[sd+'H']=(s*(.80+.25*b),.24+y,1.0+z+.65*sst(h,.45,.8)*(1-sst(h,.8,1)));e=b*(1-.75*sst(h,.35,.9));d[sd+'F']=(s*.05,-1.8*e,1);d[sd+'N']=(0,-1,-1.8*e);d[sd+'c']=-5+38*b
    return d
# the trunk he holds: a post with its middle at (0, 2.55) and 1.6 m thick to its middle, so its bark is .95 ahead of him
TZ,TR=2.55,1.6
def bark(an,y,out=0.): a=np.radians(an);return (np.sin(a)*(TR+out),y,TZ-np.cos(a)*(TR+out))
def cl(hL,hR,fL,fR,hip,turn=(4,0,0),back=(2,0,0),look=(0,0,0),liftH=(0,0),liftF=(0,0),aH=62,aF=34,jaw=6):
    d=but(GUARD,hip=hip,turn=turn,back=back,look=look,jaw=jaw)
    for sd,s,h,f,lh,lf in(('L',-1,hL,fL,liftH[0],liftF[0]),('R',1,hR,fR,liftH[1],liftF[1])):
        a=np.radians(s*aH);n=np.array([-np.sin(a),0,np.cos(a)]);t=np.array([s*np.cos(a),0,s*np.sin(a)]);d[sd+'H']=bark(s*aH,h,.32+lh);d[sd+'N']=tuple(n);d[sd+'F']=tuple(unit(t*.75+np.array([0,1.,0])));d[sd+'E']=(s*1,-.5,-.6);d[sd+'c']=9-8*min(1,lh*3);d[sd+'g']=1
        d[sd+'B']=bark(s*aF,f,.30+lf);d[sd+'T']=(-52,s*-24,0);d[sd+'f']=0;d[sd+'K']=(s*1.2,.25,.35)
    return d
def cling(u): a=S(TAU*u);return cl(6.9,6.3,1.9,1.3,(0,3.55+.05*a,-.42),(1-1*a,0,3),(-5-3*a,10,0),(4+2*a,128+5*S(TAU*u+1),0),jaw=8+3*a)
CLIMBT,CLIMBG=.6,3.0
def climb(u):
    def up(ph,duty=.62):
        k=(u-ph)%1;R=CLIMBG*duty
        if k<duty: return R*(.5-k/duty),0.
        s=(k-duty)/(1-duty);v=-R/duty*(1-duty);return (2*s**3-3*s**2+1)*(-R/2)+(s**3-2*s**2+s)*v+(3*s**2-2*s**3)*(R/2)+(s**3-s**2)*v,.38*S(np.pi*s)
    a,b=up(0),up(.5);c,e=up(.5+.04),up(.04);w=S(TAU*(u-.08));return cl(6.4+a[0],6.4+b[0],1.65+c[0]*1.0,1.65+e[0]*1.0,(.10*w,3.45+.10*S(2*TAU*u),-.48),(8,5*w,7*w),(4,-9*w,-9*w),(-22,0,0),(a[1],b[1]),(c[1],e[1]),jaw=8)
G0=GUARD;sh=lambda s,z,**k:but({q:(add(v,(0,0,z)) if q in('hip','LH','RH','LB','RB') else v) for q,v in s.items()},**k)
def leap():
    A=AIR;g=2.6;e=sh(A,g);c=but(G0,hip=(0,2.05,-1.9),turn=(70,0,0),back=(30,0,0),look=(-4,0,0),jaw=4);p=dict(hip=[(.26,c['hip']),(.48,(0,2.75,.6)),(.7,e['hip'])],turn=[(.26,(66,0,0)),(.48,(62,0,0)),(.7,A['turn'])],back=[(.26,(34,0,0)),(.48,(0,0,0)),(.7,A['back'])],look=[(.26,(-6,0,0)),(.7,A['look'])],jaw=[(.26,3),(.7,A['jaw'])])
    for sd,s in(('L',-1),('R',1)):
        h=G0[sd+'H'];f=G0[sd+'B'];p[sd+'H']=[(.27,h),(.42,(s*1.3,1.6,2.6)),(.7,e[sd+'H'])];p[sd+'g']=[(.27,1),(.7,A[sd+'g'])];p[sd+'F']=[(.27,G0[sd+'F']),(.40,(s*.2,-.8,1)),(.7,A[sd+'F'])];p[sd+'N']=[(.27,(0,-1,0)),(.40,(0,-1,-.8)),(.7,A[sd+'N'])];p[sd+'c']=[(.27,-5),(.42,26),(.7,A[sd+'c'])];p[sd+'o']=[(.27,1),(.7,A[sd+'o'])];p[sd+'E']=[(.3,G0[sd+'E']),(.7,A[sd+'E'])]
        p[sd+'B']=[(.45,f),(.56,add(f,(0,.7,.55))),(.7,e[sd+'B'])];p[sd+'T']=[(.22,(34,s*14,0)),(.45,(74,s*12,0)),(.56,(112,s*10,0)),(.7,A[sd+'T'])];p[sd+'f']=[(.42,1),(.56,0),(.7,0)];p[sd+'K']=[(.3,G0[sd+'K']),(.7,A[sd+'K'])]
    return keys(.7,G0,p,[(0,0),(.27,0),(.5,1.35),(.7,g)])
def air(u): a=S(TAU*u);b=S(TAU*u+1.6);return but(AIR,back=add(AIR['back'],(-2*a,0,0)),turn=add(AIR['turn'],(1*a,0,0)),LH=add(AIR['LH'],(0,.10*a,0)),RH=add(AIR['RH'],(0,.10*b,0)),LB=add(AIR['LB'],(0,.12*b,0)),RB=add(AIR['RB'],(0,.12*a,0)),jaw=12+2*a)
def land():
    g=1.6;e=sh(G0,g);p=dict(hip=[(.14,(0,2.55,.45)),(.27,(0,2.10,.55)),(.6,e['hip'])],turn=[(.14,(92,0,0)),(.27,(80,0,0)),(.6,G0['turn'])],back=[(.14,(6,0,0)),(.27,(26,0,0)),(.6,G0['back'])],look=[(.2,(14,0,0)),(.32,(12,0,0)),(.6,G0['look'])],jaw=[(.25,3),(.6,7)])
    for sd,s in(('L',-1),('R',1)):
        h,f=e[sd+'H'],e[sd+'B'];p[sd+'H']=[(.11+.02*(s>0),h),(.6,h)];p[sd+'g']=[(.1,1),(.6,1)];p[sd+'F']=[(.1,G0[sd+'F']),(.6,G0[sd+'F'])];p[sd+'N']=[(.1,(0,-1,0)),(.6,(0,-1,0))];p[sd+'c']=[(.12,-3),(.6,-5)];p[sd+'o']=[(.09,1),(.6,1)];p[sd+'E']=[(.12,G0[sd+'E']),(.6,G0[sd+'E'])]
        p[sd+'B']=[(.10,(s*.85,1.5,-1.5)),(.22+.03*(s>0),f),(.6,f)];p[sd+'T']=[(.10,(92,s*10,0)),(.24,(44,s*14,0)),(.6,G0[sd+'T'])];p[sd+'f']=[(.10,.2),(.22,1),(.6,1)];p[sd+'K']=[(.12,G0[sd+'K']),(.6,G0[sd+'K'])]
    return keys(.6,AIR,p,[(0,0),(.30,1.35),(.6,g)])
def step(p,sd,f0,f1,t0,t1,lift=.5,tail=None): p.setdefault(sd+'B',[(0,f0)]);m=tuple(np.array(f0)*.45+np.array(f1)*.55+[0,lift,0]);p[sd+'B']+=[(t0,f0),((t0+t1)/2,m),(t1,f1)]
def bite():
    g=4.0;e=sh(G0,g);p=dict(hip=[(.22,(0,2.35,-1.95)),(.42,(0,2.75,2.0)),(.52,(0,2.70,2.15)),(1.1,e['hip'])],turn=[(.22,(72,0,0)),(.42,(80,0,0)),(1.1,G0['turn'])],back=[(.22,(38,0,0)),(.42,(-6,0,0)),(.55,(0,0,0)),(1.1,G0['back'])],
        look=[(.22,(-12,0,0)),(.36,(-16,0,0)),(.44,(16,0,8)),(.56,(20,0,-10)),(.68,(14,0,8)),(.8,(10,0,0)),(1.1,G0['look'])],jaw=[(.18,16),(.33,42),(.39,40),(.44,0),(.8,1),(1.1,7)])
    LH,RH,LF,RF=[G0[k] for k in('LH','RH','LB','RB')];step(p,'L',RH and LH,e['LH'],.20,.38,.7);step(p,'R',RH,e['RH'],.24,.42,.7);p['LH'],p['RH']=p.pop('LB'),p.pop('RB')
    step(p,'L',LF,e['LB'],.40,.66,.6);step(p,'R',RF,e['RB'],.34,.60,.6)
    for sd,s in(('L',-1),('R',1)): p[sd+'T']=[(.2,(44,s*14,0)),(.38,(72,s*12,0)),(.50,(74,s*12,0)),(.66,G0[sd+'T'])];p[sd+'F']=[(.2,G0[sd+'F']),(.29,(s*.1,-.9,1)),(.40,G0[sd+'F'])];p[sd+'N']=[(.2,(0,-1,0)),(.29,(0,-1,-.9)),(.40,(0,-1,0))]
    return keys(1.1,G0,p,[(0,0),(.22,0),(.42,3.2),(.7,g),(1.1,g)])
def mirror(fr):
    o=[];X=np.array([-1,1,1]);Y=np.array([1,-1,-1])
    for c,g in fr:
        m=dict(c)
        for k in('hip',): m[k]=c[k]*X
        for k in('turn','back','look'): m[k]=np.asarray(c[k])*Y
        for k in('hand','elbow','F','N','ball','knee'): m[k]=[np.asarray(c[k][1])*X,np.asarray(c[k][0])*X]
        m['foot']=[np.asarray(c['foot'][1])*Y,np.asarray(c['foot'][0])*Y]
        for k in('grip','wrist','curl','open','flat'): m[k]=c[k][::-1]
        o.append((m,(-g[0],g[1])))
    return o
MIR=lambda s:{('R' if k[0]=='L' else 'L')+k[1:] if k[0] in 'LR' and k!='look' else k:((v[0],-v[1],-v[2]) if k in('turn','back','look') or k[1:]=='T' else v if np.ndim(v)==0 else (-v[0],v[1],v[2])) for k,v in s.items()}
# half up on his hind legs, ready to claw
UP=st((0,3.45,-.9),(42,0,0),(14,0,0),(6,0,0),(1.7,3.6,1.9),E=(1,-.3,-.5),g=0,w=10,c=22,o=.4,B=(.95,.14,-1.55),T=(30,14,0),K=(.75,.1,1),jaw=12,L=dict(B=(-.95,.14,-.85)))
def claw(right=True):
    # from the guard; the right hand. For the left one everything in a mirror, from a guard in a mirror to the real one
    G1=G0 if right else MIR(G0);g=3.0;e=sh(G1,g)
    hurry=dict(hip=[(.26,(-.15,3.0,-1.5)),(.46,(.05,3.1,1.1)),(.60,(.1,2.9,1.45)),(1.0,e['hip'])],turn=[(.26,(60,14,0)),(.46,(64,-16,0)),(.60,(72,-20,0)),(1.0,G1['turn'])],back=[(.26,(-2,30,-10)),(.46,(16,-26,6)),(.60,(20,-32,8)),(1.0,G1['back'])],look=[(.26,(2,6,0)),(.5,(10,-4,0)),(1.0,G1['look'])],jaw=[(.26,22),(.5,12),(1.0,7)],
        RH=[(.05,G1['RH']),(.28,(2.9,3.9,-.3)),(.36,(3.2,3.6,2.4)),(.44,(1.2,2.3,4.9)),(.52,(-1.3,1.35,4.4)),(.62,(-1.7,1.0,3.6)),(.82,e['RH']),(1.0,e['RH'])],RE=[(.28,(.8,.5,-.8)),(.44,(1,.5,-.2)),(.62,(1,.7,.1)),(.82,G1['RE'])],Rg=[(.05,1),(.2,0),(.60,0),(.80,1),(1.0,1)],Rw=[(.05,0),(.28,-32),(.38,-18),(.46,26),(.6,30),(.8,0)],Rc=[(.05,-5),(.28,2),(.44,24),(.6,40),(.8,-5)],Ro=[(.05,1),(.25,.5),(.6,.4),(.8,1)],
        LH=[(.40,G1['LH']),(.52,add(G1['LH'],(0,.5,1.7))),(.66,e['LH']),(1.0,e['LH'])],LF=[(.40,G1['LF']),(.50,(-.1,-.8,1)),(.66,G1['LF'])],LN=[(.40,(0,-1,0)),(.50,(0,-1,-.8)),(.66,(0,-1,0))])
    # which foot is behind: that one steps first
    step(hurry,'R',G1['RB'],e['RB'],.22,.44,.6);step(hurry,'L',G1['LB'],e['LB'],.48,.72,.5);hurry['RT']=[(.22,G1['RT']),(.33,(70,14,0)),(.44,(34,14,0)),(1.0,G1['RT'])];hurry['LT']=[(.36,G1['LT']),(.52,(74,-12,0)),(.72,G1['LT'])]
    fr=keys(1.0,G1,hurry,[(0,0),(.2,0),(.46,2.4),(.7,g),(1.0,g)]);return fr if right else mirror(fr)
def flurry():
    g=5.0;e=sh(G0,g);T=2.6;hits=[(.50,1),(.78,-1),(1.06,1),(1.34,-1)];go=lambda t:float(np.interp(t,[0,.25,1.4,1.62,1.95,2.6],[0,0,2.6,2.9,g,g]))
    p=dict(hip=[(.3,(0,3.45,-1.0))],turn=[(.3,(40,-8,0))],back=[(.3,(4,-18,0))],look=[(.3,(2,0,0))],jaw=[(.3,22)],RH=[(.05,G0['RH'])],LH=[(.05,G0['LH'])],RE=[(.3,(1,.2,-.6))],LE=[(.3,(-1,.2,-.6))],Rg=[(.05,1),(.2,0),(1.75,0),(1.95,1)],Lg=[(.05,1),(.2,0),(1.70,0),(1.92,1)],Rw=[(.05,0)],Lw=[(.05,0)],Rc=[(.05,-5)],Lc=[(.05,-5)],Ro=[(.05,1),(.2,.4),(1.75,.4),(1.95,1)],Lo=[(.05,1),(.2,.4),(1.7,.4),(1.92,1)])
    for i,(t,s) in enumerate(hits):
        a,b=('R','L') if s>0 else ('L','R');z=go(t)
        p[a+'H']+=[(t-.17,(s*2.7,4.9,z+.0)),(t-.07,(s*2.6,4.3,z+2.6)),(t,(s*.5,3.0,z+3.7)),(t+.07,(-s*1.0,2.0,z+3.0))];p[a+'w']+=[(t-.16,-30),(t,18),(t+.07,28)];p[a+'c']+=[(t-.16,2),(t+.07,34)]
        p['turn']+=[(t+.03,(46,-14*s,0))];p['back']+=[(t+.03,(16,-24*s,4*s))];p['hip']+=[(t,(.12*s,3.30,z-.55)),(t+.14,(0,3.42,go(t+.14)-.75))]
        p['jaw']+=[(t,12),(t+.14,20)]
    p['hip']+=[(1.66,(0,3.2,go(1.66)-1.1)),(1.86,(0,2.8,g-1.0)),(2.0,(0,2.7,g-.85)),(2.6,e['hip'])];p['turn']+=[(1.64,(50,0,0)),(1.86,(78,0,0)),(2.6,G0['turn'])];p['back']+=[(1.64,(26,0,0)),(1.86,(-4,0,0)),(2.6,G0['back'])];p['look']+=[(1.45,(6,0,0)),(1.70,(-14,0,0)),(1.84,(12,0,0)),(1.96,(20,0,-10)),(2.1,(14,0,9)),(2.3,(8,0,0)),(2.6,G0['look'])];p['jaw']=p['jaw'][:-1]+[(1.60,24),(1.74,42),(1.80,41),(1.86,0),(2.2,1),(2.6,7)]
    for a,s,t in(('R',1,1.80),('L',-1,1.76)): p[a+'H']+=[(1.60,(s*1.8,3.2,go(1.6)+1.2)),(t+.06,e[a+'H']),(2.6,e[a+'H'])];p[a+'w']+=[(1.6,0),(2.6,0)];p[a+'c']+=[(1.6,20),(1.9,-5)];p[a+'E']+=[(1.5,(s*1,.2,-.6)),(1.9,G0[a+'E'])]
    B0=G0['LB'];f=lambda sd,z:add(G0[sd+'B'],(0,0,z))
    p['LB']=[(0,f('L',0)),(.62,f('L',0)),(.76,f('L',.95)[:1]+(.5,)+f('L',.95)[2:]),(.90,f('L',1.9)),(1.60,f('L',1.9)),(1.78,f('L',3.6)[:1]+(.7,)+f('L',3.6)[2:]),(1.96,f('L',g)),(2.6,f('L',g))]
    p['RB']=[(0,f('R',0)),(.20,f('R',0)),(.32,f('R',.8)[:1]+(.5,)+f('R',.8)[2:]),(.44,f('R',1.6)),(.92,f('R',1.6)),(1.06,f('R',2.4)[:1]+(.45,)+f('R',2.4)[2:]),(1.20,f('R',3.2)),(1.80,f('R',3.2)),(1.95,f('R',4.2)[:1]+(.45,)+f('R',4.2)[2:]),(2.10,f('R',g)),(2.6,f('R',g))]
    p['LT']=[(.62,G0['LT']),(.76,(66,-14,0)),(.9,(26,-14,0)),(1.6,(46,-14,0)),(1.78,(76,-14,0)),(1.96,G0['LT']),(2.6,G0['LT'])];p['RT']=[(.2,(46,14,0)),(.32,(66,14,0)),(.44,(26,14,0)),(.92,(46,14,0)),(1.06,(66,14,0)),(1.2,(26,14,0)),(1.8,(52,14,0)),(1.95,(68,14,0)),(2.1,G0['RT']),(2.6,G0['RT'])]
    return keys(T,G0,p,[(0,0),(.25,0),(1.4,2.6),(1.62,2.9),(1.95,g),(2.6,g)])
def pounce():
    g=3.4;e=sh(G0,g);p=dict(hip=[(.20,(0,3.6,1.3)),(.36,(0,2.95,1.95)),(.50,(0,2.35,1.95)),(.72,(0,2.75,1.75)),(.86,(0,2.35,2.25)),(1.05,(0,2.45,2.15)),(1.4,e['hip'])],turn=[(.20,(66,0,0)),(.36,(84,0,0)),(.5,(90,0,0)),(.72,(78,0,0)),(.86,(88,0,0)),(1.4,G0['turn'])],back=[(.20,(-16,0,0)),(.36,(16,0,0)),(.5,(26,0,0)),(.72,(8,0,0)),(.86,(30,0,0)),(1.05,(24,0,0)),(1.4,G0['back'])],look=[(.20,(16,0,0)),(.5,(34,0,0)),(.72,(4,0,0)),(.86,(46,0,0)),(.95,(48,0,-10)),(1.04,(42,0,9)),(1.14,(34,0,0)),(1.4,G0['look'])],jaw=[(.2,26),(.5,14),(.74,42),(.81,41),(.87,0),(1.1,1),(1.4,7)])
    for sd,s in(('L',-1),('R',1)):
        h=add(e[sd+'H'],(-s*.25,0,.35));f=e[sd+'B'];p[sd+'H']=[(.18,(s*1.7,4.9,3.9)),(.27,(s*1.3,3.2,5.0)),(.36,h),(1.08,h),(1.2,add(h,(s*.15,.35,-.2))),(1.32,e[sd+'H']),(1.4,e[sd+'H'])];p[sd+'g']=[(.18,.2),(.34,1),(1.4,1)];p[sd+'w']=[(.18,-30),(.34,0)];p[sd+'F']=[(.2,(s*.1,-.2,1)),(.35,G0[sd+'F']),(1.4,G0[sd+'F'])];p[sd+'N']=[(.2,(0,-1,-.2)),(.35,(0,-1,0)),(1.4,(0,-1,0))];p[sd+'c']=[(.2,2),(.36,16),(1.1,18),(1.3,-5)];p[sd+'o']=[(.3,1),(1.4,1)];p[sd+'E']=[(.2,(s,.1,-.4)),(.4,G0[sd+'E']),(1.4,G0[sd+'E'])]
        p[sd+'B']=[(.16,(s*.9,2.3,-1.7)),(.32,(s*.9,.9,-.1)),(.42+.04*(s>0),f),(1.4,f)];p[sd+'T']=[(.16,(112,s*10,0)),(.42,(44,s*14,0)),(1.4,G0[sd+'T'])];p[sd+'f']=[(.2,.1),(.42,1),(1.4,1)];p[sd+'K']=[(.25,G0[sd+'K']),(1.4,G0[sd+'K'])]
    return keys(1.4,AIR,p,[(0,0),(.36,2.6),(.8,3.0),(.95,g),(1.4,g)])
def shake(c,a,t0,t1,n): return [(t0+(t1-t0)*i/n,tuple(np.array(c,float)+np.array(a,float)*(1 if i%2 else -1))) for i in range(n+1)]
def roar():
    g=G0;p=dict(hip=[(.45,(0,2.35,-1.3)),(.85,(0,3.75,-1.35))]+shake((0,3.72,-1.35),(0,.02,.0),1.0,2.3,10)+[(3.0,g['hip'])],turn=[(.45,(84,0,0)),(.85,(24,0,0)),(2.3,(26,0,0)),(3.0,g['turn'])],back=[(.45,(34,0,0)),(.85,(-22,0,0))]+shake((-22,0,0),(1.2,.8,0),1.0,2.3,14)+[(2.6,(6,0,0)),(3.0,g['back'])],look=[(.45,(40,0,0)),(.85,(-24,0,0)),(1.5,(-20,10,3)),(2.2,(-18,-10,-3)),(3.0,g['look'])],jaw=[(.45,2),(.85,36)]+shake((38,),(2,),1.0,2.3,14)+[(2.6,16),(3.0,7)])
    for sd,s in(('L',-1),('R',1)):
        h=g[sd+'H'];p[sd+'H']=[(.5,h),(.68,(s*1.7,2.0,1.7)),(.9,(s*3.0,3.5,.45))]+shake((s*3.05,3.5,.4),(0,.03,.03),1.0,2.3,14)+[(2.62,(s*1.9,1.9,1.9)),(2.86,h),(3.0,h)];p[sd+'g']=[(.5,1),(.7,0),(2.5,0),(2.86,1),(3.0,1)];p[sd+'w']=[(.5,0),(.9,-22),(2.3,-22),(2.86,0)];p[sd+'c']=[(.5,10),(.9,30),(2.3,30),(2.86,-5)];p[sd+'o']=[(.5,1),(.8,.3),(2.4,.3),(2.86,1)];p[sd+'E']=[(.5,g[sd+'E']),(.9,(s*.6,-.2,-1)),(2.3,(s*.6,-.2,-1)),(2.86,g[sd+'E'])]
        f=g[sd+'B'];p[sd+'B']=[(3.0,f)];p[sd+'T']=[(.45,(42,s*14,0)),(.85,(22,s*14,0)),(2.3,(22,s*14,0)),(3.0,g[sd+'T'])]
    return keys(3.0,g,p)
# he lies on his chest, his face to one side
PRONE=st((0,.80,-.6),(91,0,0),(3,0,0),(78,34,0),(1.75,.24,2.35),E=(1,.12,-.5),F=(.0,0,1),B=(.75,.16,-5.0),T=(148,10,0),f=.0,K=(1,.12,.0),L=dict(H=(-3.0,.24,2.5),E=(-.35,.06,-1),F=(-.6,0,.8),B=(-1.05,.16,-4.4),K=(-1,.12,.1),T=(140,-14,0)),jaw=9)
def breath(k,base,a,t0,t1,every=1.6): return [(t0+i*every/2,tuple(np.asarray(base,float)+np.asarray(a,float)*(i%2))) for i in range(int((t1-t0)/(every/2))+1)]
def stunned():
    g=G0;q=PRONE;p=dict(hip=[(.18,(.1,3.2,-1.7)),(.42,(-.2,3.0,-1.5)),(.72,(.05,2.2,-1.0)),(1.0,(0,.86,-.62)),(1.14,(0,.96,-.6)),(1.3,q['hip']),(8.0,q['hip']),(8.7,(0,1.55,-1.0)),(9.4,(0,2.55,-1.45)),(10,g['hip'])],turn=[(.18,(52,-8,6)),(.42,(60,8,-8)),(.72,(84,0,-3)),(1.0,(93,0,0)),(1.3,q['turn']),(8.0,q['turn']),(8.7,(80,0,0)),(9.4,(78,0,0)),(10,g['turn'])],
        back=[(.18,(-14,-10,6)),(.42,(8,10,-6)),(.72,(18,0,0)),(1.0,(-6,0,0)),(1.3,q['back'])]+breath('b',(3,0,0),(-3,0,0),1.6,8.0)+[(8.7,(22,0,0)),(9.4,(24,0,0)),(10,g['back'])],look=[(.18,(-26,-10,0)),(.42,(16,12,0)),(.72,(44,8,0)),(1.0,(74,26,0)),(1.14,(70,30,0)),(1.3,q['look']),(8.0,q['look']),(8.7,(46,8,0)),(9.2,(26,-10,0)),(9.5,(20,8,0)),(10,g['look'])],jaw=[(.18,28),(.7,10),(1.05,18),(1.3,9)]+breath('j',(8,),(4,),1.6,8.0)+[(9,6),(10,7)])
    for sd,s in(('L',-1),('R',1)):
        h,f=g[sd+'H'],g[sd+'B'];a=q[sd+'H'];p[sd+'H']=[(.05,h),(.22,add(h,(s*.6,1.6,.2))),(.45,(s*1.9,1.9,1.6)),(.80,add(a,(0,.25,.1))),(.95,a),(8.1+.25*(s>0),a),(8.35+.25*(s>0),(s*1.5,.6,1.4)),(8.6+.25*(s>0),h),(10,h)]
        p[sd+'g']=[(.05,1),(.25,.2),(.6,.4),(.85,1),(10,1)];p[sd+'c']=[(.05,-5),(.25,26),(.9,10),(1.3,16),(8,16),(8.6,-5)];p[sd+'E']=[(.3,(s,.1,-.5)),(.9,q[sd+'E']),(8.1,q[sd+'E']),(8.9,g[sd+'E'])];p[sd+'o']=[(.05,1),(.25,.6),(.8,1)]
        b=q[sd+'B'];p[sd+'B']=[(.50,f),(.78,add(f,(0,.35,-1.0))),(1.05,b),(8.2+.35*(s>0),b),(8.5+.35*(s>0),(s*1.0,.75,(f[2]+b[2])/2)),(8.85+.35*(s>0),f),(10,f)];p[sd+'T']=[(.45,(52,s*14,0)),(.78,(112,s*12,0)),(1.05,q[sd+'T']),(8.2+.35*(s>0),q[sd+'T']),(8.5+.35*(s>0),(96,s*12,0)),(8.85+.35*(s>0),(48,s*14,0)),(10,g[sd+'T'])];p[sd+'f']=[(.5,1),(.8,0),(8.55+.35*(s>0),0),(8.85+.35*(s>0),1)];p[sd+'K']=[(.5,g[sd+'K']),(.85,(s*.9,-.2,.8)),(1.1,q[sd+'K']),(8.2,q[sd+'K']),(8.5+.35*(s>0),(s*1.1,.1,.8)),(8.9+.35*(s>0),g[sd+'K'])]
    return keys(10,g,p)
DEAD=but(PRONE,hip=(0,.80,-.9),turn=(91,0,0),look=(80,-40,0),RH=(1.2,.24,3.3),LH=(-2.6,.24,.35),LE=(-1,.03,.25),LF=(-.75,0,-.65),LN=(0,-1,0),LB=(-.8,.16,-5.2),RB=(1.15,.16,-4.8),jaw=17)
def killed():
    g=G0;q=DEAD;p=dict(hip=[(.25,(.1,3.5,-1.7)),(.6,(.15,3.9,-1.4)),(1.0,(-.1,3.8,-1.2)),(1.35,(0,2.9,-1.0)),(1.62,(0,1.4,-.95)),(1.80,(0,.84,-.9)),(1.94,(0,.93,-.9)),(2.1,q['hip']),(4,q['hip'])],turn=[(.25,(46,-10,6)),(.6,(26,10,-6)),(1.0,(30,-8,6)),(1.35,(52,0,0)),(1.62,(80,0,0)),(1.80,(92,0,0)),(2.1,q['turn']),(4,q['turn'])],back=[(.25,(-16,-12,6)),(.6,(-20,14,-6)),(1.0,(6,-10,6)),(1.35,(20,0,0)),(1.80,(-4,0,0)),(2.1,(3,0,0)),(2.6,(0,0,0)),(3.4,(4,0,0)),(4,(4,0,0))],look=[(.25,(-30,-14,0)),(.6,(-34,14,6)),(1.0,(24,-10,0)),(1.35,(40,-8,0)),(1.80,(74,-32,0)),(2.0,(72,-36,0)),(2.2,q['look']),(4,q['look'])],jaw=[(.25,34),(.9,30),(1.4,12),(1.85,22),(2.2,14),(4,17)])
    up={'R':[(.05,g['RH']),(.3,(2.0,3.4,1.4)),(.6,(1.6,5.0,1.9)),(1.0,(1.5,4.2,1.7)),(1.4,(1.4,2.4,2.9)),(1.70,add(q['RH'],(0,.3,0))),(1.82,q['RH']),(4,q['RH'])],'L':[(.05,g['LH']),(.3,(-2.2,2.6,1.3)),(.6,(-2.5,3.0,.3)),(1.0,(-2.4,2.9,.4)),(1.4,(-2.2,1.7,.5)),(1.75,add(q['LH'],(0,.25,0))),(1.9,q['LH']),(4,q['LH'])]}
    for sd,s in(('L',-1),('R',1)):
        f=g[sd+'B'];b=q[sd+'B'];p[sd+'H']=up[sd];p[sd+'g']=[(.05,1),(.3,0),(1.3,0),(1.75,1),(4,1)];p[sd+'c']=[(.05,-5),(.4,34),(1.2,20),(1.8,8),(2.6,20),(4,20)];p[sd+'E']=[(.3,(s,-.2,-.5)),(1.2,(s,-.1,-.4)),(1.8,q[sd+'E']),(4,q[sd+'E'])];p[sd+'o']=[(.05,1),(.3,.4),(1.4,.5),(1.7,1)]
        p[sd+'F']=[(1.2,g[sd+'F']),(1.6,q[sd+'F']),(4,q[sd+'F'])]
        p[sd+'B']=[(1.25,f),(1.55,add(f,(0,.35,-1.1))),(1.85,b),(4,b)];p[sd+'T']=[(.6,(26,s*14,0)),(1.25,(56,s*14,0)),(1.55,(112,s*12,0)),(1.85,q[sd+'T']),(4,q[sd+'T'])];p[sd+'f']=[(1.2,1),(1.55,0),(4,0)];p[sd+'K']=[(1.2,g[sd+'K']),(1.6,(s*.9,-.2,.8)),(1.9,q[sd+'K']),(4,q[sd+'K'])]
    return keys(4,g,p)
def shield(u):
    a=S(TAU*u);b=S(TAU*u-.8);d=but(GUARD,hip=(-.12,2.62+.05*b,-1.45),turn=(76-1.2*a,0,-4),back=(26-3*a,6,-4),look=(24-2*b,-4+3*S(TAU*u+1),0),jaw=5+3*a,LH=(-.75,.24,1.15),LB=(-1.0,.14,-1.6),RB=(1.0,.14,-2.1))
    d['cover']=1;return d
def cover(c):
    """The right hand on the nape: put where the neck is now."""
    G,P=solve(dict(c));n=B['Neck'];g=G[n];at=P[n]+rot(g,np.array([.16,.30,-.64]));up=rot(g,np.array([0,1.,0]));bk=rot(g,np.array([0,0,-1.]));rt=rot(g,np.array([1.,0,0]))
    c['hand'][1]=at+rt*.42+bk*.10-up*.02;c['F'][1]=-rt+up*.12;c['N'][1]=-bk;c['elbow'][1]=rt*1.0+bk*.7+up*.25;c['curl'][1]=14;c['open'][1]=.8;return c
ORDER='REST GUARD WALK RUN CLING CLIMB LEAP AIR LAND BITE CLAW_L CLAW_R FLURRY POUNCE ROAR STUNNED KILLED SHIELD'.split()
def all_moves(only=None):
    F=dict(REST=lambda:(loop(3.0,rest),3.0,1),GUARD=lambda:(loop(2.0,guard),2.0,1),WALK=lambda:(loop(WALKT,walk),WALKT,1,1.5),RUN=lambda:(loop(RUNT,run),RUNT,1,8),CLING=lambda:(loop(3.0,cling),3.0,1,0,None,False),CLIMB=lambda:(loop(CLIMBT,climb),CLIMBT,1,0,None,False),LEAP=lambda:(leap(),.7,0,3),AIR=lambda:(loop(.8,air),.8,1,7),LAND=lambda:(land(),.6,0),BITE=lambda:(bite(),1.1,0),CLAW_L=lambda:(claw(False),1.0,0),CLAW_R=lambda:(claw(True),1.0,0),FLURRY=lambda:(flurry(),2.6,0),POUNCE=lambda:(pounce(),1.4,0),ROAR=lambda:(roar(),3.0,0),STUNNED=lambda:(stunned(),10.,0,0,aside(1.0,1.5,8.2,9.0)),KILLED=lambda:(killed(),4.0,0,0,aside(1.6,2.2,9,10)),
        SHIELD=lambda:([(cover(c),g) for c,g in loop(2.0,shield)],2.0,1))
    return {k:bake(*F[k]()) for k in ORDER if not only or k in only}
def aside(a,b,c,d):
    """While he lies there the mane falls off his neck to both sides, so that the nape shows."""
    return lambda t:(float(sst(t,a,b)*(1-sst(t,c,d))),dict(HairBack=(0,.95,-.45),LHair=(-1,.35,-.35),RHair=(1,.35,-.35)))
