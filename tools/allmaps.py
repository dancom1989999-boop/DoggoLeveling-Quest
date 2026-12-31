# Every map as it is in the game now, each a scene of its own in one Blender file.   python3 allmaps.py <out.blend> <name=what> ...
# what: a picture of the running mod (snap .bin), or cave:<cave.pak>:<which pieces>
import sys,os,io,math,struct,zlib,numpy as np; sys.path[:0]=['/root/rig']; import snap,bpy,mathutils
from PIL import Image
ART='/root/x/DoggoMods-1.0.0/source/mods/DoggoMaps/art/'; TMP='/tmp/bltex/'; os.makedirs(TMP,exist_ok=True); IMG={}
bpy.ops.wm.read_factory_settings(use_empty=False)
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
def image(key,arr):
    if key not in IMG:
        if isinstance(arr,str): p=arr
        else: p=TMP+'%d.%s'%(abs(hash(key)),'png' if arr.shape[2]==4 else 'jpg'); Image.fromarray(arr).save(p,**({} if arr.shape[2]==4 else dict(quality=86)))
        i=bpy.data.images.load(p); i.name=key[:60]; i.pack(); IMG[key]=i
    return IMG[key]
def material(name,img,col,strength,alpha=False,add=False):
    m=bpy.data.materials.new(name); m.use_nodes=True; T=m.node_tree; N=T.nodes; N.clear(); L=T.links; out=N.new('ShaderNodeOutputMaterial'); em=N.new('ShaderNodeEmission'); em.inputs[1].default_value=strength; mix=N.new('ShaderNodeMix'); mix.data_type='RGBA'; mix.blend_type='MULTIPLY'; mix.inputs[0].default_value=1; c=N.new('ShaderNodeVertexColor'); c.layer_name='light'
    mix.inputs[6].default_value=(*col[:3],1)
    if img: t=N.new('ShaderNodeTexImage'); t.image=img; m2=N.new('ShaderNodeMix'); m2.data_type='RGBA'; m2.blend_type='MULTIPLY'; m2.inputs[0].default_value=1; m2.inputs[7].default_value=(*col[:3],1); L.new(t.outputs[0],m2.inputs[6]); L.new(m2.outputs[2],mix.inputs[6])
    L.new(c.outputs[0],mix.inputs[7]); L.new(mix.outputs[2],em.inputs[0]); last=em.outputs[0]
    if add or alpha and img:
        tr=N.new('ShaderNodeBsdfTransparent'); x=N.new('ShaderNodeAddShader' if add else 'ShaderNodeMixShader')
        if add: L.new(tr.outputs[0],x.inputs[0]); L.new(last,x.inputs[1])
        else: L.new(t.outputs[1],x.inputs[0]); L.new(tr.outputs[0],x.inputs[1]); L.new(last,x.inputs[2])
        last=x.outputs[0]; m.surface_render_method='BLENDED' if add else 'DITHERED'
    L.new(last,out.inputs[0]); m.use_backface_culling=not alpha and not add; return m
def shade(v,t):                                              # the game's own things bring no light with them: sun from the side, as in the game
    n=np.zeros((len(v),3)); f=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]])
    for k in range(3): np.add.at(n,t[:,k],f)
    n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]; l=.62+.26*np.clip(n@np.array([.45,-.35,.82]),-.6,1); return np.c_[l,l,l*1.02,np.ones(len(v))].astype(np.float32)
def add(col,name,v,t,uv,c,mat,scene):
    me=bpy.data.meshes.new(name); v=np.asarray(v,np.float32)[:,[0,2,1]]; t=np.asarray(t)[:,::-1].copy(); me.vertices.add(len(v)); me.vertices.foreach_set('co',v.ravel()); me.loops.add(t.size); me.loops.foreach_set('vertex_index',t.ravel().astype(np.int32)); me.polygons.add(len(t)); me.polygons.foreach_set('loop_start',np.arange(0,t.size,3,dtype=np.int32)); me.update(calc_edges=True)
    if uv is not None: u=me.uv_layers.new(name='uv'); u.data.foreach_set('uv',np.asarray(uv,np.float32)[t.ravel()].ravel())
    a=me.color_attributes.new('light','BYTE_COLOR','POINT'); q=shade(v,t) if c is None else np.c_[np.asarray(c,np.float32)[:,:3],np.ones(len(v))].astype(np.float32); q[:,:3]=np.clip(q[:,:3],0,1); a.data.foreach_set('color_srgb',q.ravel())
    me.materials.append(mat); o=bpy.data.objects.new(name,me); col.objects.link(o); return o
