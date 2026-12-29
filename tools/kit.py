# The things of all three maps, modelled in Blender (python module bpy 5.x):   python3 kit.py kit.pkl [kit.blend]
# Written in the game's axes (y up); kept as corners, normals, picture places, triangles. forest.py puts them down with Model.kit().
import bpy, bmesh, mathutils, math, pickle, sys, numpy as np
import os; LITE=os.environ.get('LITE')=='1'                      # 1: the light copy for the headset
V3=mathutils.Vector; pi=math.pi; KIT={}; bpy.ops.wm.read_factory_settings(use_empty=True); RND=np.random.default_rng(7)
class Thing:
    def __init__(s,name): s.name=name; s.v=[]; s.n=[]; s.u=[]; s.t=[]; s.p=[]; s.tile=[]; s.k=0; KIT[name]=s
    def add(s,P,N,U,T,tile): b=len(s.v); s.v+=list(P); s.n+=list(N); s.u+=list(U); s.tile+=[tile]*len(P); s.p+=[s.k]*len(P); s.t+=[[b+i for i in t] for t in T]; s.k+=1; return s
    # a bmesh becomes corners: one for every (place, normal, picture place) that differs
    def mesh(s,bm,tile,m=1.6,smooth=0,uv=None,grain=None,at=(0,0,0),rot=(0,0,0)):
        R=mathutils.Euler([math.radians(a) for a in rot],'XYZ').to_matrix(); o=V3(at); bm.normal_update(); bm.faces.ensure_lookup_table(); D={}; P=[];N=[];U=[];T=[]; off=RND.random(2)
        size=[max(v.co[a] for v in bm.verts)-min(v.co[a] for v in bm.verts) for a in range(3)]; long_=grain if grain is not None else int(np.argmax(size)); big={}
        for f in bm.faces:
            for v in f.verts:
                if v.index not in big or f.calc_area()>big[v.index][0]: big[v.index]=(f.calc_area(),f.normal.copy())
        for f in bm.faces:
            ax=int(np.argmax([abs(q) for q in f.normal])); a,b=[q for q in range(3) if q!=ax]
            if b==long_: a,b=b,a
            if uv: W=[uv(v.co,f) for v in f.verts]
            else:
                W=np.array([(v.co[a]/m,v.co[b]/m) for v in f.verts])+off+ax*.37; e=W.max(0)-W.min(0); W=W-W.min(0) if (e>.98).any() else W-np.floor(W.min(0)); W=W/np.maximum(e,1.) if (e>.98).any() else W; g=W.max(0); W=W-np.maximum(0,g-1); W=[tuple(q) for q in W]
            ix=[]
            for v,w in zip(f.verts,W):
                n=v.normal if smooth==1 else f.normal if smooth==0 else big[v.index][1]; k=(v.index,tuple(round(q,3) for q in n),round(w[0],4),round(w[1],4))
                if k not in D: D[k]=len(P); P.append(R@v.co+o); N.append((R@V3(n)).normalized()); U.append(w)
                ix.append(D[k])
            for i in range(1,len(ix)-1): T.append((ix[0],ix[i],ix[i+1]))
        bm.free(); return s.add(P,N,U,T,tile)
    def slab(s,c,h,tile,b=.012,m=1.6,rot=(0,0,0),taper=1.,skip=''):       # a piece of wood or stone with broken edges
        bm=bmesh.new(); bmesh.ops.create_cube(bm,size=2)
        for v in bm.verts: q=taper if v.co.y<0 else 1.; v.co=V3((v.co.x*h[0]*q,v.co.y*h[1],v.co.z*h[2]*q))
        b=0 if LITE else min(b,min(h)*.6)
        if b>.002: bmesh.ops.bevel(bm,geom=list(bm.edges),offset=b,segments=1,affect='EDGES',profile=.5)
        for a in skip.split():                                    # sides nobody sees
            x='xyz'.index(a[0]); g=1 if a[1]=='+' else -1; bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.normal[x]*g>.99],context='FACES')
        bm.normal_update(); bm.verts.index_update(); return s.mesh(bm,tile,m,2,at=c,rot=rot)
    def lathe(s,P,n,tile,m=1.,at=(0,0,0),rot=(0,0,0),smooth=1,wrap=1.,hot=0,bend=(0,0),plan=0):     # P: radius, height, from below to above
        if LITE: n=max(5,round(n*.62))
        bm=bmesh.new(); R=[]; H=max(p[1] for p in P); L=min(p[1] for p in P)
        for r,y in P:
            t=(y-L)/max(1e-6,H-L); q=(bend[0]*t*t,bend[1]*t*t); R.append([bm.verts.new((q[0]+math.cos(2*pi*k/n)*r,y,q[1]+math.sin(2*pi*k/n)*r)) for k in range(n)] if r>1e-5 else [bm.verts.new((q[0],y,q[1]))])
        for A,B in zip(R[:-1],R[1:]):
            for k in range(n):
                j=(k+1)%n; f=[A[k%len(A)],B[k%len(B)],B[j%len(B)],A[j%len(A)]]; g=[]; [g.append(x) for x in f if x not in g]
                if len(g)>2: bm.faces.new(g)
        bm.verts.index_update(); bm.normal_update()
        def uv(c,f):
            t=max(0.,(c.y-L)/max(1e-6,H-L))
            if hot==2: a=math.atan2(c.z,c.x); return(.5+.17*math.cos(a),.5+.36*(2*t-1))
            if hot: a=math.atan2(c.z,c.x); return(.5+.47*t**.8*math.cos(a+t),.5+.47*t**.8*math.sin(a+t))
            q=f.calc_center_median(); a0=math.atan2(q.z-bend[1]*0,q.x); a=math.atan2(c.z,c.x) if math.hypot(c.x,c.z)>1e-4 else a0; d=(a-a0+pi)%(2*pi)-pi; return(min(1,max(0,(c.y-L)/m%1.001)) if (H-L)<=m else t,min(1,max(0,((a0+d)/(2*pi)+.5)*wrap)))
        return s.mesh(bm,tile,m,smooth,None if plan else uv,at=at,rot=rot)
    def tube(s,P,r,n,tile,closed=0):                              # a wire or a rope along points
        n=3 if LITE and r<.03 else max(3,n-1) if LITE else n; P=[V3(p) for p in P]; P=P[::2]+([P[-1]] if len(P)%2==0 and not closed else []) if LITE and len(P)>5 else P; L=len(P); bm=bmesh.new(); R=[]
        for i,p in enumerate(P):
            d=(P[(i+1)%L]-P[i-1]) if closed else (P[min(i+1,L-1)]-P[max(i-1,0)]); d.normalize(); x=d.cross(V3((0,1,0)) if abs(d.y)<.9 else V3((1,0,0))).normalized(); y=d.cross(x); R.append([bm.verts.new(p+x*math.cos(2*pi*k/n)*r+y*math.sin(2*pi*k/n)*r) for k in range(n)])
        for i in range(L if closed else L-1):
            for k in range(n): bm.faces.new([R[i][k],R[i][(k+1)%n],R[(i+1)%L][(k+1)%n],R[(i+1)%L][k]])
        bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return s.mesh(bm,tile,.4,1)
    def flame(s,x,y,z,r,h,bend=(0,0),n=6): return s.lathe([(r*.45,0),(r,h*.2),(r*.8,h*.42),(r*.4,h*.7),(0,h)],n,'GLOW',1.,(x,y,z),hot=1,bend=bend)
