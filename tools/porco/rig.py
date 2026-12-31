# Our skeleton (all bones lie along the axes of the world in the T-pose) and our weights (heat weights from Blender on the closed skin, then our own shares).
import sys,os
from shape import *
J=[];PAR=[];NAME=[]
def bone(n,p,at): NAME.append(n);PAR.append(NAME.index(p) if p else -1);J.append(np.array(at,float));return len(J)-1
def two(n,p,at,pp=None):
    for S,s in(('L',-1),('R',1)): a=np.array(at,float)*[s,1,1];bone(S+n,(S+p) if (S+p) in NAME else p,a)
bone('Hips','', (0,5.45,-.05));bone('Spine','Hips',(0,6.0,-.02));bone('Spine1','Spine',(0,6.6,-.03));bone('Chest','Spine1',(0,7.2,-.12));bone('Neck','Chest',(0,8.28,-.15));bone('Head','Neck',(0,8.86,-.06))
two('Clav','Chest',(.24,8.02,-.02));two('Arm','Clav',(1.03,7.93,.03));two('Fore','Arm',(2.33,7.86,.09));two('Hand','Fore',WR)
two('UpLeg','Hips',(.56,5.2,-.02));two('Leg','UpLeg',(.66,KNEE1,.08));two('Foot','Leg',(.66,.60,-.02));two('Toe','Foot',(.76,.14,.80))
JAW=np.array([0,8.98,.04]);JAWP=HC+(JAW-HC)*HS;bone('Jaw','Head',JAWP)
NB=len(J)
lerp=lambda a,b,k:np.array(a)+(np.array(b)-np.array(a))*k
two('ArmTwist','Arm',lerp((1.03,7.93,.03),(2.33,7.86,.09),.55));two('ForeTwist','Fore',lerp((2.33,7.86,.09),WR,.62));two('LegTwist','UpLeg',lerp((.56,5.2,-.02),(.66,KNEE1,.08),.45))
FING=dict(Thumb=((4.14,7.76,.20),(4.42,7.56,.42),(4.89,7.22,.75)),Index=((4.55,7.90,.24),None,(5.65,7.94,.36)),Middle=((4.6,7.92,.13),None,(5.77,7.96,.13)),Ring=((4.58,7.90,.02),None,(5.65,7.93,-.11)),Pinky=((4.52,7.87,-.08),None,(5.47,7.89,-.29)))
for k,(a,b,c) in FING.items():
    a=wp(*a);b=wp(*b) if b else lerp(a,c,.52);two(k+'1','Hand',a);two(k+'2',k+'1',b);FING[k]=(a,b,np.array(c))
bone('HairTop','Head',(0,10.0,-.2));bone('HairBack','Head',(0,9.3,-.55));two('Hair','Head',(.5,9.3,-.2))
J=np.array(J);PAR=np.array(PAR);B={n:k for k,n in enumerate(NAME)}
KEYN='Hips Head LArm RArm LFore RFore LHand RHand LUpLeg RUpLeg LLeg RLeg LFoot RFoot Chest Neck'.split()
def tailof(n):
    m=dict(Hips='Spine',Spine='Spine1',Spine1='Chest',Chest='Neck',Neck='Head');s,r=n[0],n[1:]
    if n in m: return J[B[m[n]]]
    q=dict(Clav='Arm',Arm='Fore',Fore='Hand',UpLeg='Leg',Leg='Foot',Foot='Toe')
    if r in q: return J[B[s+q[r]]]
    sg=-1 if s=='L' else 1
    if r=='Hand': return J[B[s+'Middle1']]
    if r=='Toe': return J[B[n]]+[0,-.05,.45]
    if r[:-1] in FING: return J[B[s+r[:-1]+'2']] if r[-1]=='1' else FING[r[:-1]][2]*[sg,1,1]
def heat(P,t):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True);me=bpy.data.meshes.new('b');me.from_pydata(P.tolist(),[],t.tolist());o=bpy.data.objects.new('b',me);bpy.context.scene.collection.objects.link(o)
    ar=bpy.data.armatures.new('a');ao=bpy.data.objects.new('a',ar);bpy.context.scene.collection.objects.link(ao);bpy.context.view_layer.objects.active=ao;bpy.ops.object.mode_set(mode='EDIT')
    names=[n for n in NAME if n not in('Jaw','Head') and 'Twist' not in n and 'Hair' not in n]
    for n in names: b=ar.edit_bones.new(n);b.head=J[B[n]];b.tail=tailof(n)
    bpy.ops.object.mode_set(mode='OBJECT');o.select_set(True);ao.select_set(True);bpy.context.view_layer.objects.active=ao;print(bpy.ops.object.parent_set(type='ARMATURE_AUTO'))
    W=np.zeros((len(P),len(NAME)));g={x.index:B[x.name] for x in o.vertex_groups}
    for v in me.vertices:
        for e in v.groups: W[v.index,g[e.group]]=e.weight
    return W
