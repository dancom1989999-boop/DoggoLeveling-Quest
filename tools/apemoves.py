# The Beast Titan's own attacks for this mod: written here as curves for his hips, back, hands and feet, and laid over his bones. They are ours, not the game's.
#   python3 apemoves.py <ape.pak in> <ape.pak out>
import sys,struct,numpy as np
sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.'); from apepak import Pak,qm,rot,con
HIPS,HEAD,LARM,RARM,LFORE,RFORE,LHAND,RHAND,LUP,RUP,LLEG,RLEG,LFOOT,RFOOT,CHEST,NECK=range(16)
unit=lambda v:np.asarray(v,float)/max(1e-9,np.linalg.norm(v))
def ax(v,a): v=unit(v); return np.array([*(v*np.sin(a/2)),np.cos(a/2)])
def eul(p,y,r): p,y,r=np.radians([p,y,r]); return qm(ax([0,1,0],y),qm(ax([1,0,0],p),ax([0,0,1],r)))       # like the game: roll, then lean, then turn
def m2q(M):
    t=np.trace(M)
    if t>0: s=np.sqrt(t+1)*2; q=[(M[2,1]-M[1,2])/s,(M[0,2]-M[2,0])/s,(M[1,0]-M[0,1])/s,s/4]
    else:
        i=int(np.argmax(np.diag(M))); j,k=(i+1)%3,(i+2)%3; s=np.sqrt(1+M[i,i]-M[j,j]-M[k,k])*2; q=[0]*4; q[i]=s/4; q[j]=(M[j,i]+M[i,j])/s; q[k]=(M[k,i]+M[i,k])/s; q[3]=(M[k,j]-M[j,k])/s
    return np.array(q)/np.linalg.norm(q)
def frame(d,n): d=unit(d); n=np.asarray(n,float); n=unit(n-d*n.dot(d)); return np.stack([d,n,np.cross(d,n)],1)
def fro(a,b): a,b=unit(a),unit(b); c=np.cross(a,b); return ax(c,np.arctan2(np.linalg.norm(c),a.dot(b))) if np.linalg.norm(c)>1e-7 else np.array([0,0,0,1.])
class Curve:
    """Goes through its points without corners and without going past them (each part on its own)."""
    def __init__(s,keys): s.t=np.array([k[0] for k in keys],float); s.v=np.array([np.atleast_1d(k[1]) for k in keys],float); s.m=s.slopes()
    def slopes(s):
        n=len(s.t); m=np.zeros_like(s.v)
        if n<3: return m
        h=np.diff(s.t)[:,None]; d=np.diff(s.v,axis=0)/h; a,b=d[:-1],d[1:]; w1=2*h[1:]+h[:-1]; w2=h[1:]+2*h[:-1]; ok=a*b>0
        m[1:-1][ok]=((w1+w2)/(w1/np.where(ok,a,1)+w2/np.where(ok,b,1)))[ok]; return m
    def __call__(s,t):
        if t<=s.t[0]: return s.v[0]
        if t>=s.t[-1]: return s.v[-1]
        i=int(np.searchsorted(s.t,t,'right')-1); h=s.t[i+1]-s.t[i]; u=(t-s.t[i])/h
        return (2*u**3-3*u**2+1)*s.v[i]+(u**3-2*u**2+u)*h*s.m[i]+(3*u**2-2*u**3)*s.v[i+1]+(u**3-u**2)*h*s.m[i+1]
def elbow_way(e,side):
    """Which way an elbow points when the arm points along e (as his chest sees it): out and down in front of him, out and back when it hangs, out when it is up."""
    e0=unit([side*.3,-.35,.85]); n0=np.array([side*.86,-.5,-.1]); n0=unit(n0-e0*n0.dot(e0)); return rot(fro(e0,e),n0)