def cloth(nx,nz,hx,hz,pin,frames=45,wind=None,block=None,drop=0.,stiff=1.,seed=1):    # Blender's own cloth: a grid that falls or hangs. Gives its corners as [row][column]
    sc=bpy.context.scene; sc.frame_start=1; sc.frame_end=frames; sc.frame_set(1); me=bpy.data.meshes.new('c'); r=np.random.default_rng(seed)
    V=[(-hx+2*hx*i/nx,-hz+2*hz*j/nz,drop+r.uniform(-.004,.004)) if pin is None else (-hx+2*hx*i/nx,r.uniform(-.006,.006)+.03*math.sin(i*2.1/nx*pi+seed),-2*hz*j/nz) for j in range(nz+1) for i in range(nx+1)]
    F=[(j*(nx+1)+i,j*(nx+1)+i+1,(j+1)*(nx+1)+i+1,(j+1)*(nx+1)+i) for j in range(nz) for i in range(nx)]; me.from_pydata(V,[],F); o=bpy.data.objects.new('c',me); sc.collection.objects.link(o); extra=[]
    if pin is not None:
        g=o.vertex_groups.new(name='pin'); g.add([i for i in range(nx+1) if pin(i)],1.,'REPLACE')
    c=o.modifiers.new('Cloth','CLOTH'); c.settings.quality=6; c.settings.mass=.3; c.settings.tension_stiffness=15*stiff; c.settings.bending_stiffness=.4*stiff; c.collision_settings.distance_min=.012; c.point_cache.frame_end=frames
    if pin is not None: c.settings.vertex_group_mass='pin'
    if wind: e=bpy.data.objects.new('w',None); e.location=(0,3,-hz); e.rotation_euler=(pi/2,0,0); sc.collection.objects.link(e); bpy.context.view_layer.objects.active=e; bpy.ops.object.forcefield_toggle() if False else None; extra.append(e)
    for q in(block or []):
        bpy.ops.mesh.primitive_cube_add(size=2,location=q[0]); b=bpy.context.object; b.scale=q[1]; bpy.ops.object.transform_apply(scale=True); w=b.modifiers.new('b','BEVEL'); w.width=.04; w.segments=2; b.modifiers.new('col','COLLISION'); b.collision.thickness_outer=.01; extra.append(b)
    for f in range(1,frames+1): sc.frame_set(f)
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); P=np.array([v.co[:] for v in e.data.vertices]).reshape(nz+1,nx+1,3)
    for q in extra+[o]: bpy.data.objects.remove(q)
    return P
def sheet(s,P,tile,two=1,u=(0,1),v=(0,1),turn=0,flip=0):          # corners [row][column] (x,y,z) become a soft surface; two: also seen from behind
    a,b,_=P.shape; bm=bmesh.new(); W=[[bm.verts.new(P[j,i]) for i in range(b)] for j in range(a)]; where={}
    for j in range(a-1):
        for i in range(b-1): q=[W[j][i],W[j+1][i],W[j+1][i+1],W[j][i+1]]; bm.faces.new(q[::-1] if flip else q)
    bm.verts.index_update(); bm.normal_update()
    f=lambda c,_f:(lambda j,i:((v[0]+(v[1]-v[0])*j/(a-1),u[0]+(u[1]-u[0])*i/(b-1)) if turn else (u[0]+(u[1]-u[0])*i/(b-1),v[0]+(v[1]-v[0])*j/(a-1))))(*where[c.to_tuple(6)])
    for j in range(a):
        for i in range(b): where[W[j][i].co.to_tuple(6)]=(j,i)
    if two:
        bk=bm.copy()
        for x in bk.faces: x.normal_flip()
        bk.verts.index_update(); bk.normal_update(); s.mesh(bk,tile,1.,1,f); s.k-=1
    return s.mesh(bm,tile,1.,1,f)
# ---- light ----
t=Thing('lantern')                                               # the middle of its glass is at 0
t.slab((0,-.165,0),(.125,.022,.125),'METAL',.014,.6); t.lathe([(.085,-.143),(.098,-.05),(.098,.07),(.08,.138)] if not LITE else [(.088,-.143),(.1,.0),(.082,.138)],8,'GLOW',hot=2)
if not LITE:
    for a in(1,-1):
        for b in(1,-1): t.slab((a*.1,-.003,b*.1),(.011,.142,.011),'METAL',.0,.6,skip='y+ y-')
    t.tube([(math.cos(a)*.045,.285+math.sin(a)*.045,0) for a in np.arange(6)*pi/3],.008,4,'METAL',1)
