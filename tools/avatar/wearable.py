# The new outfits and accessories: modelled from a few rules (a body to lie on, shells, straps, collars, buttons), then the light in the folds is baked into one picture each.
import bpy,pickle,numpy as np,math,os,sys
from hair import HV,HN,HT,C,near,onhead,dr,nrm,Hair
from styles import ring
rng=np.random.default_rng(11)
ROW=np.array([(-.215,.104,.058,.058),(-.17,.138,.077,.076),(-.10,.146,.080,.079),(-.03,.149,.083,.080),(.03,.163,.091,.086),(.09,.180,.101,.095),(.15,.184,.103,.098),(.20,.184,.098,.098),(.24,.178,.088,.093),(.268,.142,.066,.080),(.288,.098,.049,.068),(.305,.064,.044,.058),(.352,.052,.050,.044)])
CZ=np.array([0]*10+[.004,.014,.034])
def row(y):      # y runs past the shoulder along the way, not in metres: 0..12
    i=np.clip(np.asarray(y,float),0,11.999); k=i.astype(int); f=(i-k)[...,None]; P=np.vstack([ROW[:1]*2-ROW[1:2],ROW,ROW[-1:]*2-ROW[-2:-1]]); a,b,c,d=P[k],P[k+1],P[k+2],P[k+3]; return .5*(2*b+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(3*b-a-3*c+d)*f**3)
def raw(th,s):
    th,s=np.broadcast_arrays(np.asarray(th,float),np.asarray(s,float)); r=row(s); e=2/2.7; sn,cs=np.sin(th),np.cos(th); return np.stack([r[...,1]*np.sign(sn)*np.abs(sn)**e,r[...,0],np.interp(s,np.arange(13),CZ)+np.where(cs>0,r[...,2],r[...,3])*np.sign(cs)*np.abs(cs)**e],-1)
def surf(th,s,off=0.):
    h=.02; a=raw(np.asarray(th)+h,s)-raw(np.asarray(th)-h,s); b=raw(th,np.asarray(s)+h*3)-raw(th,np.asarray(s)-h*3); n=nrm(np.cross(a,b)); p=raw(th,s); o=p-np.stack([np.zeros_like(p[...,0]),p[...,1],np.broadcast_to(np.interp(s,np.arange(13),CZ),p[...,0].shape)],-1); sg=np.sign((n*o).sum(-1,keepdims=True)); sg=np.where(sg==0,1,sg); n=n*sg; return p+n*np.asarray(off)[...,None],n
