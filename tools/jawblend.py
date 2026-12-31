# The Jaw or the Colossal Titans into the file with the bosses, as they are in the mod: skin, skeleton and all their moves one after another.
# python3 jawblend.py in.blend out.blend [porco falco bert]
import sys; sys.path.insert(0,'/root/x/quest/tools'); import bpy,mathutils,re,numpy as np
from erenpak import *
IN,OUT=sys.argv[1:3]; DO=sys.argv[3:] or ["porco","falco","bert"]; A='/root/x/DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'; bpy.ops.wm.open_mainfile(filepath=IN); sc=bpy.context.scene; C=np.array([[-1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1.]])
ONE={'porco':('Jaw Titan - Porco',134,('body','face','hair')),'falco':('Jaw Titan - Falco',154,('body','face','hair')),'bert':('Colossal Titan - Bertholdt',205,('body','head','limbs')),'armin':('Colossal Titan - Armin',265,('body','head','limbs')),
 'rod':('Rod Reiss Titan',350,('body','front','head')),'ymir':('Ymir Founding Titan',470,('body','bone','hair')),'founder':('Eren Founding Titan',590,('bone','head','hair'))}
NEW=('rod','ymir','founder')
BIG=[(0,'Stands'),(1,'Walk'),(2,'Turns'),(3,'Left hand down'),(4,'Right hand down'),(5,'Sweep left'),(6,'Sweep right'),(7,'Kick'),(8,'Stomp'),(9,'Wipes his nape'),(10,'Draws himself up'),(11,'Steam'),(12,'Steam ends'),(13,'Roar'),(14,'Throws rubble'),(15,'On his knees'),(16,'Beaten'),(17,'Arises')]
NOTES={'bert':BIG+[(18,'Back of the hand'),(19,'Reaches out')],'armin':BIG+[(18,'Three punches'),(19,'Clap')],
'porco':[(0,'Rest'),(1,'On guard'),(2,'Walk'),(3,'Run'),(4,'Clings to a tree'),(5,'Climbs'),(6,'Leaps'),(8,'Lands'),(9,'Bite'),(10,'Left claw'),(11,'Right claw'),(12,'Flurry'),(13,'Pounce'),(14,'Roar'),(17,'Hand over his nape'),(15,'Knocked down, nape free'),(16,'Beaten')],
 'falco':[(0,'Rest'),(1,'On guard'),(2,'Walk'),(6,'Takes off'),(5,'Hovers'),(3,'Flies'),(4,'Glides'),(8,'Dives'),(9,'Talons'),(7,'Lands'),(10,'Screech'),(11,'Gust'),(12,'Claws'),(13,'Bite'),(14,'Falls'),(15,'Crashed, nape free'),(16,'Beaten'),(17,'On a branch')]}
for w_ in NEW:                                                  # the names of their moves are in the code
    e_=re.search(r'enum \{ (IDLE.*?)MOVES',open('/root/x/quest/src/%s.c'%w_).read(),re.S)[1]; NOTES[w_]=[(i,x.strip().capitalize()) for i,x in enumerate(y for y in e_.split(',') if y.strip())]
def names_(who):
    s=open('/root/%s/%s/out/notes.md'%('jaw' if who in('porco','falco') else 'col',who)).read(); d={}
    if who!='falco':
        for n,x in re.findall(r'(\d+) (\w+)',s.split('0 Hips')[1].join(['0 Hips','']).split('\n')[0].replace('**','')): d.setdefault(int(n),x)
    else:
        for n,x in re.findall(r'\| (\d+) (\w+) (?=\|)|\| (\d+) \| (\w+) \|',s) and [(a,b) for a,b in re.findall(r'\| (\d+) \| (\w+) \|',s.split('## Moves')[0])]: d.setdefault(int(n),x)
    return d