t.lathe([(.165,.135),(.16,.15),(.075,.215),(.05,.222),(.05,.25),(0,.262)] if not LITE else [(.165,.135),(.07,.22),(0,.262)],8,'METAL',.8,smooth=0); t.tube([(0,.25,0),(0,.43,0)] if LITE else [(0,.325,0),(0,.43,0)],.012,4,'METAL')
t=Thing('torch'); t.lathe([(.05,0),(.045,.5),(.055,1.45)],7,'DARK',1.6); t.lathe([(.06,1.38),(.085,1.4),(.085,1.44),(.06,1.46)],7,'METAL',.6); t.lathe([(.05,1.46),(.12,1.55),(.13,1.6),(.115,1.61),(.09,1.56),(0,1.54)] if not LITE else [(.05,1.46),(.13,1.6),(0,1.55)],8,'METAL',.6)
for k in range(2 if LITE else 4): a=k*(pi if LITE else pi/2)+.4; t.tube([(math.cos(a)*q,y,math.sin(a)*q) for q,y in((.06,1.44),(.135,1.56),(.15,1.7))],.011,4,'METAL')
t.flame(0,1.55,0,.1,.46,(.05,.02),7)
if not LITE: t.flame(.05,1.55,.03,.06,.3,(.07,.04),5)
if not LITE: t.flame(-.045,1.55,-.03,.065,.34,(-.05,-.05),5)
t=Thing('fire')                                                  # 1 m wide, with its wood and a ring of stones: scaled when it is put down
def stone(t,x,y,z,s,k,sub=1,flat=.75):
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=1 if LITE else min(sub,2),radius=1.); 
    for v in bm.verts: n=1+.28*mathutils.noise.noise(v.co*1.1+V3((k*3.1,k,0))); c=v.co*n; v.co=V3((max(-.82,min(.82,c.x))*s[0]*1.15,max(-.8,min(.8,c.y))*s[1]*1.15,max(-.82,min(.82,c.z))*s[2]*1.15))
    bm.verts.index_update(); t.mesh(bm,'STONE',1.1,1,at=(x,y,z),rot=(k*31%20-10,k*77%360,k*13%16-8))
for k in range(7 if LITE else 10): a=2*pi*k/(7 if LITE else 10); stone(t,math.cos(a)*1.02,.13,math.sin(a)*1.02,(.27,.2,.23),k)
for k in range(5): a=k*1.2566; d=V3((math.cos(a),0,math.sin(a))); t.tube([d*.8+V3((0,.07,0)),d*.35+V3((0,.4,0)),d*-.06+V3((0,.74,0))],.075-.008*(k%2),6,'DARK')
t.lathe([(.55,.02),(.42,.09),(0,.12)],9,'GLOW',hot=1)
for x,z,r,h,b,n in((0,0,.24,1.15,(.1,.04),8),(.22,.06,.16,.8,(.12,.1),6),(-.2,.12,.17,.72,(-.1,.08),6),(.05,-.24,.16,.85,(.02,-.14),6),(-.16,-.16,.13,.6,(-.12,-.08),6),(.18,-.2,.1,.5,(.12,-.1),5))[:4 if LITE else 6]: t.flame(x,.06,z,r,h,b,n)
t=Thing('hearth')                                                # a fire without stones, for a fireplace, a brazier or a beacon: 1 m wide, wood laid across, embers and flames. Scaled when it is put down
for k,(x0,z0,x1,z1,y) in enumerate(((-.48,-.12,.46,.1,.07),(-.44,.16,.48,-.14,.09),(-.3,-.2,.34,.22,.2),(.3,-.22,-.32,.2,.22))[:3 if LITE else 4]): t.tube([(x0,y,z0),((x0+x1)/2,y+.03,(z0+z1)/2),(x1,y+.01,z1)],.07-.008*(k%2),5 if LITE else 6,'DARK')
t.lathe([(.4,.01),(.3,.1),(0,.16)],7 if LITE else 9,'GLOW',hot=1)
for x,z,r,h,b,n in((0,0,.2,1.,(.08,.03),8),(.24,.04,.14,.7,(.12,.06),6),(-.23,.06,.15,.62,(-.1,.05),6),(.06,-.1,.12,.5,(.02,-.08),5),(-.1,-.06,.1,.42,(-.08,-.04),5))[:3 if LITE else 5]: t.flame(x,.08,z,r,h,b,6 if LITE else n)
t=Thing('embers')                                                # the bed of a forge: glowing coal with small flames, 1 m wide
t.lathe([(.5,0),(.42,.05),(.2,.09),(0,.1)],7 if LITE else 10,'GLOW',hot=1)
for k in range(4 if LITE else 7): a=k*2.4; q=.12+.045*k; stone(t,math.cos(a)*q,.07,math.sin(a)*q,(.07,.05,.06),k+20)
for x,z,r,h,b in((0,.02,.09,.3,(.03,.01)),(.2,-.08,.07,.2,(.05,-.03)),(-.18,.1,.07,.22,(-.04,.03)))[:2 if LITE else 3]: t.flame(x,.07,z,r,h,b,5)
t=Thing('candle0'); t.lathe([(.05,0),(.055,.012),(.02,.03),(.018,.05)],7,'METAL',.3); t.lathe([(.017,.05),(.016,.2),(0,.205)],6,'CANVAS',.3)      # one that is not lit
t=Thing('pot'); t.lathe([(0,0),(.16,.015),(.25,.09),(.285,.2),(.26,.32),(.225,.37),(.25,.4),(.265,.41),(.24,.415),(.2,.37),(0,.34)],12,'METAL',.9); t.tube([(math.cos(a)*.255,.38+math.sin(a)*.3,0) for a in np.linspace(0,pi,7)],.012,4,'METAL')
t=Thing('bell'); t.lathe([(.43,0),(.45,.02),(.42,.09),(.34,.22),(.27,.42),(.25,.62),(.23,.74),(.14,.82),(0,.85)],16,'METAL',1.2); t.lathe([(0,.7),(.2,.68),(.3,.3),(.4,.02),(.43,0)][::1],12,'METAL',1.2); t.lathe([(0,-.09),(.06,-.06),(.06,0),(.02,.05),(.018,.6)],7,'METAL',1.); t.tube([(math.cos(a)*.09,.9+math.sin(a)*.09,0) for a in np.arange(8)*pi/4],.028,5,'METAL',1)
# ---- wood ----
t=Thing('barrel'); t.lathe([(.335,1),(.365,1),(.425,.75),(.445,.5),(.425,.25),(.365,0)][::-1],14,'PLANK',1.05,wrap=1.); t.lathe([(.35,.965),(0,.966)],14,'PLANK',1.1,smooth=0,plan=1)
for y,r in((.1,.398),(.3,.436),(.7,.436),(.9,.398))[1 if LITE else 0:3 if LITE else 4]: t.lathe([(r-.01,y-.03),(r+.014,y-.027),(r+.014,y+.027),(r-.01,y+.03)] if not LITE else [(r+.012,y-.03),(r+.012,y+.03)],14,'METAL',1.,smooth=0)
t.slab((.12,.972,0),(.045,.012,.045),'DARK',.0,.5)
t=Thing('crate')                                                 # half a side = 1
for a in(1,-1):
    for b in(1,-1):
        t.slab((a*.9,1,b*.9),(.1,1,.1),'DARK',.03,3.2,skip='y-')
        for y in(.1,1.9)[1 if LITE else 0:]: t.slab((0,y,b*.9) if a>0 else (b*.9,y,0),(.8,.1,.1) if a>0 else (.1,.1,.8),'DARK',0,3.2,skip='x+ x-' if a>0 else 'z+ z-')
