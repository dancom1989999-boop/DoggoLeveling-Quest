# Writes bert_pc.pak and bert_q.pak (ERN1) and fits the touch capsules to the skin.
import sys,struct,pickle;sys.path.insert(0,'/root/x/quest/tools');sys.dont_write_bytecode=True
from moves import *;from rig import KEYN
S_=pickle.load(open('shape.pkl','rb'));V,T=S_['pc'];v=V['v'].astype(float);w=V['w']/255.;W=np.zeros((len(V),N));[np.add.at(W,(np.arange(len(V)),V['b'][:,k]),w[:,k]) for k in range(4)]
outer=np.ones(len(V),bool);outer[T[1]]=~((abs(v[T[1],0])<1.9)&(v[T[1],1]<55.6)&(v[T[1],1]>52.8)&(v[T[1],2]<2.3)&(v[T[1],2]>-1.5));caps=[];names=[];FIT=[]
Q=lambda n:J[B[n]]
def cap(bone,near,f0,f1,limb,q=55,split=None,r=None,ab=None,what=''):
    """A capsule along the middle of the skin that hangs on 'near'; f0,f1: from where to where."""
    s=(W[:,[B[x] for x in near]].sum(1)>.55)&outer
    if split is not None: s&=split(v)
    p=v[s];a,b=ab or (Q(near[0]),Q(near[1]));a,b=np.array(a,float),np.array(b,float);d=(b-a)/np.linalg.norm(b-a)
    if ab is None:                                       # its axis: the middle of the skin at both ends
        t=(p-a)@d;L=np.linalg.norm(b-a);ends_=[]
        for f in(f0,f1): k=abs(t/L-f)<.16;c=(p[k].min(0)+p[k].max(0))/2;ends_.append(c+d*((f*L)-(c-a)@d))
        a,b=ends_
    dd=b-a;l=np.linalg.norm(dd);t=(p-a)@dd/l**2;k=(t>-.02)&(t<1.02) if l>.1 else np.ones(len(p),bool);dist=np.linalg.norm(p-a-np.clip(t,0,1)[:,None]*dd,axis=1);R=r or float(np.percentile(dist[k],q));e=dist[k]-R;FIT.append(np.percentile(abs(e),[50,90]));o=J[B[bone]];caps.append((B[bone],*(a-o),*(b-o),R,limb));names.append((bone,what,round(R,2),limb))
for s,L in(('L',0),('R',1)): cap(s+'Foot',(s+'Leg',s+'Foot'),.86,1.,L,what='ankle',split=lambda p:p[:,1]<5.5,ab=(Q(s+'Foot')+[0,2.6,.35],Q(s+'Foot')+[0,.1,-.1]),r=1.45)
for s,L in(('L',0),('R',1)): g=-1 if s=='L' else 1;cap(s+'Foot',(s+'Foot',s+'Toe'),0,1,L,what='foot',ab=((g*5.1,1.25,-1.4),(g*6.2,.95,3.4)),r=1.35);cap(s+'Leg',(s+'Leg',s+'Foot'),.12,.42,-1,what='calf');cap(s+'Leg',(s+'Leg',s+'Foot'),.45,.78,L,what='shin');cap(s+'UpLeg',(s+'UpLeg',s+'Leg',s+'LegTwist'),.22,.5,-1,what='thigh, upper');cap(s+'UpLeg',(s+'UpLeg',s+'Leg',s+'LegTwist'),.55,.95,-1,what='thigh, lower')
k=np.where((abs(v[:,0])<.35)&(abs(v[:,1]-52.3)<.35)&(v[:,2]<-1))[0];nape=v[k].mean(0)*[0,1,1];cap('Neck',('Neck','Chest'),0,1,2,what='nape',ab=(nape+[0,.55,1.5],nape+[0,-.75,1.42]),r=1.6)
for s,A in(('L',3),('R',4)):
    g=-1 if s=='L' else 1;al=(s+'Arm',s+'Fore',s+'ArmTwist',s+'Clav');cap(s+'Arm',al,-.02,.28,A,what='shoulder',q=32);cap(s+'Arm',al,.42,.9,A,what='upper arm');fl=(s+'Fore',s+'Hand',s+'ForeTwist');cap(s+'Fore',fl,.08,.42,A,what='forearm, upper');cap(s+'Fore',fl,.5,.95,A,what='forearm, lower');h,m1=Q(s+'Hand'),Q(s+'Middle1');cap(s+'Hand',(s+'Hand',s+'Index1',s+'Pinky1'),0,1,A,what='palm',ab=(h*.72+m1*.28,(Q(s+'Index1')+Q(s+'Pinky1'))/2),r=1.35);cap(s+'Middle1',(s+'Middle1',s+'Ring1'),0,1,A,what='fingers',ab=((m1+Q(s+'Ring1'))/2,m1*.15+Q(s+'Middle2')*.85+[g*.1,-1.3,.3]),r=.95)
