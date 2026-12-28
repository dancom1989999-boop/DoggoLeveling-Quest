# Puts a whole map into a Blender file, so you can look at it and work on it there.   python3 blend.py <camp.pkl or keep.pkl> <layout> <folder with the pictures> <out.blend>
import bpy, pickle, math, sys, numpy as np, os
D=pickle.load(open(sys.argv[1],'rb')); lay=int(sys.argv[2]); art=sys.argv[3]; forest=not isinstance(D,dict)
if forest:                                                      # the Titan Forest: our buildings, and plain trunks where the game's own trees stand (those are the game's, they are not in here)
    F=D; GF=pickle.load(open(os.environ['GAMEFOREST'],'rb')); D=dict(M=F[6],places=F[0],GV=[],GU=[],GC=[],GT=[],BV=[],BC=[],BT=[])
    pts=np.array(GF['path'],float); n=len(pts)
    for i,p in enumerate(pts):
        d=pts[(i+1)%n]-pts[i-1]; d/=np.linalg.norm(d); sd=np.array([-d[1],d[0]])
        for o,u in((-4.,.14),(4.,.86)): q=p+sd*o; D['GV'].append((q[0],0,q[1])); D['GU'].append((u,i*.9)); D['GC'].append(1.)
        j=(i+1)%n; D['GT']+=[i*2,i*2+1,j*2+1,i*2,j*2+1,j*2]
keep='WAYS' in D
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def mat(n,pic=None,alpha=0,vc=0,glow=0,gain=1.7,fade=0,tint=0):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.95; b.inputs['Specular IOR Level'].default_value=.1
    if pic:
        i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(os.path.join(art,pic),check_existing=True); i.image.pack(); g=t.nodes.new('ShaderNodeVectorMath'); g.operation='SCALE'; g.inputs[3].default_value=gain; t.links.new(i.outputs['Color'],g.inputs[0]); t.links.new(g.outputs[0],b.inputs['Base Color'])
        if tint: c=t.nodes.new('ShaderNodeVertexColor'); c.layer_name='Col'; q=t.nodes.new('ShaderNodeVectorMath'); q.operation='MULTIPLY'; t.links.new(g.outputs[0],q.inputs[0]); t.links.new(c.outputs['Color'],q.inputs[1]); t.links.new(q.outputs[0],b.inputs['Base Color'])
        if fade: c=t.nodes.new('ShaderNodeVertexColor'); c.layer_name='Col'; q=t.nodes.new('ShaderNodeMath'); q.operation='MULTIPLY'; t.links.new(i.outputs['Alpha'],q.inputs[0]); t.links.new(c.outputs['Color'],q.inputs[1]); t.links.new(q.outputs[0],b.inputs['Alpha'])
        if alpha: t.links.new(i.outputs['Alpha'],b.inputs['Alpha'])
        if glow: t.links.new(i.outputs['Color'],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=glow
    if vc: a=t.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; b.inputs['Base Color'].default_value=(0,0,0,1); b.inputs['Specular IOR Level'].default_value=0; t.links.new(a.outputs['Color'],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=1.      # as in the game: no light falls on them, their colours are painted
    return m
atlas='utgard_atlas.jpg' if keep and os.path.exists(os.path.join(art,'utgard_atlas.jpg')) else 'forest_atlas.jpg'
HOUSE=mat('House',atlas); LIGHT=mat('Lamps',atlas,glow=3); LEAF=mat('Leaves','forest_leaves.png',1,gain=3.2); ROAD=mat('Ground','forest_path.png',fade=1,gain=1.9); FAR=mat('Mountains',vc=1); GRASS=mat('Meadow','forest_ground.jpg' if forest else 'utgard_ground.jpg' if keep else 'camp_grass.jpg',tint=1); BARK=mat('Trunks of the game','forest_bark.jpg') if forest else None
sw=lambda v:np.stack([v[:,0],v[:,2],v[:,1]],1)                 # the game: y up, left handed. Blender: z up
def mesh(n,v,t,u=None,mats=(HOUSE,),col=None,which=None,nrm=None):
    me=bpy.data.meshes.new(n); t=np.asarray(t).reshape(-1,3); me.from_pydata(sw(np.asarray(v,float)).tolist(),[],t.tolist())
    for m in mats: me.materials.append(m)
    ix=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix)
    if u is not None: me.uv_layers.new(name='UVMap').data.foreach_set('uv',np.asarray(u,float)[ix].ravel().astype('f'))
    if col is not None: a=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.c_[np.asarray(col,float),np.ones(len(col))].ravel().astype('f'))
    if which is not None: me.polygons.foreach_set('material_index',np.asarray(which,'i'))
    if nrm is not None: me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); me.normals_split_custom_set_from_vertices(np.asarray(nrm,float)[:,[0,2,1]].tolist())      # round where the game shows it round
    return me
def coll(n): c=bpy.data.collections.new(n); sc.collection.children.link(c); return c
C={k:coll(k) for k in('Buildings','Trees','Rocks and hills','Ground','Far away')}; BIG=3000 if forest else 700; ME={}
used={p[0] for p in D['places'][lay]} if keep else {p[0] for p in D['places']}
if forest: s_far=1
for i in used:
    m=D['M'][i]; n,v,u,t=m[0],m[1],m[2],np.asarray(m[3]).reshape(-1,3); leaf=n.startswith('leaves'); w=None
    if not leaf:
        T=(u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int); w=(T[t[:,0]]==11).astype(int)
    ME[i]=mesh(n,v,t,u,(LEAF,) if leaf else (HOUSE,LIGHT),which=w,nrm=m[4])
