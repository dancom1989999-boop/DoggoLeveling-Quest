# New paintwork for the game's own houses: real beams, windows, doors and tiles are built onto each wall, and photographed onto the picture of the house.
#   python3 paint.py <house, e.g. House_05_LOD1> <variant 0..> <size> <samples>
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from house import *; import house
from patches import M,KS,patches
NAME,VAR,RES,SPP=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
k=[k for k in KS if M[k]['name'].replace('._','_')==NAME][0]; v,t,P=patches(k); seed=sum(map(ord,NAME))*7+VAR*101+5; r=np.random.default_rng(seed)
bpy.ops.wm.read_factory_settings(use_empty=True); MADE.clear(); sc=bpy.context.scene
STY={0:'fach',1:['plaster','fach','mixed','brick','stone','plaster','fach','mixed','plaster','brick','fach'][KS.index(k)%11]}.get(VAR,'mixed'); BIG=NAME in('House_04_LOD1','House_08_LOD1','House_13_LOD1')
if BIG: STY={'House_04_LOD1':'plaster','House_08_LOD1':'stone','House_13_LOD1':'tower'}[NAME]
class Paint(House):
    def __init__(h):
        h.enter=True; h.litp=.0; h.flat=1; h.r=r; h.b=Build(MATS,SIZE); h.off=(r.random()*9,r.random()*9); h.style=STY; h.PL='plaster_worn' if r.random()<.5 else 'plaster'; pl=PLASTER[r.integers(len(PLASTER))]; h.pl=mulc(pl,.92+.14*r.random()); h.wd=mulc(WOOD[r.integers(len(WOOD))],.9+.35*r.random()); h.inner=(1,1,1); h.shut=SHUT[r.integers(len(SHUT))]; h.has_shut=r.random()<.8; h.pattern=int(r.integers(5)); h.box_flowers=r.random()<.45; h.flowers=[]; h.stair=0; h.gr='rubble' if STY!='brick' else 'rubble'; h.holes=[]; h.rm='roof_slate' if VAR==1 and r.random()<.35 or NAME=='House_08_LOD1' else 'roof_tiles'
    def window(h,p,u,n,w,ht,i):
        q=r.random; House.window(h,p,u,n,w,ht,i)
    def door(h,p,u,n,w,ht,wide,cc):                       # shut, and painted flat on the wall
        h.enter=False; House.door(h,p,u,n,w,ht,wide,cc); h.enter=True
h=Paint(); b=h.b; kk=.85+.25*r.random(); warm=r.random(); rt=(kk,kk*(.90+.10*warm),kk*(.82+.18*warm)); tw={'brick':mulc((1,.97,.92),1),'stone':(1,.97,.92)}.get(STY,h.pl)
zeave=min((v[t[tr]][...,2].min() for tr,n,a in P if n[2]>.25 and a>50),default=14.)
def inpoly(tris,q):
    for T in tris:
        a,c,d=T; s=[np.sign((e[0]-g[0])*(q[1]-g[1])-(e[1]-g[1])*(q[0]-g[0])) for g,e in((a,c),(c,d),(d,a))]
        if abs(sum(s))==3: return True
    return False
