# puts the new houses, furniture and props of the game into the Blender map, in place of the old ones
import bpy,pickle,math,numpy as np
from mathutils import Matrix
F='/tmp/map/before175.blend'; bpy.ops.wm.open_mainfile(filepath=F)
PRE,PIE,INS,_=pickle.load(open('tm/town_map.pkl','rb')); log=open('tm.log').read(); NB=eval(log[log.index("[('House_"):].split('\n')[0])
def coll(n):
    c=bpy.data.collections.get(n)
    if not c: c=bpy.data.collections.new(n); bpy.context.scene.collection.children.link(c)
    return c
gone=[]; old=[n for n,_,_ in NB]; keep=('Washing',)
for o in list(bpy.data.objects):
    n=o.name
    if any(n==h or n.startswith(h+'_floor') for h in old) or n in('Yeager_House','Garrison_Headquarters_inside') or n.startswith(('Yeager_House_','Yeager_Basement')) and 'ruin' not in n or n.startswith('Church_') and n.endswith('_inside') or bpy.data.collections['09 Props'] in o.users_collection and not n.startswith(keep): gone.append(n); bpy.data.objects.remove(o)
m=bpy.data.materials.new('Game sheet'); m.use_nodes=True; N=m.node_tree.nodes; L=m.node_tree.links.new; P=N['Principled BSDF']; P.inputs['Roughness'].default_value=.95; P.inputs['Specular IOR Level'].default_value=.1; i=N.new('ShaderNodeTexImage'); i.image=bpy.data.images.load('/root/x/DoggoMods-1.0.0/source/mods/DoggoLeveling/art/shig_sheet.jpg'); i.image.pack(); L(i.outputs[0],P.inputs[0])
C=np.array([[1,0,0],[0,0,1],[0,1,0.]]); ME={}
def mesh(k,name):
    if k not in ME:
        p,u,_,_=PRE[k]; q=np.round(p@C,4); v,ix=np.unique(q,axis=0,return_inverse=True); t=ix.reshape(-1,3)[:,::-1]; uu=u.reshape(-1,3,2)[:,::-1].reshape(-1,2); ok=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2]); me=bpy.data.meshes.new(name); me.from_pydata(v.tolist(),[],t[ok].tolist()); me.uv_layers.new().data.foreach_set('uv',uu.reshape(-1,3,2)[ok].ravel()); me.materials.append(m); ME[k]=me
    return ME[k]
import re
S=pickle.load(open('tm/names.pkl','rb')); n=0
for far,fg,a,c,nm in S:
    if nm.split(' ')[0] in('trees','wood','garden') or nm.startswith(('Outer','Inner','Water','pier','boat','Stone','tower')) or nm in('hq',) or re.fullmatch(r'church\d',nm): continue
    cl=coll('09 Props' if nm.startswith('props') else '13 New houses, inside and out')
    for j in range(a,a+c):
        k,x,y,z,w,s=INS[j]; nn=nm.split(' ')[0] if nm.startswith('props') else nm.capitalize()
        if nm.startswith('props'): nn='Prop'
        if len(PRE[k][0])==54: continue      # bushes are there already
        o=bpy.data.objects.new('%s_%d'%(nn,n),mesh(k,nn)); o.location=(x,z,y); o.rotation_euler=(0,0,w); o.scale=(s,s,s); cl.objects.link(o); n+=1
print('out',len(gone),'in',n,'meshes',len(ME)); bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.ops.wm.save_as_mainfile(filepath='/tmp/map/new.blend',compress=True)
