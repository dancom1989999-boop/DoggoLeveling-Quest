# The Attack Titan into the file with the bosses: the new body, both skins, and his moves one after another.
import sys; sys.path.insert(0,'/root/x/quest/tools'); import bpy,mathutils,numpy as np
from erenpak import *; from aperock import things
IN,OUT=sys.argv[1:3]; A='/root/x/DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'; p=ErenPak(A+'eren.pak'); bpy.ops.wm.open_mainfile(filepath=IN); sc=bpy.context.scene
for c in [c for c in bpy.data.collections if c.name.startswith('Attack Titan')]: [bpy.data.objects.remove(o,do_unlink=True) for o in list(c.objects)]; bpy.data.collections.remove(c)
col=bpy.data.collections.new('Attack Titan'); sc.collection.children.link(col); C=np.array([[-1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1.]]); X=102; OFF=int(sc.frame_end)+60
K=dict(zip('Hips Head LArm RArm LFore RFore LHand RHand LUp RUp LLeg RLeg LFoot RFoot Chest Neck'.split(),p.key)); inv={v:k for k,v in K.items()}; nm=[inv.get(i,'bone %02d'%i) for i in range(p.nb)]; first=p.nb-6
for i,n in enumerate(('Left arm soft','Right arm soft','Left forearm soft','Right forearm soft','Left chest','Right chest')): nm[first+i]=n
rq=np.array([r[4:] for r in p.rest]); P,Q=p.fk(rq,p.rest[0][1:4]); M=np.tile(np.eye(4),(p.nb,1,1)); 
def mats(P,Q): m=np.tile(np.eye(4),(p.nb,1,1)); [m.__setitem__((slice(None),slice(0,3),k),rot(Q,np.tile(np.eye(3)[k],(p.nb,1)))) for k in range(3)]; m[:,:3,3]=P; return m
B4=np.tile(np.eye(4),(p.nb,1,1)); B4[:,:3]=p.B; R0=mats(P,Q); RI=np.linalg.inv(R0@B4); v0,_=p.skin(rq,p.rest[0][1:4])
arm=bpy.data.armatures.new('Attack Titan skeleton'); ao=bpy.data.objects.new('Attack Titan skeleton',arm); col.objects.link(ao); bpy.context.view_layer.objects.active=ao; bpy.ops.object.mode_set(mode='EDIT'); eb=[]
for i,r in enumerate(p.rest):
    e=arm.edit_bones.new(nm[i]); h=mathutils.Vector((C@np.array([*P[i],1]))[:3]); ch=[j for j in range(p.nb) if p.rest[j][0]==i and j<first]; t=mathutils.Vector((C@np.array([*P[ch[0]],1]))[:3]) if ch else h+mathutils.Vector((0,0,.4)); e.head=h; e.tail=t if (t-h).length>.05 else h+mathutils.Vector((0,0,.3)); eb.append(e)
    if r[0]>=0: e.parent=eb[r[0]]
bpy.ops.object.mode_set(mode='OBJECT'); ao.location=(X,0,0); arm.display_type='STICK'
def mat(n,d,nrm,glow=None,f=0):
    m=bpy.data.materials.new('Attack Titan '+n); m.use_nodes=True; nt=m.node_tree; S=nt.nodes['Principled BSDF']; S.inputs['Roughness'].default_value=.6
    def img(f,nc=False): t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(A+f,check_existing=True); t.image.pack(); t.image.colorspace_settings.name='Non-Color' if nc else 'sRGB'; return t.outputs[0]
    base=img('eren_%s.jpg'%d)
    if glow:
        x=nt.nodes.new('ShaderNodeMix'); x.data_type='RGBA'; nt.links.new(base,x.inputs[6]); nt.links.new(img('eren_%s_fire.jpg'%d),x.inputs[7]); nt.links.new(x.outputs[2],S.inputs['Base Color']); nt.links.new(img('eren_%s_glow.jpg'%d),S.inputs['Emission Color']); s=S.inputs['Emission Strength']
        for a,b in f: s.default_value=2.2*b; s.keyframe_insert('default_value',frame=a); x.inputs[0].default_value=b; x.inputs[0].keyframe_insert('default_value',frame=a)
    else: nt.links.new(base,S.inputs['Base Color'])
    if nrm: q=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(img('eren_%s_n.jpg'%d,True),q.inputs['Color']); nt.links.new(q.outputs[0],S.inputs['Normal'])
    return m