walls=sorted([p for p in P if abs(p[1][2])<.3 and p[2]>14],key=lambda p:-p[2]); fronts=0
for tr,n,a in P:
    n=n/np.linalg.norm(n); T=v[t[tr]]; up=abs(n[2])<.3; big=a>14
    if up:
        u=np.cross(Z,n); u/=np.linalg.norm(u); z0,z1=T[...,2].min(),T[...,2].max(); uu=T.reshape(-1,3)@u; L0,L1=uu.min(),uu.max(); L=L1-L0
    # ---- what it is made of ----
    if n[2]>.25: mat,ti,ax=h.rm,rt,(np.cross(n,Z) if np.hypot(n[0],n[1])>.05 else V(1,0,0))
    elif n[2]<-.25: mat,ti,ax='planks',mulc(h.wd,.7),None
    elif not big and up: 
        chim=a<8 and z1>zeave+2 and L<2.4; low=z1-z0<.5
        mat,ti,ax=('timber',h.wd,u) if low else ('brick',(.95,.9,.86),u) if chim else (h.PL if STY in('fach','plaster','mixed') else 'planks',h.pl if STY in('fach','plaster','mixed') else h.wd,u)
        if BIG: mat,ti=('wall_stone',(1,.97,.91))
        if z0>zeave-.5 and not chim and not low and not BIG and a>.8:      # the front and the sides of a dormer: dark boards, and a window where there is room
            mat,ti,ax='planks',mulc(h.wd,.95),u; x_=(L0+L1)/2
            m_=T.reshape(-1,3); hi_=m_[:,2]>z1-.15*(z1-z0); x_=float((m_[hi_]@u).mean()) if hi_.any() else x_; tri_=np.ptp(m_[hi_]@u)<.4*L; w_=min(1.1,L*(.26 if tri_ else .5)); ht_=min(1.4,(z1-z0)*(.42 if tri_ else .62)); c_=m_.mean(0); nh_=n*[1,1,0]; nh_/=np.linalg.norm(nh_)
            if w_>.4 and ht_>.45: sh_,fl_=h.has_shut,h.box_flowers; h.has_shut=h.box_flowers=False; h.window(nh_*(c_@nh_)+u*(u@V(0,0,0)+x_)+Z*(z0+(z1-z0)*.16)+nh_*.12,u,nh_,w_,ht_,1); h.has_shut,h.box_flowers=sh_,fl_
    else: mat=None
    if mat:
        for q in T: b.face(q,mat,ti,ax,h.off)
        if n[2]>.25 and a>25:                              # rows of thicker tiles at the foot and the ridge, and a few that slipped
            ax=ax/np.linalg.norm(ax); q=T.reshape(-1,3); s=np.cross(n,ax); s*=np.sign(s[2]) or 1; e0,e1=(q@ax).min(),(q@ax).max(); lo,hi=(q@s).min(),(q@s).max(); c0=q.mean(0); base=lambda x,y:c0+ax*(x-c0@ax)+s*(y-c0@s)
            for y,w,d in((lo+.18,.36,.10),(hi-.16,.34,.16)):
                m=max(2,int((e1-e0)/1.1)); [b.bar(base(e0+(e1-e0)*i/m+.02,y)+n*d*.5,base(e0+(e1-e0)*(i+1)/m-.02,y)+n*d*.5,s,n,w,d,h.rm,mulc(rt,.75+.3*r.random()),off=(r.random()*4,r.random())) for i in range(m)]
        continue
    # ---- a wall: storey by storey ----
    nh=n*[1,1,0]; nh/=np.linalg.norm(nh); shift=[0.]
    def surf(x,z):                                         # how far out the wall really is here: some lean a little
        best=None
        for q in T:
            a_=np.stack([q@u-L0,q[:,2]],1); m_=np.array([a_[1]-a_[0],a_[2]-a_[0]]).T
            if abs(np.linalg.det(m_))<1e-6: continue
            f=np.linalg.solve(m_,[x-a_[0,0],z-a_[0,1]]); g=np.r_[1-f.sum(),f]; e_=-g.min(); d_=float(g.clip(0,1)/g.clip(0,1).sum()@(q@nh))
            if best is None or e_<best[0]: best=(e_,d_)
        return best[1]
    at=lambda x,z:nh*(shift[0] if shift[0] else surf(min(max(x,0),L),z))+u*(L0+x)+V(0,0,z); n=nh; full=min(z1,zeave) if z1>zeave+.8 else z1
    if STY=='tower':
        for q in T: b.face(q,'wall_stone',(1,.97,.9),u,h.off)
        continue
    top=full; H=top-z0; nf=max(1,int(round(H/(4.7 if not BIG else 4.8)))); hs=H/nf; ground=z0<.5
    if z0>4 and not BIG: ground=False
    front=ground and fronts<2 and a>70; fronts+=front
    tri2=[np.stack([q@u-L0,q[:,2]],1) for q in T]
    for q in T:                                            # the bare wall, cut at the first storey
        zc=z0+hs if ground else z0
        def clip(p,keep):
            o=[]
            for i in range(len(p)):
                a_,c_=p[i],p[(i+1)%len(p)]; ia,ic=(a_[2]-zc)*keep>=0,(c_[2]-zc)*keep>=0
                if ia: o.append(a_)
                if ia!=ic: f=(zc-a_[2])/(c_[2]-a_[2]); o.append(a_+(c_-a_)*f)
            return o
        gm='rubble' if ground and(STY in('stone','brick') or r.random()<2 and VAR%2==0) else h.PL; hi_=clip(list(q),1); lo_=clip(list(q),-1) if ground else []; wm={'brick':'brick','stone':'rubble'}.get(STY,h.PL)
        if BIG and STY=='plaster': gm='wall_stone'
        if len(hi_)>2: b.face(hi_,wm,tw,u,h.off)
        if len(lo_)>2: b.face(lo_,gm,(.95,.92,.86) if gm!=h.PL else mulc(h.pl,.95),u,h.off)
    for i in range(nf):
        z=z0+i*hs; fr=STY=='fach' or STY=='mixed' and i>=nf-1
        if ground and i==0 and gm!=h.PL: fr=False
        shift[0]=max(surf(x_,z_) for x_ in(L*.1,L*.5,L*.9) for z_ in(z+.1,z+hs*.5,z+hs-.1)); h.holes=[]; h.side(at(0,z),at(L,z),z if i or not ground else 0.,hs,i if ground else i+1,nf+1,0,1,fr,front and i==0,'plaster' if fr or STY=='plaster' else 'rubble')
        if not fr: b.bar(at(-.05,z+hs)+n*.05,at(L+.05,z+hs)+n*.05,Z,n,.26,.14,'timber' if STY!='stone' else 'wall_stone',h.wd if STY!='stone' else (1,.97,.92))
    shift[0]=0.
    if z1>zeave+.8:                                        # the gable
        hg=z1-top; mid=L/2; gw=STY=='mixed'; ok=lambda x,z:inpoly(tri2,(x,z)); tw_=lambda A,B,w=.22:b.bar(A+n*.03,B+n*.03,np.cross(n,(B-A)/np.linalg.norm(B-A)),n,w,.13,'timber',mulc(h.wd,.85+.3*r.random()),skip='0e',off=(r.random()*5,r.random()*5))
        def half(z):
            x=mid
            while x<L and ok(x+.05,z): x+=.05
            return x-mid
        tw_(at(0,top+.12),at(L,top+.12),.3)
        if STY in('fach','mixed','plaster'):
            for f in(.40,.70):
                z=top+hg*f; w=half(z)
                if w>.6: tw_(at(mid-w,z),at(mid+w,z))
            for x in np.linspace(L*.12,L*.88,max(4,int(L/2))):
                z=top+.2
                while z<z1 and ok(x,z+.1): z+=.1
                if z-top>.8: tw_(at(x,top+.2),at(x,min(z-.1,top+hg*.40 if abs(x-mid)>1 else z-.1)),.18)
            w=half(top+hg*.4); 
            if w>2: tw_(at(mid-w*.85,top+hg*.40),at(mid-.25,top+hg*.85),.17); tw_(at(mid+w*.85,top+hg*.40),at(mid+.25,top+hg*.85),.17)
        for x in ((-1.5,1.5) if half(top+2.6)>2.6 else (0,)):
            if half(top+2.4)>1: h.window(at(mid+x,top+.75),u,n,1.0,1.4,1)
        if hg>5.5 and half(top+hg*.62)>.8: h.window(at(mid,top+hg*.47),u,n,.8,1.,1)
    for x in(0,L):                                         # the corners of the house
        if STY in('stone','brick') or BIG:
            for j in range(int((full-z0)/.62)): l=.8 if j%2 else .5; s_=1 if x==0 else -1; b.bar(at(x,z0+j*.62+.3)+n*.02,at(x+s_*l,z0+j*.62+.3)+n*.02,Z,n,.57,.10,'wall_stone',mulc((1.,.97,.9),.85+.25*r.random()),off=(r.random()*4,r.random()*4))
