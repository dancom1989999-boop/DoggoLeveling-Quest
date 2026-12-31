# Skeleton of ours (49 bones, rest turn none) on the joint places of the file; weights: the file's own, joined to our bones, softened, with jaw and twist bones added.
import sys;sys.dont_write_bytecode=True
import numpy as np
from src import load
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
sst=lambda x,a,b:(lambda k:k*k*(3-2*k))(np.clip((np.asarray(x,float)-a)/(b-a),0,1))
SRC,SJ=load();J=[];PAR=[];NAME=[]
def bone(n,p,at): NAME.append(n);PAR.append(NAME.index(p) if p else -1);J.append(np.array(at,float))
def two(n,p,at):
    for S,s in(('L',1),('R',-1)): bone(S+n,(S+p) if (S+p) in NAME else p,np.array(at,float)*[s,1,1])
F=lambda k:SJ[[x for x in SJ if x.startswith(k)][0]]
for n,p,k in(('Hips','','pelvis'),('Spine','Hips','spine_01'),('Spine1','Spine','spine_02'),('Chest','Spine1','spine_03'),('Neck','Chest','neck'),('Head','Neck','head_')): bone(n,p,F(k)*[0,1,1])
for n,p,k in(('Clav','Chest','clavicle_l'),('Arm','Clav','upperarm_l'),('Fore','Arm','lowerarm_l'),('Hand','Fore','hand_l'),('UpLeg','Hips','thigh_l'),('Leg','UpLeg','calf_l'),('Foot','Leg','foot_l'),('Toe','Foot','ball_l')): two(n,p,F(k))
HINGE=np.array([0,54.85,-.15]);bone('Jaw','Head',HINGE)
lp=lambda a,b,k:F(a)+(F(b)-F(a))*k
two('ArmTwist','Arm',lp('upperarm_l','lowerarm_l',.55));two('ForeTwist','Fore',lp('lowerarm_l','hand_l',.62));two('LegTwist','UpLeg',lp('thigh_l','calf_l',.45))
FG='Thumb Index Middle Ring Pinky'.split()
for k in FG: two(k+'1','Hand',F(k.lower()+'_01_l'));two(k+'2',k+'1',F(k.lower()+'_02_l'))
J=np.array(J);PAR=np.array(PAR);B={n:k for k,n in enumerate(NAME)};N=len(NAME)
# longer arms: the upper arm and the forearm grow along themselves, the hands keep their size (shape.pkl grows the same way, longer.py)
LONG=1.24;J0=J.copy()
def longer(p,share=None):
    """Where a point of him goes. share: how much of it hangs on that arm."""
    p=np.array(p,float);o=np.zeros_like(p)
    for i,S in enumerate('LR'):
        a,b,c=(J0[B[S+x]] for x in('Arm','Fore','Hand'))
        for q,r in((a,b),(b,c)): d=r-q;t=np.clip((p-q)@d/(d@d),0,1);o+=((LONG-1)*t*(1 if share is None else share[:,i]))[:,None]*d
    return p+o
for S in 'LR':
    I=[B[S+x] for x in('Fore','Hand','ArmTwist','ForeTwist')]+[B[S+k+n] for k in FG for n in '12'];J[I]=longer(J0[I],np.array([[S=='L',S=='R']]*len(I),float))
KEYN='Hips Head LArm RArm LFore RFore LHand RHand LUpLeg RUpLeg LLeg RLeg LFoot RFoot Chest Neck'.split()
MAP=dict(pelvis='Hips',spine_01='Spine',spine_02='Spine1',spine_03='Chest',neck='Neck',head='Head',clavicle='Clav',upperarm='Arm',lowerarm='Fore',hand='Hand',thigh='UpLeg',calf='Leg',foot='Foot',ball='Toe')
def ours(n):
    if n.startswith('lowerarm_twist'): k='Fore'
    elif n.split('_')[0].capitalize() in FG: k=n.split('_')[0].capitalize()+('1' if '_01_' in n else '2')
    else: k=next((v for a,v in MAP.items() if n.startswith(a+'_')),'Hips')
    s='L' if '_l_' in n else 'R' if '_r_' in n else '';return B[k if k in B else s+k] if k in B or s else 0
