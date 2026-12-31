# Life for the moves of the titans that come with a flare. The curves in erenmoves.py, jaw and colossal moves say where he goes; this makes a body out of it:
#   - a blow starts in the hips and runs through the back, the shoulder and the arm into the fingers (each part a little later than the one before), and what is heavy swings on and settles
#   - his back and his hips go further into every blow (gain), he holds his arm back a moment longer and then strikes faster (hits)
#   - he breathes and shifts his weight, so no picture is ever quite still
#   - what hits the ground shakes through him
#   - feet stay exactly where they stood, and so do hands that are on the ground or hold on to something
#   python3 lively.py who in.pak out.pak [in2.pak out2.pak ...]
import sys; sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.'); sys.dont_write_bytecode=True
import numpy as np; from erenpak import ErenPak; from apepak import qm,rot,con
HIPS,HEAD,LARM,RARM,LFORE,RFORE,LHAND,RHAND,LUP,RUP,LLEG,RLEG,LFOOT,RFOOT,CHEST,NECK=range(16)
nrm=lambda q:q/np.maximum(np.linalg.norm(q,axis=-1,keepdims=True),1e-9)
def axq(v,a): v=np.asarray(v,float); v=v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9); a=np.asarray(a,float)[...,None]; return np.concatenate([v*np.sin(a/2),np.cos(a/2)],-1)
def sgn(q):
    q=q.copy()
    for i in range(1,len(q)): q[i]*=np.where((q[i]*q[i-1]).sum(-1,keepdims=True)<0,-1,1)
    return q
def fk(p,q,hip):
    G=np.zeros_like(q); P=np.zeros(q.shape[:2]+(3,))
    for i,r in enumerate(p.rest):
        if r[0]<0: G[:,i]=q[:,i]; P[:,i]=hip
        else: G[:,i]=qm(G[:,r[0]],q[:,i]); P[:,i]=P[:,r[0]]+rot(G[:,r[0]],np.tile(r[1:4],(len(q),1)))
    return G,P
def shift(x,frames,loop):
    """The same curve, so many frames later."""
    n=len(x); t=np.arange(n)-frames
    if loop: t=t%(n-1)
    t=np.clip(t,0,n-1); a=np.minimum(t.astype(int),n-2); k=(t-a).reshape((n,)+(1,)*(x.ndim-1)); return x[a]*(1-k)+x[a+1]*k
def spring(x,f,z,fps,loop):
    """Follows x like something heavy: f times a second, z how quickly it comes to rest. Its own lateness is taken out again."""
    w=2*np.pi*f; x=shift(x,-2*z/w*fps,loop); sub=4; dt=1/fps/sub; y=x[0].copy(); v=np.zeros_like(y); n=len(x); out=np.zeros_like(x)
    for turn in range(3 if loop else 1):
        for i in range(n-(1 if loop else 0)):
            out[i]=y; j=(i+1)%(n-1) if loop else min(i+1,n-1)
            for s in range(sub): g=x[i]+(x[j]-x[i])*(s+1)/sub; v=v+(w*w*(g-y)-2*z*w*v)*dt; y=y+v*dt
    if loop: out[-1]=out[0]
    return out
def ik(p,G,P,a,b,c,goal,w):
    """Bones a, b with their end c: the end goes to goal (w = how much), the knee stays on its side. Changes G and P of these and says the turn of c."""
    A,B,C=P[:,a],P[:,b],P[:,c]; T=C+(goal-C)*w[:,None]; l1=np.linalg.norm(B-A,axis=1); l2=np.linalg.norm(C-B,axis=1); v=T-A; d=np.clip(np.linalg.norm(v,axis=1),abs(l1-l2).max()+1e-3,(l1+l2)*.9995); e=v/np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-9)
    side=B-A-(C-A)*(((B-A)*(C-A)).sum(1)/np.maximum(((C-A)**2).sum(1),1e-9))[:,None]; side=side-e*(side*e).sum(1,keepdims=True); L=np.linalg.norm(side,axis=1,keepdims=True); side=side/np.maximum(L,1e-6)
    x=(d*d+l1*l1-l2*l2)/(2*d); y=np.sqrt(np.maximum(0,l1*l1-x*x)); M=A+e*x[:,None]+side*y[:,None]; E=A+e*d[:,None]
    def fro(u,t): u=u/np.linalg.norm(u,axis=1,keepdims=True); t=t/np.linalg.norm(t,axis=1,keepdims=True); k=np.cross(u,t); s=np.linalg.norm(k,axis=1); return np.where(s[:,None]>1e-7,axq(k+1e-12,np.arctan2(s,(u*t).sum(1))),[0,0,0,1.])
    return qm(fro(B-A,M-A),G[:,a]),qm(fro(C-B,E-M),G[:,b])