for c in [c for c in bpy.data.collections if c.name in [ONE[w][0] for w in DO]]: [bpy.data.objects.remove(o,do_unlink=True) for o in list(c.objects)]; bpy.data.collections.remove(c)
first=None
for who in DO:
    Who,X,PARTS=ONE[who]; p=ErenPak(A+who+'.pak'); N={} if who in NEW else names_(who); nm=[N.get(i,'bone %02d'%i) for i in range(p.nb)]; assert len(set(nm))==p.nb,nm; OFF=int(sc.frame_end)+60; first=first or OFF
    col=bpy.data.collections.new(Who); sc.collection.children.link(col); rq=np.array([r[4:] for r in p.rest]); P,Q=p.fk(rq,p.rest[0][1:4])
    def mats(P,Q): m=np.tile(np.eye(4),(p.nb,1,1)); [m.__setitem__((slice(None),slice(0,3),k),rot(Q,np.tile(np.eye(3)[k],(p.nb,1)))) for k in range(3)]; m[:,:3,3]=P; return m
    B4=np.tile(np.eye(4),(p.nb,1,1)); B4[:,:3]=p.B; RI=np.linalg.inv(mats(P,Q)@B4); v0,_=p.skin(rq,p.rest[0][1:4])
    arm=bpy.data.armatures.new(Who+' skeleton'); ao=bpy.data.objects.new(Who+' skeleton',arm); col.objects.link(ao); bpy.context.view_layer.objects.active=ao; bpy.ops.object.mode_set(mode='EDIT'); eb=[]; vec=lambda q:mathutils.Vector((C@np.array([*q,1]))[:3])
    for i,r in enumerate(p.rest):
        e=arm.edit_bones.new(nm[i]); h=vec(P[i]); ch=[j for j in range(p.nb) if p.rest[j][0]==i and 'Twist' not in nm[j] and 'Wing' not in nm[j]]; t=vec(P[ch[0]]) if ch else h+(h-vec(P[r[0]]))*.5 if r[0]>=0 else h+mathutils.Vector((0,0,.4)); e.head=h; e.tail=t if (t-h).length>.05 else h+mathutils.Vector((0,0,.3)); eb.append(e)
        if r[0]>=0: e.parent=eb[r[0]]
    bpy.ops.object.mode_set(mode='OBJECT'); ao.location=(X,0,0); arm.display_type='WIRE'
    ML=[]
    for part in PARTS:
        m=bpy.data.materials.new(Who+' '+part); m.use_nodes=True; nt=m.node_tree; S=nt.nodes['Principled BSDF']; S.inputs['Roughness'].default_value=.6
        def img(f,nc=False): t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(A+f,check_existing=True); t.image.pack(); t.image.colorspace_settings.name='Non-Color' if nc else 'sRGB'; return t.outputs[0]
        nt.links.new(img('%s_%s.jpg'%(who,part)),S.inputs['Base Color']); q=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(img('%s_%s_n.jpg'%(who,part),True),q.inputs['Color']); nt.links.new(q.outputs[0],S.inputs['Normal']); ML.append(m)
    seq=[]; marks=[]; cuts=[]
    for k,n in NOTES[who]:
        m=p.moves[k]; marks.append((len(seq)+1,n)); 
        if seq: cuts.append(len(seq)+1)
        cut=len(m['q'])-(1 if m['loop'] else 0); times=max(1,round(60/cut)) if m['loop'] else 1
        for _ in range(times): seq+=[(m['q'][i],np.array(m['hip'][i]),np.array(m['goes'][i],float)) for i in range(cut)]
    S_=[(q.copy(),h,g) for q,h,g in seq]
    for c in cuts:                                                  # from one move into the next without a jump
        a=seq[c-2]
        for j in range(6):
            u=(j+1)/7; u=u*u*(3-2*u); q=S_[c-1+j][0]; s=np.sign((a[0]*q).sum(-1,keepdims=True)); q=a[0]*s*(1-u)+q*u; S_[c-1+j]=(q/np.linalg.norm(q,axis=-1,keepdims=True),a[1]*(1-u)+S_[c-1+j][1]*u,S_[c-1+j][2]*u+a[2]*(1-u))
    seq=S_
    me=bpy.data.meshes.new(Who); T=np.concatenate(p.T)[:,[0,2,1]]; me.from_pydata(((C[:3,:3]@v0.T).T).tolist(),[],T.tolist()); [me.materials.append(m) for m in ML]; me.polygons.foreach_set('material_index',np.concatenate([np.full(len(t),i) for i,t in enumerate(p.T)])); l=me.uv_layers.new(name='UV'); ix=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix); l.data.foreach_set('uv',p.V['uv'][ix].ravel()); me.polygons.foreach_set('use_smooth',[True]*len(T))
    o=bpy.data.objects.new(Who,me); col.objects.link(o); o.parent=ao; md=o.modifiers.new('Skeleton','ARMATURE'); md.object=ao; W=np.zeros((p.nv,p.nb)); [np.add.at(W,(np.arange(p.nv),p.V['b'][:,k]),p.V['w'][:,k]/255.) for k in range(4)]
    for i in range(p.nb):
        q=np.nonzero(W[:,i]>.003)[0]
        if len(q): g=o.vertex_groups.new(name=nm[i]); [g.add([int(x)],float(W[x,i]),'REPLACE') for x in q]
    L=np.array([np.array(arm.bones[n].matrix_local) for n in nm]); Ci=np.linalg.inv(C); a=bpy.data.actions.new(Who+' - all moves'); a.use_fake_user=True; ao.animation_data_create(); ao.animation_data.action=a; a.slots.new(id_type='OBJECT',name=ao.name); ao.animation_data.action_slot=a.slots[0]; bag=a.layers.new('Layer').strips.new(type='KEYFRAME').channelbag(a.slots[0],ensure=True); V=np.zeros((len(seq),p.nb,7)); last=[None]*p.nb
    for b in ao.pose.bones: b.rotation_mode='QUATERNION'
    for f,(q,h,g) in enumerate(seq):
        Pf,Qf=p.fk(q,h+[g[0],0,g[1]]); Z=C@mats(Pf,Qf)@B4@RI@Ci@L
        for i in range(p.nb):
            j=p.rest[i][0]; m=np.linalg.inv((Z[j]@np.linalg.inv(L[j])@L[i]) if j>=0 else L[i])@Z[i]; lo,r_,_=mathutils.Matrix(m).decompose()
            if last[i] is not None and last[i].dot(r_)<0: r_=-r_
            last[i]=r_; V[f,i]=[*lo,*r_]
    t=np.arange(len(seq))+1.+OFF
    for i in range(p.nb):
        for path,s,k in(('location',0,3),('rotation_quaternion',3,4)):
            if path=='location' and i: continue
            for c in range(k): fc=bag.fcurves.new('pose.bones["%s"].%s'%(nm[i],path),index=c); fc.keyframe_points.add(len(t)); fc.keyframe_points.foreach_set('co',np.stack([t,V[:,i,s+c]],1).ravel().astype('f4')); fc.update()
    for f,n in marks: sc.timeline_markers.new((Who.upper()+': ' if f==1 else '')+n,frame=OFF+f)
    sc.frame_end=OFF+len(seq); ao.hide_set(True); print(Who,'frames',OFF+1,sc.frame_end,[(OFF+f,n) for f,n in marks])