def isl(m):
    _,w=np.unique(np.c_[np.round(m['v']*1e3),np.round(m['uv']*4096)].astype(int),axis=0,return_inverse=True);q=w.ravel()[m['t']];return connected_components(coo_matrix((np.ones(len(q)*2),(np.r_[q[:,0],q[:,1]],np.r_[q[:,1],q[:,2]])),(w.max()+1,)*2),False)[1][q[:,0]]
def edges(t): return np.unique(np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1),axis=0)
def jawshare(p,neckfade=True):
    a=np.degrees(np.arctan2(HINGE[1]-p[:,1],np.maximum(p[:,2]-HINGE[2],.02)));w=2.4+13*sst(abs(p[:,0]),1.0,1.8);j=sst(a,15.6-w,15.6+w)*sst(p[:,2],-.05,.75)
    return j*(sst(p[:,1]+.55*np.clip(p[:,2]-1.6,0,1),52.5,53.25) if neckfade else 1)
def base():
    """All corners of the file in one list: v n uv(from the top) t mat W pid(place) isl."""
    o=0;V=[];Nn=[];U=[];T=[];MT=[];W=[];I=[];k0=0
    for i,m in enumerate(SRC):
        w=np.zeros((len(m['v']),N));[np.add.at(w,(slice(None),ours(n)),m['W'][:,k]) for k,n in enumerate(SJ)];c=isl(m);V.append(m['v']);Nn.append(m['n']);U.append(m['uv']);T.append(m['t']+o);MT.append(np.full(len(m['t']),i));W.append(w);I.append(c+k0);k0+=c.max()+1;o+=len(w)
    v,n,u,t,mt,W,I=[np.concatenate(x) for x in(V,Nn,U,T,MT,W,I)]
    _,f,pid=np.unique(np.round(v*200).astype(int),axis=0,return_index=True,return_inverse=True);pid=pid.ravel();v=v[f][pid]
    t0=t;q=pid[t];ok=(q[:,0]!=q[:,1])&(q[:,1]!=q[:,2])&(q[:,0]!=q[:,2]);t,mt,I=t[ok],mt[ok],I[ok]
    P=v[f];w=np.zeros((len(f),N));np.add.at(w,pid,W);w/=w.sum(1,keepdims=True);E=edges(pid[t]);A=coo_matrix((np.ones(len(E)*2),(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(len(f),)*2).tocsr();d=np.maximum(np.asarray(A.sum(1)).ravel(),1)
    big=1-sst(-P[:,1],-36.5,-35.)*(abs(P[:,0])>12)          # hands and feet stay as they are
    big*=sst(P[:,1],2.5,5)
    for _ in range(3): w=w*(1-.5*big[:,None])+(A@w)/d[:,None]*.5*big[:,None]
    W=w[pid];ci=np.zeros(len(v),int);ci[t]=I[:,None]
    # head: which piece goes with the jaw
    hd=np.zeros(len(v),bool);hd[t[mt==0]]=True;js=jawshare(v)*hd
    for c in np.unique(I[mt==0]):
        s=np.unique(t[I==c]);x=v[s];u_=u[s].mean(0)
        if len(s)>400 or .16<u_[0]<.36 and u_[1]<.3: js[s]=jawshare(v[s],len(s)>400);continue            # skin, mouth pocket
        if u_[1]>.84: js[s]=float(u_[0]<.48);W[s]=0;W[s,B['Head']]=1                                      # rows of teeth
        elif abs(x[:,0].mean())<.2 and x[:,1].max()<55: js[s]=1.;W[s]=0;W[s,B['Head']]=1                    # tongue
        elif x[:,1].min()>56: js[s]=0;W[s]=0;W[s,B['Head']]=1                                              # eyes
    W=W*(1-js[:,None]);W[:,B['Jaw']]+=js
    for S in 'LR':
        for a,b,tw,top in((S+'Arm',S+'Fore',S+'ArmTwist',0),(S+'Fore',S+'Hand',S+'ForeTwist',1),(S+'UpLeg',S+'Leg',S+'LegTwist',0)):
            A0,C=J[B[a]],J[B[b]];d=C-A0;x=np.clip((v-A0)@d/(d@d),0,1);k=(sst(x,.15,1) if top else 1-sst(x,0,.85))*.96;m=W[:,B[a]]*k;W[:,B[tw]]+=m;W[:,B[a]]-=m
    W/=W.sum(1,keepdims=True);return dict(v=v,n=n,uv=u,t=t,mt=mt,I=I,W=W,pid=pid)
