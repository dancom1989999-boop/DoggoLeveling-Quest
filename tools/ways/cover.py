import sys; from nav import *; from bake import *
import matplotlib; matplotlib.use('Agg'); from matplotlib.path import Path
def paint(n,V,S,K,cs=.5):
    "how many shapes lie over each square, and the kind"
    x0,x1,z0,z1=BOX[n.split('_')[0]]; nx,nz=int((x1-x0)/cs),int((z1-z0)/cs); c=np.zeros((nz,nx),np.uint8); kd=np.full((nz,nx),255,np.uint8)
    for s,k in zip(S,K):
        p=V[s][:,[0,2]]; a=np.maximum(((p.min(0)-[x0,z0])/cs).astype(int),0); b=((p.max(0)-[x0,z0])/cs).astype(int)+2
        X,Z=np.meshgrid(x0+(np.arange(a[0],min(b[0],nx))+.5)*cs,z0+(np.arange(a[1],min(b[1],nz))+.5)*cs)
        if not X.size: continue
        q=np.roll(p,-1,0); pos=np.ones(X.shape,bool); neg=pos.copy()
        for u,w in zip(p,q): d=(w[0]-u[0])*(Z-u[1])-(w[1]-u[1])*(X-u[0]); pos&=d>=0; neg&=d<=0
        m=pos|neg; i=slice(a[1],a[1]+m.shape[0]),slice(a[0],a[0]+m.shape[1]); c[i]+=m; kd[i][m]=k
    return c,kd
if __name__=='__main__':
    for n in sys.argv[1:]:
        V,S,K=get(n); c,kd=paint(n,V,S,K); sol,d,_=truth(n); 
        print(n,'covered m2',(c>0).sum()*CS*CS,'twice',(c>1).sum()*CS*CS,'on solid',((c>0)&sol).sum()*CS*CS,'least distance to a wall: narrow %.2f wide %.2f'%(d[kd==1].min() if (kd==1).any() else 0,d[kd==0].min()),'1%% %.2f %.2f'%(np.percentile(d[kd==1],1),np.percentile(d[kd==0],1)))
