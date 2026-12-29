import UnityPy,numpy as np,sys,collections,pickle
sys.setrecursionlimit(9999)
src=open('/tmp/map/dump.py').read(); exec(src[src.index('def q2m'):src.index('for f,nm in W')])
env=UnityPy.load('/tmp/v3/assets/bin/Data/data.unity3d'); F='level6'; M={}
def world(p):
    if p.m_PathID in M: return M[p.m_PathID]
    t=p.read(); m=np.eye(4); m[:3,:3]=q2m(t.m_LocalRotation)*[t.m_LocalScale.x,t.m_LocalScale.y,t.m_LocalScale.z]; m[:3,3]=[t.m_LocalPosition.x,t.m_LocalPosition.y,t.m_LocalPosition.z]
    r=world(t.m_Father) if t.m_Father.m_PathID else (np.eye(4),'',True); g=t.m_GameObject.read(); M[p.m_PathID]=(r[0]@m,r[1]+'/'+g.m_Name,r[2] and bool(g.m_IsActive)); return M[p.m_PathID]
R=[]; tops=collections.Counter(); err=collections.Counter(); ms={}; mats={}; tex={}
from UnityPy.helpers.MeshHelper import MeshHandler
for o in env.objects:
    if o.assets_file.name!=F or o.type.name not in('MeshRenderer','MeshCollider','BoxCollider','Terrain','TerrainCollider','CapsuleCollider','SphereCollider','Light','RenderSettings','LODGroup'): continue
    try:
        r=o.read()
        if o.type.name=='RenderSettings': print('RS',{k:getattr(r,k) for k in dir(r) if k.startswith('m_') and ('Fog' in k or 'Ambient' in k or 'Sky' in k)}); continue
        g=r.m_GameObject.read(); w,p,a=world(g.m_Components[0]); d=dict(k=o.type.name,p=p,w=w,a=a,on=bool(getattr(r,'m_Enabled',1)))
        if o.type.name=='MeshRenderer':
            mf=[c for c in g.m_Components if c.deref().type.name=='MeshFilter']
            if not mf: continue
            q=mf[0].read().m_Mesh
            if not q.m_PathID: continue
            d['m']=(q.m_FileID,q.m_PathID); ms.setdefault(d['m'],q); d['mt']=[(x.m_FileID,x.m_PathID) for x in r.m_Materials]
            for x in r.m_Materials:
                if x.m_PathID: mats.setdefault((x.m_FileID,x.m_PathID),x)
            s=r.m_StaticBatchInfo; d['sb']=(s.firstSubMesh,s.subMeshCount); d['lm']=(r.m_LightmapIndex,(r.m_LightmapTilingOffset.x,r.m_LightmapTilingOffset.y,r.m_LightmapTilingOffset.z,r.m_LightmapTilingOffset.w))
        elif o.type.name=='MeshCollider':
            q=r.m_Mesh
            if q.m_PathID: d['m']=(q.m_FileID,q.m_PathID); ms.setdefault(d['m'],q)
        elif o.type.name=='BoxCollider': d['b']=((r.m_Center.x,r.m_Center.y,r.m_Center.z),(r.m_Size.x,r.m_Size.y,r.m_Size.z)); d['trig']=r.m_IsTrigger
        elif o.type.name=='Light': d['l']=(r.m_Type,r.m_Intensity,(r.m_Color.r,r.m_Color.g,r.m_Color.b))
        elif o.type.name=='Terrain': d['t']=r
        R.append(d); tops[('/'.join(p.split('/')[1:3]) if not p.startswith('/OVRP') else 'player',o.type.name,a)]+=1
    except Exception as e: err[o.type.name+str(e)[:60]]+=1
print(err); [print(k,n) for k,n in tops.most_common(90)]
MS={}
for k,q in ms.items():
    try: x=q.read(); h=MeshHandler(x); h.process(); MS[k]=dict(name=x.m_Name,v=np.array(h.m_Vertices,float),uv=np.array(h.m_UV0,float) if h.m_UV0 is not None and len(h.m_UV0) else None,c=np.array(h.m_Colors) if h.m_Colors is not None and len(h.m_Colors) else None,uv1=np.array(h.m_UV1,float) if h.m_UV1 is not None and len(h.m_UV1) else None,t=[np.array(t).reshape(-1) for t in h.get_triangles()])
    except Exception as e: print('mesh',k,str(e)[:80])
MT={}
for k,x in mats.items():
    try:
        m=x.read(); T={}
        for n,e in m.m_SavedProperties.m_TexEnvs:
            if e.m_Texture.m_PathID: q_=e.m_Texture.deref(); T[n]=(q_.assets_file.name.replace('.','_'),e.m_Texture.m_PathID,e.m_Scale.x,e.m_Scale.y,e.m_Offset.x,e.m_Offset.y); tex.setdefault(T[n][:2],e.m_Texture)
        C={n:(c.r,c.g,c.b,c.a) for n,c in m.m_SavedProperties.m_Colors}; MT[k]=dict(name=m.m_Name,tex=T,col=C,shader=m.m_Shader.read().m_ParsedForm.m_Name if m.m_Shader.m_PathID else '')
    except Exception as e: print('mat',k,str(e)[:80])
TX={}
for k,x in tex.items():
    try: t=x.read(); TX[k]=(t.m_Name,t.m_Width,t.m_Height); t.image.convert('RGBA').save('t_%s_%d.png'%(k[0],k[1]))
    except Exception as e: print('tex',k,str(e)[:80])
for d in R: d.pop('t',None)
pickle.dump((R,MS,MT,TX),open('shig3.pkl','wb')); print(len(R),len(MS),len(MT),TX)