if STY=='tower':                                           # open arches, floor by floor, where the game has them
    for tr,n,a in P:
        n=n/np.linalg.norm(n)
        if abs(n[2])>.3 or a<14: continue
        u=np.cross(Z,n); T=v[t[tr]].reshape(-1,3); L0,L1=(T@u).min(),(T@u).max(); z0,z1=T[:,2].min(),T[:,2].max(); L=L1-L0; O=n*(T@n).mean(); hh=z1-z0; two=9<z0<27 
        if hh<3: continue
        for c in((-.21,.21) if two else (0,)):
            w=min(1.55,L*.3) if two else min(2.9,L*.5); base=z0+(0.05 if z0<1 else .9); hr=min(hh-1.3-(base-z0)-w/2,8); cx=L0+L/2+c*L; q=[O+u*(cx+w/2*math.cos(e))+V(0,0,base+hr+w/2*math.sin(e))+n*.03 for e in np.linspace(0,math.pi,11)]; q=[O+u*(cx+w/2)+V(0,0,base)+n*.03]+q+[O+u*(cx-w/2)+V(0,0,base)+n*.03]; b.face(q[::-1] if np.cross(q[1]-q[0],q[2]-q[1])@n<0 else q,'cloth',(.02,.02,.025),uv=[[.5,.5]]*len(q))
            es=np.linspace(0,math.pi,10)
            for e0,e1 in zip(es[:-1],es[1:]): f=lambda e,g:O+u*(cx+(w/2+g)*math.cos(e))+V(0,0,base+hr+(w/2+g)*math.sin(e)); A=[f(e0,0),f(e0,.42),f(e1,.42),f(e1,0)]; b.hexa([x_ for x_ in A],[x_+n*.13 for x_ in A],'wall_stone',mulc((1,.96,.88),.8+.3*r.random()),off=(e0*3,0))
            for s in(-1,1):
                for j in range(int(hr/.6)): b.bar(O+u*(cx+s*(w/2+.2))+V(0,0,base+j*.6+.02)+n*.03,O+u*(cx+s*(w/2+.2))+V(0,0,base+j*.6+.58)+n*.03,u,n,.42,.16,'wall_stone',mulc((1,.96,.88),.8+.3*r.random()),off=(r.random()*3,r.random()*3))
