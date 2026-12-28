# Puts a whole map into a Blender file, so you can look at it and work on it there.   python3 blend.py <camp.pkl or keep.pkl> <layout> <folder with the pictures> <out.blend>
import bpy, pickle, math, sys, numpy as np, os
D=pickle.load(open(sys.argv[1],'rb')); lay=int(sys.argv[2]); art=sys.argv[3]; keep='WAYS' in D
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def mat(n,pic=None,alpha=0,vc=0,glow=0,gain=1.7,fade=0):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.95; b.inputs['Specular IOR Level'].default_value=.1
    if pic:
        i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(os.path.join(art,pic),check_existing=True); i.image.pack(); g=t.nodes.new('ShaderNodeVectorMath'); g.operation='SCALE'; g.inputs[3].default_value=gain; t.links.new(i.outputs['Color'],g.inputs[0]); t.links.new(g.outputs[0],b.inputs['Base Color'])
        if fade: c=t.nodes.new('ShaderNodeVertexColor'); c.layer_name='Col'; q=t.nodes.new('ShaderNodeMath'); q.operation='MULTIPLY'; t.links.new(i.outputs['Alpha'],q.inputs[0]); t.links.new(c.outputs['Color'],q.inputs[1]); t.links.new(q.outputs[0],b.inputs['Alpha'])
        if alpha: t.links.new(i.outputs['Alpha'],b.inputs['Alpha'])
        if glow: t.links.new(i.outputs['Color'],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=glow
    if vc: a=t.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; t.links.new(a.outputs['Color'],b.inputs['Base Color'])
    return m
atlas='utgard_atlas.jpg' if keep and os.path.exists(os.path.join(art,'utgard_atlas.jpg')) else 'forest_atlas.jpg'
HOUSE=mat('House',atlas); LIGHT=mat('Lamps',atlas,glow=3); LEAF=mat('Leaves','forest_leaves.png',1,gain=3.2); ROAD=mat('Ground','forest_path.png',fade=1,gain=1.9); FAR=mat('Mountains',vc=1); GRASS=mat('Meadow','camp_grass.jpg')
sw=lambda v:np.stack([v[:,0],v[:,2],v[:,1]],1)                 # the game: y up, left handed. Blender: z up
def mesh(n,v,t,u=None,mats=(HOUSE,),col=None,which=None):
    me=bpy.data.meshes.new(n); t=np.asarray(t).reshape(-1,3); me.from_pydata(sw(np.asarray(v,float)).tolist(),[],t.tolist())
    for m in mats: me.materials.append(m)
    ix=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix)
    if u is not None: me.uv_layers.new(name='UVMap').data.foreach_set('uv',np.asarray(u,float)[ix].ravel().astype('f'))
    if col is not None: a=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.c_[np.asarray(col,float),np.ones(len(col))].ravel().astype('f'))
    if which is not None: me.polygons.foreach_set('material_index',np.asarray(which,'i'))
    me.validate(); return me
def coll(n): c=bpy.data.collections.new(n); sc.collection.children.link(c); return c
C={k:coll(k) for k in('Buildings','Trees','Rocks and hills','Ground','Far away')}; ME={}
used={p[0] for p in D['places'][lay]} if keep else {p[0] for p in D['places']}
for i in used:
    m=D['M'][i]; n,v,u,t=m[0],m[1],m[2],np.asarray(m[3]).reshape(-1,3); leaf=n.startswith('leaves'); w=None
    if not leaf:
        T=(u[:,0]*4).astype(int)+4*((1-u[:,1])*4).astype(int); w=(T[t[:,0]]==11).astype(int)
    ME[i]=mesh(n,v,t,u,(LEAF,) if leaf else (HOUSE,LIGHT),which=w)
for p in (D['places'][lay] if keep else D['places']):
    i,x,y,z,yaw=p[:5]; n=D['M'][i][0]; o=bpy.data.objects.new(n,ME[i]); o.location=(x,z,y); o.rotation_euler=(0,0,-math.radians(yaw))
    C['Trees' if n.startswith(('leaves','wood')) and n!='woodyard' else 'Rocks and hills' if n.startswith(('rocks','hill','knoll')) else 'Buildings'].objects.link(o)
g=700; me=mesh('meadow',[(-g,-.03,-g),(-g,-.03,g),(g,-.03,g),(g,-.03,-g)],[0,1,2,0,2,3],[(0,0),(0,g/12),(g/12,g/12),(g/12,0)],(GRASS,)); C['Ground'].objects.link(bpy.data.objects.new('meadow',me))
G=[D['WAYS'][lay]] if keep else [(D['GV'],D['GU'],D['GC'],D['GT'])]
for gv,gu,gc,gt in G:
    gv=np.array(gv,float); gv[:,1]+=.02; me=mesh('ways',gv,gt,np.array(gu),(ROAD,),col=np.repeat(np.array(gc,float).reshape(-1,1),3,1)); C['Ground'].objects.link(bpy.data.objects.new('ways',me))
me=mesh('mountains',D['BV'],D['BT'],mats=(FAR,),col=D['BC']); C['Far away'].objects.link(bpy.data.objects.new('mountains',me))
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
