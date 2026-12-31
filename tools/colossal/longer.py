# shape.pkl with the longer arms of rig.py
import pickle,numpy as np
from rig import *
S=pickle.load(open('shape0.pkl','rb'))
for k in('pc','q'):
    V=S[k][0];W=np.zeros((len(V),N));[np.add.at(W,(np.arange(len(V)),V['b'][:,i]),V['w'][:,i]/255.) for i in range(4)]
    sh=np.stack([W[:,[B[s+x] for x in('Arm','ArmTwist','Fore','ForeTwist','Hand')]+[B[s+f+n] for f in FG for n in '12']].sum(1) for s in 'LR'],1);V=V.copy();V['v']=longer(V['v'],sh);S[k]=(V,*S[k][1:])
pickle.dump(S,open('shape.pkl','wb'))
