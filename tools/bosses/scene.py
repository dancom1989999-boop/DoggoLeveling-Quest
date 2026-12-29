import UnityPy,sys,os,math
import numpy as np
from UnityPy.helpers.MeshHelper import MeshHandler
import bpy,mathutils,pickle
BP,BQ=pickle.load(open('/tmp/bb/done.pkl','rb')); BT='/tmp/bb/out/'; TM={}
WPN=pickle.load(open('/tmp/bb/weapons.out','rb'))
def wmat():
    m=bpy.data.materials.get('Crystal weapon')
    if m: return m
    m=bpy.data.materials.new('Crystal weapon'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.35; t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(BT+'WarWeapon.jpg'); t.location=(-700,300); nt.links.new(t.outputs[0],b.inputs['Base Color']); t2=nt.nodes.new('ShaderNodeTexImage'); t2.image=bpy.data.images.load(BT+'WarWeapon_n.jpg'); t2.image.colorspace_settings.name='Non-Color'; t2.location=(-700,-200); u=nt.nodes.new('ShaderNodeNormalMap'); u.location=(-350,-200); nt.links.new(t2.outputs[0],u.inputs['Color']); nt.links.new(u.outputs[0],b.inputs['Normal']); return m

env=UnityPy.load('/root/qd/data.unity3d')
WANT=[('Armoured Titan','NetworkArmouredTitan'),('Female Titan','FemaleMulti'),('Warhammer Titan','WarhammerMulti'),('Beast Titan','BeastTitan')]
roots={}
for o in env.objects:
    if o.type.name=='GameObject' and o.peek_name() in [w[1] for w in WANT]:
        t=o.read().m_Components[0].deref().read()
        if not t.m_Father.m_PathID: roots[o.peek_name()]=t
def trs(t,scale=True):
    p,q,s=t.m_LocalPosition,t.m_LocalRotation,t.m_LocalScale
    m=mathutils.Quaternion((q.w,q.x,q.y,q.z)).to_matrix().to_4x4(); m=np.array(m)
    m[:3,:3]=m[:3,:3]*np.array([s.x,s.y,s.z]); m[:3,3]=[p.x,p.y,p.z]; return m
C=np.array([[-1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1.]])      # Unity to Blender, looking at the front view
bpy.ops.wm.read_factory_settings(use_empty=True)
images={}
def image(pptr):
    if not pptr or not pptr.m_PathID: return None
    t=pptr.read(); k=(t.m_Name,pptr.m_PathID,pptr.assetsfile.name if hasattr(pptr,'assetsfile') else '')
    if k not in images:
        f='/tmp/bossbl/%s_%d.png'%(''.join(c if c.isalnum() else '_' for c in t.m_Name),abs(pptr.m_PathID)%99999); t.image.save(f)
        im=bpy.data.images.load(f); im.name=t.m_Name; im.pack(); images[k]=im
    return images[k]
mats={}
def material(pptr,boss):
    if not pptr.m_PathID: return None
    mm=pptr.read(); k=(mm.m_Name,pptr.m_PathID)
    if k in mats: return mats[k]
    m=bpy.data.materials.new(boss+' '+mm.m_Name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.55
    P=mm.m_SavedProperties; col={a:(c.r,c.g,c.b,c.a) for a,c in P.m_Colors}; tex={a:c for a,c in P.m_TexEnvs}; fl=dict(P.m_Floats)
    bt=BT+mm.m_Name+'.jpg'
    im=(TM.setdefault(bt,bpy.data.images.load(bt)) if os.path.exists(bt) else None) or image(tex['_MainTex'].m_Texture) if '_MainTex' in tex else None; c=(1,1,1,1) if os.path.exists(bt) else col.get('_Color',(1,1,1,1))
    lin=lambda x:x**2.2
    c4=(lin(max(c[0],0)),lin(max(c[1],0)),lin(max(c[2],0)),1)
    if im:
        n=nt.nodes.new('ShaderNodeTexImage'); n.image=im; n.location=(-700,300); out=n.outputs['Color']
        if min(c[:3])<.98:
            x=nt.nodes.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.inputs[7].default_value=c4; x.location=(-350,300); nt.links.new(out,x.inputs[6]); out=x.outputs[2]
        nt.links.new(out,b.inputs['Base Color'])
        if fl.get('_Mode',0)in(1,2,3): nt.links.new(n.outputs['Alpha'],b.inputs['Alpha'])
        m['tex']=1
    else: b.inputs['Base Color'].default_value=c4
    nm=bpy.data.images.load(BT+mm.m_Name+'_n.jpg') if os.path.exists(bt) else image(tex['_BumpMap'].m_Texture) if '_BumpMap' in tex else None
    if nm:
        nm.colorspace_settings.name='Non-Color'; n=nt.nodes.new('ShaderNodeTexImage'); n.image=nm; n.location=(-700,-200); u=nt.nodes.new('ShaderNodeNormalMap'); u.location=(-350,-200); nt.links.new(n.outputs['Color'],u.inputs['Color']); nt.links.new(u.outputs['Normal'],b.inputs['Normal'])
    print('   material',mm.m_Name,mm.m_Shader.read().m_ParsedForm.m_Name if mm.m_Shader.m_PathID else '',c,'pic' if im else '-','bump' if nm else '-')
    mats[k]=m; return m
X=0
for boss,root in WANT:
    rt=roots[root]; col=bpy.data.collections.new(boss); bpy.context.scene.collection.children.link(col)
    N={}; order=[]
    def walk(t,par,pm,act,pid):
        g=t.m_GameObject.read(); w=pm@trs(t); a=act and (g.m_IsActive or par is None)
        N[pid]=dict(name=g.m_Name,m=w,par=par,act=bool(a),g=g); order.append(pid)
        for c in t.m_Children: walk(c.read(),pid,w,a,c.m_PathID)
    I=trs(rt); I[:3,3]=0; base=np.eye(4)
    walk(rt,None,np.eye(4),True,rt.object_reader.path_id)
    off=np.eye(4); r0=N[order[0]]['m'][:3,3].copy(); off[:3,3]=-r0
    T=C@off
    print('==',boss,root,len(order))
    parts=[]; used=set()
    for pid in order:
        n=N[pid]; g=n['g']; R=None; F=None
        for c in g.m_Components:
            r=c.deref(); ty=r.type.name
            if ty in('SkinnedMeshRenderer','MeshRenderer'): R=(ty,r.read())
            if ty=='MeshFilter': F=r.read()
        if not R or n['name'].startswith('Spike') or 'Fake' in n['name'] or n['name'] in('ThrownRocks','CrystalCord','Crystal','NapeWound'): continue
        mp=R[1].m_Mesh if R[0][0]=='S' else F.m_Mesh if F else None
        if not mp or not mp.m_PathID: continue
        try: mesh=mp.read(); h=MeshHandler(mesh); h.process()
        except Exception as e: print('   no mesh',n['name'],e); continue
        v=np.array(h.m_Vertices,float).reshape(-1,3) if h.m_Vertices is not None else np.zeros((0,3))
        if not len(v): print('   empty',n['name']); continue
        N0=len(v); BB=BQ.get(n['name']) if R[0][0]=='S' else None
        if BB is not None: v=BB['v']
        WW=WPN['weapon'] if n['name']=='Weapon' and R[0][0]=='S' else None
        if WW is not None: v=WW[0]
        v4=np.c_[v[:,:3],np.ones(len(v))]; bones=[]
        if R[0][0]=='S' and R[1].m_Bones and h.m_BoneIndices is not None and len(h.m_BoneIndices):
            bones=[b.m_PathID for b in R[1].m_Bones]; bi=np.array(h.m_BoneIndices).reshape(N0,-1); bw=np.array(h.m_BoneWeights,float).reshape(N0,-1) if h.m_BoneWeights is not None and len(h.m_BoneWeights) else np.ones(bi.shape)
            M=[]
            for b,bp in zip(bones,mesh.m_BindPose):
                B=np.array([[getattr(bp,'e%d%d'%(i,j)) for j in range(4)] for i in range(4)]); M.append(N[b]['m']@B if b in N else np.eye(4))
            if BB is not None: bi=np.argsort(-BB['w'],1)[:,:4]; bw=np.take_along_axis(BB['w'],bi,1)
            M=np.array(M); w=bw/np.maximum(bw.sum(1,keepdims=True),1e-9); p=np.einsum('vk,vkij,vj->vi',w,M[bi],v4)
        else: p=v4@n['m'].T
        p=(p@T.T)[:,:3]
        tris=[WW[3].tolist()] if WW is not None else h.get_triangles() if BB is None else [BB['tri'][BB['m']==k].tolist() for k in range(BB['m'].max()+1)]; me=bpy.data.meshes.new(n['name']); faces=[];mi=[]
        for s,l in enumerate(tris):
            for t in l: faces.append((t[0],t[2],t[1])); mi.append(s)
        me.from_pydata(p.tolist(),[],faces)
        rm=R[1].m_Materials
        for s in range(max(1,len(tris))): me.materials.append(wmat() if WW is not None else material(rm[min(s,len(rm)-1)],boss) if rm else None)
        me.polygons.foreach_set('material_index',mi)
        if WW is not None:
            l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',WW[2][WW[3][:,[0,2,1]]].reshape(-1).astype(np.float32))
        elif BB is not None:
            l=me.uv_layers.new(name='UV'); u=np.concatenate([BB['uv'][BB['m']==k] for k in range(BB['m'].max()+1)])[:,[0,2,1]]; l.data.foreach_set('uv',u.reshape(-1,2).ravel())
        elif h.m_UV0 is not None and len(h.m_UV0):
            uv=np.array(h.m_UV0,float).reshape(len(v),-1)[:,:2]; l=me.uv_layers.new(name='UV'); idx=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',idx); l.data.foreach_set('uv',uv[idx].ravel())
        me.polygons.foreach_set('use_smooth',[True]*len(faces)); 
        bad=me.validate()
        ob=bpy.data.objects.new(boss+' - '+n['name'],me); col.objects.link(ob)
        on=n['act'] and getattr(R[1],'m_Enabled',1)
        parts.append((ob,bones,pid,on))
        if bones:
            vg={}
            for k in range(bi.shape[1]):
                for a in range(len(v)):
                    if w[a,k]>0: vg.setdefault(bones[bi[a,k]],[]).append((a,w[a,k]))
            for b,l in vg.items():
                g_=ob.vertex_groups.new(name=str(b)); used.add(b)
                for a,x in l: g_.add([a],float(x),'ADD')
        else:
            g_=ob.vertex_groups.new(name=str(pid)); g_.add(list(range(len(v))),1,'REPLACE'); used.add(pid)
        print('  ',n['name'],len(v),len(faces),'on' if on else 'OFF','bones',len(bones),'fixed' if bad else '', p.min(0).round(1),p.max(0).round(1), 'parent',N[n['par']]['name'] if n['par'] in N else None)
    # the skeleton
    need=set()
    for b in used:
        while b is not None and b not in need: need.add(b); b=N[b]['par']
    need.discard(order[0])
    arm=bpy.data.armatures.new(boss+' skeleton'); ao=bpy.data.objects.new(boss+' skeleton',arm); col.objects.link(ao); bpy.context.view_layer.objects.active=ao; bpy.ops.object.mode_set(mode='EDIT')
    pos={b:mathutils.Vector((T@N[b]['m'])[:3,3]) for b in N}; eb={}; names={}; cnt={}
    for b in order:
        if b not in need: continue
        nm=N[b]['name']; cnt[nm]=cnt.get(nm,0)+1; nm=nm if cnt[nm]==1 else '%s.%03d'%(nm,cnt[nm]); e=arm.edit_bones.new(nm[:60]); names[b]=e.name; e.head=pos[b]
        ch=[c for c in order if N[c]['par']==b and c in need]
        far=max(ch,key=lambda c:(pos[c]-pos[b]).length) if ch else None
        par=N[b]['par']
        if far and (pos[far]-pos[b]).length>.05: e.tail=pos[far] if len(ch)==1 else pos[b]+(sum((pos[c]-pos[b] for c in ch),mathutils.Vector()))/len(ch)
        else: d=(pos[b]-pos[par]) if par in pos else mathutils.Vector((0,0,1)); e.tail=pos[b]+(d.normalized()*max(.15,d.length*.4) if d.length>.01 else mathutils.Vector((0,0,.3)))
        if (e.tail-e.head).length<.05: e.tail=e.head+mathutils.Vector((0,0,.3))
        eb[b]=e
        if par in eb: e.parent=eb[par]
    bpy.ops.object.mode_set(mode='OBJECT'); arm.display_type='STICK'; ao.show_in_front=True
    for ob,bones,pid,on in parts:
        for g_ in ob.vertex_groups: g_.name=names[int(g_.name)]
        ob.parent=ao; md=ob.modifiers.new('Skeleton','ARMATURE'); md.object=ao
        if not on: ob.hide_set(True); ob.hide_render=True
    vs=np.array([v.co for ob,_,_,on in parts if on for v in ob.data.vertices]); print('   box',vs.min(0),vs.max(0))
    body=max((q for q in parts if q[3]),key=lambda q:len(q[0].data.vertices))[0]; bv=np.array([v.co for v in body.data.vertices])
    cx,cy=(bv[:,0].min()+bv[:,0].max())/2,(bv[:,1].min()+bv[:,1].max())/2; k=-1 if boss[0]=='A' else 1
    ao.rotation_euler.z=0 if k==1 else math.pi; ao.location=(X-k*cx,-k*cy,-vs[:,2].min()); X+=24
    hs=[p for ob,_,_,on in parts if on for p in [max(v.co.z for v in ob.data.vertices)]]; print('   height',max(hs))
sc=bpy.context.scene
sun=bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN')); sun.data.energy=3; sun.rotation_euler=(.8,.2,.5); sc.collection.objects.link(sun)
wd=bpy.data.worlds.new('World'); sc.world=wd; wd.use_nodes=True; wd.node_tree.nodes['Background'].inputs[0].default_value=(.5,.6,.75,1); wd.node_tree.nodes['Background'].inputs[1].default_value=.6
cam=bpy.data.objects.new('Camera',bpy.data.cameras.new('Camera')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=112; cam.location=(39,-120,11); cam.rotation_euler=(math.pi/2,0,0); cam.data.clip_end=500

wc=bpy.data.collections.new('Warhammer weapons'); sc.collection.children.link(wc)
b_,n_,u_,f_,sh_=WPN['weapon']
for i,(k,d) in enumerate([('Hammer',0*b_)]+[(k,sh_[k]) for k in('Spear','Sword','Whip')]):
    p,uu,ff=(b_+d,u_,f_); q=np.stack([p[:,2],-p[:,0],p[:,1]-p[:,1].min()],1); me=bpy.data.meshes.new(k); me.from_pydata(q.tolist(),[],ff.tolist()); l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',uu[ff].reshape(-1).astype(np.float32)); me.materials.append(wmat()); o=bpy.data.objects.new('Warhammer '+k,me); wc.objects.link(o); o.location=(40+i*4.5,14,0); o.rotation_euler=(0,0,.4)
def cmat():
    m=wmat().copy(); m.name='Crystal core'
    for t in m.node_tree.nodes:
        if t.type=='TEX_IMAGE':
            n='WarCore_n' if 'WarWeapon_n' in t.image.name else 'WarCore'; q=t.image.colorspace_settings.name; t.image=bpy.data.images.load(BT+n+'.jpg'); t.image.colorspace_settings.name=q
    b=m.node_tree.nodes['Principled BSDF']; t=[t for t in m.node_tree.nodes if t.type=='TEX_IMAGE' and t.image.name.startswith('WarCore.')][0]; m.node_tree.links.new(t.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.6; return m
CM=cmat(); SP=pickle.load(open('/tmp/bb/spikes.pkl','rb'))
def eul(e):
    x,y,z=np.radians(e); cx,sx,cy,sy,cz,sz=math.cos(x),math.sin(x),math.cos(y),math.sin(y),math.cos(z),math.sin(z); return np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])@np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
def thing(name,p,F,U,k,at,c):
    q=np.stack([p[:,0],p[:,2],p[:,1]],1); F=F[:,[0,2,1]]; me=bpy.data.meshes.new(name); me.from_pydata(q.tolist(),[],F.tolist()); l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',U[F].reshape(-1).astype(np.float32)); me.materials.append(wmat()); me.materials.append(CM); me.polygons.foreach_set('material_index',np.asarray(k).astype(np.int32)); o=bpy.data.objects.new(name,me); o.location=at; c.objects.link(o)
at=0
for clip,i,name in(('SpikesHeal',15,'Cocoon'),('SpikesAoE',7,'Attack around him'),('SpikesCircle',4,'Attack in a circle')):
    c=bpy.data.collections.new('Warhammer '+name); sc.collection.children.link(c); v,_,u,f,k=WPN['spike']; n=0
    for nm,p in SP[clip][i][1].items():
        if str(nm).startswith('Spike'): n+=1; thing('%s spike %d'%(name,n),(v*p[3])@eul(p[4]).T+p[1],f,u,k,(at,45,0),c)
    at+=48
c=bpy.data.collections.new('Warhammer egg'); sc.collection.children.link(c); v,_,u,f,k=WPN['egg']; v=v*[1,1,1]; thing('Egg',v,f,u,k,(-24,30,-float(v[:,1].min())),c)
for im in bpy.data.images:
    if im.source=='FILE' and not im.packed_file: im.pack()
MODE=sys.argv[1] if len(sys.argv)>1 else ''
for o in bpy.data.objects:
    if o.type=='ARMATURE': o.hide_set(True)
sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=False
bpy.data.objects['Sun'].data.angle=.05
if 'save' in MODE:
    c=bpy.data.objects['Camera']; bpy.data.objects.remove(c); bpy.ops.wm.save_as_mainfile(filepath='/mnt/user-data/outputs/Blender/Better bosses.blend',compress=True); sys.exit()
def shot(x,z,w,f,px=900,py=1100,yaw=0):
    a=math.radians(yaw); cam.location=(x+100*math.sin(a),-100*math.cos(a),z); cam.rotation_euler=(math.pi/2,0,a); cam.data.ortho_scale=w; sc.render.resolution_x=px; sc.render.resolution_y=py; sc.render.filepath=f; bpy.ops.render.render(write_still=True)
if 'close' in MODE:
    for i,(x,z,w) in enumerate(((0,17.5,14),(24,16.5,13),(48,16,14),(72,16,15))): shot(x,z,w,'/tmp/bb/c%d.png'%i,800,900,-20)
elif 'war' not in MODE and 'belly' not in MODE and 'arms' not in MODE: shot(39,11,96,'/tmp/bb/all.png',1900,560)
if 'war' in MODE: shot(48,16,14,'/tmp/bb/w0.png',800,900,-20); shot(48,11,24,'/tmp/bb/w1.png',800,900,25)
if 'belly' in MODE: shot(48,12.5,7,'/tmp/bb/b0.png',800,900,0); shot(48,12.5,7,'/tmp/bb/b1.png',800,900,-40)
if 'arms' in MODE: shot(48,11,26,'/tmp/bb/b2.png',900,900,30)
