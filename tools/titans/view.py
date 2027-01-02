# draws a titan mesh: python3 view.py <pickle with v,tris(list),uv per corner or vertex> out.png
import bpy,pickle,numpy as np,math,sys
def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
    for r,e in(((.95,.1,.55),3.2),((1.2,0,-2.2),1.2)):
        s=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); s.data.energy=e; s.data.angle=.15; s.rotation_euler=r; sc.collection.objects.link(s)
    w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.55,.7,1); w.node_tree.nodes['Background'].inputs[1].default_value=.55
    c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True; sc.view_settings.view_transform='Standard'; return sc,c
def material(name,pic,col=(1,1,1),nrm=None,rough=.6):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=rough; lin=[max(0,x)**2.2 for x in col]
    if pic:
        t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(pic); x=nt.nodes.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.inputs[7].default_value=(*lin,1); nt.links.new(t.outputs[0],x.inputs[6]); nt.links.new(x.outputs[2],b.inputs['Base Color'])
    else: b.inputs['Base Color'].default_value=(*lin,1)
    if nrm:
        n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(nrm); n.image.colorspace_settings.name='Non-Color'; u=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs[0],u.inputs[1]); nt.links.new(u.outputs[0],b.inputs['Normal'])
    return m
def add(sc,v,tri,cuv,mi,mats,loc=(0,0,0),yaw=0,normals=None):     # unity to blender: x,y,z -> -x,-z... here (x,z,y) mirrors, so the corners are turned round
    q=np.stack([-v[:,0],-v[:,2],v[:,1]],1); me=bpy.data.meshes.new('m'); me.from_pydata(q.tolist(),[],tri[:,::-1].tolist()); l=me.uv_layers.new(); l.data.foreach_set("uv",np.asarray(cuv,np.float32).reshape(-1,3,2)[:,::-1].ravel()); me.polygons.foreach_set('material_index',np.asarray(mi,np.int32)); me.polygons.foreach_set('use_smooth',np.ones(len(tri),bool))
    for m in mats: me.materials.append(m)
    if normals is not None: me.normals_split_custom_set_from_vertices(np.stack([-normals[:,0],-normals[:,2],normals[:,1]],1).tolist())
    o=bpy.data.objects.new('m',me); o.location=loc; o.rotation_euler=(0,0,yaw); sc.collection.objects.link(o); return o
def shot(sc,c,eye,at,w,h,f,ortho=None,lens=50):
    from mathutils import Vector
    c.location=eye; c.rotation_euler=(Vector(at)-Vector(eye)).to_track_quat('-Z','Y').to_euler(); c.data.type='ORTHO' if ortho else 'PERSP'; c.data.ortho_scale=ortho or 1; c.data.lens=lens; sc.render.resolution_x=w; sc.render.resolution_y=h; sc.render.filepath=f; bpy.ops.render.render(write_still=True)
