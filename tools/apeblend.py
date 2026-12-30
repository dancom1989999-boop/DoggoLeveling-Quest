# Puts the Beast Titan's moves into the Blender file with the bosses, as actions on his skeleton and one after another on the timeline.
#   python3 apeblend.py <ape.pak> <in.blend> <out.blend>
import sys; sys.path.insert(0,'/root/x/quest/tools'); sys.path.insert(0,'/root'); from apemoves import *; import bpy,mathutils
from beastview import B as BP,N,world
PAK,IN,OUT=sys.argv[1:4]; p=Pak(PAK); W=world(); bones=[i for i,n in enumerate(N) if n['name'].startswith('mixamorig')]; names=[N[b]['name'] for b in bones]+['Left arm soft','Right arm soft','Left forearm soft','Right forearm soft','Left chest','Right chest']; bones=bones+[bones[p.key[k]] for k in(LARM,RARM,LFORE,RFORE,CHEST,CHEST)]
C=np.array([[-1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1.]]); r0=W[0][:3,3].copy(); O=np.eye(4); O[:3,3]=-r0; T=C@O; Ti=np.linalg.inv(T)
B4=np.tile(np.eye(4),(p.nb,1,1)); B4[:,:3]=p.B; REST=np.array([W[b]@B4[p.key[CHEST] if i>=69 else i] for i,b in enumerate(bones)]); RI=np.linalg.inv(REST); used=np.unique(p.V['b'][p.V['w']>0])
def now(q,hip,grow=(1,1,1,1)):
    own=np.ones(p.nb); K=p.key; e=lambda x:(lambda y:y*y*(3-2*y))(min(1,max(0,x)))
    for i,g in enumerate(grow):
        if g<1: own[K[LLEG+i] if i<2 else K[LFORE+i-2]]=.04+.96*e(g*1.15); own[K[LFOOT+i] if i<2 else K[LHAND+i-2]]=.35+.65*e(g*1.6-.6)
    P=np.zeros((p.nb,3));Q=np.zeros((p.nb,4));S=np.ones(p.nb); M=np.tile(np.eye(4),(p.nb,1,1))
    for i,r in enumerate(p.rest):
        if r[0]<0: P[i]=hip;Q[i]=q[i]
        else: j=r[0]; P[i]=P[j]+rot(Q[j],np.array(r[1:4])*S[j]); Q[i]=qm(Q[j],q[i]); S[i]=S[j]*own[i]
    for k in range(3): e_=np.eye(3)[k]; M[:,:3,k]=rot(Q,np.tile(e_,(p.nb,1)))*S[:,None]
    M[:,:3,3]=P; return M
bpy.ops.wm.open_mainfile(filepath=IN); ao=bpy.data.objects['Beast Titan skeleton']; arm=ao.data; sc=bpy.context.scene; idx=[(i,ao.pose.bones[n]) for i,n in enumerate(names) if n in ao.pose.bones]
print('bones there',len(idx),'of',p.nb,'missing with skin',[names[i] for i in used if names[i] not in ao.pose.bones])

# his new bones, and what of the skin hangs on them
bpy.context.view_layer.objects.active=ao; hid=ao.hide_get(); ao.hide_set(False); bpy.ops.object.mode_set(mode='EDIT'); first=p.nb-6
for i in range(first,p.nb):
    if names[i] in arm.edit_bones: continue
    a=arm.edit_bones[names[p.rest[i][0]]]; e=arm.edit_bones.new(names[i]); off=mathutils.Vector((T@W[bones[i]]@np.array([*p.rest[i][1:4],1]))[:3]) if i>=first+4 else a.head; e.head=off; e.tail=off+(a.tail-a.head)*.5; e.roll=a.roll; e.parent=a