def cavefile(f):
    d=open(f,'rb').read(); r=zlib.decompress(d[4:],-15); h=struct.unpack_from('<4s7i4f4i4f4i',r); n,rooms,words,fills,steps=h[1:6]; at=struct.calcsize('<4s7i4f4i4f4i'); P=[]
    for i in range(n): P.append(struct.unpack_from('<4B5f2i',r,at)); at+=32
    at+=fills*16+steps*28+rooms*words*4+h[12]*h[13]*h[14]*2+(h[20]*h[21]*h[22]+7)//8
    two=lambda k,rows,vn: (lambda a: np.cumsum((a[0]|a[1]<<8).astype(np.uint16).astype(np.int16),1).astype(np.int16).T)(np.frombuffer(r,np.uint8,vn*rows*2,k).astype(int).reshape(2,rows,vn))
    for w,m,hard,ax,x,y,z,fine,size,vn,tn in P:
        v=two(at,3,vn)/fine+np.array([x,y,z]); k=at+6*vn
        if ax: a=np.frombuffer(r,np.uint8,vn,k); k+=vn; uv=np.where((a==0)[:,None],v[:,[2,1]],np.where((a==1)[:,None],v[:,[0,2]],v[:,[0,1]]))/size
        else: uv=two(k,2,vn)/(16384. if m==6 else 1024.); k+=4*vn
        c=np.cumsum(np.frombuffer(r,np.uint8,vn*3,k).reshape(3,vn).astype(int),1).T%256/255.; k+=3*vn; b=np.frombuffer(r,np.uint8,tn*6,k).astype(int).reshape(2,-1); b=b[0]|b[1]<<8; new=np.cumsum(b==0)-(b==0); ids=new-b; at=k+tn*6; yield w,m,hard,v,ids.reshape(-1,3),uv,c
def land(col,n,sc):                                            # the ground of the game: hills, and which picture lies where
    f='/root/rig/terrain/'+n; z=np.load(f+'.npz'); H=z['H'][::4,::4]; k=len(H); sx,sz=z['step']*4; X,Z=np.meshgrid(np.arange(k),np.arange(k)); v=np.stack([X*sx+z['at'][0],H+z['at'][1],Z*sz+z['at'][2]],-1).reshape(-1,3); a=(X[:-1,:-1]+k*Z[:-1,:-1]).ravel(); t=np.concatenate([np.c_[a,a+k,a+1],np.c_[a+1,a+k,a+k+1]])
    m=bpy.data.materials.new('Ground '+n); m.use_nodes=True; T=m.node_tree; N=T.nodes; N.clear(); L=T.links; uv=N.new('ShaderNodeUVMap'); uv.uv_map='uv'; last=None; big=((k-1)*sx,(k-1)*sz)
    ma=N.new('ShaderNodeTexImage'); ma.image=image('where '+n,np.asarray(Image.open(f+'_a.png').convert('RGB'))); ma.image.colorspace_settings.name='Non-Color'; L.new(uv.outputs[0],ma.inputs[0]); sep=N.new('ShaderNodeSeparateColor'); L.new(ma.outputs[0],sep.inputs[0])
    for i,tile in enumerate(z['tile'][:3]):
        mp=N.new('ShaderNodeVectorMath'); mp.operation='MULTIPLY'; mp.inputs[1].default_value=(big[0]/tile[0],big[1]/tile[1],1); L.new(uv.outputs[0],mp.inputs[0]); tx=N.new('ShaderNodeTexImage'); tx.image=image('%s ground %d'%(n,i),f+'_%d.jpg'%i); L.new(mp.outputs[0],tx.inputs[0])
        if last is None: last=tx.outputs[0]
        else: mx=N.new('ShaderNodeMix'); mx.data_type='RGBA'; L.new(sep.outputs[i],mx.inputs[0]); L.new(last,mx.inputs[6]); L.new(tx.outputs[0],mx.inputs[7]); last=mx.outputs[2]
    em=N.new('ShaderNodeEmission'); em.inputs[1].default_value=.8; out=N.new('ShaderNodeOutputMaterial'); L.new(last,em.inputs[0]); L.new(em.outputs[0],out.inputs[0]); q=np.stack([X/(k-1),Z/(k-1)],-1).reshape(-1,2); add(col,'Ground' if n=='shig' else 'Land outside',v,t,q,None,m,sc)