class Body:
    def __init__(s,p,m=None):
        s.p=p; s.k=list(p.key); m=m or p.moves[0]; s.q0=m['q'][0].copy(); s.h0=m['hip'][0].copy(); s.P,s.Q=p.fk(s.q0,s.h0); s.par=[r[0] for r in p.rest]
        s.spine=[]; b=s.k[CHEST]
        while b!=s.k[HIPS]: s.spine.insert(0,b); b=s.par[b]
        s.fingers=[[c for c in s.kids(s.k[h])] for h in(LHAND,RHAND)]; root_=[min([c for c in f if s.par[c]==s.k[h]],key=lambda c:np.linalg.norm(p.rest[c][1:4])) for f,h in zip(s.fingers,(LHAND,RHAND))]; s.thumb=[[c for c in f if c==r_ or c in s.kids(r_)] for f,r_ in zip(s.fingers,root_)]
    def kids(s,b):
        o=[]
        for i in range(b+1,s.p.nb):
            if s.par[i]==b or s.par[i] in o: o.append(i)
        return o
    def palm(s,side):
        """Which way the palm looks as he stands there: where the fingertips go when he makes a fist."""
        q=s.q0.copy(); f=[i for i in s.fingers[side] if i not in s.thumb[side]]
        for i in f: q[i]=qm(q[i],ax([1,0,0],np.radians(25)))
        P,_=s.p.fk(q,s.h0); return unit((P[f]-s.P[f]).sum(0))
    def solve(s,c):
        """c: hip (from where he stands), turn (lean, yaw, roll), back (the same, spread over the spine), look (the same), and for each side hand, elbow, wrist, curl, foot, toe, knee."""
        k,par=s.k,s.par; G=s.Q.copy(); D=np.tile([0,0,0,1.],(s.p.nb,1)); turn=eul(*c['turn']); n=len(s.spine)
        def drop(b,d):                                              # this bone and all that hang on it turn by d
            D[b]=d
            for i in range(b+1,s.p.nb):
                if par[i]>=0 and (par[i]==b or par[i] in done): D[i]=D[par[i]]; done.add(i)
        done=set(); drop(k[HIPS],turn); d=turn
        for j,b in enumerate(s.spine): d=qm(d,eul(*(np.asarray(c['back'],float)/n))); done=set(); drop(b,d)
        L=eul(*c['look']); m=L*(1 if L.dot(d)>0 else -1)+d; done=set(); drop(k[NECK],m/np.linalg.norm(m)); done=set(); drop(k[HEAD],L)
        def place():
            P=np.zeros((s.p.nb,3)); P[0]=s.h0+c['hip']
            for i in range(1,s.p.nb): P[i]=P[par[i]]+rot(D[par[i]],s.P[i]-s.P[par[i]])
            return P
        P=place()
        for side in(0,1):                                           # the shoulder blade goes along with the arm
            c_=s.par[k[LARM+side]]; a=k[LARM+side]; v0=rot(D[c_],s.P[k[LHAND+side]]-s.P[a]); v1=np.asarray(c['hand'][side],float)-P[a]; f_=fro(v0,v1); an=2*np.degrees(np.arccos(np.clip(f_[3],-1,1)))
            if an>1: done=set(); drop(c_,qm(ax(f_[:3],np.radians(32*(1-np.exp(-an*.45/32)))),D[c_])); P=place()
        for side in(0,1):
            for a,f,h,goal,pole in((LARM,LFORE,LHAND,c['hand'][side],c['elbow'][side]),(LUP,LLEG,LFOOT,c['foot'][side],c['knee'][side])):
                a,f,h=k[a+side],k[f+side],k[h+side]; l1,l2=np.linalg.norm(s.P[f]-s.P[a]),np.linalg.norm(s.P[h]-s.P[f]); v=np.asarray(goal,float)-P[a]; far=np.linalg.norm(v); top=(l1+l2)*(.955 if a in(k[LARM],k[RARM]) else .985); w_=.78 if a in(k[LARM],k[RARM]) else .9
                if far>top*w_: far=top-(top-top*w_)*np.exp(-(far-top*w_)/(top*(1-w_)))      # softly to its full length, so that nothing snaps straight
                if a in(k[LARM],k[RARM]): dc=D[k[CHEST]]; pole=rot(dc,elbow_way(rot(con(dc),unit(v)),1 if side else -1)); pole=c.get('pole',{}).get(side,pole)
                e=unit(v); x=(far*far+l1*l1-l2*l2)/(2*far); y=np.sqrt(max(1e-6,l1*l1-x*x)); n_=np.asarray(pole,float); n_=unit(n_-e*n_.dot(e)); mid=P[a]+e*x+n_*y; end=P[a]+e*far
                b0=s.P[f]-s.P[a]; b1=s.P[h]-s.P[f]; bend0=np.cross(b0,b1); bend=np.cross(mid-P[a],end-mid)
                if h in(k[LFOOT],k[RFOOT]) or np.linalg.norm(bend0)<.05*l1*l2: bend0=np.cross(b0,b1) if np.linalg.norm(bend0)>.02*l1*l2 else np.cross(b0,[0,0,-1])
                da=qc=m2q(frame(mid-P[a],bend)@frame(b0,bend0).T); df=m2q(frame(end-mid,bend)@frame(b1,bend0).T)
                if a in(k[LARM],k[RARM]) and side in c.get('pole',{}):      # an arm far over the shoulder: no wringing, each part only swings and takes a share of the turn
                    base=D[par[a]]; u=unit(mid-P[a]); sw=qm(fro(rot(base,b0),u),base); tw=qm(da,con(sw)); an=2*np.degrees(np.arctan2(tw[:3].dot(u),tw[3])); an=(an+180)%360-180; da=qm(ax(u,np.radians(an*c['turned'])),sw)
                    u2=unit(end-mid); df=qm(fro(rot(da,b1),u2),da)
                    if side in c['lay']:                                    # and the lower arm turns half of the way to the hand
                        F_,N_=c['lay'][side]; mf=[i for i in s.fingers[side] if i not in s.thumb[side]]; r0=s.P[mf].mean(0)-s.P[h]; hq=m2q(frame(F_,N_)@frame(r0,s.palm(side)).T); hs=qm(fro(rot(df,b1),rot(hq,b1)),df); t2=qm(hq,con(hs)); u3=unit(rot(hq,b1)); a2=2*np.degrees(np.arctan2(t2[:3].dot(u3),t2[3])); a2=(a2+180)%360-180; df=qm(ax(u2,np.radians(a2*.6)),df); s.told=(an,a2)
                done=set(); drop(a,da); done=set(); drop(f,df)
                if h==k[LHAND+side]:
                    if side in c.get('lay',{}):                             # this hand lies flat on something: where its fingers and its palm point
                        F_,N_=c['lay'][side]; mf=[i for i in s.fingers[side] if i not in s.thumb[side]]; r0=s.P[mf].mean(0)-s.P[h]; done=set(); drop(h,m2q(frame(F_,N_)@frame(r0,s.palm(side)).T)); P=place(); continue
                    w=c['wrist'][side]; along=unit(end-mid); hinge=unit(bend); done=set(); drop(h,qm(ax(hinge,np.radians(w[0])),qm(ax(along,np.radians(w[1])),df)))
                else: done=set(); drop(h,eul(*c['toe'][side]))
                P=place()
        G=qm(D,G); q=np.zeros((s.p.nb,4)); q[0]=G[0]
        for i in range(1,s.p.nb): q[i]=qm(con(G[par[i]]),G[i])
        for side in(0,1):
            a=c['curl'][side]
            for i in s.fingers[side]:
                if s.p.rest[i][0]>=0: q[i]=qm(q[i],ax([1,0,0],np.radians(a*(.35 if i in s.thumb[side] else 1))))
        return q,P[0]

# ---- the moves: right-handed ones; the left-handed ones are the same in a mirror ----
# hip: from where he stands. turn: lean, yaw, roll of the hips. back: the same, spread over the spine. look: which way his face goes. goes: how far he has moved ahead.
# R and L: the hands, the way they go over the ground he started on; RF and LF: the feet. c: how much the fingers are closed. w: wrist.
RH,LH=(7.0,8.5,3.0),(-7.1,9.1,3.1); RF0,LF0=(2.55,.95,-.75),(-2.8,.92,-.4); OUT=(1,-.1,-.55)
def move(T,ways,mirror=False,fps=30,loop=0):
    d=dict(hip=[(0,(0,0,0))],turn=[(0,(0,0,0))],back=[(0,(0,0,0))],look=[(0,(0,0,0))],goes=[(0,0)],side=[(0,0)],R=[(0,RH)],L=[(0,LH)],RE=[(0,OUT)],LE=[(0,(-1,-.1,-.55))],RF=[(0,RF0)],LF=[(0,LF0)],RT=[(0,(0,0,0))],LT=[(0,(0,0,0))],
        RK=[(0,(.35,0,1))],LK=[(0,(-.35,0,1))],Rc=[(0,12)],Lc=[(0,12)],Rw=[(0,(0,0))],Lw=[(0,(0,0))]); d.update(ways)
    C={k:Curve(v) for k,v in d.items()}; n=int(round(T*fps))+1; out=[]
    for i in range(n):
        t=min(i/fps,T); g=float(C['goes'](t)[0]); sx=float(C['side'](t)[0]); G=np.array([sx,0,g]); v={k:C[k](t) for k in C}
        c=dict(hip=v['hip'],turn=v['turn'],back=v['back'],look=v['look'],hand=[v['L']-G,v['R']-G],elbow=[v['LE'],v['RE']],foot=[v['LF']-G,v['RF']-G],knee=[v['LK'],v['RK']],toe=[v['LT'],v['RT']],curl=[v['Lc'][0],v['Rc'][0]],wrist=[v['Lw']*[1,-1],v['Rw']])
        if mirror:
            X=np.array([-1,1,1]); Y=np.array([1,-1,-1])
            c=dict(hip=c['hip']*X,turn=c['turn']*Y,back=c['back']*Y,look=c['look']*Y,hand=[c['hand'][1]*X,c['hand'][0]*X],elbow=[c['elbow'][1]*X,c['elbow'][0]*X],foot=[c['foot'][1]*X,c['foot'][0]*X],knee=[c['knee'][1]*X,c['knee'][0]*X],toe=[c['toe'][1]*Y,c['toe'][0]*Y],curl=c['curl'][::-1],wrist=[c['wrist'][1]*[1,-1],c['wrist'][0]*[1,-1]])
        out.append((c,(-sx if mirror else sx,g)))
    return out