bpy.ops.object.mode_set(mode='OBJECT')
for o in bpy.data.objects:
    if o.type!='MESH' or not o.name.startswith('Beast Titan - ') or 'Rocks' in o.name or names[first] in o.vertex_groups or names[first+2] in o.vertex_groups: continue
    n=len(o.data.vertices); G={g.index:g.name for g in o.vertex_groups}; ix={nm:i for i,nm in enumerate(names)}; WW=np.zeros((n,p.nb)); co=np.empty(n*3); o.data.vertices.foreach_get('co',co); co=np.c_[co.reshape(-1,3),np.ones(n)]
    for v in o.data.vertices:
        for g in v.groups:
            if G.get(g.group) in ix: WW[v.index,ix[G[g.group]]]+=g.weight
    WW/=np.maximum(WW.sum(1,keepdims=True),1e-9); me=o.data; me.calc_loop_triangles(); E=np.array([e.vertices[:] for e in me.edges]); d=np.bincount(E.ravel(),minlength=n).astype(float); hands=np.array([b_ for b_ in range(65) if 17<=b_<38 or 44<=b_<65]); stay=WW[:,hands].sum(1)>.5
    for _ in range(6):
        M_=np.zeros_like(WW); np.add.at(M_,E[:,0],WW[E[:,1]]); np.add.at(M_,E[:,1],WW[E[:,0]]); M_/=np.maximum(d,1)[:,None]; WW=np.where((d>0)[:,None]&~stay[:,None],WW*.5+M_*.5,WW)
    for k,(a,b_) in enumerate(SOFT):
        i,j=p.key[a],p.key[b_]; y=np.array(p.rest[j][1:4]); l=np.linalg.norm(y); loc=co@(np.linalg.inv(REST[i])@Ti).T; loc=loc@B4[i].T; u=np.clip(loc[:,:3]@(y/l)/l,0,1); m_=.85*np.sin(np.pi*u)**1.3*WW[:,i]; WW[:,first+k]+=m_; WW[:,i]-=m_
    if WW[:,p.key[CHEST]].any(): chest_weights(p,{'v':(co@(np.linalg.inv(REST[p.key[CHEST]])@Ti).T)[:,:3]},WW,first+4)
    o.vertex_groups.clear()
    for i in range(p.nb):
        l_=np.nonzero(WW[:,i]>.003)[0]
        if len(l_): g=o.vertex_groups.new(name=names[i]); [g.add([int(x)],float(WW[x,i]),'REPLACE') for x in l_]
idx=[(i,ao.pose.bones[n]) for i,n in enumerate(names) if n in ao.pose.bones]
have={i for i,_ in idx}; order=sorted(idx,key=lambda x:x[0]); L={b.name:np.array(b.matrix_local) for b in arm.bones}
for _,b in idx: b.rotation_mode='QUATERNION'
def pose_of(M,goes):
    G=np.eye(4); G[2,3]=goes; D={i:T@G@M[i]@B4[i]@RI[i]@Ti for i in have}; out={}; full={}
    for i,b in order:
        A=D[i]@L[b.name]; full[b.name]=A; q=b.parent
        base=np.linalg.inv(L[q.name])@L[b.name] if q else L[b.name]; up=full.get(q.name,L[q.name]) if q else np.eye(4); out[b.name]=np.linalg.inv(up@base)@A if q else np.linalg.inv(base)@A
    return out
def key(action_name,frames,start=1):
    a=bpy.data.actions.new(action_name); a.use_fake_user=True; ao.animation_data_create(); ao.animation_data.action=a; ch={}; last={}
    for f,(M,g) in enumerate(frames):
        for n,m in pose_of(M,g).items():
            l,q,s=mathutils.Matrix(m).decompose()
            if n in last and last[n].dot(q)<0: q=-q
            last[n]=q; ch.setdefault(n,[]).append((*l,*q,*s))
    if len(ao.animation_data.action.slots)==0: a.slots.new(id_type='OBJECT',name=ao.name)
    ao.animation_data.action_slot=a.slots[0]; strip=a.layers.new('Layer').strips.new(type='KEYFRAME'); bag=strip.channelbag(a.slots[0],ensure=True)
    for n,v in ch.items():
        v=np.array(v); t=np.arange(len(v))+start
        for path,o,k in(('location',0,3),('rotation_quaternion',3,4),('scale',7,3)):
            if path=='scale' and abs(v[:,7:]-1).max()<1e-3: continue
            for c in range(k):
                fc=bag.fcurves.new('pose.bones["%s"].%s'%(n,path),index=c); fc.keyframe_points.add(len(v)); fc.keyframe_points.foreach_set('co',np.stack([t,v[:,o+c]],1).ravel().astype('f4')); fc.keyframe_points.foreach_set('interpolation',[1]*len(v)); fc.update()
    return a
