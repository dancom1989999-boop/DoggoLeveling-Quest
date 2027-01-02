import UnityPy,pickle,numpy as np,sys
from UnityPy.helpers.MeshHelper import MeshHandler
env=UnityPy.load('/root/qd/data.unity3d'); scripts={}
def pos(t): p,q,s=t.m_LocalPosition,t.m_LocalRotation,t.m_LocalScale; return [round(v,4) for v in(p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x,s.y,s.z)]
def mat(t):
    x,y,z,X,Y,Z,w,a,b,c=pos(t); m=np.eye(4); m[:3,:3]=np.array([[1-2*(Y*Y+Z*Z),2*(X*Y-Z*w),2*(X*Z+Y*w)],[2*(X*Y+Z*w),1-2*(X*X+Z*Z),2*(Y*Z-X*w)],[2*(X*Z-Y*w),2*(Y*Z+X*w),1-2*(X*X+Y*Y)]])*[a,b,c]; m[:3,3]=[x,y,z]; return m
def tree(t,d=0,most=9):
    g=t.m_GameObject.read(); cs=[]
    for c in g.m_Components:
        try: o=c.deref()
        except Exception: continue
        n=o.type.name
        if n=='MonoBehaviour':
            try: n=o.read(check_read=False).m_Script.read().m_ClassName
            except Exception: pass
        if n in('MeshFilter',): n+=':'+str(o.read().m_Mesh and o.read().m_Mesh.read().m_Name)
        if n in('SkinnedMeshRenderer','MeshRenderer'):
            r=o.read(); n+=':'+(r.m_Mesh.read().m_Name if hasattr(r,'m_Mesh') and r.m_Mesh else '')+'['+','.join(m.read().m_Name if m else '-' for m in r.m_Materials)+']'
        if n=='RectTransform': r=o.read(); n='Rect(%.0f,%.0f %.0fx%.0f a%.1f,%.1f-%.1f,%.1f)'%(r.m_AnchoredPosition.x,r.m_AnchoredPosition.y,r.m_SizeDelta.x,r.m_SizeDelta.y,r.m_AnchorMin.x,r.m_AnchorMin.y,r.m_AnchorMax.x,r.m_AnchorMax.y)
        if n!='Transform': cs.append(n)
    print('  '*d+g.m_Name+('' if g.m_IsActive else ' (off)'),pos(t),' '.join(cs))
    if d<most:
        for c in t.m_Children: tree(c.read(),d+1,most)
def up(t,names=()):
    o=[t.m_GameObject.read().m_Name]
    while t.m_Father.m_PathID: t=t.m_Father.read(); o.append(t.m_GameObject.read().m_Name)
    return '/'.join(o[::-1])