def s_of(y): return float(np.interp(y,ROW[:,0],np.arange(13)))
class W:
    def __init__(s): s.v=[];s.f=[];s.m=[];s.sm=[];s.cols={};s.k=0
    def mat(s,c,w=0.,rough=.9): key=(tuple(c),w); s.cols.setdefault(key,len(s.cols)); return s.cols[key]
    def add(s,v,f,c,weave=0.,smooth=True): v=np.asarray(v,float).reshape(-1,3); s.v.append(v); s.f+=[[int(x)+s.k for x in q] for q in f]; s.m+=[s.mat(c,weave)]*len(f); s.sm+=[smooth]*len(f); s.k+=len(v)
    def sheet(s,G,c,weave=0.,G2=None,wrap=False,rim=True,flip=False,mid=None):
        """A grid of points as cloth; with a second grid underneath it gets an edge."""
        nv,nu=G.shape[:2]; id=lambda i,j:i*nu+j%nu; F=[[id(i,j),id(i,j+1),id(i+1,j+1),id(i+1,j)] for i in range(nv-1) for j in range(nu if wrap else nu-1)]
        ref=mid if mid is not None else G2
        if ref is not None: V=G.reshape(-1,3); Q=np.array(F); fn=np.cross(V[Q[:,1]]-V[Q[:,0]],V[Q[:,3]]-V[Q[:,0]]); o=V[Q].mean(1)-np.broadcast_to(ref,G.shape).reshape(-1,3)[Q].mean(1); flip=bool((np.einsum('ij,ij->i',fn,o)*1e9).sum()<0)
        if flip: F=[q[::-1] for q in F]
        s.add(G.reshape(-1,3),F,c,weave)
        if G2 is not None and rim:
            B=[(i,0) for i in range(nv)]+[(nv-1,j) for j in range(1,nu)]+[(i,nu-1) for i in range(nv-2,-1,-1)]+[(0,j) for j in range(nu-2,0,-1)] if not wrap else None
            loops=[B] if B else [[(0,j) for j in range(nu)],[(nv-1,j) for j in range(nu)][::-1]]
            for L in loops: n=len(L); V=[G[a] for a in L]+[G2[a] for a in L]; s.add(V,[[i,i+n,(i+1)%n+n,(i+1)%n] if flip else [i,(i+1)%n,(i+1)%n+n,i+n] for i in range(n)],c,weave,False)
    def shell(s,s0,s1,t0,t1,off,c,th=.004,weave=0.,nu=32,nv=14,wave=0.,wf=7,rim=True):
        S=np.linspace(s0,s1,nv); f=lambda t,x:t(x) if callable(t) else t; G=[];I=[]
        for x in S:
            a,b=f(t0,x),f(t1,x); T=np.linspace(a,b,nu); o=(off(x) if callable(off) else off)+wave*np.sin(T*wf+x*1.3)*np.interp(x,[s0,(s0+s1)/2,s1],[1,.5,.2]); G.append(surf(T,x,o+th)[0]); I.append(surf(T,x,np.full(nu,-.002)+np.minimum(o,0))[0])
        s.sheet(np.array(G),c,weave,np.array(I),flip=False,rim=rim)
    def full(s,s0,s1,off,c,weave=0.,nu=40,nv=16,close=True):
        S=np.linspace(s0,s1,nv); T=np.linspace(0,2*math.pi,nu,endpoint=False); G=np.array([surf(T,x,np.full(nu,off(x) if callable(off) else off))[0] for x in S]); s.sheet(G,c,weave,wrap=True)
        if close: 
            for k,fl in((0,False),(nv-1,True)): ctr=G[k].mean(0); V=np.vstack([G[k],ctr]); s.add(V,[[(j+1)%nu,j,nu] if not fl else [j,(j+1)%nu,nu] for j in range(nu)],c,weave)
    def strap(s,P,w,off,c,th=.003,n=26,weave=0.):
        P=np.array(P,float); u=np.linspace(0,1,len(P)); t=np.linspace(0,1,n); q=np.c_[np.interp(t,u,P[:,0]),np.interp(t,u,P[:,1])]
        for _ in range(3): q[1:-1]=(q[:-2]+2*q[1:-1]+q[2:])/4
        p,N=surf(q[:,0],q[:,1],np.full(n,off)); s.band(p,N,w,c,th,weave)
    def band(s,p,N,w,c,th=.003,weave=0.,closed=False):
        T=nrm(np.roll(p,-1,0)-np.roll(p,1,0) if closed else np.gradient(p,axis=0)); S_=nrm(np.cross(T,N)); w=np.broadcast_to(np.asarray(w,float),(len(p),))[:,None]; A=np.stack([p-S_*w/2-N*.002,p-S_*w/2+N*th*.6,p-S_*w*.42+N*th,p+S_*w*.42+N*th,p+S_*w/2+N*th*.6,p+S_*w/2-N*.002],1)
        if closed: A=np.concatenate([A,A[:1]])
        m=len(A); F=[[i*6+k,i*6+k+1,i*6+k+7,i*6+k+6] for i in range(m-1) for k in range(5)]; F=F if closed else F+[[0,1,2,3,4,5][::-1],[(m-1)*6+k for k in range(6)]]; s.add(A,F,c,weave)
    def ball(s,c0,r,c,flat=(1,1,1),seg=10,rings=6):
        V=[];F=[]
        for i in range(rings+1):
            for j in range(seg): a=math.pi*i/rings; b=2*math.pi*j/seg; V.append(np.asarray(c0)+np.array([math.sin(a)*math.cos(b),math.cos(a),math.sin(a)*math.sin(b)])*r*np.array(flat))
        F=[[i*seg+j,i*seg+(j+1)%seg,(i+1)*seg+(j+1)%seg,(i+1)*seg+j] for i in range(rings) for j in range(seg)]; s.add(V,F,c)
    def button(s,th,y,r,c,off=.008):
        p,n=surf(np.array([th]),np.array([y]),np.array([off])); p,n=p[0],n[0]; u=nrm(np.cross(n,[0,1,0])); w=np.cross(n,u); V=[];seg=10
        for q,h in((1,-.002),(1,.0018),(.78,.0030),(.60,.0022)): V+=[p+(u*math.cos(2*math.pi*j/seg)+w*math.sin(2*math.pi*j/seg))*r*q+n*h for j in range(seg)]
        V.append(p+n*.002); F=[[i*seg+j,i*seg+(j+1)%seg,(i+1)*seg+(j+1)%seg,(i+1)*seg+j] for i in range(3) for j in range(seg)]+[[3*seg+j,3*seg+(j+1)%seg,4*seg] for j in range(seg)]; s.add(V,F,c)
    def box(s,p,u,v,n,a,b,h,c):
        p,u,v,n=[np.asarray(x,float) for x in(p,u,v,n)]; V=[p+u*i*a+v*j*b+n*k for k in(-.002,h) for i,j in((-1,-1),(1,-1),(1,1),(-1,1))]; V+=[p+u*i*a*.9+v*j*b*.86+n*(h+.0008) for i,j in((-1,-1),(1,-1),(1,1),(-1,1))]; s.add(V,[[4*k+i,4*k+(i+1)%4,4*k+4+(i+1)%4,4*k+4+i] for k in(0,1) for i in range(4)]+[[8,9,10,11]],c,0,False)
    def collar(s,t0,t1,y,h,lean,c,fold=0.,foldout=.018,off=.004,nu=28,weave=0.,point=0.):
        T=np.linspace(t0,t1,nu); p,_=surf(T,np.full(nu,y),np.full(nu,off)); o=nrm(p*[1,0,1]); u=np.linspace(0,1,nu); up=np.array([0,1.,0]); rows=[p-up*.006,p+up*h*.5+o*lean*.3,p+up*h+o*lean]
        ed=np.clip(np.abs(u-.5)*2-.72,0,1)/.28
        if fold: rows+=[p+up*(h+.002)+o*(lean+.006),p+up*(h-fold*.5)+o*(lean+foldout*.75),p+up*(h-fold-point*ed[:,None])+o*(lean+foldout)]
        G=np.array(rows); I=G-(o*.0035)[None]; s.sheet(G,c,weave,mid=I); s.sheet(I,c,weave,mid=G)