def spread(W,E,times,mask=None):
    n=len(W);A=coo_matrix((np.ones(len(E)*2),(np.r_[E[:,0],E[:,1]],np.r_[E[:,1],E[:,0]])),(n,n)).tocsr();d=np.maximum(np.asarray(A.sum(1)).ravel(),1)
    for _ in range(times): N=W*.5+.5*(A@W)/d[:,None];W=N if mask is None else np.where(mask[:,None],N,W)
    return W
def edges(t): return np.unique(np.sort(np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]),1),axis=0)
def neckline(p):
    """How far up the neck a point lies: 0 where the neck starts, 1 where it is all head."""
    a=J[B['Neck']];b=J[B['Head']];d=b-a;l=np.linalg.norm(d);d=d/l;return (p-a)@d/l
def chin(p):
    """How much of the skin under the mask goes with the jaw."""
    q=p-JAWP; an=np.degrees(np.arctan2(q[:,1],np.maximum(q[:,2],1e-3)));return sst(-an,28,52)*sst(q[:,2],.02,.22)
def twists(W,p):
    for S in 'LR':
        for a,b,t,top in((S+'Arm',S+'Fore',S+'ArmTwist',0),(S+'Fore',S+'Hand',S+'ForeTwist',1),(S+'UpLeg',S+'Leg',S+'LegTwist',0)):
            A,C=J[B[a]],J[B[b]];d=C-A;l=np.linalg.norm(d);u=np.clip((p-A)@(d/l)/l,0,1);
            # near the root the bone itself holds back (twist bone undoes the turn); near the hand the twist bone brings it
            k=(sst(u,.15,1.0) if top else 1-sst(u,0,.85))*.96;m=W[:,B[a]]*k;W[:,B[t]]+=m;W[:,B[a]]-=m
    return W
def weights():
    f='heat.npz';M,m,v,P,t,i,ish,claw,info,lo=body();tb=t[~ish[t[:,0]]];use=np.unique(tb);new=np.full(len(P),-1);new[use]=np.arange(len(use));key=np.r_[J.ravel(),P[use[::50]].ravel()]
    if os.path.exists(f) and np.array_equal(np.load(f)['key'],key): W0=np.load(f)['W']
    else: W0=heat(P[use],new[tb]);np.savez(f,W=W0,key=key)
    W=np.zeros((len(P),len(NAME)));W[use]=W0;print('no weight:',(W[use].sum(1)<.01).sum())
    bad=(W.sum(1)<.01)&~ish
    if bad.any(): 
        from scipy.spatial import cKDTree;g=np.where(~bad&~ish)[0];W[bad]=W[g[cKDTree(P[g]).query(P[bad])[1]]]
    # claws are stiff
    for S in 'LR':
        for k in FING:
            tip=FING[k][2]*[-1 if S=='L' else 1,1,1];w=(claw>0)&(np.linalg.norm(P-tip,axis=1)<.62);W[w]=0;W[w,B[S+k+'2']]=1
        w=(claw>0)&(P[:,1]<1)&(P[:,0]*(-1 if S=='L' else 1)>0);W[w]=0;W[w,B[S+'Toe']]=1
    # neck and head
    u=neckline(P);h=sst(u,.35,1.15);top=(np.abs(P[:,0])<.75)&(P[:,1]>8.1)
    W[ish]=0;W[ish,B['Neck']]=1-h[ish];W[ish,B['Head']]=h[ish];j=chin(P)*ish;W[:,B['Jaw']]=W[:,B['Head']]*0+j;W[ish]*=np.where(np.arange(len(NAME))==B['Jaw'],1,(1-j[ish])[:,None])
    b=~ish&top;k=(h*sst(u,.1,.5))[b];n=W[b];n=n*(1-k)[:,None];n[:,B['Head']]+=k;W[b]=n
    W/=W.sum(1,keepdims=True);E=edges(t);soft=(claw<1);W=spread(W,E,6,soft)
    big=soft&(np.abs(P[:,0])<3.6)&(P[:,1]>.9);W=spread(W,E,22,big)      # shoulders and hips: softer
    W=twists(W,P);W/=W.sum(1,keepdims=True);return M,m,v,P,t,i,ish,claw,W
def top4(W):
    o=np.argsort(-W,1,kind='stable')[:,:4];w=np.take_along_axis(W,o,1);w[w<.004]=0;w/=w.sum(1,keepdims=True);q=np.round(w*255).astype(int);q[:,0]+=255-q.sum(1);return np.where(q>0,o,0),q
if __name__=='__main__':
    M,m,v,P,t,i,ish,claw,W=weights();print(len(NAME),list(enumerate(NAME)));print('chest-ish sums',{n:round(W[:,B[n]].sum()) for n in NAME})
