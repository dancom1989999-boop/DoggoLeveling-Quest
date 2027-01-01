import UnityPy,numpy as np
from UnityPy.helpers.MeshHelper import MeshHandler
G='/mnt/user-data/uploads/AoQ_PCVR_v0_5_0f/AoQ_PCVR_v0_5_0f/AttackOnQuest_Data/'
env=UnityPy.load(G+'sharedassets0.assets')
for o in env.objects:
    if o.type.name!='SkinnedMeshRenderer': continue
    r=o.read(); g=r.m_GameObject.read()
    try: par=g.m_Transform.read().m_Father.read().m_GameObject.read().m_Name
    except Exception: continue
    if g.m_Name=='Body' and par=='NetworkArmouredTitan': break
else: raise SystemExit('not found')
m=r.m_Mesh.read(); h=MeshHandler(m); h.process(); V=np.array(h.m_Vertices)[:,:3]; N=np.array(h.m_Normals)[:,:3]; UV=np.array(h.m_UV0)[:,:2]; BI=np.array(h.m_BoneIndices); BW=np.array(h.m_BoneWeights); T=np.concatenate([np.array(t) for t in h.get_triangles()]).reshape(-1,3)
names=[b.read().m_GameObject.read().m_Name.split(':')[-1] for b in r.m_Bones]; BP=np.array([[[getattr(b,'e%d%d'%(i,j)) for j in range(4)] for i in range(4)] for b in m.m_BindPose])
mat=r.m_Materials[0].read(); print(len(V),len(T),len(names),mat.m_Name)
for k,e in mat.m_SavedProperties.m_TexEnvs:
    if e.m_Texture and e.m_Texture.path_id:
        t=e.m_Texture.read(); print(k,t.m_Name,t.m_Width,t.m_Height)
        if k=='_MainTex': t.image.convert('RGB').save('/tmp/shig/arm/body.png')
print(mat.m_SavedProperties.m_Colors[:3])
np.savez('/tmp/shig/arm/body.npz',V=V,N=N,UV=UV,BI=BI,BW=BW,T=T,names=names,BP=BP)
for b in ('LeftLeg','LeftUpLeg','Spine2'):
    k=names.index(b); w=(BW*(BI==k)).sum(1); print(b,'tris all over .5:',int((w[T].mean(1)>.5).sum()))