label={2:'Walk',0:'Standing',7:'Two-fist slam',17:'Claw sweep right',18:'Claw sweep left',8:'Snatch upwards right',19:'Snatch upwards left',9:'Rips a rock out right',11:'Pitch right',10:'Rips a rock out left',12:'Pitch left'}
fr=lambda k:[(now(p.moves[k]['q'][i],p.moves[k]['hip'][i]),p.moves[k]['goes'][i][1]) for i in range(len(p.moves[k]['q']))]
old=ao.animation_data and ao.animation_data.action
for k,n in label.items(): key('Beast Titan - '+n,fr(k))
# all of them, one after another
idle=p.moves[0]; seq=[]; marks=[]; pos=0.
def stand(n,grow=lambda i:(1,1,1,1)):
    for i in range(n): j=i%(len(idle['q'])-1); seq.append((now(idle['q'][j],idle['hip'][j],grow(i)),0.))
stand(20)

marks.append((len(seq)+1,'Walk'))
for _ in range(3): seq+=[(a_,0.) for a_,_g in fr(2)[:-1]]
stand(14)
TH=[]
for k,what in((7,'slam'),(17,0),(18,0),(8,0),(19,0),(9,'rock'),(11,'rock'),(10,'crush'),(12,'crush'),(9,'limb'),(11,'limb')):
    if what=='limb' and k==9: LIMB0=len(seq)
    marks.append((len(seq)+1,label[k]+(': crushes it' if what=='crush' and k==10 else ' the rubble' if what=='crush' else ' his own arm' if what=='limb' else ''))); f=fr(k); TH.append((what,k,len(seq))); 
    if what=='limb': seq+=[(now(p.moves[k]['q'][i],p.moves[k]['hip'][i],(1,1,0.,1)),p.moves[k]['goes'][i][1]) for i in range(len(p.moves[k]['q']))]
    else: seq+=f
    if k not in(9,10): stand(14 if what!='limb' else 40,(lambda i:(1,1,0.,1)) if what=='limb' else (lambda i:(1,1,1,1)))
marks.append((len(seq)+1,'Both arms and a leg grow back')); GROW0=len(seq)
def g(i): t=i/30; c=lambda a:min(1,max(0,(t-a)/6)); return (1,c(1.5),c(0),c(.8))
stand(30*9,g)
for n,ks in(('Falls to his knees',(13,)),('Guards his nape with his hand',(21,)*4),('Without that hand: nape open',(20,)*3),('Gets up',(14,))):
    marks.append((len(seq)+1,n))
    for k in ks: seq+=fr(k)[:-1]
stand(14)
a=key('Beast Titan - all new attacks',seq)
for m in list(sc.timeline_markers): sc.timeline_markers.remove(m)
for f,n in marks: sc.timeline_markers.new(n,frame=f)
sc.frame_start=1; sc.frame_end=len(seq); sc.render.fps=30; sc.frame_set(1)
# ---- the things he fights with ----
from aperock import things
col=bpy.data.collections.new('Beast Titan things'); sc.collection.children.link(col); import os
mt=bpy.data.materials.new('Beast Titan stone'); mt.use_nodes=True; nt=mt.node_tree; im_=nt.nodes.new('ShaderNodeTexImage'); im_.image=bpy.data.images.load('/tmp/m/stone.png'); im_.image.name='Beast Titan stone'; im_.image.pack(); BS=nt.nodes['Principled BSDF']; BS.inputs['Roughness'].default_value=.85; nt.links.new(im_.outputs[0],BS.inputs['Base Color'])
ME={}; row=0; base_=np.array(ao.matrix_world.translation)
def obj(name,me): o=bpy.data.objects.new(name,me); col.objects.link(o); return o
for nme,P,N_,U,F in things():
    me=bpy.data.meshes.new('Beast Titan '+nme); me.from_pydata((P[:,[0,2,1]]*[-1,-1,1]).tolist(),[],F[:,[0,2,1]].tolist()); l=me.uv_layers.new(); ix_=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',ix_); l.data.foreach_set('uv',U[ix_].ravel()); me.normals_split_custom_set_from_vertices((N_[:,[0,2,1]]*[-1,-1,1]).tolist()); me.materials.append(mt); ME[nme]=me
    o=obj('Beast Titan '+nme,me); w_=abs(P[:,0]).max(); row+=w_+.6; o.location=base_+[14+row,-6,1.6 if nme!='Torn up ground' else 0]; row+=w_+.6