for n in('Jaw Titans - who made them','Who made these models'):
    if n in bpy.data.texts: bpy.data.texts.remove(bpy.data.texts[n])
bpy.data.texts.new('Who made these models').write('''Jaw Titans (Porco, Falco): made from two models by HiGuys920 on Sketchfab, licence CC BY 4.0.
  https://sketchfab.com/3d-models/aot-4-porco-galliard-jaw-titan-3d-model-38ba8a362dfb44c4bf402adee9188bcd
  https://sketchfab.com/3d-models/aot-4-falco-jaw-titan-fv-3d-model-09cc1dd0467344f9acc9a9d6b51f652e
Colossal Titan (Bertholdt): made from "Colossal Titan" by Falah3D on Sketchfab, licence CC BY 4.0.
  https://sketchfab.com/3d-models/colossal-titan-a4e73ec043e646dc9138f8346165987a
  https://creativecommons.org/licenses/by/4.0/
Rod Reiss Titan: made from "Rod Reiss Titan" by Lightning McQueen productions on Sketchfab, licence CC BY 4.0.
Ymir and Eren Founding Titan: made from two models by HiGuys920 on Sketchfab, licence CC BY 4.0.
Smiling Titan: made from "Aot Smiling Titan rig" by Prime Slayer3D on Sketchfab, licence CC BY 4.0.
Changed: new mesh, skeletons, pictures and moves.
''')
sc.frame_set(first+1); bpy.ops.object.select_all(action='DESELECT')
for scr in bpy.data.screens:
    for ar in scr.areas:
        if ar.type=='VIEW_3D': r=ar.spaces.active.region_3d; r.view_perspective='PERSP'; r.view_location=(170,-2,22) if 'bert' in DO else (132,-2,6); r.view_distance=170 if 'bert' in DO else 70; r.view_rotation=mathutils.Euler((1.36,0,.16)).to_quaternion()
bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.ops.wm.save_as_mainfile(filepath=OUT,compress=True)
