# The normal titans of Attack on Quest, better looking (with the makers' permission). One body is used by all: normal, abnormal and crawler. The outline stays, the game's own hitboxes are not touched.
import sys,os; sys.path.insert(0,'/root/tt'); os.makedirs('/root/tt/out',exist_ok=True); os.makedirs('/tmp/bb',exist_ok=True)
src=open('/root/x/quest/tools/bosses/better.py').read()
exec(src.split("parts={}\nfor o in env")[0].replace("env=UnityPy.load('/root/qd/data.unity3d')","").replace("OUT='/tmp/bb/out/'","OUT='/root/tt/out/'")); exec("def normals"+src.split("def normals",1)[1])
import pickle
from scipy.spatial import cKDTree
P0=pickle.load(open('/root/tt/titan.pkl','rb')); SC=2.; KEYS=('Body','Hair','Head')
def rounder3(level):
    key=np.round(P0['v']/8*2e5).astype(np.int64); u,first,inv=np.unique(key,axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); v0=P0['v'][first]; F=[];C=[];M=[]; seen=set()
    for k,l in enumerate(P0['tris']):
        for t in l:
            f=tuple(int(inv[x]) for x in t)
            if len(set(f))<3 or tuple(sorted(f)) in seen: continue
            seen.add(tuple(sorted(f))); F.append(f); C.append(t); M.append(k)
    me=bpy.data.meshes.new('x'); me.from_pydata(v0.tolist(),[],F); me.polygons.foreach_set('material_index',M); l=me.uv_layers.new(name='OLD'); l.data.foreach_set('uv',P0['uv'][np.array(C).ravel()].ravel().astype(np.float32)); me.uv_layers.new(name='NEW')
    for i in range(3): me.materials.append(bpy.data.materials.new('m%d'%i))
    ob=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.objects.active=ob; ob.select_set(True)
    # every part gets a sheet of its own, cut where it shows least: between the limbs, and along their sides
    NM=[x.split(':')[-1] for x in P0['names']]; W0=np.zeros((len(v0),63)); [np.add.at(W0,(np.arange(len(v0)),P0['bi'][first][:,i]),P0['bw'][first][:,i]) for i in range(4)]
    def reg(n):
        sd='L' if n.startswith('Left') else 'R' if n.startswith('Right') else ''
        if 'Hand' in n: return sd+'hand'
        if 'Foot' in n or 'Toe' in n: return sd+'foot'
        if 'Leg' in n: return sd+'leg'
        if 'Arm' in n or 'ForeArm' in n: return sd+'arm'
        if n in('Head','Jaw','Neck'): return 'head'
        return 'body'
    RG=[reg(n) for n in NM]; names=sorted(set(RG)); WR=np.stack([W0[:,[i for i,x in enumerate(RG) if x==r]].sum(1) for r in names],1); nuv=np.zeros((len(F),3,2))
    for k in range(3):
        ix=[i for i,m in enumerate(M) if m==k]; fs=np.array([F[i] for i in ix]); used,loc=np.unique(fs,return_inverse=True); loc=loc.reshape(-1,3); mk=bpy.data.meshes.new('u'); mk.from_pydata(v0[used].tolist(),[],loc.tolist()); mk.uv_layers.new(name='NEW'); o2=bpy.data.objects.new('u',mk); bpy.context.scene.collection.objects.link(o2)
        bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active=o2; o2.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
        if k==1:
            bpy.ops.object.mode_set(mode='OBJECT'); tri=v0[fs]; fn=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]); fn/=np.maximum(np.linalg.norm(fn,axis=1,keepdims=True),1e-12); r=WR[fs].mean(1).argmax(1)
            half=np.array([(1 if names[a].endswith(('hand',)) and n[1]>0 else 1 if names[a].endswith('foot') and n[1]>-.5 else 1 if not names[a].endswith(('hand','foot')) and n[2]>0 else 0) for a,n in zip(r,fn)])
            # smooth the cut: each face takes what most of its neighbours are
            E={}; 
            for i,f in enumerate(loc):
                for a,b_ in((0,1),(1,2),(2,0)): E.setdefault(tuple(sorted((int(f[a]),int(f[b_])))),[]).append(i)
            nb=[[] for _ in loc]
            for l in E.values():
                if len(l)==2: nb[l[0]].append(l[1]); nb[l[1]].append(l[0])
            lab=r*2+half
            for it in range(12):
                for i,l in enumerate(nb):
                    c=[lab[j] for j in l]
                    for x in set(c):
                        if c.count(x)>=2 and x!=lab[i]: lab[i]=x
            bm=bmesh.new(); bm.from_mesh(mk); bm.faces.ensure_lookup_table()
            for e in bm.edges:
                l=[f.index for f in e.link_faces]; e.seam=bool(len(l)!=2 or lab[l[0]]!=lab[l[1]])
            bm.to_mesh(mk); bm.free(); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.unwrap(method='ANGLE_BASED',margin=.001)
        else: bpy.ops.uv.smart_project(angle_limit=math.radians((60,0,80)[k]),island_margin=.004)
        bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(rotate=True,scale=True,margin_method='FRACTION',margin=.004,shape_method='CONCAVE'); bpy.ops.object.mode_set(mode='OBJECT')
        u=np.empty(len(ix)*6,np.float32); mk.uv_layers['NEW'].data.foreach_get('uv',u); nuv[ix]=u.reshape(-1,3,2); bpy.data.objects.remove(o2)
    me.uv_layers['NEW'].data.foreach_set('uv',nuv.ravel().astype(np.float32)); bpy.context.view_layer.objects.active=ob; ob.select_set(True)
    vg=[ob.vertex_groups.new(name=str(i)) for i in range(63)]
    for a,o in enumerate(first):
        for b,w in zip(P0['bi'][o],P0['bw'][o]):
            if w>0: vg[b].add([a],float(w),'ADD')
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.join_triangles(bm,faces=bm.faces,cmp_seam=False,cmp_sharp=False,cmp_uvs=True,cmp_vcols=False,cmp_materials=True,angle_face_threshold=.7,angle_shape_threshold=.9); bm.to_mesh(me); bm.free()
    md=ob.modifiers.new('s','SUBSURF'); md.levels=level; md.render_levels=level; md.uv_smooth='PRESERVE_BOUNDARIES'; md.boundary_smooth='ALL'; md.use_limit_surface=False
    def ev(): bpy.context.view_layer.update(); e=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); return e,e.data
    def solve(goal):
        base=goal.copy()
        for it in range(4):
            me.vertices.foreach_set('co',base.ravel().astype(np.float32)); me.update(); e,d=ev(); c=np.empty(len(d.vertices)*3,np.float32); d.vertices.foreach_get('co',c); c=c.reshape(-1,3)
            if it<3: base+=(goal-c[:len(goal)])*(.75 if it else .9)
        return c.astype(float)
    sh={k:solve(v0+P0['sh'][k][first]) for k in KEYS}; c=solve(v0); e,d=ev(); d.calc_loop_triangles(); T=len(d.loop_triangles)
    g=lambda n,z,t: (lambda a:(d.loop_triangles.foreach_get(n,a),a)[1])(np.empty(T*z,t)); tv,tl,tm=g('vertices',3,int),g('loops',3,int),g('material_index',1,int); U={}
    for n in('OLD','NEW'): a=np.empty(len(d.loops)*2,np.float32); d.uv_layers[n].data.foreach_get('uv',a); U[n]=a.reshape(-1,2)[tl].reshape(-1,3,2).astype(float)
    w=np.zeros((len(d.vertices),63))
    for x in d.vertices:
        for q in x.groups: w[x.index,q.group]=q.weight
    return dict(v=c,tri=tv.reshape(-1,3),uv=U['NEW'],old=U['OLD'],m=tm,w=w/np.maximum(w.sum(1,keepdims=True),1e-9),sh={k:s-c for k,s in sh.items()})
if __name__=='__main__':
    q=rounder3(2); n=normals(q); v=q['v']; t=q['tri']; vol=np.einsum('ij,ij->i',v[t[:,0]],np.cross(v[t[:,1]],v[t[:,2]])).sum(); q['flip']=1 if vol>0 else -1
    q['d']=np.zeros(len(v)); q['dn']=np.zeros(len(v)); q['ao']=np.nan_to_num(shade(q,SC,1.6),nan=.9); print(len(v),'points',len(t),'triangles',np.bincount(q['m']),'flip',q['flip'],'ao',q['ao'].mean())
    for k in range(3): u=q['uv'][q['m']==k]; d1,d2=u[:,1]-u[:,0],u[:,2]-u[:,0]; print('part',k,'uses',np.abs(d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]).sum()/2,'of its sheet')
    pickle.dump(q,open('/root/tt/round.pkl','wb'))