def step(foot,ways,name): pass
F=lambda f,z,y=0,x=0:(f[0]+x,f[1]+y,f[2]+z)
H=lambda h,z,y=0,x=0:(h[0]+x,h[1]+y,h[2]+z)
SLAM=dict(goes=[(0,0),(.7,0),(1.45,6),(3.2,6)],
    hip=[(0,(0,0,0)),(.4,(0,-2,-.7)),(1.0,(0,.5,-.6)),(1.24,(0,.7,-.1)),(1.45,(0,-3.4,.9)),(1.62,(0,-4.3,1.0)),(2.1,(0,-3.9,.9)),(2.7,(0,-1,.2)),(3.2,(0,0,0))],
    turn=[(0,(0,0,0)),(.4,(16,0,0)),(1.0,(-10,0,0)),(1.24,(-13,0,0)),(1.45,(34,0,0)),(1.62,(42,0,0)),(2.1,(39,0,0)),(3.2,(0,0,0))],
    back=[(0,(0,0,0)),(.4,(20,0,0)),(1.0,(-24,0,0)),(1.24,(-30,0,0)),(1.45,(36,0,0)),(1.62,(46,0,0)),(2.1,(42,0,0)),(3.2,(0,0,0))],
    look=[(0,(0,0,0)),(.4,(6,0,0)),(1.1,(4,0,0)),(1.45,(22,0,0)),(1.62,(34,0,0)),(2.1,(24,0,0)),(3.2,(0,0,0))],
    R=[(0,RH),(.4,(5.5,6.2,3.2)),(.75,(6.6,17,8.5)),(1.05,(2.2,27,2.4)),(1.24,(1.9,27.6,1.0)),(1.36,(2.0,20,14.5)),(1.45,(2.2,2.2,17)),(1.62,(2.4,1.3,16.6)),(2.1,(2.5,1.5,16.4)),(2.55,(5.2,6,12)),(3.2,H(RH,6))],
    L=[(0,LH),(.4,(-5.5,6.6,3.2)),(.75,(-6.6,17,8.5)),(1.05,(-2.2,27,2.4)),(1.24,(-1.9,27.6,1.0)),(1.36,(-2.0,20,14.5)),(1.45,(-2.2,2.2,17)),(1.62,(-2.4,1.3,16.6)),(2.1,(-2.5,1.5,16.4)),(2.6,(-5.2,6,12)),(3.2,H(LH,6))],
    RE=[(0,OUT),(.75,(1,0,.2)),(1.2,(1,0,.5)),(1.5,(1,.3,-.3)),(3.2,OUT)],LE=[(0,(-1,-.1,-.55)),(.75,(-1,0,.2)),(1.2,(-1,0,.5)),(1.5,(-1,.3,-.3)),(3.2,(-1,-.1,-.55))],
    LF=[(0,LF0),(.85,LF0),(1.12,F(LF0,5,1.7,-.5)),(1.42,F(LF0,9.5,0,-.7)),(2.45,F(LF0,9.5,0,-.7)),(2.75,F(LF0,7.6,.8,-.3)),(3.1,F(LF0,6)),(3.2,F(LF0,6))],
    RF=[(0,RF0),(1.1,RF0),(1.45,F(RF0,.4,.7)),(1.9,F(RF0,.4,.7)),(2.3,F(RF0,3.6,1.5)),(2.7,F(RF0,6)),(3.2,F(RF0,6))],
    RT=[(0,(0,0,0)),(1.1,(0,0,0)),(1.45,(28,0,0)),(1.9,(28,0,0)),(2.7,(0,0,0)),(3.2,(0,0,0))],LT=[(0,(0,0,0)),(.85,(0,0,0)),(1.12,(-14,0,0)),(1.42,(0,0,0)),(3.2,(0,0,0))],
    Rc=[(0,12),(.6,70),(2.2,70),(3.2,12)],Lc=[(0,12),(.6,70),(2.2,70),(3.2,12)])
SWEEP=dict(goes=[(0,0),(.95,0),(1.6,4),(3.1,4)],
    hip=[(0,(0,0,0)),(.75,(.7,-1.8,-.6)),(1.1,(.8,-2.6,-.4)),(1.42,(0,-3.7,.4)),(1.75,(-.9,-3.2,.2)),(2.3,(-.4,-1.4,0)),(3.1,(0,0,0))],
    turn=[(0,(0,0,0)),(.75,(8,26,0)),(1.1,(12,34,0)),(1.42,(24,-4,0)),(1.75,(18,-36,0)),(2.2,(8,-26,0)),(3.1,(0,0,0))],
    back=[(0,(0,0,0)),(.75,(10,30,-6)),(1.1,(16,40,-8)),(1.42,(34,2,-10)),(1.75,(24,-36,4)),(2.2,(10,-22,2)),(3.1,(0,0,0))],
    look=[(0,(0,0,0)),(1.1,(10,8,0)),(1.42,(20,0,0)),(1.8,(14,-26,0)),(3.1,(0,0,0))],
    R=[(0,RH),(.45,(10.5,9,-1.5)),(.8,(14,11,-5)),(1.1,(14.6,9,-5.4)),(1.27,(14.5,3.4,5)),(1.42,(8,1.9,16)),(1.56,(-3,2.0,18)),(1.75,(-11,5,12)),(2.05,(-10.5,10,8.5)),(2.5,(-1,8.5,9)),(3.1,H(RH,4))],
    L=[(0,LH),(.8,(-6,9,6)),(1.1,(-5,10,7)),(1.45,(-9.5,9,2)),(1.8,(-11,8.5,-3)),(2.4,(-9,8,2)),(3.1,H(LH,4))],
    RE=[(0,OUT),(1.1,(.6,.8,-.6)),(1.42,(.9,.7,-.2)),(1.8,(.4,.7,.6)),(3.1,OUT)],
    LF=[(0,LF0),(.95,LF0),(1.2,F(LF0,3,1.3,-.8)),(1.42,F(LF0,5.5,0,-1.2)),(2.4,F(LF0,5.5,0,-1.2)),(2.7,F(LF0,4.6,.6,-.4)),(3.0,F(LF0,4)),(3.1,F(LF0,4))],
    RF=[(0,RF0),(.3,RF0),(.6,F(RF0,-1.6,.8,1)),(.85,F(RF0,-2.2,0,1.4)),(1.55,F(RF0,-2.2,0,1.4)),(1.9,F(RF0,1.4,1.2,.6)),(2.3,F(RF0,4)),(3.1,F(RF0,4))],
    RT=[(0,(0,0,0)),(.6,(0,14,0)),(1.3,(0,22,0)),(1.6,(26,4,0)),(1.9,(18,0,0)),(2.3,(0,0,0)),(3.1,(0,0,0))],
    Rc=[(0,12),(.8,4),(1.4,22),(1.8,40),(3.1,12)],Rw=[(0,(0,0)),(.8,(-12,0)),(1.25,(-18,0)),(1.5,(16,0)),(1.8,(20,0)),(3.1,(0,0))])
