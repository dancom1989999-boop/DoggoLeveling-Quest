from grab import *
D={}
def mesh(m):
    h=MeshHandler(m); h.process(); return dict(v=np.array(h.m_Vertices,float),n=np.array(h.m_Normals,float),uv=np.array(h.m_UV0,float)[:,:2] if h.m_UV0 else np.zeros((len(h.m_Vertices),2)),tris=[np.array(x).reshape(-1,3) for x in h.get_triangles()])
want={'AnimeHead','ErenHair','EyePatch','Goggles','LeviHair','LongHair','TitanEyes','Torso'}
for o in env.objects:
    if o.type.name=='Mesh':
        m=o.read()
        if m.m_Name in want: D[m.m_Name]=mesh(m)
        if m.m_Name=='AnimeHead':
            S=m.m_Shapes; d=np.zeros((m.m_VertexData.m_VertexCount,3))
            for x in S.vertices: d[x.index]=[x.vertex.x,x.vertex.y,x.vertex.z]
            D['mouth']=d; print('shape',[c.name for c in S.channels],np.abs(d).max(0))
for o in env.objects:
    if o.path_id==4466 and o.assets_file.name=='sharedassets0.assets' or o.path_id==12103 and o.assets_file.name=='level0':
        print(o.assets_file.name)
        try: print({k:v for k,v in o.read_typetree(check_read=False).items() if 'hair' in k.lower()})
        except Exception as e: print('no tree',e)
for o in env.objects:
    if o.type.name=='GameObject':
        g=o.read()
        if g.m_Name in('LowPolyTorso','ErenHead','HeadTransform','Jacket','MaleHair','LongHair','LeviHair','Cloak'):
            t=g.m_Components[0].deref().read(); print(o.assets_file.name,up(t),pos(t),[c.deref().type.name for c in g.m_Components if c])
    if o.type.name=='Material':
        m=o.read()
        if m.m_Name in('Jacket','Material','AnimeHair','Glass','MetalLight','MetalDark') : print(m.m_Name,[(k,[round(c,2) for c in(v.r,v.g,v.b,v.a)]) for k,v in m.m_SavedProperties.m_Colors if k=='_Color'],[(k,round(v,2)) for k,v in m.m_SavedProperties.m_Floats if k in('_Glossiness','_Metallic','_Mode')],[(k,v.m_Texture.read().m_Name) for k,v in m.m_SavedProperties.m_TexEnvs if v.m_Texture and v.m_Texture.m_PathID],m.m_Shader.read().m_ParsedForm.m_Name if m.m_Shader else '')
pickle.dump(D,open('av.pkl','wb')); print({k:(v['v'].shape if isinstance(v,dict) else v.shape) for k,v in D.items()})