for a,b in((1,0),(-1,0),(0,1),(0,-1)): t.slab((a*.86,1,b*.86),(.03 if a else .8,.8,.03 if b else .8),'PLANK',0,2.2,skip=('x' if a else 'z')+('-' if a+b>0 else '+')); LITE or t.slab((a*.92,1,b*.92),(.03 if a else 1.12,.085,.03 if b else 1.12),'DARK',.02,3.2,rot=(45*a,0,45*b))
t.slab((0,1.88,0),(.8,.04,.8),'PLANK',0,2.2,skip='y-')
t=Thing('table')                                                 # 2 x 1.2 x .8 m; grows with place()
for k in range(4): t.slab((0,.775,-.45+.3*k),(1,.028,.146),'PLANK',.012,1.7)
for a in(1,-1):
    for b in(1,-1): t.slab((a*.86,.375,b*.46),(.05,.375,.05),'DARK',.014,1.4,taper=.72)
    t.slab((a*.86,.7,0),(.035,.05,.42),'DARK',.01,1.4); t.slab((a*.86,.16,0),(.028,.035,.42),'DARK',.008,1.4)
t.slab((0,.7,.5),(.82,.045,.02),'DARK',.0,1.4); t.slab((0,.7,-.5),(.82,.045,.02),'DARK',.0,1.4); t.slab((0,.16,0),(.84,.035,.028),'DARK',.008,1.4)
t=Thing('bench'); [t.slab((0,.455,z),(1,.03,.095),'PLANK',.012,1.7) for z in(.1,-.1)]                                    # 2 x .4 m
for a in(1,-1): t.slab((a*.72,.215,0),(.035,.215,.17),'DARK',.012,1.4,taper=1.12)
t.slab((0,.22,0),(.72,.04,.02),'DARK',.006,1.4)
t=Thing('chair'); t.slab((0,.45,0),(.225,.024,.215),'PLANK',.012,1.)
for a in(1,-1): t.slab((a*.18,.215,.17),(.025,.215,.025),'DARK',.007,1.2,taper=.75); t.tube([(a*.18,0,-.2),(a*.18,.45,-.18),(a*.18,.8,-.2),(a*.18,1.1,-.27)],.026,5,'DARK'); t.slab((a*.18,.2,0),(.014,.018,.17),'DARK',0,1.2)
for y,z in((.68,-.19),(.86,-.215),(1.03,-.25)): t.slab((0,y,z),(.17,.05,.012),'PLANK',.007,1.,rot=(-10,0,0))
t.slab((0,.2,.17),(.17,.018,.014),'DARK',0,1.2)
t=Thing('stool'); t.lathe([(0,.41),(.17,.41),(.19,.425),(.19,.45),(.175,.462)],10,'PLANK',.9); t.lathe([(.178,.461),(0,.462)],10,'PLANK',.9,smooth=0,plan=1); [t.tube([(math.cos(a)*.1,.42,math.sin(a)*.1),(math.cos(a)*.17,0,math.sin(a)*.17)],.022,5,'DARK') for a in(.5,2.6,4.7)]
t=Thing('mug'); t.lathe([(0,.0),(.042,0),(.048,.02),(.044,.11),(.036,.108),(.034,.03),(0,.03)],8,'PLANK',.3); t.tube([(.045+math.sin(a)*.035,.06+math.cos(a)*.032,0) for a in np.linspace(0,pi,5)],.007,4,'METAL')
t=Thing('plate'); t.lathe([(0,.002),(.07,.004),(.115,.018),(.12,.024),(.075,.012),(0,.01)],10,'METAL',.4)
t=Thing('chest')                                                 # its middle on the floor, .9 wide, front +z
t.slab((0,.2,0),(.45,.19,.26),'PLANK',.012,1.2); bm=bmesh.new(); n=8; A_=[(math.cos(pi*k/n)*.265,.38+math.sin(pi*k/n)*.17) for k in range(n+1)]; W=[[bm.verts.new((x,y,z)) for z,y in A_] for x in(-.455,.455)]
for k in range(n): bm.faces.new([W[0][k],W[0][k+1],W[1][k+1],W[1][k]])
bm.faces.new(W[0]); bm.faces.new(W[1][::-1]); bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); t.mesh(bm,'PLANK',1.2,0,grain=0)
for x in(-.32,0,.32): t.tube([(x,.38+math.sin(pi*k/n)*.178,math.cos(pi*k/n)*.273) for k in range(n+1)],.02,4,'METAL'); t.slab((x,.2,.262),(.02,.18,.008),'METAL',0,.8)
t.slab((0,.34,.275),(.05,.065,.014),'METAL',.008,.5)
# ---- beds: the cover is a real cloth that fell over the mattress ----
def soft(t,c,h,tile,lift=.35,n=(7,4),m=1.6,seed=0):                # a mattress or a pillow
    if LITE: n=(n[0]//2+1,n[1]//2+1)
    bm=bmesh.new(); bmesh.ops.create_grid(bm,x_segments=n[0],y_segments=n[1],size=1.); r=mathutils.noise
    for v in bm.verts:
        x,z=v.co.x,v.co.y; e=max(0,1-abs(x)**5)*max(0,1-abs(z)**4); v.co=V3((x*h[0],-h[1]+2*h[1]*(e**.5)*(1-lift*.15*r.noise(V3((x*3,z*3,seed)))),z*h[2]))
    bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    if sum(f.normal.y for f in bm.faces)<0: [f.normal_flip() for f in bm.faces]
    t.mesh(bm,tile,m,1,at=c)
top=cloth(26,30,.72,.8,None,40,block=[((0,0,-.12),(.45,1.0,.12))],drop=.05)[::6 if LITE else 4,::4 if LITE else 3]          # rows along the bed
def cover(t,y,x0=.25,turn=0,sx=1.,wide=1.):                         # x along the bed
    P=np.stack([top[...,1]*sx+x0,np.maximum(top[...,2],-.21)+y+.012,top[...,0]*wide],2); sheet(t,P,'FLAG',0,(0,1),(0,1),1,flip=1)
for nm,two in(('bed',0),('bunk',1)):
    t=Thing(nm)
    for k in range(two+1):
        y=.35+k*1.25
        for z in(.47,-.47): t.slab((0,y,z),(1.02,.085,.03),'DARK',.012,1.6)
        t.slab((0,y-.03,0),(1.02,.02,.45),'PLANK',0,1.6); soft(t,(0,y+.13,0),(1.,.1,.445),'CANVAS',seed=k); cover(t,y+.215,.24+.05*k,sx=.86,wide=.95+.04*k); soft(t,(-.79,y+.265,.0),(.19,.075,.33),'CANVAS',n=(5,6),seed=3+k)
        for a in(1,-1): t.slab((a*1.02,y+.2,0),(.022,.1,.42),'PLANK',.01,1.4)
    for a in(1,-1):
        for b in(1,-1): t.slab((a*1.05,(.7+two*1.35)/2,b*.49),(.045,(.7+two*1.35)/2,.045),'DARK',.014,1.8); t.lathe([(.03,0),(.055,.035),(.04,.075),(0,.09)],7,'DARK',.5,at=(a*1.05,.7+two*1.35,b*.49))
    if two:
        for q in(.35,.65,.95,1.25): t.tube([(.95,q,.53),(.55,q,.53)],.02,5,'DARK')
        for x in(.95,.55): t.tube([(x,.1,.53),(x,1.75,.53)],.024,5,'DARK')
        t.slab((-.2,1.9,.47),(.8,.03,.018),'DARK',.006,1.6)
# ---- books: every one of its own height, some lean ----
def row(t,y,w,h,r,k):
    x=-w+.05; n=0
    while x<w-(.09):
        big_=1.7 if LITE else 1.
        if r.random()<.07 and n: x+=r.uniform(.05,.16); n=0; continue
        d=r.uniform(.022,.045)*big_; H=h*r.uniform(.62,.94); D=r.uniform(.11,.16); lean=r.uniform(4,11) if (n==0 and x>-w+.2 and r.random()<.6) else 0; c=int(r.integers(0,13)); u0=(c+.12)/13; bm=bmesh.new(); bmesh.ops.create_cube(bm,size=2)
        for v in bm.verts: v.co=V3((v.co.x*d,v.co.y*H/2,v.co.z*D/2))
        bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.normal.z<-.9 or f.normal.y<-.9],context='FACES'); bm.verts.index_update()
        def uv(q,f,u0=u0,H=H,d=d): z=abs(f.normal.y)>.9; return((q.x/d*.5+.5)*.055+u0,.545+(.36 if not z else .02)*(q.y/H+.5)*(1 if not z else 0)+(.33 if z else 0)) if abs(f.normal.x)<.9 else (u0+.02,.56+.3*(q.y/H+.5))
        t.mesh(bm,'BOOKS',1.,0,uv,at=(x+d+(H/2*math.sin(math.radians(lean))),y+H/2,-.02),rot=(0,0,-lean)); t.k-=1; x+=2*d+.003+(H*math.sin(math.radians(lean)) if lean else 0); n+=1
    t.k+=1