def plainmat(n,col,rough): m=bpy.data.materials.new(n); m.use_nodes=True; q=m.node_tree.nodes['Principled BSDF']; q.inputs['Base Color'].default_value=(*col,1); q.inputs['Roughness'].default_value=rough; return m
for n in('glass','glass_dark'): house_=SPECIAL.__setitem__(n,lambda x:plainmat(x,(.05,.062,.075),.35))
def lit(x): m=plainmat(x,(.9,.6,.3),.5); m.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value=(1,.62,.28,1); m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value=.5; return m
SPECIAL['glass_lit']=lit; SPECIAL.setdefault('cloth',lambda x:plainmat(x,(.02,.022,.027),.9))
for n in('in_plaster','in_planks','in_timber','in_cloth','in_brick','crystal'): SPECIAL[n]=lambda x:plainmat(x,(.3,.25,.2),.9)
hi=bpy.data.objects.new('high',b.mesh('high')); sc.collection.objects.link(hi)
# flower boxes: a few dabs of colour
if h.flowers:
    B=Build(['cloth'],dict(cloth=1)); 
    for p,u,w in h.flowers:
        for j in range(16): c=p+u*r.uniform(-w,w)+V(0,0,r.uniform(-.05,.18))+np.cross(u,Z)*r.uniform(-.12,.12); s=r.uniform(.07,.15); g=r.random()<.55; B.box(c,s,s,s,'cloth',(.16,.30,.10) if g else [(.75,.12,.12),(.85,.65,.15),(.8,.45,.6)][r.integers(3)],r.random()*3,skip='')
    me=B.mesh('flowers'); mt=bpy.data.materials.new('fl'); mt.use_nodes=True; c_=mt.node_tree.nodes.new('ShaderNodeVertexColor'); c_.layer_name='Tint'; mt.node_tree.links.new(c_.outputs[0],mt.node_tree.nodes['Principled BSDF'].inputs[0]); me.materials.clear(); me.materials.append(mt); fo=bpy.data.objects.new('flowers',me); sc.collection.objects.link(fo); fo.select_set(True)