AM=np.array(ao.matrix_world); GX=lambda f:(T@np.eye(4),)
def keys(o,L):
    'L: frame, matrix in the game or None = not there'
    last=None
    for f,m in L:
        o.hide_viewport=o.hide_render=m is None; o.keyframe_insert('hide_viewport',frame=f); o.keyframe_insert('hide_render',frame=f)
        if m is None: continue
        q=mathutils.Matrix(AM@T@m@np.array([[-1,0,0,0],[0,0,1,0],[0,-1,0,0],[0,0,0,1.]])); l,r_,s_=q.decompose(); o.rotation_mode='QUATERNION'
        if last is not None and last.dot(r_)<0: r_=-r_
        last=r_; o.location=l; o.rotation_quaternion=r_; o.scale=s_
        for pth in('location','rotation_quaternion','scale'): o.keyframe_insert(pth,frame=f)
def grip(k,i,right): M=now(p.moves[k]['q'][i],p.moves[k]['hip'][i])[p.key[RHAND if right else LHAND]].copy(); M[2,3]+=p.moves[k]['goes'][i][1]; Z=np.eye(4); Z[:3,3]=[0,1.5,.75]; return M@Z
def spun(R0,at,t,sp): c_=np.eye(4); c_[:3,:3]=np.array(mathutils.Euler((sp[0]*t,sp[1]*t,sp[2]*t)).to_matrix())@R0; c_[:3,3]=at; return c_
def ground(at,size,f0,f1):
    o=obj('Beast Titan torn ground',ME['Torn up ground']); m=np.eye(4)*size; m[3,3]=1; m[:3,3]=[at[0],0,at[2]]; keys(o,[(1,None),(f0,m),(f1,None)])
n0={7:44,9:33}
larm=[o for o in bpy.data.objects if o.name=='Beast Titan - Left Arm'][0]
for what,k,s0 in TH:
    right=k in(9,11); s1=s0+1
    if what=='slam': a_=(grip(7,46,1)[:3,3]+grip(7,46,0)[:3,3])/2; ground(a_,1.,s1+44,s1+250)
    if what in('rock','crush','limb') and k in(9,10):
        n_=len(p.moves[k]['q']); k2=k+2; pitch0=s0+n_; HANDS=[(s1+i,grip(k,i,right)) for i in range(33,n_)]+[(pitch0+1+i,grip(k2,i,right)) for i in range(49)]; a_=grip(k,33,right)[:3,3]; ground(a_,.6,s1+33,s1+260)
        out=HANDS[-1][1][:3,3]; R0=HANDS[-1][1][:3,:3]; fly_=lambda v,sp,g_=0:[(pitch0+49+j,spun(R0,out+np.array(v)*j/30+[0,-g_*(j/30)**2/2,0],j/30,sp)) for j in range(1,20)]
        if what=='rock': o=obj('Beast Titan boulder',ME['Boulder']); keys(o,[(1,None)]+HANDS+fly_((0,-14,115),(6,0,3))+[(pitch0+70,None)])
        if what=='crush':
            cr=s1+62; o=obj('Beast Titan boulder before he crushes it',ME['Boulder']); keys(o,[(1,None)]+[h for h in HANDS if h[0]<cr]+[(cr,None)]); o=obj('Beast Titan crushed',ME['Crushed in his fist']); keys(o,[(1,None)]+[h for h in HANDS if h[0]>=cr]+[(pitch0+50,None)])
            at=dict(HANDS)[cr][:3,3]; rn=np.random.RandomState(3)
            for i in range(10):                                  # splinters that fall out of his fist
                v=rn.normal(size=3)*4+[0,4,0]; z=rn.uniform(.15,.3); o=obj('Beast Titan splinter',ME['Shard %d'%(i%4+1)]); L_=[(1,None)]
                for j in range(0,40,2):
                    pt=at+v*j/30+[0,-9*(j/30)**2,0]
                    if pt[1]<.1: break
                    m=spun(np.eye(3)*z,pt,j/30,rn.uniform(4,8)*np.array([1,.4,.7])); L_.append((cr+j,m))
                keys(o,L_+[(cr+40,None)])
            for i in range(11):
                r_=.15*np.sqrt(i/11); g_=i*2.4; z=.55+.07*(i*7%6); o=obj('Beast Titan rubble',ME['Shard %d'%(i%4+1)]); sp=(5+i%3,3,2); keys(o,[(1,None)]+[(f,m@np.diag([z,z,z,1])) for f,m in fly_((110*r_*np.cos(g_),-12+80*r_*np.sin(g_),110*(1-.015*i)),sp)]+[(pitch0+70,None)])
        if what=='limb':                                         # his left arm, cut off, lies there and he takes it
            s2=s0; sc.frame_set(1); dg=bpy.context.evaluated_depsgraph_get(); src=larm.evaluated_get(dg); me=bpy.data.meshes.new_from_object(src); v=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',v); v=v.reshape(-1,3); ct=v.mean(0); v-=ct; e_,vec=np.linalg.eigh(v.T@v); A_=vec[:,[0,1,2]]; A_=A_*np.sign(np.linalg.det(A_)); v=v@A_; me.vertices.foreach_set('co',v.ravel()); me.update()      # its length lies along z
            o=obj('Beast Titan arm he throws',me); h0=dict(HANDS); f0=min(h0); lie=np.eye(4); lie[:3,:3]=np.array(mathutils.Euler((0,.5,0)).to_matrix()); lie[:3,3]=[a_[0]+1.5,.7,a_[2]+1.5]
            mv=[(f,(lie*(1-min(1,(f-f0)/8))+m*min(1,(f-f0)/8)) if f<f0+8 else m) for f,m in HANDS]
            for q_,(f,m) in enumerate(mv):
                if f<f0+8: u_=np.linalg.svd(m[:3,:3]); m[:3,:3]=u_[0]@u_[2]
            keys(o,[(1,None),(LIMB0+1,lie),(f0-1,lie)]+mv+fly_((0,-12,85),(11,0,0))+[(pitch0+70,None)])
