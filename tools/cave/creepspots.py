# Where the Anglers hang in Deep Caverns: on the ceiling of ways where a lantern looks right, never near a real station or a secret.   python3 creepspots.py <work folder of deep.py>     prints both lists
import numpy as np,pickle,sys
from scipy import ndimage as nd
O=sys.argv[1]; G=np.load(O+'/G.npy'); W=pickle.load(open(O+'/ways.pkl','rb')); S=3.2; LO=np.array([-588,-9-(G.shape[1]-80)*S,-351.]); at=lambda P: nd.map_coordinates(G,((P-LO)/S).T,order=1,mode='nearest'); rg=np.random.default_rng(66)
import json
far=[s['at'] for s in W['station']]+[s['at'] for s in W['secret']]+[s['mouth'] for s in W['secret']]; C=[]
for w in W['way']:
    if w['kind'] not in('way','dead','loop'): continue
    for i in range(16,len(w['p'])-16,3):
        p=w['p'][i]
        if p[1]>-150: continue
        y=np.arange(0,24,.1); col=p+np.array([0,1,0])*(1+y[:,None]); g=at(col); k=int(np.argmax(g>=0))
        if g[k]<0: continue
        dn=p+np.array([0,1,0])*(1-y[:,None]); h=at(dn); j=int(np.argmax(h>=0)); top=p[1]+1+y[k]; fl=p[1]+1-y[j]; H=top-fl
        if not 8.5<H<15 or min(np.linalg.norm(p-f) for f in far)<38: continue
        C.append((*(p[[0]]),top,p[2],H-2.9))
C=np.array(C); got=[]
for i in rg.permutation(len(C)):
    d=90 if C[i][1]>-420 else 60
    if all(np.linalg.norm(C[i][:3]-q[:3])>d for q in got): got.append(C[i])
    if len(got)==28: break
print(len(C),'places,',len(got),'taken'); print('CS',', '.join('new Vector4(%.1ff, %.1ff, %.1ff, %.1ff)'%tuple(q) for q in got)); print('C ',', '.join('{ %.1ff, %.1ff, %.1ff, %.1ff }'%tuple(q) for q in got))