for nm,w,h,books in(('shelf',1.2,2.1,1),('rack',1.2,2.1,0)):
    t=Thing(nm); r=np.random.default_rng(5); t.slab((0,h/2,-.17),(w,h/2,.018),'DARK',0,1.8,skip='z-')
    for a in(1,-1): t.slab((a*w,h/2,0),(.035,h/2,.2),'PLANK',.012,1.8)
    for k in range(4): t.slab((0,h*k/3+(.03 if k==0 else 0),0),(w-.03,.026,.185),'PLANK',.008,1.8); 
    t.slab((0,h+.05,.01),(w+.07,.035,.225),'DARK',.018,1.8); t.slab((0,.05,.17),(w-.03,.05,.02),'DARK',.006,1.8)
    if books: [row(t,h*k/3+.03,w-.05,h/3-.06,r,k) for k in range(3)]
# ---- flags: hung up and left alone until the folds come ----
hang_=cloth(22,40,.55,.9,lambda i:i%7 in(0,1) or i==22,70,stiff=.6,seed=3)
P=hang_[::10 if LITE else 4,::4 if LITE else 2]; P=np.stack([P[...,0],P[...,2],P[...,1]],2); P[:,:,0]*=.6/np.abs(P[0,:,0]).max(); P[...,1]*=1.8/abs(P[...,1].min()); P[...,2]*=1.35; j=np.arange(P.shape[0])/(P.shape[0]-1); i_=np.abs(np.linspace(-1,1,P.shape[1])); P[-1,:,1]+=.22*(1-i_)
t=Thing('banner'); sheet(t,P,'FLAG',1,(.02,.98),(1,0),1,flip=1); t.tube([(-.72,.012,0),(.72,.012,0)],.026,6,'DARK'); [t.lathe([(.02,-.02),(.05,.015),(.045,.05),(0,.085)],7,'METAL',.4,at=(a*.72,.012,0),rot=(0,0,-90*a)) for a in(1,-1)]
t.tube([(-.6,.03,0),(0,.3,0),(.6,.03,0)],.009,4,'ROPE')
# ---- windows and doors ----
t=Thing('shutter')                                               # .3 wide to both sides, 1 high from 0; its hinge side at x = -.3, outside +z
for k in range(3): t.slab((-.2+.2*k,.5,0),(.097,.5,.017),'PLANK',0,1.5)
for y in(.2,.8): t.slab((0,y,.026),(.27,.04,.012),'DARK',0,1.5,skip='z-'); LITE or t.slab((-.2,y,.042),(.12,.018,.006),'METAL',0,.6,skip='z-')
t=Thing('panes')                                                 # bars in front of the glass: 1.2 x 1 m from its middle
t.slab((0,0,0),(.022,.5,.03),'DARK',0,1.6); t.slab((0,0,0),(.6,.02,.026),'DARK',0,1.6); [t.slab((a*.585,0,0),(.022,.5,.035),'DARK',0,1.6) for a in(1,-1)]; [t.slab((0,a*.48,0),(.6,.022,.035),'DARK',0,1.6) for a in(1,-1)]
t=Thing('box'); t.slab((0,0,0),(.55,.09,.1),'PLANK',.014,1.4)            # a flower box: the green comes from stone's moss
for k in range(9): stone(t,-.46+.115*k,.12+.02*(k%3),.01*(k%2),(.09,.075,.09),k+20,1)
t=Thing('door')                                                  # hinge at x = 0, 1.5 wide, 2.28 high, outside +z
for k in range(5): t.slab((.15+.3*k,1.14,0),(.147,1.13,.026),'PLANK',.01,1.7)
for y in(.35,1.14,1.95): t.slab((.75,y,-.04),(.7,.075,.018),'DARK',.008,1.7)
for y in(.35,1.95): t.slab((.42,y,.033),(.42,.032,.007),'METAL',.004,.9); t.lathe([(.05,0),(.05,.012),(0,.014)],7,'METAL',.4,at=(.86,y,.03),rot=(90,0,0)); t.lathe([(.022,-.07),(.022,.07)],6,'METAL',.4,at=(0,y,.03))
t.tube([(1.34,1.0,.03),(1.34,1.02,.085),(1.34,1.18,.085),(1.34,1.2,.03)],.013,5,'METAL')
for k in range(3): t=Thing('rock%d'%k); stone(t,0,0,0,(1,1,1),k+5,2)
# ---- for the wood yard ----
def trunk(t,L,r,n,knots,seed,at=(0,0,0),rot=(0,0,0),flare=0.):           # a round log along x: bark that is a little uneven, broken edges, light ends
    n=max(6,round(n*.55)) if LITE else max(8,n-2)
    bm=bmesh.new(); k=0 if LITE else 1; X=[-L]+[-L+2*L*i/(k+1) for i in range(1,k+1)]+[L]; R=[]; wob=lambda x,a:1+.035*mathutils.noise.noise(V3((x*.7+seed*3,math.cos(a)*1.3,math.sin(a)*1.3)))*2
    for x in X: e=1+flare*max(0,-x/L)**3; R.append([bm.verts.new((x,math.cos(2*pi*j/n)*r*wob(x,2*pi*j/n)*e,math.sin(2*pi*j/n)*r*wob(x,2*pi*j/n)*e)) for j in range(n)])
    for i in range(len(X)-1):
        for j in range(n): bm.faces.new([R[i][j],R[i+1][j],R[i+1][(j+1)%n],R[i][(j+1)%n]])
    bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    if sum(f.calc_center_median().yz.dot(f.normal.yz) for f in bm.faces)<0: [f.normal_flip() for f in bm.faces]
    def uv(c,f): q=f.calc_center_median(); a0=math.atan2(q.z,q.y); d=(math.atan2(c.z,c.y)-a0+pi)%(2*pi)-pi; x0=(q.x+L)/(2*L)*(len(X)-1); return((c.x+L)/(2*L)*(len(X)-1)-math.floor(x0),min(1,max(0,((a0+d)/(2*pi)+.5))))
    t.mesh(bm,'LOG',1.,1,uv,at=at,rot=rot); ends=[[(v.co.y,v.co.z) for v in R_] for R_ in()] 
    for g in(1,-1):
        bm=bmesh.new(); e=1+flare*(g<0); Q=[(math.cos(2*pi*j/n)*r*wob(g*L,2*pi*j/n)*e,math.sin(2*pi*j/n)*r*wob(g*L,2*pi*j/n)*e) for j in range(n)]; o=[bm.verts.new((g*L,y,z)) for y,z in Q]; i_=[bm.verts.new((g*(L+r*.1),y*.88,z*.88)) for y,z in Q]
        for j in range(n): bm.faces.new([o[j],i_[j],i_[(j+1)%n],o[(j+1)%n]])
        bm.faces.new(i_); bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
        if sum(f.normal.x*f.calc_area() for f in bm.faces)*g<0: [f.normal_flip() for f in bm.faces]
        t.mesh(bm,'RINGS',1.,0,lambda c,f,e=e:(.5+c.y/(r*1.12*e)*.42,.5+c.z/(r*1.12*e)*.42),at=at,rot=rot)
    for k,(x,a,h) in enumerate(knots): t.lathe([(r*.24,0),(r*.17,h)],6,'LOG',1.,(x,math.cos(a)*r*.9,math.sin(a)*r*.9),rot=(math.degrees(a),0,0)) if 0 else t.tube([(x,math.cos(a)*r*.9,math.sin(a)*r*.9),(x+.03,math.cos(a)*(r+h),math.sin(a)*(r+h))],r*.17,5,'LOG')