def smooth(x,a,b): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def grow(G,mean,gain,most):
    """These turns, but further away from how he stands."""
    r=qm(G,con(np.tile(mean,(len(G),1)))); r=r*np.where(r[:,3:]<0,-1,1); a=2*np.arctan2(np.linalg.norm(r[:,:3],axis=1),r[:,3]); x=a*(gain-1); lim=np.radians(most); x=lim*np.tanh(x/lim); return nrm(qm(axq(r[:,:3]+1e-9,a+x),np.tile(mean,(len(G),1))))
def warp(t,hits,T,sharp):
    """The hand is back a moment longer, then it is there just as before."""
    o=t.copy()
    for at,back in hits:
        u=np.clip((t-at+back)/back,0,1); f=at-back+back*u**sharp; k=(t>at-back)&(t<=at); o[k]=f[k]; b=back*.8; v=np.clip((t-at)/b,0,1); f=at+b*(v+(sharp-1)*v*(1-v)**2); k=(t>at)&(t<at+b); o[k]=f[k]
    return np.clip(o,0,T)
def at_time(x,o,fps): i=np.clip(o*fps,0,len(x)-1.0001); a=i.astype(int); k=(i-a).reshape((len(o),)+(1,)*(x.ndim-1)); return x[a]*(1-k)+x[a+1]*k
def lively(p,m,slow,how=1.,gain=1.,most=14.,hits=(),sharp=1.7,floor=None,holds=False,shocks=(),breath=1.,arms=1.,feet=True):
    q=sgn(np.array(m['q'],float)); hip=m['hip'].copy(); n=len(q); loop=bool(m['loop']); fps=p.fps; k=p.key; par=[r[0] for r in p.rest]
    if n<4: return
    if hits: o=warp(np.arange(n)/fps,hits,(n-1)/fps,sharp); q=nrm(at_time(sgn(q),o,fps)); hip=at_time(hip,o,fps); m['goes']=at_time(m['goes'],o,fps)
    G0,P0=fk(p,q,hip); G0=np.stack([sgn(G0[:,i]) for i in range(p.nb)],1); t=np.arange(n)/fps; T=max(m['ends'],1e-3)
    # breath and weight, whole rounds in a loop
    base=3.6*slow**.5; c=max(1,round(T/base)) if loop else T/base; ph=2*np.pi*c*t/T; env=np.ones(n) if loop else smooth(t,0,.4*slow)*(1-smooth(t,T-.45*slow,T)); amp=breath*env
    spine=[]; b=k[CHEST]
    while b!=k[HIPS]: spine.insert(0,b); b=par[b]
    X,Y,Z=np.eye(3); W=G0.copy(); H=hip.copy()
    if gain!=1:
        for b in [k[HIPS]]+spine:
            g=sgn(G0[:,b]); mean=nrm(g[:-1].mean(0)) if loop else g[0]; W[:,b]=grow(g,mean,1+(gain-1)*(1 if b!=k[HIPS] else .7),most)
        c0=hip[:-1].mean(0) if loop else hip[0]; e=hip-c0; e[:,1]=np.where(e[:,1]<0,e[:,1]*(1+(gain-1)*.6),e[:,1]*(1+(gain-1)*(.8 if loop else .2))); e[:,0]*=gain; H=c0+e
    lift=np.radians(1.6)*np.sin(ph)*amp; roll=np.radians(1.1)*np.sin(ph/(2 if not loop or c%2==0 else 1)+.7)*amp
    tall=np.linalg.norm(P0[0,k[HEAD]]-P0[0,k[LFOOT]])
    H[:,1]+=tall*.0035*np.sin(ph-.5)*amp; H[:,0]+=tall*.004*np.sin(ph/(2 if not loop or c%2==0 else 1))*amp
    ex=[np.zeros((n,3)) for _ in range(3)]                            # turns on top: back, shoulders, head (about x, y, z, radians)
    ex[0][:,0]-=lift; ex[0][:,2]+=roll; ex[1][:,0]-=lift*.6; ex[2][:,0]+=lift*.8; ex[2][:,2]-=roll*.7
    for at,g in shocks:                                              # a blow into the ground runs up through him
        s=t-at; o=np.where(s>0,np.exp(-np.maximum(s,0)*4.2/slow)*np.sin(np.maximum(s,0)*2*np.pi*3.1/slow**.6),0)*g; H[:,1]-=tall*.012*o; ex[0][:,0]+=np.radians(4.5)*o; ex[2][:,0]+=np.radians(6)*shift(o[:,None],2*slow,False)[:,0]; ex[1][:,2]+=np.radians(2)*o
    def turned(G,e): a=np.linalg.norm(e,axis=1); return qm(axq(np.where(a[:,None]>1e-9,e,[1,0,0]),a),G)
    d=.016*slow*how*fps                                              # how much later each next part is, in frames
    parts=[(k[HIPS],-3.2,2.6,.8,None)]+[(b,-2.4+.8*i,2.8,.7,0) for i,b in enumerate(spine)]+[(k[NECK],.3,2.6,.62,2),(k[HEAD],1.2,2.4,.58,2)]
    clav=[par[k[LARM+s]] for s in(0,1)]
    for s in(0,1): parts+=[(clav[s],-.6,3.2,.66,1),(k[LARM+s],.0,3.6,.68,1),(k[LFORE+s],.7,3.8,.64,1),(k[LHAND+s],1.7,3.4,.52,1)]
    new={}
    for b,late,f,z,e in parts:
        if b in new: continue
        g=W[:,b]
        if e is not None: g=turned(g,ex[e]*(1 if e else (spine.index(b)+1)/len(spine)))
        a=arms if b in(k[LARM],k[RARM],k[LFORE],k[RFORE],k[LHAND],k[RHAND]) else 1.
        g=sgn(g); s_=nrm(spring(shift(g,late*d,loop),f/slow**.55,z,fps,loop)); new[b]=nrm(g*(1-a)+s_*a*np.sign((g*s_).sum(-1,keepdims=True)))
    hs=spring(shift(H,-3.2*d*.6,loop),3.2/slow**.55,.85,fps,loop)
    if not loop:                                                     # it starts and ends exactly as before, so everything joins
        e=np.minimum(smooth(t,0,.16*slow),1-smooth(t,T-.30*slow,T))
        for b in new: r=G0[:,b]; new[b]=nrm(r*(1-e[:,None])+new[b]*e[:,None]*np.sign((r*new[b]).sum(-1,keepdims=True)))
        hs=hip*(1-e[:,None])+hs*e[:,None]
    G=np.zeros_like(G0); P=np.zeros_like(P0); L=q.copy()
    def lay(over={}):
        for i,r in enumerate(p.rest):
            if r[0]<0: G[:,i]=over.get(i,new.get(i,q[:,i])); P[:,i]=hs
            else: G[:,i]=over[i] if i in over else new[i] if i in new else qm(G[:,r[0]],q[:,i]); P[:,i]=P[:,r[0]]+rot(G[:,r[0]],np.tile(r[1:4],(n,1)))
    lay(); over={}
    if feet:
        for s in(0,1):
            a,b,c=k[LUP+s],k[LLEG+s],k[LFOOT+s]
            # first the leg as it was, so that the knee looks where it did
            G[:,a],G[:,b]=G0[:,a],G0[:,b]; P[:,b]=P[:,a]+rot(G[:,a],np.tile(p.rest[b][1:4],(n,1))); P[:,c]=P[:,b]+rot(G[:,b],np.tile(p.rest[c][1:4],(n,1)))
            over[a],over[b]=ik(p,G,P,a,b,c,P0[:,c],np.ones(n)); over[c]=G0[:,c]
        lay(over)
    lowest=P0[:,[k[LHAND],k[RHAND]],1]; fl=floor if floor is not None else tall*.05
    for s in(0,1):
        w=np.ones(n) if holds else 1-smooth(lowest[:,s],fl,fl*2.2)
        if w.max()<=0: continue
        a,b,c=k[LARM+s],k[LFORE+s],k[LHAND+s]; ga,gb=ik(p,G,P,a,b,c,P0[:,c],w); over[a]=ga; over[b]=gb; g=new[c]; over[c]=nrm(g*(1-w[:,None])+G0[:,c]*w[:,None]*np.sign((g*G0[:,c]).sum(-1,keepdims=True)))
    lay(over)
    for i in range(p.nb): L[:,i]=G[:,i] if par[i]<0 else qm(con(G[:,par[i]]),G[:,i])
    # the fingers: late, and they close and open a little with everything he does
    kids=lambda h:[i for i in range(p.nb) if par[i]==h or(par[i]>=0 and par[par[i]]==h)]
    for s in(0,1):
        for i in kids(k[LHAND+s]):
            if i in(over.keys()|new.keys()): continue
            L[:,i]=nrm(shift(sgn(q[:,i]),2.4*d,loop))
    if not loop: L[-1]=q[-1]; L[0]=q[0]; hs[0]=hip[0]; hs[-1]=hip[-1]
    L=nrm(sgn(L));
    if loop: L[-1]=L[0]*np.sign((L[0]*L[-2]).sum(-1,keepdims=True)); hs[-1]=hs[0]
    m['q']=L; m['hip']=hs