GRAB=dict(goes=[(0,0),(.55,0),(1.1,6),(2.7,6)],
    hip=[(0,(0,0,0)),(.5,(.3,-3.4,-.6)),(.62,(.3,-3.5,-.4)),(1.05,(0,1.0,.9)),(1.3,(0,.9,.8)),(1.8,(0,-1.2,0)),(2.7,(0,0,0))],
    turn=[(0,(0,0,0)),(.55,(22,24,0)),(1.05,(-4,-22,0)),(1.35,(-6,-24,0)),(1.8,(8,-8,0)),(2.7,(0,0,0))],
    back=[(0,(0,0,0)),(.55,(24,26,-6)),(1.05,(-12,-26,-16)),(1.35,(-14,-28,-16)),(1.8,(12,-8,0)),(2.7,(0,0,0))],
    look=[(0,(0,0,0)),(.55,(-18,0,0)),(1.05,(-32,0,0)),(1.35,(-30,0,0)),(1.8,(-4,0,0)),(2.7,(0,0,0))],
    R=[(0,RH),(.5,(9,7.5,-4.5)),(.62,(9,7.6,-4.4)),(.85,(9.5,13,8)),(1.05,(3.2,27.2,14)),(1.3,(.8,28.4,13.6)),(1.6,(2.4,21,14.2)),(1.95,(5,12,11.5)),(2.7,H(RH,6))],
    L=[(0,LH),(.55,(-5,10,7)),(1.05,(-10,9.5,1.5)),(1.35,(-10.5,9.5,1.5)),(1.9,(-8,8,5)),(2.7,H(LH,6))],
    RE=[(0,OUT),(.62,(1,-.1,-.6)),(.85,(1,.2,-.3)),(1.05,(1,-.5,-.2)),(1.6,(1,-.5,-.2)),(2.7,OUT)],
    LF=[(0,LF0),(.6,LF0),(.82,F(LF0,4,1.6)),(1.05,F(LF0,8.5)),(2.0,F(LF0,8.5)),(2.25,F(LF0,7,.7)),(2.55,F(LF0,6)),(2.7,F(LF0,6))],
    RF=[(0,RF0),(.75,RF0),(1.05,F(RF0,1.2,1.6)),(1.35,F(RF0,1.4,1.5)),(1.65,F(RF0,4.5,1.3)),(1.95,F(RF0,6)),(2.7,F(RF0,6))],
    RT=[(0,(0,0,0)),(.75,(0,0,0)),(1.05,(42,0,0)),(1.35,(38,0,0)),(1.95,(0,0,0)),(2.7,(0,0,0))],
    Rc=[(0,12),(.8,-6),(1.12,-8),(1.3,78),(1.9,70),(2.7,12)],Rw=[(0,(0,0)),(.85,(-20,0)),(1.1,(-10,0)),(1.3,(24,0)),(2.7,(0,0))])
READY=dict(hip=(.6,-.9,-1.0),turn=(-2,30,0),back=(-6,30,-6),look=(0,4,0),R=(9.6,16.6,-1.5),L=(-3.5,13,8.5),RE=(1,-.8,-.5),LE=(-1,-.5,-.2),Rc=48,Rw=(-26,0),RF=(3.6,.95,-3.0),RT=(0,34,0))
PICK=dict(
    hip=[(0,(0,0,0)),(.55,(.4,-3.0,-.6)),(1.0,(.8,-5.5,-.6)),(1.3,(.8,-5.7,-.7)),(1.5,(.8,-5.0,-.9)),(2.1,(.7,-1.7,-1.0)),(2.6,READY['hip'])],
    turn=[(0,(0,0,0)),(.55,(18,6,0)),(1.0,(36,12,0)),(1.3,(38,14,0)),(1.55,(32,18,0)),(2.1,(4,28,0)),(2.6,READY['turn'])],
    back=[(0,(0,0,0)),(.55,(20,6,0)),(1.0,(44,14,-8)),(1.3,(47,16,-10)),(1.55,(36,20,-8)),(2.1,(0,30,-6)),(2.6,READY['back'])],
    look=[(0,(0,0,0)),(.55,(14,8,0)),(1.0,(38,12,0)),(1.35,(34,10,0)),(1.8,(8,4,0)),(2.6,READY['look'])],
    R=[(0,RH),(.5,(8.6,8.5,4)),(.85,(7.0,3.2,8.8)),(1.02,(6.2,1.7,9.2)),(1.18,(6.0,1.5,8.8)),(1.34,(6.0,1.7,8.6)),(1.55,(6.4,4.6,8.2)),(1.95,(8.6,12,4.2)),(2.6,READY['R'])],
    L=[(0,LH),(.6,(-5.5,8,4.6)),(1.0,(-4.6,5.8,5.2)),(1.4,(-4.6,5.8,5.2)),(2.0,(-4.6,10,7)),(2.6,READY['L'])],
    RE=[(0,OUT),(1.0,(1,.4,-.4)),(1.5,(1,.2,-.4)),(2.6,READY['RE'])],LE=[(0,(-1,-.1,-.55)),(1.0,(-1,.3,-.3)),(2.6,READY['LE'])],
    RF=[(0,RF0),(.2,RF0),(.45,F(RF0,-1.2,.8,.5)),(.7,READY['RF']),(2.6,READY['RF'])],RT=[(0,(0,0,0)),(.7,READY['RT']),(2.6,READY['RT'])],
    Rc=[(0,12),(.8,-6),(1.02,8),(1.22,48),(2.6,48)],Rw=[(0,(0,0)),(.9,(10,0)),(1.3,(18,0)),(1.9,(-10,0)),(2.6,READY['Rw'])])
