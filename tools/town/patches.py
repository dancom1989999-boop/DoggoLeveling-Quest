import pickle,numpy as np,math
inst,M=pickle.load(open('/tmp/map/ghouse.pkl','rb')); KS=sorted([k for k in M if M[k]['name'].startswith('House')],key=lambda k:M[k]['name'])
def patches(k):
    """the flat pieces of one house, in Blender's axes: list of (triangles, normal, area)"""
    m=M[k]; v=m['v'][:,[0,2,1]]; t=m['t'][0].reshape(-1,3)[:,::-1]; p=v[t]; n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]); a=np.linalg.norm(n,axis=1)/2; n/=np.maximum(2*a,1e-9)[:,None]
    q=np.unique(np.round(v/.01).astype(int),axis=0,return_inverse=True)[1].ravel()[t]; E={}
    for i in range(len(t)):
        for j in range(3): E.setdefault(tuple(sorted((q[i,j],q[i,(j+1)%3]))),[]).append(i)
    g=-np.ones(len(t),int); c=0
    for s in np.argsort(-a):
        if g[s]>=0 or a[s]<1e-6: continue
        g[s]=c; st=[s]
        while st:
            i=st.pop()
            for j in range(3):
                for o in E[tuple(sorted((q[i,j],q[i,(j+1)%3])))]:
                    if g[o]<0 and n[o]@n[s]>.97: g[o]=c; st.append(o)
        c+=1
    return v,t,[(np.where(g==i)[0],n[np.where(g==i)[0]].T@a[g==i]/a[g==i].sum(),a[g==i].sum()) for i in range(c)]
if __name__=='__main__':
    for k in KS:
        v,t,P=patches(k); print(M[k]['name'],len(P))
        for tr,n,a in P:
            if a<3: continue
            q=v[t[tr]].reshape(-1,3); print('   %5.0f m2 n=%s x %5.1f..%5.1f y %5.1f..%5.1f z %5.1f..%5.1f'%(a,n.round(2),*[f for i in range(3) for f in(q[:,i].min(),q[:,i].max())]))