label=[(1,'Stance',2),(2,'Walk',2),(3,'Run',3),(14,'Jab, cross, hook',1),(5,'Haymaker',1),(15,'Uppercut',1),(16,'Shoulder charge',1),(17,'Both fists down',1),(20,'Steps back',1),(22,'Steps aside',1),(12,'Loses his balance, nape open',1),(11,'He burns',1),(19,'Burning flurry',1),(17,'Burning slam',1),(18,'Too hot, back open',1),(13,'Beaten',1)]
seq=[]; marks=[]; fire=None
for k,n,times in label:
    marks.append((len(seq)+1,n)); m=p.moves[k]
    if k==11: fire=len(seq)+31
    for _ in range(times): seq+=[(m['q'][i],m['hip'][i],m['goes'][i]) for i in range(len(m['q'])-(1 if m['loop'] else 0))]
    if k not in(1,2,3,13): g=p.moves[1]; seq+=[(g['q'][i],g['hip'][i],(0,0)) for i in range(10)]
# from one move into the next without a jump
def blend(seq,cuts,w=5):
    S=[(q.copy(),h.copy(),np.array(g,float)) for q,h,g in seq]
    for c in cuts:
        a=seq[c-2]
        for j in range(w):
            if c-1+j>=len(S): break
            u=(j+1)/(w+1); u=u*u*(3-2*u); q=S[c-1+j][0]; s=np.sign((a[0]*q).sum(-1,keepdims=True)); q=a[0]*s*(1-u)+q*u; S[c-1+j]=(q/np.linalg.norm(q,axis=-1,keepdims=True),a[1]*(1-u)+S[c-1+j][1]*u,S[c-1+j][2])
    return S
cuts=[]; at=0
for (f,n),(k,_,times) in zip(marks,label):
    if f>1: cuts.append(f)
    if k not in(1,2,3,13): cuts.append(f+len(p.moves[k]['q'])*1)
seq=blend(seq,cuts); F=[(OFF+1,0),(OFF+fire-3,0),(OFF+fire+3,1)]; ML=[mat('body','body',1,1,F),mat('face','face',1,1,F),mat('hair','hair',0)]
me=bpy.data.meshes.new('Attack Titan'); T=np.concatenate(p.T)[:,[0,2,1]]; me.from_pydata(((C[:3,:3]@v0.T).T).tolist(),[],T.tolist()); [me.materials.append(m) for m in ML]; me.polygons.foreach_set('material_index',np.concatenate([np.full(len(t),i) for i,t in enumerate(p.T)])); l=me.uv_layers.new(name='UV'); ix=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix); l.data.foreach_set('uv',p.V['uv'][ix].ravel()); me.polygons.foreach_set('use_smooth',[True]*len(T))
o=bpy.data.objects.new('Attack Titan - Body',me); col.objects.link(o); o.parent=ao; md=o.modifiers.new('Skeleton','ARMATURE'); md.object=ao
W=np.zeros((p.nv,p.nb)); [np.add.at(W,(np.arange(p.nv),p.V['b'][:,k]),p.V['w'][:,k]/255.) for k in range(4)]
for i in range(p.nb):
    q=np.nonzero(W[:,i]>.003)[0]
    if len(q): g=o.vertex_groups.new(name=nm[i]); [g.add([int(x)],float(W[x,i]),'REPLACE') for x in q]
