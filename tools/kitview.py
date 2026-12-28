# The whole kit side by side in a Blender file.   python3 kitview.py kit.pkl atlas.jpg out.blend [picture.jpg]
import bpy, pickle, sys, math, mathutils, numpy as np
K=pickle.load(open(sys.argv[1],'rb')); TILES='LOG PLANK DARK SHINGLE STONE CANVAS METAL ROPE THATCH LEAVES BOOKS GLOW DIRT RINGS WINDOW FLAG'.split()
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def mat(n,glow):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.85; i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(sys.argv[2],check_existing=True); i.image.pack(); g=t.nodes.new('ShaderNodeVectorMath'); g.operation='SCALE'; g.inputs[3].default_value=1.7; t.links.new(i.outputs[0],g.inputs[0]); t.links.new(g.outputs[0],b.inputs['Base Color'])
    if glow: t.links.new(i.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=2.5
    return m
M=[mat('House',0),mat('Lamps',1)]; x=z=0; row=0
for n,q in K.items():
    s={'crate':.5}.get(n,.5 if n.startswith('rock') else 1); v=q['v']*s; v=v[:,[0,2,1]]; T=np.array([TILES.index(a) for a in q['tile']]); u=np.stack([((T%4)*512+32+q['u'][:,0]*448)/2048,1-((T//4)*512+32+(1-q['u'][:,1])*448)/2048],1)
    me=bpy.data.meshes.new(n); me.from_pydata(v.tolist(),[],q['t'][:,::-1].tolist()); [me.materials.append(m) for m in M]; ix=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix); me.uv_layers.new(name='UVMap').data.foreach_set('uv',u[ix].ravel().astype('f')); me.polygons.foreach_set('material_index',(T[q['t'][:,0]]==11).astype('i')); me.normals_split_custom_set_from_vertices(q['n'][:,[0,2,1]].tolist())
    o=bpy.data.objects.new(n,me); w=np.ptp(v[:,0]); 
    if x+w>9: x=0; row+=1
    o.location=(x-v[:,0].min(),row*2.6,-v[:,2].min()); x+=w+.45; sc.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=60); g=bpy.data.materials.new('floor'); g.use_nodes=True; g.node_tree.nodes['Principled BSDF'].inputs[0].default_value=(.2,.2,.19,1); bpy.context.object.data.materials.append(g)
s=bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN')); s.data.energy=3.5; s.data.angle=.1; s.rotation_euler=(.8,.15,-.5); sc.collection.objects.link(s); w=bpy.data.worlds.new('w'); w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.6,.7,.85,1); w.node_tree.nodes['Background'].inputs[1].default_value=.6; sc.world=w
cam=bpy.data.objects.new('Camera',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; e,l=mathutils.Vector((4.5,-6.5,6.5)),mathutils.Vector((4.5,4.6,.5)); cam.location=e; cam.rotation_euler=(l-e).to_track_quat('-Z','Y').to_euler(); cam.data.lens=34; sc.view_settings.view_transform='Standard'
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[3],compress=True)
if len(sys.argv)>4: sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True; sc.render.resolution_x=1600; sc.render.resolution_y=1000; sc.render.image_settings.file_format='JPEG'; sc.render.filepath=sys.argv[4]; bpy.ops.render.render(write_still=True)