PITCH=dict(goes=[(0,0),(.85,0),(1.62,7),(2.0,8),(3.3,8)],
    hip=[(0,READY['hip']),(.45,(.9,-.5,-1.3)),(.85,(1.0,-.6,-1.4)),(1.25,(.3,-2.6,-.4)),(1.55,(0,-2.9,.8)),(1.85,(-.2,-2.9,1.2)),(2.4,(0,-1.6,.6)),(3.3,(0,0,0))],
    turn=[(0,READY['turn']),(.5,(-6,42,0)),(.85,(-7,48,0)),(1.25,(-2,36,0)),(1.45,(8,2,0)),(1.6,(16,-22,0)),(1.9,(26,-34,0)),(2.4,(16,-18,0)),(3.3,(0,0,0))],
    back=[(0,READY['back']),(.5,(-10,36,-6)),(.85,(-12,40,-6)),(1.25,(-22,42,-10)),(1.42,(-18,26,-14)),(1.6,(18,-20,-12)),(1.9,(40,-34,0)),(2.4,(24,-16,0)),(3.3,(0,0,0))],
    look=[(0,READY['look']),(.8,(-4,2,0)),(1.6,(6,0,0)),(1.95,(14,-6,0)),(3.3,(0,0,0))],
    R=[(0,READY['R']),(.45,(9.2,13.4,-4.4)),(.85,(10.4,12.6,-7.4)),(1.15,(11.4,17,-7.6)),(1.35,(10.4,21.5,-3.2)),(1.5,(6.6,25.6,6)),(1.6,(2.6,23.2,15)),(1.72,(-1.6,15,19)),(1.95,(-6.4,6.4,16)),(2.4,(-2.5,6,13)),(3.3,H(RH,8))],
    L=[(0,READY['L']),(.45,(-3.4,15,8)),(.85,(-3.4,17,9)),(1.2,(-4.6,18.5,13)),(1.45,(-9.5,14,9)),(1.65,(-10,9.5,4.6)),(2.0,(-10,9,4)),(2.6,(-8.5,8.4,7)),(3.3,H(LH,8))],
    RE=[(0,READY['RE']),(.85,(1,-.5,-.6)),(1.3,(1,-.2,.2)),(1.6,(1,.1,0)),(1.95,(.7,.6,.2)),(3.3,OUT)],LE=[(0,READY['LE']),(1.2,(-1,-.6,0)),(1.7,(-1,-.2,-.6)),(3.3,(-1,-.1,-.55))],
    LF=[(0,LF0),(.2,LF0),(.6,(-1.6,6.4,3.0)),(.85,(-1.6,7.0,3.6)),(1.15,(-2.2,3.6,8.6)),(1.38,(-2.6,.95,12.6)),(2.6,(-2.6,.95,12.6)),(2.85,F(LF0,9.6,.8)),(3.15,F(LF0,8)),(3.3,F(LF0,8))],
    LT=[(0,(0,0,0)),(.2,(0,0,0)),(.7,(26,0,0)),(1.15,(-14,0,0)),(1.4,(0,0,0)),(3.3,(0,0,0))],
    RF=[(0,READY['RF']),(1.2,READY['RF']),(1.5,(3.6,1.8,-2.0)),(1.8,(3.8,3.6,2.4)),(2.05,(3.6,3.0,7)),(2.35,F(RF0,8,0,.6)),(3.3,F(RF0,8))],
    RT=[(0,READY['RT']),(1.2,READY['RT']),(1.5,(46,12,0)),(1.8,(60,0,0)),(2.35,(0,0,0)),(3.3,(0,0,0))],
    Rc=[(0,48),(1.52,46),(1.64,2),(1.95,20),(3.3,12)],Rw=[(0,READY['Rw']),(1.3,(-34,0)),(1.6,(6,0)),(1.75,(26,0)),(3.3,(0,0))])
# he falls forward onto his knees and fists, with his nape up; one hand goes over it. Then he gets up.
KNEEL=dict(hip=(0,-6.0,.6),turn=(62,0,0),back=(30,0,0),look=(66,0,0),R=(4.9,1.5,10.6),L=(-4.7,1.5,11.2),RF=(2.6,1.5,-6.2),LF=(-2.8,1.5,-5.8),RT=(58,0,0),LT=(58,0,0))
FALL_=dict(hip=[(0,(0,0,0)),(.3,(0,-1.0,-1.2)),(.75,(.2,-3.4,-.6)),(1.1,(0,-6.3,.6)),(1.3,(0,-5.8,.7)),(1.6,(0,-6.2,.6)),(2.4,KNEEL['hip'])],
    turn=[(0,(0,0,0)),(.3,(-10,6,3)),(.75,(16,-5,-4)),(1.1,(40,0,0)),(1.5,(66,0,0)),(1.8,(61,0,0)),(2.4,KNEEL['turn'])],back=[(0,(0,0,0)),(.3,(-14,8,4)),(.75,(16,-6,0)),(1.1,(26,0,0)),(1.5,(36,0,0)),(2.4,KNEEL['back'])],look=[(0,(0,0,0)),(.3,(-20,0,0)),(.9,(20,0,0)),(1.5,(74,0,0)),(2.4,KNEEL['look'])],
    R=[(0,RH),(.35,(9.2,14,-2)),(.8,(8,12,5)),(1.15,(6,7.5,9.6)),(1.48,(5,1.3,10.8)),(2.4,KNEEL['R'])],L=[(0,LH),(.35,(-9.2,13,-1)),(.8,(-8,13,5)),(1.15,(-6,8,10)),(1.44,(-4.8,1.3,11.4)),(2.4,KNEEL['L'])],
    RF=[(0,RF0),(.5,RF0),(.9,(2.6,2.4,-3.6)),(1.1,KNEEL['RF']),(2.4,KNEEL['RF'])],LF=[(0,LF0),(.6,LF0),(.95,(-2.8,2.2,-3.4)),(1.15,KNEEL['LF']),(2.4,KNEEL['LF'])],RT=[(0,(0,0,0)),(.5,(0,0,0)),(1.1,KNEEL['RT']),(2.4,KNEEL['RT'])],LT=[(0,(0,0,0)),(.6,(0,0,0)),(1.15,KNEEL['LT']),(2.4,KNEEL['LT'])],
    Rc=[(0,12),(.6,-10),(1.5,60),(2.4,60)],Lc=[(0,12),(.6,-10),(1.5,60),(2.4,60)])