L=[np.array(arm.bones[n].matrix_local) for n in nm]; Ci=np.linalg.inv(C); a=bpy.data.actions.new('Attack Titan - all moves'); a.use_fake_user=True; ao.animation_data_create(); ao.animation_data.action=a; a.slots.new(id_type='OBJECT',name=ao.name); ao.animation_data.action_slot=a.slots[0]; bag=a.layers.new('Layer').strips.new(type='KEYFRAME').channelbag(a.slots[0],ensure=True); V=np.zeros((len(seq),p.nb,7)); last=[None]*p.nb
for b in ao.pose.bones: b.rotation_mode='QUATERNION'
for f,(q,h,g) in enumerate(seq):
    Pf,Qf=p.fk(q,np.array(h)+[g[0],0,g[1]]); D=C@mats(Pf,Qf)@B4@RI@Ci; Z=D@np.array(L)
    for i in range(p.nb):
        j=p.rest[i][0]; m=np.linalg.inv((Z[j]@np.linalg.inv(L[j])@L[i]) if j>=0 else L[i])@Z[i]; lo,r_,_=mathutils.Matrix(m).decompose()
        if last[i] is not None and last[i].dot(r_)<0: r_=-r_
        last[i]=r_; V[f,i]=[*lo,*r_]
t=np.arange(len(seq))+1.+OFF
for i in range(p.nb):
    for path,s,k in(('location',0,3),('rotation_quaternion',3,4)):
        if path=='location' and i: continue
        for c in range(k): fc=bag.fcurves.new('pose.bones["%s"].%s'%(nm[i],path),index=c); fc.keyframe_points.add(len(t)); fc.keyframe_points.foreach_set('co',np.stack([t,V[:,i,s+c]],1).ravel().astype('f4')); fc.update()
for f,n in marks: sc.timeline_markers.new(('ATTACK TITAN: ' if f==1 else '')+n,frame=OFF+f)
sc.frame_end=OFF+len(seq); sc.frame_set(OFF+1)
for scr in bpy.data.screens:
    for ar in scr.areas:
        if ar.type=='VIEW_3D': r=ar.spaces.active.region_3d; r.view_perspective='PERSP'; r.view_location=(X-14,-6,10); r.view_distance=72; r.view_rotation=mathutils.Euler((1.33,0,.25)).to_quaternion()
bpy.ops.object.select_all(action='DESELECT'); ao.show_in_front=False; bpy.context.view_layer.objects.active=ao; arm.display_type='WIRE'; ao.hide_set(True); bpy.ops.wm.save_as_mainfile(filepath=OUT,compress=True); print('saved',len(seq),marks)
if len(sys.argv)>3:
    sc.render.engine='CYCLES'; sc.cycles.samples=8; sc.cycles.use_denoising=False; sc.render.resolution_x=420; sc.render.resolution_y=420; cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.location=(X+34,-44,15); d=mathutils.Vector((X,-6,9))-cam.location; cam.rotation_euler=d.to_track_quat('-Z','Y').to_euler(); cam.data.lens=44
    for c in bpy.data.collections:
        if c.name!='Attack Titan': c.hide_render=True
    M_=dict((n,OFF+f) for f,n in marks); from PIL import Image; fr=[M_['Jab, cross, hook']+26,M_['Uppercut']+22,M_['Both fists down']+36,M_['Loses his balance, nape open']+33,M_['Loses his balance, nape open']+120,M_['He burns']+55,M_['Burning flurry']+74,M_['Too hot, back open']+90]; im=Image.new('RGB',(1680,840))
    for i,f in enumerate(fr): sc.frame_set(f); sc.render.filepath='/tmp/bl/g.png'; bpy.ops.render.render(write_still=True); im.paste(Image.open('/tmp/bl/g.png').convert('RGB'),(i%4*420,i//4*420))
    im.save('/tmp/bl/erenall.png')