def build(w,name,size=512):
    """Blender object → corners, one picture, light in the folds."""
    me=bpy.data.meshes.new(name); V=np.concatenate(w.v); q=np.stack([-V[:,0],-V[:,2],V[:,1]],1); me.from_pydata(q.tolist(),[],[f[::-1] for f in w.f]); ob=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(ob)
    for (c,we) in w.cols:
        m=bpy.data.materials.new('c'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; lin=[x**2.2 for x in c]; no=nt.nodes.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value=420 if we<.5 else 190; no.inputs['Detail'].default_value=3; tc=nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(tc.outputs['Object'],no.inputs['Vector']); r=nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.3; r.color_ramp.elements[1].position=.7; k=.10+.5*we*(we<.5)
        big=nt.nodes.new('ShaderNodeTexNoise'); big.inputs['Scale'].default_value=14; nt.links.new(tc.outputs['Object'],big.inputs['Vector']); mx=nt.nodes.new('ShaderNodeMath'); mx.operation='MULTIPLY_ADD'; mx.inputs[1].default_value=.7; nt.links.new(no.outputs[0],mx.inputs[0]); a=nt.nodes.new('ShaderNodeMath'); a.operation='MULTIPLY'; a.inputs[1].default_value=.3; nt.links.new(big.outputs[0],a.inputs[0]); nt.links.new(a.outputs[0],mx.inputs[2]); nt.links.new(mx.outputs[0],r.inputs[0])
        r.color_ramp.elements[0].color=(*[x*(1-k*1.6) for x in lin],1); r.color_ramp.elements[1].color=(*[min(1,x*(1+k)) for x in lin],1); nt.links.new(r.outputs[0],b.inputs['Base Color']); im=nt.nodes.new('ShaderNodeTexImage'); im.name='BAKE'; me.materials.append(m)
    me.polygons.foreach_set('material_index',np.array(w.m,np.int32)); me.polygons.foreach_set('use_smooth',np.array(w.sm,bool))
    bpy.context.view_layer.objects.active=ob; [o.select_set(False) for o in bpy.context.scene.objects]; ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.00002); bpy.ops.uv.smart_project(angle_limit=math.radians(60),island_margin=.006); bpy.ops.object.mode_set(mode='OBJECT')
    try: me.set_sharp_from_angle(angle=math.radians(50))
    except Exception as e: print(e)
    sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=48; out=[]
    for kind in('DIFFUSE','AO'):
        im=bpy.data.images.new(name+kind,size,size); 
        for m in me.materials: n=m.node_tree.nodes['BAKE']; n.image=im; m.node_tree.nodes.active=n
        kw=dict(pass_filter={'COLOR'}) if kind=='DIFFUSE' else {}; bpy.ops.object.bake(type=kind,margin=6,**kw); a=np.array(im.pixels[:],np.float32).reshape(size,size,4)[::-1,:,:3]; out.append(a)
    col,ao=out; srgb=col      # an 8 bit picture of blender already holds sRGB
    pic=np.clip(srgb*(.42+.58*np.clip(ao*1.12,0,1)),0,1); from PIL import Image; os.makedirs('/root/av/tex',exist_ok=True); Image.fromarray((pic*255).astype('u1')).save('/root/av/tex/%s.png'%name)
    me.calc_loop_triangles(); nt=len(me.loop_triangles); g=lambda s,k,t:(lambda b:(me.loop_triangles.foreach_get(s,b),b)[1])(np.empty(nt*k,t)); L=g('loops',3,np.int32); vi=np.empty(len(me.loops),np.int32); me.loops.foreach_get('vertex_index',vi); co=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',co); uv=np.empty(len(me.loops)*2,np.float32); me.uv_layers.active.data.foreach_get('uv',uv); cn=np.array([x.vector[:] for x in me.corner_normals],np.float32)
    co=co.reshape(-1,3)[vi]; back=lambda a:np.stack([-a[:,0],a[:,2],-a[:,1]],1); key=np.c_[np.round(back(co),5),np.round(uv.reshape(-1,2),5),np.round(back(cn),2)]; u,idx,inv=np.unique(key,axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); T=inv[L].reshape(-1,3)[:,::-1]
    r=dict(v=back(co)[idx].astype(float),n=back(cn)[idx].astype(float),uv=uv.reshape(-1,2)[idx].astype(float),tris=[T]); bpy.data.objects.remove(ob); print(name,len(idx),'corners',len(T),'triangles',r['v'].min(0).round(3),r['v'].max(0).round(3),flush=True); return r
