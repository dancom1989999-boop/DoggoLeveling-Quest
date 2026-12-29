exec(open('/tmp/bb/better.py').read())
import pickle
LEVEL={'Body':2,'Head':2,'Hair':1,'Body:Mesh':2,'HeadnHands:Mesh':1,'WarhammerTitan':1,'Beast':1,'Left Arm':1,'Left Leg':1,'Right Arm':1,'Right Leg':1}
Q={}
if 1: # uvhair: this one has no picture of its own
    p=parts['Hair']; v=p['v']-p['v'].mean(0); a=np.arctan2(v[:,0],v[:,2])/(2*math.pi); y=(v[:,1]-v[:,1].min())/np.ptp(v[:,1]); p['uv']=np.stack([a*.98+.5,y*.96+.02],1)
for n,p in parts.items():
    q=Q[n]=rounder(p,LEVEL[n]); q['d']=np.zeros(len(q['v'])); q['dn']=np.zeros(len(q['v']))
    on=normals(q); c=q['v']; t=q['tri']; vol=np.einsum('ij,ij->i',c[t[:,0]],np.cross(c[t[:,1]],c[t[:,2]])).sum(); q['flip']=1 if vol>0 else -1
    q['ao']=shade(q,p['s'],1.6); print(n,len(p['v']),'->',len(c),'points',len(t),'triangles, flip',q['flip'],'ao %.2f'%q['ao'].mean(),flush=True)
pickle.dump((parts,Q),open('/tmp/bb/round.pkl','wb'))
