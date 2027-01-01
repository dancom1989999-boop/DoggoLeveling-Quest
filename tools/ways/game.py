import UnityPy,pickle,struct,numpy as np
D='/root/rig/data/'
LV={'forest':4,'camp':5,'shig':6,'utg':7,'cave':9,'forest1':0,'camp1':1,'shig1':2,'utg1':3}
out={}
for n,i in LV.items():
    e=UnityPy.load(*[D+f for f in ['level%d'%i,'sharedassets%d.assets'%i,'sharedassets0.assets','resources.assets','globalgamemanagers.assets']])
    lv=[f for k,f in e.files.items() if k.endswith('level%d'%i)][0]
    nav=None
    for o in lv.objects.values():
        if o.type.name=='NavMeshSettings':
            t=o.read_typetree(); p=t['m_NavMeshData']; 
            if p['m_PathID']:
                f=lv if p['m_FileID']==0 else e.files[[k for k in e.files if k.endswith(lv.externals[p['m_FileID']-1].name)][0]]
                nav=f.objects[p['m_PathID']].read_typetree(); print(n,'nav in',f.name,len(nav['m_NavMeshTiles']))
            else: print(n,'NO NAV',t)
    ter=[]
    for o in lv.objects.values():
        if o.type.name=='Terrain':
            t=o.read_typetree(); 
            if t['m_TerrainData']['m_PathID']==0: print('   no data'); continue
            g=o.read().m_GameObject.read(); tr=g.m_Transform.read(); td=o.read().m_TerrainData.read_typetree()
            h=td['m_Heightmap']; ter.append(dict(name=g.m_Name,pos=(tr.m_LocalPosition.x,tr.m_LocalPosition.y,tr.m_LocalPosition.z),res=h.get('m_Resolution',h.get('m_Width')),scale=h['m_Scale'],h=np.array(h['m_Heights'],np.int16),trees=len(td['m_DetailDatabase']['m_TreeInstances']),on=t['m_Enabled'],active=g.m_IsActive))
            x=ter[-1]; print('  terrain',x['name'],x['pos'],x['res'],x['scale'],x['h'].min(),x['h'].max(),x['trees'],x['active'])
    out[n]=dict(nav=nav,ter=ter)
pickle.dump(out,open('game.pkl','wb'))
t=out['utg']['nav']['m_NavMeshTiles'][5]; print(t.keys()); b=bytes(t['m_MeshData']); print(len(b),struct.unpack('<30i',b[:120])); print(struct.unpack('<30f',b[:120]))