# slow: how heavy (1 = 20 metres). For each move: s = where something hits the ground, x = as it is (somebody lies there, or it is made for one place)
WHO=dict(
  eren=(1.05,{0:dict(breath=1.3),1:dict(gain=1.8,breath=1.4),2:dict(gain=1.15,most=8),3:dict(gain=1.35,most=9),4:dict(gain=1.3),5:dict(gain=1.35,hits=[(.84,.42)]),6:dict(gain=1.15),7:dict(gain=1.15),9:dict(gain=1.25,shocks=[(1.0,1.)]),8:dict(gain=1.15,shocks=[(2.15,1.)]),
    10:dict(gain=1.2),11:dict(gain=1.2),14:dict(gain=1.45,hits=[(.38,.2),(.88,.24),(1.38,.24)]),15:dict(gain=1.35,hits=[(.7,.32)]),16:dict(gain=1.3,shocks=[(1.45,.7)]),17:dict(gain=1.15,floor=2.2,hits=[(1.1,.3)],shocks=[(1.12,1.4)]),12:dict(how=.7,shocks=[(1.6,.5),(2.45,1.)]),13:dict(how=.6,shocks=[(2.5,.8)]),18:dict(how=.7,shocks=[(1.15,1.)]),19:dict(gain=1.35,hits=[(2.45,.3)],shocks=[(2.6,.9)]),20:dict(gain=1.3),21:dict(gain=1.3),22:dict(gain=1.3),23:dict(gain=1.2,hits=[(.62,.16),(.94,.15),(1.24,.14),(1.52,.13),(1.78,.12),(2.42,.24)],shocks=[(2.44,1.6)]),24:dict(gain=1.15,hits=[(1.26,.3)],shocks=[(1.28,1.8)],floor=2.2),25:dict(gain=1.15,hits=[(.64,.26)]),26:dict(gain=1.1,hits=[(.64,.3),(1.24,.24)]),27:dict(gain=1.15,hits=[(1.8,.26)])}),
  bert=(2.6,{0:dict(breath=1.5),3:dict(gain=1.12,hits=[(1.88,.65)],shocks=[(1.92,1.3)]),4:dict(gain=1.12,hits=[(1.88,.65)],shocks=[(1.92,1.3)]),5:dict(gain=1.08,hits=[(1.75,.45)]),6:dict(gain=1.08,hits=[(1.75,.45)]),7:dict(gain=1.4,hits=[(1.45,.42)]),8:dict(gain=1.4,hits=[(1.38,.34)],shocks=[(1.4,1.2)]),9:dict(gain=1.2),13:dict(gain=1.25),14:dict(gain=1.12,hits=[(3.6,.35)]),
    18:dict(gain=1.35,hits=[(1.36,.4)]),19:dict(gain=1.2,hits=[(1.95,.5)]),15:dict(how=.6,shocks=[(1.55,.8)]),16:dict(x=1),11:dict(how=.3),1:dict(gain=1.35,most=8,how=.7,breath=0),2:dict(gain=1.3,how=.7,breath=.4),20:dict(gain=1.1,hits=[(2.0,.65)],shocks=[(2.04,1.6)]),21:dict(gain=1.2,hits=[(1.25,.34),(2.6,.34),(3.95,.34)],shocks=[(1.27,1.2),(2.62,1.2),(3.97,1.6)]),22:dict(gain=1.2,hits=[(1.62,.4)],shocks=[(1.64,.5)])}),
  porco=(.6,{0:dict(breath=1.3,floor=.95),1:dict(gain=1.3,breath=1.5,floor=.95),2:dict(gain=1.15,breath=0,floor=1.0),3:dict(gain=1.08,breath=0,how=.7,floor=1.0),4:dict(holds=True,how=.4,breath=1.4),5:dict(holds=True,how=.4),9:dict(gain=1.3,floor=.95,hits=[(.42,.24)]),10:dict(gain=1.4,floor=.95,hits=[(.45,.26)]),11:dict(gain=1.4,floor=.95,hits=[(.45,.26)]),
    12:dict(gain=1.35,floor=.95,hits=[(.5,.14),(.78,.14),(1.06,.14),(1.34,.14),(1.84,.24)]),14:dict(gain=1.25,floor=.95),16:dict(x=1),15:dict(how=.5),8:dict(floor=.95,shocks=[(.12,1.)]),13:dict(how=.5,floor=.95,shocks=[(.36,1.),(.78,.5)]),17:dict(floor=.95),18:dict(feet=False,floor=-9),19:dict(feet=False,floor=-9),20:dict(feet=False,floor=-9)}),
  falco=(.7,{0:dict(breath=1.3),1:dict(gain=1.3,breath=1.4),16:dict(x=1),15:dict(how=.5),2:dict(gain=1.3,breath=0),3:dict(gain=1.25,how=.7,breath=0,feet=False,floor=-9),4:dict(gain=1.4,feet=False,floor=-9),5:dict(feet=False,floor=-9,how=.7),6:dict(floor=-9),7:dict(shocks=[(.8,.8)],floor=-9),8:dict(feet=False,floor=-9,breath=3.),9:dict(gain=1.2,feet=False,floor=-9),10:dict(gain=1.2),11:dict(gain=1.2),12:dict(gain=1.4,hits=[(.46,.26),(.95,.24)]),13:dict(gain=1.4,hits=[(.46,.26)]),14:dict(x=1)}))
def run(p,who):
    slow,own=WHO[who]
    for i,m in enumerate(p.moves):
        o=dict(own.get(i,{}));
        if o.pop('x',0): continue
        lively(p,m,slow,**o)
if __name__=='__main__':
    who=sys.argv[1]
    for a,b in zip(sys.argv[2::2],sys.argv[3::2]):
        p=ErenPak(a); run(p,who); print(who,len(p.moves),'moves',p.write(b)//1024,'KB')
