import pickle,struct,numpy as np
g=pickle.load(open('/root/nav/game.pkl','rb'))
def polys(k):
    "the game's own baked mesh: list of triangles (V,T)"
    V=[];T=[];n=0
    for t in g[k]['nav']['m_NavMeshTiles']:
        b=bytes(t['m_MeshData']); h=struct.unpack('<11i',b[:44]); pc,vc,dm,dv,dt,bv=h[5:11]
        v=np.frombuffer(b,np.float32,vc*3,72).reshape(-1,3); p=72+vc*12
        P=np.frombuffer(b,np.uint8,pc*32,p).reshape(-1,32); V.append(v)
        for q in P:
            ix=np.frombuffer(q[:12].tobytes(),np.uint16); m=q[28]
            for k2 in range(2,m): T.append((n+ix[0],n+ix[k2-1],n+ix[k2]))
        n+=vc
    return np.concatenate(V).astype(float),np.array(T)
if __name__=='__main__':
    for k in g: V,T=polys(k); print(k,V.shape,T.shape,V.min(0).round(1),V.max(0).round(1),np.unique(V[:,1].round(1),return_counts=True))