# his left arm is gone in that part
for f,hd in((1,False),(LIMB0+1,True),(GROW0+1,False)): larm.hide_viewport=hd; larm.hide_render=hd; larm.keyframe_insert('hide_viewport',frame=f); larm.keyframe_insert('hide_render',frame=f)
# check: his skin in Blender is where the game puts it
for o in bpy.data.objects:
    if o.name.startswith('Beast Titan - ') and 'Rocks' in o.name: o.hide_set(True); o.hide_render=True
for f,k in((21+58*3+14+43,7),):
    sc.frame_set(f); dg=bpy.context.evaluated_depsgraph_get(); H={n:np.array(ao.pose.bones[n].matrix)[:3,3] for n in(names[p.key[LHAND]],names[p.key[RHAND]],names[p.key[HEAD]])}; i=f-21-58*3-14; M=now(p.moves[k]['q'][i],p.moves[k]['hip'][i]); gz=p.moves[k]['goes'][i][1]
    for nme,b in zip(H,(p.key[LHAND],p.key[RHAND],p.key[HEAD])): x=T@np.array([*(M[b][:3,3]+[0,0,gz]),1]); print('check',nme,H[nme].round(2),x[:3].round(2))
ao.hide_set(hid)
# look at him, playing
ao.show_in_front=False; ao.hide_set(True) if False else None
for scr in bpy.data.screens:
    for ar in scr.areas:
        if ar.type=='VIEW_3D':
            r=ar.spaces.active.region_3d; r.view_perspective='PERSP'; r.view_location=tuple(np.array(ao.matrix_world.translation)+[0,-4,11]); r.view_distance=52; r.view_rotation=mathutils.Euler((1.33,0,.75)).to_quaternion(); ar.spaces.active.shading.type='MATERIAL'; ar.spaces.active.clip_end=2000; ar.spaces.active.overlay.show_bones=False
bpy.ops.object.select_all(action='DESELECT'); ao.select_set(True); bpy.context.view_layer.objects.active=ao
bpy.ops.wm.save_as_mainfile(filepath=OUT,compress=True); print('saved',len(seq),'frames',marks)