for k in range(3): t=Thing('log%d'%k); trunk(t,3.2,.26,12,[((-1.7,.9,2.1)[k],k*2.2+.6,.07)],k+1)       # 6.4 m long, .26 thick
t=Thing('stump'); trunk(t,.35,.42,14,[],9,at=(0,.25,0),rot=(0,0,90),flare=.16)
def flat(t,Q,th,tile,m,edge=None):                                 # a shape cut out of a sheet, seen from both sides; Q: (x, y) once around. edge: corners that are ground sharp
    bm=bmesh.new(); f=[bm.verts.new((x,y,0 if edge and i in edge else th)) for i,(x,y) in enumerate(Q)]; b=[f[i] if edge and i in edge else bm.verts.new((x,y,-th)) for i,(x,y) in enumerate(Q)]; bm.faces.new(f); bm.faces.new(b[::-1]); n=len(Q)
    for i in range(n):
        j=(i+1)%n; q=[]; [q.append(v) for v in(f[i],b[i],b[j],f[j]) if v not in q]
        if len(q)>2: bm.faces.new(q)
    bmesh.ops.triangulate(bm,faces=[x for x in bm.faces if len(x.verts)>4]); bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return bm
t=Thing('axe')                                                    # its edge is at 0, looking down; the handle goes up and back
t.mesh(flat(t,[(-.085,0),(.085,0),(.05,.13),(.055,.2),(-.055,.2),(-.05,.13)],.024,'METAL',.5,(0,1)),'METAL',.5,0)
t.tube([(-.075,.165,0),(.1,.165,0),(.3,.185,0),(.52,.175,0),(.68,.15,0),(.74,.12,0)],.02,6,'PLANK')
t=Thing('saw')                                                    # for two people: 1.5 m along x, its teeth at the bottom
T_=9 if LITE else 22; low=[]; 
for i in range(T_): x=-.72+1.44*i/T_; w=1.44/T_; b=lambda q:-.035*(1-(q/.72)**2); low+=[(x,b(x)),(x+w*.5,b(x+w*.5)-.032)]
low+=[(.72,0)]; Q=low+[(.75,.1),(.7,.16),(.35,.135),(0,.125),(-.35,.135),(-.7,.16),(-.75,.1)]; t.mesh(flat(t,Q,.004,'METAL',.9),'METAL',.9,0)
for a in(1,-1): t.lathe([(.017,-.02),(.022,.1),(.017,.2),(.022,.32),(.012,.345)],7,'PLANK',.5,at=(a*.74,.06,0)); t.slab((a*.735,.1,0),(.02,.03,.012),'METAL',.003,.4)
t=Thing('horse')                                                  # a saw horse, 2.5 m along x, a log of .2 lies in it at y = .99
for x in(1.25,-1.25):
    for g in(1,-1): t.slab((x+g*.035,.63,g*-.0),(.034,.77,.05),'DARK',.01,1.6,rot=(g*35,0,0))
    t.tube([(x-.09,.645,0),(x+.09,.645,0)],.022,6,'METAL')
