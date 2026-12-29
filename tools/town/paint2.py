# The castle and the bridges of the game's Shiganshina, painted anew: stone on their walls, slate on their roofs, and the windows where they always were.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from house import *; import pickle,cv2
i_,M=pickle.load(open('ghouse.pkl','rb')); NAME,TEXN,RES,SPP=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
bpy.ops.wm.read_factory_settings(use_empty=True); MADE.clear(); sc=bpy.context.scene; m=[m for m in M.values() if m['name']==NAME][0]; v=m['v'][:,[0,2,1]]; t=np.concatenate([x.reshape(-1,3) for x in m['t']])[:,::-1]; uv=m['uv']; old=cv2.imread('g/'+TEXN+'.png').astype(np.float32)/255; H=old.shape[0]
b=Build(MATS,SIZE); r=np.random.default_rng(5); cen=lambda q:old[int(np.clip((1-q[1])*H,0,H-1)),int(np.clip(q[0]*H,0,H-1))]
for a in t:
    p=v[a]; n=np.cross(p[1]-p[0],p[2]-p[0]); ar=np.linalg.norm(n)/2
    if ar<1e-6: continue
    n/=2*ar; c=np.mean([cen(uv[a].mean(0)*.6+uv[k]*.4) for k in a],0); red=c[2]>c[0]*1.25 and c[2]>c[1]*1.15; blue=c[0]>c[2]*1.12
    if n[2]>.3: mat,ti=('roof_slate',(1,1,1)) if n[2]<.92 else ('wall_stone',(.92,.9,.86))
    elif n[2]<-.3: mat,ti='wall_stone',(.6,.6,.6)
    elif NAME!='Castle' and n[2]>.9: mat,ti='planks',(1,1,1)
    else: mat,ti='wall_stone',(1,.98,.94)
    if NAME!='Castle' and n[2]>.2: mat,ti=('roof_slate',(1,1,1)) if p[:,2].max()>20 else ('cobble' if 'cobble' in SIZE else 'wall_stone',(1,1,1))
    ax=np.cross(n,Z); b.face(p,mat,ti,ax if np.linalg.norm(ax)>.1 else V(1,0,0))
hi=bpy.data.objects.new('high',b.mesh('high')); sc.collection.objects.link(hi); low=bpy.data.meshes.new('low'); low.from_pydata(v.tolist(),[],t.tolist()); u=low.uv_layers.new(name='UV'); u.data.foreach_set('uv',uv[t.ravel()].ravel()); lo=bpy.data.objects.new('low',low); sc.collection.objects.link(lo)
for a_ in('visible_diffuse','visible_glossy','visible_transmission','visible_shadow'): setattr(lo,a_,False)
mt=bpy.data.materials.new('low'); mt.use_nodes=True; im=bpy.data.images.new('bake',RES,RES); nd=mt.node_tree.nodes.new('ShaderNodeTexImage'); nd.image=im; mt.node_tree.nodes.active=nd; low.materials.append(mt)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(1,1,1,1); w.node_tree.nodes['Background'].inputs[1].default_value=1.25
sc.render.engine='CYCLES'; sc.cycles.samples=SPP; sc.cycles.max_bounces=3; bpy.ops.object.select_all(action='DESELECT'); hi.select_set(True); lo.select_set(True); bpy.context.view_layer.objects.active=lo; bk=sc.render.bake; bk.use_selected_to_active=True; bk.cage_extrusion=.05; bk.max_ray_distance=.15; bk.margin=8; bk.use_pass_direct=bk.use_pass_indirect=bk.use_pass_diffuse=bk.use_pass_glossy=bk.use_pass_emit=True
bpy.ops.object.bake(type='COMBINED'); f=os.path.abspath(f'paint/{NAME}_raw.png'); im.filepath_raw=f; im.file_format='PNG'; im.save()
q=cv2.fastNlMeansDenoisingColored(cv2.imread(f),None,2,3,3,9).astype(np.float32)/255; o=cv2.resize(old,(RES,RES),interpolation=cv2.INTER_CUBIC); L=o.mean(2); base=cv2.GaussianBlur(L,(0,0),RES/50); dark=np.clip((base*.62-L)/(base*.25+1e-3),0,1)[...,None]; out=q*(1-dark)+np.clip(o*np.float32([1.1,.95,.85]),0,1)*dark   # what is much darker than its surroundings is a window, a door or a joint: it stays
cv2.imwrite(f'paint/{TEXN}_0.png',np.uint8(np.clip(out,0,1)*255)); print('painted',NAME)