UP_=dict(hip=[(0,KNEEL['hip']),(.8,(0,-6.4,.2)),(1.9,(0,-4.6,-.2)),(3.1,(0,-3.0,0)),(4.9,(0,0,0))],turn=[(0,KNEEL['turn']),(.8,(66,0,0)),(1.9,(40,0,0)),(3.1,(20,0,0)),(4.9,(0,0,0))],back=[(0,KNEEL['back']),(.8,(34,0,0)),(1.9,(26,0,0)),(3.1,(22,0,0)),(4.2,(-6,0,0)),(4.9,(0,0,0))],look=[(0,KNEEL['look']),(1.9,(24,0,0)),(3.1,(4,0,0)),(4.9,(0,0,0))],
    R=[(0,KNEEL['R']),(1.2,KNEEL['R']),(2.2,(4.6,5.0,7.4)),(3.3,(6.4,6.6,4.2)),(4.9,RH)],L=[(0,KNEEL['L']),(1.6,KNEEL['L']),(2.6,(-3.6,6.4,6.0)),(3.5,(-6.2,7,4)),(4.9,LH)],
    RF=[(0,KNEEL['RF']),(2.2,KNEEL['RF']),(2.8,(2.6,2.6,-3.2)),(3.3,RF0),(4.9,RF0)],LF=[(0,KNEEL['LF']),(1.0,KNEEL['LF']),(1.5,(-2.8,2.8,-2)),(2.0,F(LF0,1.6)),(3.6,F(LF0,1.6)),(3.9,F(LF0,.8,.6)),(4.2,LF0),(4.9,LF0)],RT=[(0,KNEEL['RT']),(2.2,KNEEL['RT']),(3.3,(0,0,0)),(4.9,(0,0,0))],LT=[(0,KNEEL['LT']),(1.0,KNEEL['LT']),(2.0,(0,0,0)),(4.9,(0,0,0))],Rc=[(0,60),(3,40),(4.9,12)],Lc=[(0,60),(3,40),(4.9,12)])
def kneels(cover,at=None):
    """He kneels there and breathes hard. cover: 1 his right hand is over his nape, -1 his left one, 0 none."""
    T=2.6; w=lambda v,a:[(0,v),(T/2,tuple(np.array(v,float)+np.array(a,float))),(T,v)]; d=dict(hip=w(KNEEL['hip'],(0,.22,0)),turn=w(KNEEL['turn'],(-2,0,0)),back=w(KNEEL['back'],(-5,0,0)),look=w(KNEEL['look'],(-5,3,0)))
    for k in('R','L','RF','LF','RT','LT'): d[k]=[(0,KNEEL[k]),(T,KNEEL[k])]
    d['Rc']=d['Lc']=[(0,60),(T,60)]
    if cover: k='R' if cover>0 else 'L'; d[k]=w(at,(0,.22,-.1)); d[k+'c']=[(0,14),(T,14)]
    return d,T
NAPE=(.221,-.578,-1.821)                                     # in the space of his neck
# which one goes where in the list of moves; the first 17 are the ones of the game
OURS={7:('slam',SLAM,3.2,0),8:('grab',GRAB,2.7,0),9:('pick',PICK,2.6,0),10:('pick left',PICK,2.6,1),11:('pitch',PITCH,3.3,0),12:('pitch left',PITCH,3.3,1),17:('sweep',SWEEP,3.1,0),18:('sweep left',SWEEP,3.1,1),19:('grab left',GRAB,2.7,1),13:('fall',FALL_,2.4,0),14:('get up',UP_,4.9,0)}
def bake(b,T,ways,mirror,**more):
    Q=[];H_=[];D=[]
    for c,g in move(T,ways,mirror): c.update(more); q,h=b.solve(c); Q.append(q); H_.append(h); D.append(g)
    Q=np.array(Q)
    for i in range(1,len(Q)): f=(Q[i]*Q[i-1]).sum(-1)<0; Q[i][f]*=-1
    return dict(q=soften(Q,1.),hip=np.array(H_),goes=np.array(D,float),ends=T,loop=0)
def soften(Q,sigma,loop=False):
    """Takes the shaking out of the turning of the bones, a little."""
    r=int(np.ceil(sigma*3)); w=np.exp(-.5*(np.arange(-r,r+1)/sigma)**2); w/=w.sum(); n=len(Q); i=np.arange(n)[:,None]+np.arange(-r,r+1)
    i=i%(n-1) if loop else np.clip(i,0,n-1); X=Q[i]; s=np.sign((X*Q[:,None]).sum(-1,keepdims=True)); s[s==0]=1; o=np.einsum('j,ijbk->ibk',w,X*s); return o/np.linalg.norm(o,axis=-1,keepdims=True)

def any_up(p,i,top):
    while i>=0:
        if i==top: return True
        i=p.rest[i][0]
    return False
def smooth_skin(p,V,times=4):
    """The bones share the skin at the joints more softly. Only where two bones meet; the parts that can come off keep to themselves."""
    pos=np.round(V['v'],3); _,same=np.unique(pos,axis=0,return_inverse=True); same=same.ravel(); m=same.max()+1; W=np.zeros((m,p.nb)); cnt=np.zeros(m); np.add.at(cnt,same,1)
    for k in range(4): np.add.at(W,(same,V['b'][:,k]),V['w'][:,k]/255.)
    W/=cnt[:,None]; T=np.concatenate([same[t] for t in p.T]); E=np.unique(np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1),axis=0); E=E[E[:,0]!=E[:,1]]; d=np.zeros(m); np.add.at(d,E.ravel(),1)
    fine=np.zeros(m,bool); fine[same]=True; hands={i for h in(LHAND,RHAND) for i in range(p.nb) if i==p.key[h] or any_up(p,i,p.key[h])}; stay=W[:,list(hands)].sum(1)>.5      # fingers stay as they are
    for _ in range(times):
        N=np.zeros_like(W); np.add.at(N,E[:,0],W[E[:,1]]); np.add.at(N,E[:,1],W[E[:,0]]); N/=np.maximum(d,1)[:,None]; N=np.where((d>0)[:,None]&~stay[:,None],W*.5+N*.5,W); W=N
    W=W[same]; top=np.argsort(-W,1)[:,:4]; w=np.take_along_axis(W,top,1); w/=w.sum(1,keepdims=True); q=np.round(w*255).astype(int); q[:,0]+=255-q.sum(1); o=V.copy(); o['b']=np.where(q>0,top,0); o['w']=q; return o

# ---- softer arms: four more bones, and hands and fingers that have weight ----
SOFT=[(LARM,LFORE),(RARM,RFORE),(LFORE,LHAND),(RFORE,RHAND)]      # each lies on this bone and bends its middle
def along(p,V,i,j):
    """How far each corner lies along the bone i, from 0 at its start to 1 where bone j starts."""
    y=np.array(p.rest[j][1:4],float); l=np.linalg.norm(y); v=np.c_[V['v'],np.ones(len(V))]@np.r_[p.B[i],[[0,0,0,1]]].T; return v[:,:3]@(y/l)/l
