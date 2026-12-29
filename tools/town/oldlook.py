import bpy,pickle,numpy as np,math
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; pre,dirt,FILL,BL,SP,TIT=pickle.load(open('om/old_map.pkl','rb')); C=np.array([[1,0,0],[0,0,1],[0,1,0.]])
def mat(n,f,rep):
    m=bpy.data.materials.new(n); m.use_nodes=True; N=m.node_tree.nodes; K=m.node_tree.links.new; N.clear(); i=N.new('ShaderNodeTexImage'); i.image=bpy.data.images.load('/tmp/map/om/'+f); e=N.new('ShaderNodeEmission'); g=N.new('ShaderNodeNewGeometry'); t=N.new('ShaderNodeBsdfTransparent'); x=N.new('ShaderNodeMixShader'); K(i.outputs[0],e.inputs[0]); K(g.outputs['Backfacing'],x.inputs[0]); K(e.outputs[0],x.inputs[1]); K(t.outputs[0],x.inputs[2]); K(x.outputs[0],N.new('ShaderNodeOutputMaterial').inputs[0]); return m
def add(p,u,m):
    t=np.arange(len(p)).reshape(-1,3)[:,::-1]; me=bpy.data.meshes.new('m'); me.from_pydata((p@C).tolist(),[],t.tolist()); me.uv_layers.new().data.foreach_set('uv',u[t.ravel()].ravel()); me.materials.append(m); sc.collection.objects.link(bpy.data.objects.new('o',me))
s=mat('s','old_sheet.png',0)
for n,p,u,c in pre: add(p,u,s)
d=np.c_[dirt[:,0],np.full(len(dirt),.1),dirt[:,1]]; add(d,dirt/2,mat('d','old_dirt.png',1)); g=np.array([[-500,.05,-500],[-500,.05,500],[500,.05,500],[-500,.05,-500],[500,.05,500],[500,.05,-500.]]); add(g,g[:,[0,2]]/2,mat('g','old_grass.png',1))
for b in BL:                                             # what titans go round: red
    ca,sa=math.cos(b[4]),math.sin(b[4]); q=[(x*b[2]/2,z*b[3]/2) for x,z in((-1,-1),(-1,1),(1,1),(1,-1))]; 
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.62,.9,1)
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.clip_end=3000; c.data.angle=math.radians(80); sc.render.engine='CYCLES'; sc.cycles.samples=8; sc.cycles.max_bounces=1; sc.cycles.transparent_max_bounces=8; sc.render.resolution_x=960; sc.render.resolution_y=540; sc.view_settings.view_transform='Standard'
for i,(a,b) in enumerate((((0,284,138),(0,100,40)),((6,150,3),(-5,60,8)),((-34,-60,25),(-34,-150,25)),((-150,-90,30),(-165,60,0)),((-93,33,3),(-101.9,26.6,1)),((4,275,137.5),(1,285,135.5)))): c.location=a; c.rotation_euler=(Vector(b)-Vector(a)).to_track_quat('-Z','Y').to_euler(); sc.render.filepath='/tmp/map/ol%d.png'%i; bpy.ops.render.render(write_still=True)