# ---- photographed onto the game's shape ----
m=M[k]; low=bpy.data.meshes.new('low'); 
q_=m['uv'][t]; e1=q_[:,1]-q_[:,0]; e2=q_[:,2]-q_[:,0]; ua=abs(e1[:,0]*e2[:,1]-e1[:,1]*e2[:,0])/2; wa=np.linalg.norm(np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]),axis=1)/2; den=ua/np.maximum(wa,1e-6); t=t[(den<4*np.median(np.repeat(den,np.maximum(wa,0).astype(int))))|(ua<.002)]       # a piece that lies across the picture of the others is left out
low.from_pydata(v.tolist(),[],t.tolist()); uv=low.uv_layers.new(name='UV'); uv.data.foreach_set('uv',m['uv'][t.ravel()].ravel()); lo=bpy.data.objects.new('low',low); sc.collection.objects.link(lo); lo.visible_camera=False
for a_ in('visible_diffuse','visible_glossy','visible_transmission','visible_shadow'): setattr(lo,a_,False)
mt=bpy.data.materials.new('low'); mt.use_nodes=True; im=bpy.data.images.new('bake',RES,RES); nd=mt.node_tree.nodes.new('ShaderNodeTexImage'); nd.image=im; mt.node_tree.nodes.active=nd; low.materials.append(mt)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; N=w.node_tree.nodes; L_=w.node_tree.links.new; tc=N.new('ShaderNodeTexCoord'); sp=N.new('ShaderNodeSeparateXYZ'); L_(tc.outputs['Generated'],sp.inputs[0]); mr=N.new('ShaderNodeMapRange'); mr.inputs[1].default_value=-1; mr.inputs[2].default_value=1; L_(sp.outputs[2],mr.inputs[0]); cr=N.new('ShaderNodeValToRGB'); L_(mr.outputs[0],cr.inputs[0]); e=cr.color_ramp.elements; e[0].color=(.34,.30,.26,1); e[1].color=(1.15,1.2,1.3,1); q=e.new(.5); q.color=(.92,.90,.87,1); L_(cr.outputs[0],N['Background'].inputs[0]); N['Background'].inputs[1].default_value=1.42
g=bpy.data.meshes.new('g'); g.from_pydata([(-60,-60,-.02),(60,-60,-.02),(60,60,-.02),(-60,60,-.02)],[],[(0,1,2,3)]); go=bpy.data.objects.new('g',g); sc.collection.objects.link(go); gm=plainmat('ground',(.22,.20,.18),.9); g.materials.append(gm)
sc.render.engine='CYCLES'; sc.cycles.samples=SPP; sc.cycles.max_bounces=3; sc.cycles.use_denoising=False; bpy.ops.object.select_all(action='DESELECT'); hi.select_set(True); [o.select_set(True) for o in bpy.data.objects if o.name=='flowers']; lo.select_set(True); bpy.context.view_layer.objects.active=lo
bk=sc.render.bake; bk.use_selected_to_active=True; bk.cage_extrusion=.6; bk.max_ray_distance=.9; bk.margin=8
import cv2
def shoot(res,spp,light):
    global im
    im=bpy.data.images.new('b%d'%res,res,res,float_buffer=light); nd.image=im; sc.cycles.samples=spp; bk.use_pass_direct=bk.use_pass_indirect=light; bk.use_pass_color=not light
    bpy.ops.object.bake(type='DIFFUSE'); a=np.zeros(res*res*4,np.float32); im.pixels.foreach_get(a); return a.reshape(res,res,4)[::-1,:,:3]
C=shoot(RES,4,False); L=shoot(RES//2,SPP,True); L=cv2.bilateralFilter(np.ascontiguousarray(L.astype(np.float32)),7,.25,3); L=cv2.resize(L,(RES,RES),interpolation=cv2.INTER_LINEAR)
C=np.where(C<=.04045,C/12.92,((C+.055)/1.055)**2.4)
out=C*L; out=np.where(out<=.0031308,out*12.92,1.055*np.clip(out,1e-8,None)**(1/2.4)-.055); cv2.imwrite(f'paint/{NAME}_{VAR}.png',np.uint8(np.clip(out[...,::-1],0,1)*255+.5)); print('painted',NAME,VAR,STY,len(hi.data.polygons))