def point(p,i): M=p.B[i]; return -M[:,:3].T@M[:,3]/np.linalg.norm(M[:,0])**2                                        # where a bone starts, in the space of the skin
def chest_weights(p,V,W,first):
    """The muscles of his chest and back beside the shoulder: one bone for each side."""
    x=V['v']; core=[p.key[CHEST],p.rest[p.key[CHEST]][0]]
    for s_ in(0,1):
        sh=point(p,p.key[LARM+s_]); c=point(p,p.key[CHEST]); side=np.sign(sh[0]-c[0]); mid=np.array([c[0]+(sh[0]-c[0])*.58,sh[1]-1.9,0]); d=np.hypot((x[:,0]-mid[0])/2.5,(x[:,1]-mid[1])/3.0)
        f=.8*np.exp(-d**2)/(1+np.exp(-(side*(x[:,0]-c[0])-1.0)/.5))
        for i in core: m=W[:,i]*f; W[:,first+s_]+=m; W[:,i]-=m
def chest(p,b,m,first):
    """They are pulled along by the arm: up when it goes up, across when it swings across. And he breathes."""
    n=len(m['q']); ch,loop=p.key[CHEST],bool(m['loop']); T=np.arange(n)/30*2*np.pi/2.7
    for s_ in(0,1):
        a,f=p.key[LARM+s_],p.key[LFORE+s_]; c0=con(b.Q[ch]); e0=rot(c0,unit(b.P[f]-b.P[a])); R=np.zeros((n,3))
        for t in range(n):
            P,Q=p.fk(m['q'][t],m['hip'][t]); g=fro(e0,rot(con(Q[ch]),unit(P[f]-P[a]))); an=2*np.arccos(np.clip(g[3],-1,1))
            if an>1e-4: R[t]=unit(g[:3])*np.radians(21)*np.tanh(np.degrees(an)*.36/21)
        r=6; w=np.exp(-.5*(np.arange(-r,r+1)/1.8)**2); w/=w.sum(); k=np.arange(n)[:,None]+np.arange(-r,r+1); k=k%(n-1) if loop and n>2 else np.clip(k,0,n-1); R=np.einsum('j,ijk->ik',w,R[k])
        for t in range(n): v=R[t]; l=np.linalg.norm(v); m['q'][t,first+s_]=ax(v,l) if l>1e-6 else np.array([0,0,0,1.])
def breathe(p,m):
    """While he stands his chest rises and falls."""
    n=len(m['q']); ch=p.key[CHEST]; low=p.rest[ch][0]
    for t in range(n): a=np.sin(t/max(1,n-1)*2*np.pi); m['q'][t,ch]=qm(m['q'][t,ch],ax([1,0,0],np.radians(-2.2*a))); m['q'][t,low]=qm(m['q'][t,low],ax([1,0,0],np.radians(1.0*a)))
def soft_weights(p,V,first):
    W=np.zeros((len(V),first+len(SOFT)+2)); [np.add.at(W,(np.arange(len(V)),V['b'][:,k]),V['w'][:,k]/255.) for k in range(4)]
    for n,(a,b) in enumerate(SOFT):
        i,j=p.key[a],p.key[b]; u=np.clip(along(p,V,i,j),0,1); m=.85*np.sin(np.pi*u)**1.3*W[:,i]; W[:,first+n]+=m; W[:,i]-=m
    chest_weights(p,V,W,first+len(SOFT))
    top=np.argsort(-W,1,kind='stable')[:,:4]; w=np.take_along_axis(W,top,1); w/=w.sum(1,keepdims=True); q=np.round(w*255).astype(int); q[:,0]+=255-q.sum(1); o=V.copy(); o['b']=np.where(q>0,top,0); o['w']=q; return o
def add_soft(p):
    """The new bones: at the start of the arm and of the forearm, and they turn a little on their own."""
    first=p.nb; p.V=soft_weights(p,p.V,first); p.rest=list(p.rest)+[(p.key[a],0.,0.,0.,0.,0.,0.,1.) for a,_ in SOFT]
    for s_ in(0,1): c=p.rest[p.key[LARM+s_]][0]; p.rest.append((p.key[CHEST],*p.rest[c][1:4],0.,0.,0.,1.))      # beside the shoulder blade, on the chest
    more=[p.B[p.key[a]] for a,_ in SOFT]
    for s_ in(0,1): B=p.B[p.key[CHEST]].copy(); B[:,3]-=np.array(p.rest[first+len(SOFT)+s_][1:4]); more.append(B)
    p.B=np.concatenate([p.B,np.stack(more)]); p.nb+=len(more)
    for m in p.moves:
        if m: m['q']=np.concatenate([m['q'],np.tile([0,0,0,1.],(len(m['q']),len(SOFT)+2,1))],1)
    return first
def relax(p,b,m,loop,k):
    """The game's own moves: his elbows are never straight, and while he stands his arms sway."""
    n=len(m['q']); T=np.arange(n)/max(1,n-1)*2*np.pi
    for s_ in(0,1):
        f=b.k[LFORE+s_]; a=b.k[LARM+s_]; up=b.P[f]-b.P[a]; lo=b.P[b.k[LHAND+s_]]-b.P[f]; h=rot(con(b.Q[f]),unit(np.cross(up,lo))); g=np.full(n,15.)
        P=[p.fk(m['q'][i],m['hip'][i])[0] for i in range(n)]; fwd=np.array([unit(x[f]-x[a])[2] for x in P]); g+=np.clip(fwd*42,0,22)
        if k==0: g+=6*np.sin(T+1.1*s_); sw=ax([1,0,0],0); 
        for i in range(n):
            m['q'][i,f]=qm(m['q'][i,f],ax(h,np.radians(g[i])))
            if k==0: m['q'][i,a]=qm(m['q'][i,a],ax([0,0,1],np.radians(2.6*np.sin(T[i]+.6+1.1*s_)))); c_=b.par[a]; m['q'][i,c_]=qm(m['q'][i,c_],ax([1,0,0],np.radians(1.8*np.sin(T[i]+2.2*s_))))