for g in(1,-1): t.slab((0,.3,g*.235),(1.28,.045,.025),'DARK',.01,1.6)
t=Thing('sword')                                                  # a long thin blade in a rack: stands on its grip, .13 to 1.57
bm=flat(t,[(-.026,.44),(.026,.44),(.03,.7),(.03,1.45),(-.03,1.57),(-.03,.7)],.0045,'METAL',.8); t.mesh(bm,'METAL',.8,0); t.slab((0,.425,0),(.05,.012,.028),'METAL',.004,.5); t.lathe([(.014,.15),(.02,.2),(.016,.28),(.019,.41)] if not LITE else [(.016,.14),(.019,.41)],6,'ROPE',.35); LITE or t.lathe([(.012,.13),(.024,.145),(.012,.16)],6,'METAL',.3)
t=Thing('chips'); 
for k in range(7 if LITE else 16): a=RND.uniform(0,6.28); q=RND.uniform(.45,1.1); t.slab((math.cos(a)*q,.012,math.sin(a)*q),(RND.uniform(.03,.07),.008,RND.uniform(.015,.03)),'PLANK',0,.5,rot=(RND.uniform(-12,12),RND.uniform(0,360),RND.uniform(-12,12)))
# ---- the gate ----
t=Thing('leaf')                                                  # half of the big gate: its hinge at x = 0, 4.6 wide, from 0 to 3.4 high, outside +z
for k in range(12): t.slab((.24+.375*k,1.62+(.06*(k%2)),0),(.18,1.55+.06*(k%2),.035),'PLANK',.012,2.2)
for y in(.55,2.7): t.slab((2.3,y,-.075),(2.27,.12,.045),'DARK',.014,2.2); t.slab((1.75,y,.045),(1.75,.055,.012),'METAL',.006,.9); [t.lathe([(.055,0),(.05,.02),(0,.03)],7,'METAL',.4,at=(.35+.75*k,y,.055),rot=(90,0,0)) for k in range(5)]
t.slab((2.3,1.62,-.07),(2.3,.1,.035),'DARK',.012,2.2,rot=(0,0,math.degrees(math.atan2(2.1,4.4)))); t.slab((.08,1.75,0),(.1,1.85,.1),'DARK',.02,2.2); t.slab((4.52,1.65,0),(.07,1.6,.07),'DARK',.016,2.2)
for y in(.55,2.7): t.lathe([(.04,-.14),(.04,.14)],7,'METAL',.4,at=(-.04,y,.05))
t.tube([(4.2,1.45,.05),(4.2,1.45,.12),(4.2,1.75,.12),(4.2,1.75,.05)],.018,5,'METAL')
t=Thing('crest')                                                 # two blades behind a shield, 1.3 wide
for a in(1,-1): t.slab((a*.02,.05,-.03),(.03,.72,.006),'METAL',0,.8,rot=(0,0,a*48)); t.slab((a*.43,-.34,-.03),(.012,.11,.03),'METAL',.004,.5,rot=(0,0,a*48)); t.slab((a*.5,-.4,-.03),(.02,.1,.02),'DARK',.005,.5,rot=(0,0,a*48))
Q=[(-.3,.34),(0,.4),(.3,.34),(.29,.05),(.2,-.2),(0,-.42),(-.2,-.2),(-.29,.05)]; t.mesh(flat(t,Q,.03,'METAL',.9),'METAL',.9,0); t.mesh(flat(t,[(x*.82,y*.82) for x,y in Q],.042,'FLAG',.8),'FLAG',.8,0); t.lathe([(.09,0),(.075,.035),(0,.05)],9,'METAL',.4,at=(0,0,.04),rot=(90,0,0))
# ---- for a kitchen and a table ----
t=Thing('candle'); t.lathe([(.05,0),(.055,.012),(.02,.03),(.018,.05)],7,'METAL',.3); t.lathe([(.017,.05),(.016,.2),(0,.205)],6,'CANVAS',.3); t.flame(0,.2,0,.014,.07,(.004,0),5)
t=Thing('bread'); t.lathe([(0,0),(.1,.01),(.14,.05),(.13,.09),(.08,.125),(0,.135)],8,'THATCH',.5)
t=Thing('bowl'); t.lathe([(0,.004),(.05,0),(.075,.012),(.115,.06),(.118,.07),(.105,.062),(.065,.022),(0,.016)],9,'PLANK',.4)
t=Thing('jug'); t.lathe([(0,0),(.07,0),(.095,.06),(.09,.15),(.05,.22),(.045,.27),(.06,.29),(.04,.285),(.035,.22),(0,.2)],9,'STONE',.5); t.tube([(.05+math.sin(a)*.06,.2+math.cos(a)*.06,0) for a in np.linspace(.1,pi-.1,5)],.011,4,'STONE')
t=Thing('wheel')                                                 # a wheel of iron full of candles: its ring is at 0, it hangs from .95 above
n_=8 if LITE else 12; t.tube([(math.cos(2*pi*k/n_)*.85,0,math.sin(2*pi*k/n_)*.85) for k in range(n_)],.035,4 if LITE else 6,'METAL',1)
for k in range(4): a=k*pi/2+pi/4; t.tube([(math.cos(a)*.85,0,math.sin(a)*.85),(0,0,0)],.022,4,'METAL'); t.tube([(math.cos(a)*.85,.02,math.sin(a)*.85),(math.cos(a)*.3,.6,math.sin(a)*.3),(0,.95,0)],.012,3,'METAL')
t.lathe([(.0,-.1),(.07,-.06),(.07,.05),(0,.09)],7,'METAL',.4)
for k in range(8): a=2*pi*k/8; x,z=math.cos(a)*.85,math.sin(a)*.85; t.lathe([(.05,.03),(.03,.05),(.018,.06),(.016,.06+.1+.04*(k%3)),(0,.165+.04*(k%3))],5 if LITE else 6,'CANVAS',.3,at=(x,0,z)); t.flame(x,.16+.04*(k%3),z,.016,.08,(.004,.002),4 if LITE else 5)
t=Thing('sack'); bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=1 if LITE else 2,radius=1.)
for v in bm.verts: y=v.co.y; q=1+.12*mathutils.noise.noise(v.co*1.7); v.co=V3((v.co.x*.3*q*(1-.25*max(0,y)),max(-.33,y*.42)+.33,v.co.z*.24*q*(1-.25*max(0,y))))
bm.verts.index_update(); t.mesh(bm,'CANVAS',.9,1); t.lathe([(.07,.7),(.05,.76),(.09,.84),(0,.83)],6,'CANVAS',.4); t.tube([(math.cos(a)*.062,.755,math.sin(a)*.062) for a in np.arange(6)*pi/3],.012,3,'ROPE',1)
# ---- leaves: real shapes, no flat pictures ----
def leafuv(c,f=None):                                             # the picture of the leaves laid around a shape without a seam: the top in its middle, the rim on a circle, below the same again
    d=V3(c).normalized() if V3(c).length>1e-6 else V3((0,1,0)); g=math.acos(max(-1,min(1,d.y))); r=g/(pi/2) if g<pi/2 else (pi-g)/(pi/2); p=math.atan2(d.z,d.x); return(.5+.48*r*math.cos(p),.5+.48*r*math.sin(p))
