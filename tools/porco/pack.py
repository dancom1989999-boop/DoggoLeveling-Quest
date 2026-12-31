# Writes porco_pc.pak and porco_q.pak (ERN1, the same as eren.pak) and the numbers for the notes.
import sys,struct,pickle;sys.path.insert(0,'/root/x/quest/tools');sys.dont_write_bytecode=True
from moves import *;from check import SP
S_=pickle.load(open('shape.pkl','rb'));V,T=S_['pc'];v=V['v'].astype(float);w=V['w']/255.;hairs_=np.zeros(len(V),bool);hairs_[np.unique(T[2])]=True
W=np.zeros((len(V),N));[np.add.at(W,(np.arange(len(V)),V['b'][:,k]),w[:,k]) for k in range(4)]
caps=[];names=[]
def cap(bone,a,b,limb,near,q=60,r=None,hair=False):
    a,b=np.array(a,float),np.array(b,float);d=b-a;l=np.linalg.norm(d);s=W[:,[B[x] for x in near]].sum(1)>.6;s&=hairs_==hair;p=v[s];t=np.clip((p-a)@d/l**2,0,1);R=r or float(np.percentile(np.linalg.norm(p-a-t[:,None]*d,axis=1),q));o=J[B[bone]];caps.append((B[bone],*(a-o),*(b-o),R,limb));names.append((bone,round(R,2),limb))
Q=lambda n:J[B[n]]
for s,L,A in(('L',0,3),('R',1,4)): cap(s+'Foot',Q(s+'Foot')+[0,-.25,-.05],Q(s+'Toe')+[0,.05,.25],L,(s+'Foot',s+'Toe'),70);cap(s+'Leg',Q(s+'Leg'),Q(s+'Foot'),L,(s+'Leg',));cap(s+'UpLeg',Q(s+'UpLeg')+[0,-.25,0],Q(s+'Leg'),L,(s+'UpLeg',s+'LegTwist'))
for s,L,A in(('L',0,3),('R',1,4)): g=-1 if s=='L' else 1;cap(s+'Arm',Q(s+'Arm'),Q(s+'Fore'),A,(s+'Arm',s+'ArmTwist'));cap(s+'Fore',Q(s+'Fore'),Q(s+'Hand'),A,(s+'Fore',s+'ForeTwist'));cap(s+'Hand',Q(s+'Hand')+[g*.15,0,.05],Q(s+'Middle2')+[g*.55,-.02,.02],A,(s+'Hand',),r=.36)
cap('Head',[0,9.35,.30],[0,9.05,.36],5,('Head',),r=.46);cap('Jaw',[-.12,8.62,.40],[.12,8.62,.40],5,('Jaw',),r=.26)
cap('Neck',[-.12,8.42,-.42],[.12,8.42,-.42],2,('Neck',),r=.36);cap('Head',[0,9.45,-.35],[0,9.1,-.45],-1,('Head',),r=.62)
cap('Chest',[-.35,7.65,-.05],[.35,7.65,-.05],-1,('Chest',),r=.72);cap('Spine1',[0,7.05,.0],[0,6.55,.05],-1,('Spine1',),r=.66);cap('Hips',[-.28,5.55,-.05],[.28,5.55,-.05],-1,('Hips',),r=.62)
b=(np.abs(v[:,0])<.12)&(np.abs(v[:,1]-8.42)<.10)&~hairs_&(W[:,B['Head']]+W[:,B['Neck']]+W[:,B['Chest']]>.6);k=np.where(b)[0];nape=v[k[v[k,2].argmin()]]*[0,1,1]
def write(MV,mesh,path):
    V,T=S_[mesh];o=[b'ERN1',struct.pack('<i',N)]
    for i in range(N): p=PAR[i];o.append(struct.pack('<i7f',p,*(J[i]-(J[p] if p>=0 else 0)),0,0,0,1))
    from rig import KEYN;o.append(struct.pack('<16i',*[B[k] for k in KEYN]));o.append(struct.pack('<i',len(caps)));o+=[struct.pack('<i7fi',*c) for c in caps];o.append(struct.pack('<3f',*(nape-J[B['Neck']])));o.append(struct.pack('<2i',len(MV),30))
    for k in ORDER:
        m=MV[k];n=len(m['q']);o.append(struct.pack('<ifi',n,(n-1)/30,m['loop']))
        for i in range(n): o.append(struct.pack('<5f',*m['hip'][i],*m['goes'][i])+np.clip(np.round(m['q'][i]*32767),-32767,32767).astype('<i2').tobytes())
    o+=[struct.pack('<i',len(V)),V.tobytes()]
    for i in range(N): o.append(np.c_[np.eye(3),-J[i]].astype('<f4').tobytes())
    for t in T: o.append(struct.pack('<i',t.size)+t.astype('<u2').tobytes()+(b'\0\0' if t.size%2 else b''))
    d=b''.join(o);open(path,'wb').write(d);print(path,len(d)//1024,'KB')
if __name__=='__main__':
    MV=all_moves();write(MV,'pc','out/porco_pc.pak');write(MV,'q','out/porco_q.pak')
    from erenpak import ErenPak
    for f in('pc','q'):
        p=ErenPak('out/porco_%s.pak'%f);x,n=p.skin(p.moves[1]['q'][0],p.moves[1]['hip'][0]);x0,n0=skin(p.V,*fk(MV['GUARD']['q'][0],MV['GUARD']['hip'][0]));print(p.nb,p.nv,[len(t) for t in p.T],sum(len(t) for t in p.T),'moves',len(p.moves),'same as ours within',abs(x-x0).max().round(4),'weights sum',set(p.V['w'].astype(int).sum(1)),'bone max',p.V['b'].max(),'nan',np.isnan(p.V['v']).any()|np.isnan(p.V['t']).any())
        for t in p.T: c=np.cross(p.V['v'][t[:,1]]-p.V['v'][t[:,0]],p.V['v'][t[:,2]]-p.V['v'][t[:,0]]);print('   triangles face out',((c*p.V['n'][t].sum(1)).sum(1)>0).mean().round(3),end='')
        print()
    print('nape',nape,nape-J[B['Neck']],'height skull %.2f hair %.2f'%(v[~hairs_][:,1].max(),v[:,1].max()))
    for i,c in enumerate(caps): print(i,names[i])
    m=MV['STUNNED']
    for t in(1.5,4,8): G,P=fk(m['q'][int(t*30)],m['hip'][int(t*30)]);print('nape at',t,(P[B['Neck']]+rot(G[B['Neck']],nape-J[B['Neck']])).round(2))
    # how fast the ends of his limbs are, in the times of the blows
    for k in('BITE','CLAW_L','CLAW_R','FLURRY','POUNCE'):
        m=MV[k];q=np.array([[p+rot(g,np.array(c[1:4])*.5+np.array(c[4:7])*.5) if 0 else P[c[0]]+rot(G[c[0]],np.array(c[4:7])) for c in(caps[8],caps[11],caps[13])] for G,P in [fk(m['q'][i],m['hip'][i]) for i in range(len(m['q']))]])+np.array([[[0,0,g[1]]] for g in m['goes']]);print(k,[(nm,'reach z',q[:,j,2].max().round(1),'x',q[:,j,0].min().round(1),q[:,j,0].max().round(1)) for j,nm in enumerate(('LHand','RHand','Jaw'))])