for p in (D['places'][lay] if keep else D['places']):
    i,x,y,z,yaw=p[:5]; n=D['M'][i][0]; o=bpy.data.objects.new(n,ME[i]); o.location=(x,z,y); o.rotation_euler=(0,0,-math.radians(yaw))
    C['Trees' if n.startswith(('leaves','wood','shrub')) and n!='woodyard' else 'Rocks and hills' if n.startswith(('rocks','hill','knoll')) else 'Buildings'].objects.link(o)
import mathutils                                                # the meadow as the game lays it: squares of 24 m, the picture pushed about, lighter and darker, more yellow and more blue
N_=lambda x,z:.5+.5*mathutils.noise.noise((x,z,0.)); CELL=60 if forest else 24; S_=int(BIG*2/CELL)+1; gv=[];gu=[];gc=[];gt=[]
for i in range(S_*S_):
    a=len(gv); gt+=[a,a+1,a+2,a,a+2,a+3]
    for k in range(4):
        rt,up=int(k>1),int(k in(1,2)); x,z=i%S_+rt,i//S_+up; ny=.8+.2*(.6*N_(x*.33,z*.33)+.4*N_(x*.9+9,z*.9+4)); hue=.6*N_(x*.21+40,z*.21+7)+.4*N_(x*.57+2,z*.57+60)-.5
        gv.append(((x-S_/2)*CELL,-.03,(z-S_/2)*CELL)); gu.append((rt+.42*N_(x*.47+3,z*.47)+.8*N_(x*.19+70,z*.19+5),up+.42*N_(x*.47,z*.47+21)+.8*N_(x*.19+11,z*.19+90))); gc.append((ny*(1+.22*hue),ny*(1+.05*hue),ny*(1-.28*hue)))
me=mesh('meadow',gv,gt,gu,(GRASS,),col=gc); C['Ground'].objects.link(bpy.data.objects.new('meadow',me))
G=[D['WAYS'][lay]] if keep else [(D['GV'],D['GU'],D['GC'],D['GT'])]
for gv,gu,gc,gt in G:
    gv=np.array(gv,float); gv[:,1]+=.02; me=mesh('ways',gv,gt,np.array(gu),(ROAD,),col=np.repeat(np.array(gc,float).reshape(-1,1),3,1)); C['Ground'].objects.link(bpy.data.objects.new('ways',me))
if len(D['BV']): me=mesh('mountains',np.asarray(D['BV'],float)+(np.array([-10.,0,65.]) if 'small' not in sys.argv[2:3] and not os.environ.get('GAMEFOREST') and 'SHE' in D else 0),D['BT'],mats=(FAR,),col=np.asarray(D['BC'],float)**2.2)      # the camp's mountains stand around the middle of the map, as in the game; C['Far away'].objects.link(bpy.data.objects.new('mountains',me))
if forest:
    TY=['ThickTree1','ThickTree2','ThickTree3','ThickTree4','SkinnyTree1','SkinnyTree2','SkinnyTree3','SkinnyTree4']; TM=[]
    for k in range(8):
        pr=GF['prof'][k]; V=[];T=[];U=[]; n=10
        for j,(h,ox,oz,rad) in enumerate(pr):
            for i in range(n+1): a=2*math.pi*i/n; V.append((ox+math.cos(a)*rad,h,oz+math.sin(a)*rad)); U.append((i/n*3,h/14))
        for j in range(len(pr)-1):
            for i in range(n): a=j*(n+1)+i; T+=[a,a+n+1,a+n+2,a,a+n+2,a+1]
        TM.append(mesh('game_'+TY[k],V,T,U,(BARK,)))
    for nm,x,z in GF['base']: o=bpy.data.objects.new('game tree',TM[TY.index(nm)]); o.location=(x,z,0); C['Trees'].objects.link(o)
    for k,x,z,yaw in F[2]: o=bpy.data.objects.new('new tree',TM[int(k)]); o.location=(x,z,0); o.rotation_euler=(0,0,-math.radians(yaw)); C['Trees'].objects.link(o)
s=bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN')); s.data.energy=4.5; s.data.color=(1,.93,.82); s.data.angle=.03; s.rotation_euler=(math.radians(48),0,math.radians(35)); sc.collection.objects.link(s)
w=bpy.data.worlds.new('Sky'); w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.42,.56,.78,1); w.node_tree.nodes['Background'].inputs[1].default_value=1.1; sc.world=w
bpy.context.view_layer.update(); cam=bpy.data.objects.new('Camera',bpy.data.cameras.new('Camera')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.lens=24; cam.data.clip_end=4000
import mathutils
e,l=[mathutils.Vector(q) for q in eval(os.environ.get('CAM','((-120,130,42),(-195,45,0))'))]; cam.location=e; cam.rotation_euler=(l-e).to_track_quat('-Z','Y').to_euler()
sc.view_settings.view_transform='Standard'
for scr in bpy.data.screens:
    for a in scr.areas:
        if a.type=='VIEW_3D': a.spaces[0].shading.type='MATERIAL'; a.spaces[0].clip_end=4000
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[4],compress=True); print('saved',len(bpy.data.objects),'things')
if len(sys.argv)>5:
    sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True; sc.cycles.max_bounces=3; sc.render.resolution_x=1280; sc.render.resolution_y=720; sc.render.filepath=sys.argv[5]; bpy.ops.render.render(write_still=True)