for k in range(3):                                               # a clump of leaves: a ball with bumps and points, 1 m around its middle
    t=Thing('crown%d'%k); bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=1 if LITE else 2,radius=1.)
    for i,v in enumerate(bm.verts): n=mathutils.noise.noise(v.co*1.6+V3((k*5.3,k*1.7,0))); v.co*=1+.22*n+(.0 if LITE else .13*((i*7+k)%3-1)); v.co.y*=.9
    bm.verts.index_update(); t.mesh(bm,'LEAVES',1.,1,leafuv)
for k in range(3):                                               # a smaller clump with fewer faces, for the sides of a tree
    t=Thing('twig%d'%k); bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=1,radius=1.)
    for i,v in enumerate(bm.verts): n=mathutils.noise.noise(v.co*1.6+V3((k*3.1+9,k*2.7,4))); v.co*=1+.24*n; v.co.y*=.9
    bm.verts.index_update(); t.mesh(bm,'LEAVES',1.,1,leafuv)
t=Thing('tier')                                                  # one ring of a fir: a pointed hat with a ragged rim, 1 wide and 1 high, closed below
n_=7 if LITE else 11; bm=bmesh.new(); top=bm.verts.new((0,1,0)); low=bm.verts.new((0,.3,0)); rim=[]
for i in range(n_*2): a=pi*i/n_; r=(1. if i%2==0 else .78)*(1+.06*math.sin(i*2.3)); rim.append(bm.verts.new((math.cos(a)*r,(-.02 if i%2==0 else .1),math.sin(a)*r)))
for i in range(n_*2): j=(i+1)%(n_*2); bm.faces.new([rim[i],top,rim[j]]); bm.faces.new([rim[j],low,rim[i]])
bm.verts.index_update(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); t.mesh(bm,'LEAVES',1.,1,leafuv)
out={}
for n,s in KIT.items(): out[n]=dict(v=np.array([tuple(q) for q in s.v],'f8'),n=np.array([tuple(q) for q in s.n],'f8'),u=np.clip(np.array(s.u,'f8'),0,1),t=np.array(s.t,int),p=np.array(s.p,int),tile=s.tile); q=out[n]; print('%-9s %5d corners %5d triangles  %s %s'%(n,len(q['v']),len(q['t']),q['v'].min(0).round(2),q['v'].max(0).round(2)))
# which way round: the game shows the side where cross(b-a, c-a) looks along the normal
for n,q in out.items():
    P=q['v'][q['t']]; g=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); w=(g*q['n'][q['t']].sum(1)).sum(1)<0; q['t'][w]=q['t'][w][:,::-1]; print(n,'turned',int(w.sum())) if w.any() else None
pickle.dump(out,open(sys.argv[1],'wb'))
