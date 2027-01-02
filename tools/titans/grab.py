import UnityPy,pickle,numpy as np
from PIL import Image
exec(open('/tmp/titan1.py').read().split("a=grab(")[0])
env=UnityPy.load('/root/qd/data.unity3d')
for o in env.objects:
    if o.type.name=='Texture2D':
        t=o.read()
        if t.m_Name.startswith('Titan'): t.image.save('/root/tt/%s.png'%t.m_Name); print(t.m_Name,t.m_Width,t.m_Height,t.m_TextureFormat)
def mat(t):
    p,q,s=t.m_LocalPosition,t.m_LocalRotation,t.m_LocalScale; x,y,z,w=q.x,q.y,q.z,q.w
    R=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]); m=np.eye(4); m[:3,:3]=R*[s.x,s.y,s.z]; m[:3,3]=[p.x,p.y,p.z]; return m
def world(t):
    m=mat(t)
    while t.m_Father.m_PathID: t=t.m_Father.read(); m=mat(t)@m
    return m
r=grab('/root/qd/data.unity3d'); m=r.m_Mesh.read(); h=MeshHandler(m); h.process(); n=len(h.m_Vertices); sh={}
S=m.m_Shapes
for c in S.channels:
    for k in range(c.frameIndex,c.frameIndex+c.frameCount):
        f=S.shapes[k]; d=np.zeros((n,3))
        for x in S.vertices[f.firstVertex:f.firstVertex+f.vertexCount]: d[x.index]=[x.vertex.x,x.vertex.y,x.vertex.z]
        sh[c.name]=d; print(c.name,'weight',S.fullWeights[k],f.vertexCount,np.abs(d).max(0))
bw=[b.read() for b in r.m_Bones]; nm=[b.m_GameObject.read().m_Name for b in bw]; W=[world(b) for b in bw]; B=[np.array([[getattr(bp,'e%d%d'%(i,j)) for j in range(4)] for i in range(4)]) for bp in m.m_BindPose]
T=r.m_GameObject.read().m_Components[0].deref().read(); print('renderer at',world(T).round(3).tolist(),'root',r.m_RootBone.read().m_GameObject.read().m_Name,'box',r.m_AABB, 'quality',r.m_Quality,'motion',r.m_MotionVectors)
pickle.dump(dict(v=np.array(h.m_Vertices,float),n=np.array(h.m_Normals,float),uv=np.array(h.m_UV0,float)[:,:2],tris=[np.array(x) for x in h.get_triangles()],bi=np.array(h.m_BoneIndices),bw=np.array(h.m_BoneWeights,float),sh=sh,names=nm,W=W,B=B),open('/root/tt/titan.pkl','wb')); print(nm)
k=int(np.bincount(np.array(h.m_BoneIndices)[:,0]).argmax()); print('mesh to world scale',abs(np.linalg.det((W[k]@B[k])[:3,:3]))**(1/3))