cap('Head',('Head',),0,1,-1,what='skull',ab=((0,57.4,.4),(0,57.3,-1.0)),r=2.45);cap('Head',('Head','Jaw'),0,1,-1,what='face',ab=((0,56.2,.7),(0,54.6,.9)),r=1.9)
cap('Neck',('Neck','Chest'),0,1,-1,what='throat',ab=((0,53.4,-.2),(0,51.2,-.5)),r=1.65)
def slab(bone,near,y0,y1,x,what):
    s=(W[:,[B[n] for n in near]].sum(1)>.5)&(v[:,1]>y0-1)&(v[:,1]<y1+1);p=v[s];c=p[(abs(p[:,0])<x+1.6)&(abs(p[:,0])>.6)][:,2];mid=np.median(c);zb,zf=np.median(c[c<c.min()+.35*np.ptp(c)]),np.median(c[c>c.max()-.35*np.ptp(c)]);R=(zf-zb)/2+(.4 if what=='chest' else 0)
    for g in(-1,1): cap(bone,near,0,1,-1,what=what,ab=((g*x,y0,(zf+zb)/2),(g*x,y1,(zf+zb)/2)),r=R)
slab('Chest',('Chest','LClav','RClav'),42.8,45.6,2.2,'chest');slab('Spine1',('Spine1',),38.5,41.8,1.9,'waist');slab('Hips',('Hips','Spine'),32.0,35.6,2.0,'hips')
def write(M,mesh,path):
    V,T=S_[mesh];o=[b'ERN1',struct.pack('<i',N)]
    for i in range(N): p=PAR[i];o.append(struct.pack('<i7f',p,*(J[i]-(J[p] if p>=0 else 0)),0,0,0,1))
    o.append(struct.pack('<16i',*[B[k] for k in KEYN]));o.append(struct.pack('<i',len(caps)));o+=[struct.pack('<i7fi',*c) for c in caps];o.append(struct.pack('<3f',*(nape-J[B['Neck']])));o.append(struct.pack('<2i',len(M),30))
    for k in ORDER:
        m=M[k];n=len(m['q']);o.append(struct.pack('<ifi',n,(n-1)/30,m['loop']))
        for i in range(n): o.append(struct.pack('<5f',*m['hip'][i],*m['goes'][i])+np.clip(np.round(m['q'][i]*32767),-32767,32767).astype('<i2').tobytes())
    o+=[struct.pack('<i',len(V)),V.tobytes()]
    for i in range(N): o.append(np.c_[np.eye(3),-J[i]].astype('<f4').tobytes())
    for t in T: o.append(struct.pack('<i',t.size)+t.astype('<u2').tobytes()+(b'\0\0' if t.size%2 else b''))
    d=b''.join(o);open(path,'wb').write(d);print(path,len(d)//1024,'KB')
if __name__=='__main__':
    M=all_moves();pickle.dump(M,open('mv.pkl','wb'));write(M,'pc','out/bert_pc.pak');write(M,'q','out/bert_q.pak')
    from erenpak import ErenPak
    for f in('pc','q'):
        p=ErenPak('out/bert_%s.pak'%f);x,_=p.skin(p.moves[3]['q'][60],p.moves[3]['hip'][60]);x0,_=skin(p.V,*fk(M['SLAM_L']['q'][60],M['SLAM_L']['hip'][60]));print(f,'bones',p.nb,'corners',p.nv,[len(t) for t in p.T],sum(map(len,p.T)),'moves',len(p.moves),'same as ours within',abs(x-x0).max().round(4),'weight sums',set(p.V['w'].astype(int).sum(1)),'nan',any(np.isnan(p.V[k]).any() for k in 'v n uv t'.split()),'height',p.V['v'][:,1].min().round(3),p.V['v'][:,1].max().round(3))
    print('nape',nape.round(2),'in Neck',(nape-J[B['Neck']]).round(3));[print(i,n,'off the skin: half within %.2f, 90%% within %.2f'%tuple(e)) for i,(n,e) in enumerate(zip(names,FIT))]
