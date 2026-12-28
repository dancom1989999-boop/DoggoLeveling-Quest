# Does anything hang in the air? Every model is taken apart into pieces that touch; a piece must reach the ground or something that does.   python3 floats.py <camp.pkl | keep.pkl | fplaces.pkl> [model]
import pickle,sys,numpy as np
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
D=pickle.load(open(sys.argv[1],'rb')); M=D['M'] if isinstance(D,dict) else D[6]; bad=0; GAP=.07
for m in M:
    name,v,t=m[0],np.asarray(m[1],float),np.asarray(m[3]).reshape(-1,3)
    if name.startswith(('leaves','hill','knoll','o_','wood0','wood1','wood2','wood3')) or (len(sys.argv)>2 and name!=sys.argv[2]) or not len(t): continue
    _,w=np.unique(np.round(v*100).astype(int),axis=0,return_inverse=True); w=w.ravel(); T=w[t]; n=w.max()+1
    k,c=connected_components(coo_matrix((np.ones(len(T)*2),(np.concatenate([T[:,0],T[:,1]]),np.concatenate([T[:,1],T[:,2]]))),shape=(n,n)),directed=False); tc=c[T[:,0]]
    P=v[t]; e=np.maximum(np.linalg.norm(P[:,1]-P[:,0],axis=1),np.linalg.norm(P[:,2]-P[:,0],axis=1)); S=[];W=[]
    q_=np.ceil(e/.09).clip(1,60).astype(int)                      # points all over every triangle, 9 cm apart at most: long thin ones too
    for q in np.unique(q_):
        sel=q_==q; a=np.array([(i/q,j/q) for i in range(q+1) for j in range(q+1-i)]); p=P[sel]; pts=p[:,0,None]+(p[:,1]-p[:,0])[:,None]*a[None,:,0,None]+(p[:,2]-p[:,0])[:,None]*a[None,:,1,None]; S.append(pts.reshape(-1,3)); W.append(np.repeat(tc[sel],len(a)))
    S=np.concatenate(S); W=np.concatenate(W); low=np.full(k,1e9); np.minimum.at(low,W,S[:,1]); g=k; rows=[np.flatnonzero(low<.2)]; cols=[np.full((low<.2).sum(),g)]; base=k+1
    for sh in range(8):                                           # pieces that come into the same small cube touch: cubes of 10 cm, eight times, each half a cube further
        c_=np.floor(S/.1+np.array([(sh>>a&1)*.5 for a in range(3)])).astype(np.int64); u,inv=np.unique(c_,axis=0,return_inverse=True); e_=np.unique(np.stack([W,inv.ravel()],1),axis=0); rows.append(e_[:,0]); cols.append(e_[:,1]+base); base+=len(u)
    rows=np.concatenate(rows); cols=np.concatenate(cols); _,grp=connected_components(coo_matrix((np.ones(len(rows)),(rows,cols)),shape=(base,base)),directed=False); air=grp[:k]!=grp[g]
    if not air.any(): continue
    lo=np.full((k,3),1e9); hi=-lo; np.minimum.at(lo,W,S); np.maximum.at(hi,W,S); area=np.zeros(k); np.add.at(area,tc,np.linalg.norm(np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]),axis=1)/2); seen=set()
    for gid in np.unique(grp[:k][air]):
        q=np.flatnonzero(grp[:k]==gid); L,H=lo[q].min(0),hi[q].max(0); A=area[q].sum()
        if A<.004: continue
        tr=cKDTree(S[~np.isin(W,q)]); d=tr.query(S[np.isin(W,q)][::3])[0].min(); bad+=1; print('%-10s floats: %2d pieces, %.2f m2, from %s to %s, %.2f m from the next thing'%(name,len(q),A,L.round(1),H.round(1),d))
print(bad,'things in the air')
