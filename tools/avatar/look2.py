from grab import *
import UnityPy.classes
seen={}
for o in env.objects:
    if o.type.name=='MonoBehaviour':
        try: n=o.read(check_read=False).m_Script.read().m_ClassName
        except Exception: continue
        if n in('AvatarCustomization','NetworkCosmetics'): seen[n]=o; print(n,o.assets_file.name,o.path_id)
for o in env.objects:
    if o.type.name=='GameObject':
        g=o.read()
        if g.m_Name in('NetworkPlayer','OVRPlayerControllerJoined'):
            t=g.m_Components[0].deref().read()
            if g.m_Name=='NetworkPlayer' and not t.m_Father.m_PathID or 'Joined' in g.m_Name:
                print('####',o.assets_file.name,up(t))
                def rend(t,d=0):
                    g=t.m_GameObject.read()
                    for c in g.m_Components:
                        try: q=c.deref()
                        except Exception: continue
                        if q.type.name in('SkinnedMeshRenderer','MeshRenderer'):
                            r=q.read(); ms=[]
                            for m in r.m_Materials:
                                try: ms.append(m.read().m_Name)
                                except Exception: ms.append('?')
                            try: me=r.m_Mesh.read().m_Name+' bones%d'%len(r.m_Bones) if hasattr(r,'m_Mesh') else ''
                            except Exception: me='?'
                            print('  ',up(t).split('/',1)[-1],'on' if g.m_IsActive else 'off','en' if r.m_Enabled else 'dis',me,ms,'layer',g.m_Layer)
                    for c in t.m_Children: rend(c.read(),d+1)
                rend(t)
for o in env.objects:
    if o.type.name=='Mesh':
        m=o.read()
        if any(k in m.m_Name for k in('Hair','Head','Eye','Goggle','Torso')): print('mesh',o.assets_file.name,m.m_Name,m.m_VertexData.m_VertexCount,[s.indexCount//3 for s in m.m_SubMeshes],m.m_LocalAABB.m_Center,m.m_LocalAABB.m_Extent,'readable',m.m_IsReadable)
    if o.type.name=='Texture2D':
        t=o.read()
        if any(k in t.m_Name.lower() for k in('eye','hair','head','anime','torso','skin','uniform','jacket')): print('tex',t.m_Name,t.m_Width,t.m_Height,t.m_TextureFormat); t.image.save('/root/av/%s.png'%t.m_Name)
    if o.type.name=='Material':
        m=o.read()
        if any(k in m.m_Name for k in('Anime','Eye','Torso','Hair','Skin','Uniform','Joined')): 
            e=m.m_SavedProperties; print('mat',m.m_Name,[(k,(v.m_Texture.read().m_Name if v.m_Texture and v.m_Texture.m_PathID else None)) for k,v in e.m_TexEnvs if v.m_Texture and v.m_Texture.m_PathID],[(k,[round(c,2) for c in(v.r,v.g,v.b,v.a)]) for k,v in e.m_Colors if k in('_Color','_EmissionColor')],m.m_ShaderKeywords if hasattr(m,'m_ShaderKeywords') else '')