def elbows(p,b,m,loop,limit=35):
    """Turns the arm around the line from shoulder to hand wherever the elbow points the wrong way. Says how wrong it was."""
    n=len(m['q']); ch=p.key[CHEST]; worst=0
    for s_ in(0,1):
        a,f,h=p.key[LARM+s_],p.key[LFORE+s_],p.key[LHAND+s_]; up=p.rest[a][0]; F=[p.fk(m['q'][t],m['hip'][t]) for t in range(n)]; A=np.zeros(n); E=np.zeros((n,3))
        for t,(P,Q) in enumerate(F):
            dc=qm(Q[ch],con(b.Q[ch])); e=unit(P[h]-P[a]); E[t]=e; y=P[f]-P[a]; y=y-e*y.dot(e); w=rot(dc,elbow_way(rot(con(dc),e),1 if s_ else -1)); w=unit(w-e*w.dot(e)); A[t]=np.degrees(np.arctan2(np.cross(y,w).dot(e),y.dot(w)))
        worst=max(worst,abs(A).max()); D_=np.sign(A)*np.maximum(0,abs(A)-limit)
        r_=8; w=np.exp(-.5*(np.arange(-r_,r_+1)/2.5)**2); w/=w.sum(); k=np.arange(n)[:,None]+np.arange(-r_,r_+1); k=k%(n-1) if loop and n>2 else np.clip(k,0,n-1); D_=(D_[k]*w).sum(1)
        for t,(P,Q) in enumerate(F):
            if abs(D_[t])<.2: continue
            d=ax(E[t],np.radians(D_[t])); qa=qm(d,Q[a]); qf=qm(d,Q[f]); m['q'][t,a]=qm(con(Q[up]),qa); m['q'][t,h]=qm(con(qf),Q[h]) if abs(D_[t])<50 else qm(con(qf),qm(ax(E[t],np.radians(D_[t]*.5)),Q[h]))
    return worst
def spring(X,om,ze,fps,loop):
    """Follows the points X with weight: late, and a little too far."""
    n=len(X); L=np.concatenate([X[:-1]]*3+[X[-1:]]) if loop else X; x=L[0].copy(); v=np.zeros(3) if not loop else (L[1]-L[0])*fps; o=[]
    for t in L:
        for _ in range(8): v+=(om*om*(t-x)-2*ze*om*v)/(fps*8); x=x+v/(fps*8)
        o.append(x.copy())
    return np.array(o[-n:])
def alive(p,b,m,first,fps=30):
    """Hands, fingers and the middle of his arms have weight: they come late and swing on."""
    n=len(m['q']); loop=bool(m['loop']); q=m['q']; go=np.stack([m['goes'][:,0],np.zeros(n),m['goes'][:,1]],1); kids={i:[j for j in range(p.nb) if p.rest[j][0]==i] for i in range(p.nb)}
    def world():
        F=[p.fk(q[i],m['hip'][i]+go[i]) for i in range(n)]; return np.array([f[0] for f in F]),np.array([f[1] for f in F])
    def drag(i,tip,om,ze,most,weight):
        """bone i leans to where its tip would be if it had weight. tip: in the bone's own space"""
        P,Q=world(); up=Q[:,p.rest[i][0]]; X=P[:,i]+rot(Q[:,i],np.tile(tip,(n,1))); Y=spring(X,om,ze,fps,loop)
        late=Y-X; e=X-P[:,i]; l=np.linalg.norm(e,axis=1,keepdims=True); e=e/l; c=np.cross(e,late)/l; a=np.linalg.norm(c,axis=1,keepdims=True); c=c/np.maximum(a,1e-9)*np.radians(most)*np.tanh(a*weight*57.3/most)
        r=5; w=np.exp(-.5*(np.arange(-r,r+1)/1.6)**2); w/=w.sum(); k=np.arange(n)[:,None]+np.arange(-r,r+1); k=k%(n-1) if loop else np.clip(k,0,n-1); c=np.einsum('j,ijk->ik',w,c[k])      # no shaking
        for t in range(n):
            a2=np.linalg.norm(c[t])
            if a2>1e-5: q[t,i]=qm(con(up[t]),qm(ax(c[t],a2),Q[t,i]))
    for s_ in(0,1):
        for a,om,most in((LARM,21,9),(LFORE,18,11)):                # the middle of the upper arm and of the forearm
            i=first+(0 if a==LARM else 2)+s_; j=p.key[(LFORE if a==LARM else LHAND)+s_]; drag(i,np.array(p.rest[j][1:4])*.5,om,.5,most,1.0)
        h=p.key[LHAND+s_]; mid=[c for c in kids[h]][:4]; drag(h,np.mean([p.rest[c][1:4] for c in mid],0)*1.5,16,.6,17,.7)      # the fingers stay firm
    chest(p,b,m,first+4)
    for i in range(1,n): f=(q[i]*q[i-1]).sum(-1)<0; q[i][f]*=-1
    if loop: q[-1]=q[0]*np.sign((q[0]*q[-1]).sum(-1,keepdims=True))
def build(path):
    p=Pak(path); b=Body(p)
    for i,m in enumerate(p.moves[:7]): m['q']=np.array(m['q']); relax(p,b,m,m['loop'],i)
    breathe(p,p.moves[0]); b=Body(p); L=p.moves[:17]
    for i,m in enumerate(L):
        if i not in OURS: m['q']=soften(m['q'],.8,bool(m['loop']))
    L+=[None]*6
    for k,(name,w,T,mi) in OURS.items(): L[k]=bake(b,T,w,mi)
    w,T=kneels(0); L[20]=dict(bake(b,T,w,0),loop=1); P_,Q_=p.fk(L[20]['q'][0],L[20]['hip'][0]); N=P_[b.k[NECK]]+rot(Q_[b.k[NECK]],np.array(NAPE)); print('nape of him kneeling',N.round(2))
    for i,s_ in((21,1),(22,-1)): side=1 if s_>0 else 0; w,T=kneels(s_,tuple(N+[1.55*s_,1.0,.75])); L[i]=dict(bake(b,T,w,0,pole={side:np.array([.75*s_,.75,.55])},turned=.35,lay={side:(np.array([-.86*s_,-.12,-.5]),np.array([-.12*s_,-1.,.1]))}),loop=1)
    guard=L[21:23]; keep=[m['q'].copy() for m in guard]; print('turn of the arm over his shoulder and of its hand',np.round(b.told)); w0=[elbows(p,b,m,bool(m['loop'])) for m in L]; w1=[elbows(p,b,dict(m,q=m['q'].copy()),bool(m['loop'])) for m in L]; print('elbows wrong by, before',np.round(w0).astype(int),'now',np.round(w1).astype(int))
    for m,q in zip(guard,keep): m['q']=q                         # the arm that comes over his shoulder is right as it is
    p.moves=L; was=p.V; p.V=smooth_skin(p,p.V); first=add_soft(p)
    for m in L: alive(p,b,m,first)
    return p,was
def write(p,path):
    o=[p.b[:4],struct.pack('<i',p.nb)]+[struct.pack('<i7f',*r) for r in p.rest]+[p.b[8+p.nb0*32:p.at_moves],p.moves_bytes(p.moves),struct.pack('<i',p.nv),p.V.tobytes()]; q=p.at_verts+4+p.nv*56; o+=[p.b[q:q+40],p.B.astype('<f4').tobytes(),p.b[q+40+p.nb0*48:]]; o=b''.join(o); open(path,'wb').write(o); return len(o)
if __name__=='__main__':
    p,was=build(sys.argv[1]); print('bones',p.nb,'moves',len(p.moves),'size',write(p,sys.argv[2])//1024,'KB')