CAM={}
def scene(name,what):
    sc=bpy.data.scenes.new(name); sc.view_settings.view_transform='Standard'; w=bpy.data.worlds.new(name); w.use_nodes=True; dark='av' in name; w.node_tree.nodes['Background'].inputs[0].default_value=(.02,.03,.05,1) if dark else (.30,.42,.60,1); sc.world=w; C={}
    def coll(n):
        if n not in C: C[n]=bpy.data.collections.new(n); sc.collection.children.link(C[n])
        return C[n]
    if what.startswith('cave:'):
        _,f,use=what.split(':'); use=[int(x) for x in use.split(',')]; M={}; NM=['rock','floor','gem','water','brick','planks','air']; CN=['Rock','Ground','Crystals','Water','Bricks','Planks','Mist and light']
        for i,(w_,m,hard,v,t,uv,c) in enumerate(cavefile(f)):
            if w_ not in use: continue
            if m not in M: M[m]=bpy.data.materials.get('cave '+NM[m]+f[-9:]) or material('cave '+NM[m]+f[-9:],image('cave '+NM[m]+f[-9:],ART+'cave_%s.jpg'%('blue' if m==2 and 'cave4' in f else NM[m])),(1,1,1),2.,add=m==6)
            add(coll(CN[m]),NM[m]+(' (solid)' if hard and m==2 else ''),v,t,uv,c,M[m],sc)
    else:
        S=snap.load(what); M={}; seen=0
        if name.startswith('Shiganshina') and 'old' not in name: land(coll('Ground'),'shig',sc); land(coll('Ground'),'shigfar',sc)
        for o in S.obj:
            if any(x in o.path for x in('OVRPlayer','Refills','_Bird','_Cricket','_Stars','_Sky','ODM')): continue
            for k,(mi,t) in enumerate(o.sub):
                if mi<0 or not len(t): continue
                m=S.mat[mi]
                if 'Black' in m.name or snap.kind(m) is None: continue
                if mi not in M:
                    q=snap.tex_of(S,m.main) if m.main>=0 else None; im=None; cut=False
                    if q is not None:
                        b,inf=q if isinstance(q,tuple) else (q[0],q[1]); at,W,H=[int(x) for x in inf[0]]; a=np.uint8(np.clip(np.asarray(b[at:at+W*H]).reshape(H,W,4),0,1)*255+.5); a=a[::-1]; cut=a[...,3].min()<200
                        while a.shape[0]>1024: a=a[::2,::2]
                        im=image('%s %d %s'%(S.tex[m.main].name or m.name,W,name),a if cut else a[...,:3])
                    if im is None and 'ark' in m.name: im=image('bark',ART+'forest_bark.jpg')
                    col=m.color or m.tint or (1,1,1,1); M[mi]=material(m.name.replace('DoggoLeveling_','')[:50],im,[min(2.,x) for x in col[:3]],(1.35 if name.startswith('Shiganshina') else 2.),alpha=cut)
                n=o.path.split('/')[-1].replace('DoggoLeveling_',''); G='Castle' if 'Castle' in n else 'Ground' if n in('Moor','Way','Meadow','Floor') or 'round' in n else 'Far away' if 'ountain' in o.path or 'Behind' in n else 'Wall' if 'TownWall' in n else 'Trees' if any(x in S.mat[mi].name for x in('eaves','Leaf','unk','ark')) else 'Buildings and things'
                u=o.uv; u=u*np.array(m.st[:2])+np.array(m.st[2:]) if u is not None else None; vv,ix=np.unique(t.ravel(),return_inverse=True); add(coll(G),n,o.v[vv],ix.reshape(-1,3),u[vv] if u is not None else None,o.c[vv]/255. if o.c is not None else None,M[mi],sc); seen+=1
    cam=bpy.data.objects.new('Camera '+name,bpy.data.cameras.new(name)); sc.collection.objects.link(cam); sc.camera=cam; cam.data.lens=20; cam.data.clip_end=6000; e,l=[mathutils.Vector(q) for q in VIEW.get(name,((0,-250,120),(0,0,20)))]; cam.location=e; cam.rotation_euler=(l-e).to_track_quat('-Z','Y').to_euler(); print(name,len(sc.objects),'things',flush=True); return sc
VIEW={'Ember Caverns (new)':((-60,-190,14),(0,-20,48)),'Crystal Caverns':((-60,-190,14),(20,0,40)),'Blue Crystal Caverns (new)':((-60,-190,14),(20,0,40)),'Deep Caverns':((380,-60,20),(440,0,26)),'Shiganshina':((-120,-330,130),(-40,60,20)),'Shiganshina, the new one':((-120,-330,130),(-40,60,20)),'Shiganshina, the old one (0.3)':((-70,-260,125),(10,60,0)),'Utgard, the old keep':((-30,20,45),(70,130,14)),'Utgard, Greywatch':((-60,-20,70),(75,130,20)),'Foxwood Camp':((-150,-120,90),(0,60,0)),'Titan Forest':((-160,-160,60),(0,40,20))}
S0=[scene(*a.split('=',1)) for a in sys.argv[2:]]
bpy.context.window.scene=S0[0]
for s in list(bpy.data.scenes):
    if s not in S0: bpy.data.scenes.remove(s)
for scr in bpy.data.screens:
    for a in scr.areas:
        if a.type=='VIEW_3D': a.spaces[0].shading.type='MATERIAL'; a.spaces[0].shading.use_scene_world=True; a.spaces[0].clip_end=6000; a.spaces[0].region_3d.view_perspective='CAMERA'; a.spaces[0].overlay.show_overlays=False
bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.ops.wm.save_as_mainfile(filepath=sys.argv[1],compress=True); print('saved',os.path.getsize(sys.argv[1])>>20,'MB')
if os.environ.get('SHOT'):
    s=S0[0]; s.render.engine='CYCLES'; s.cycles.samples=4; s.cycles.device='CPU'; s.render.resolution_x=960; s.render.resolution_y=540; s.render.filepath=os.environ['SHOT']; bpy.ops.render.render(write_still=True)
