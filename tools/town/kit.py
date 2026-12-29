# The building set for both maps: collects faces with real-world picture coordinates and turns them into Blender objects
import bpy,numpy as np,math,os
from mathutils import Matrix,Vector
TEX=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'textures'))
V=lambda *a:np.array(a,float)
class Build:
    def __init__(s,mats,size): s.v=[];s.f=[];s.uv=[];s.m=[];s.c=[];s.mats=mats;s.ix={m:i for i,m in enumerate(mats)};s.size=size;s.n=0
    def face(s,p,mat,tint=(1,1,1),u=None,off=(0,0),uv=None):
        """a flat face; u = the direction the picture runs along"""
        p=np.asarray(p,float); k=len(p)
        if uv is None:
            nrm=np.zeros(3)
            for i in range(k): a=p[i];b=p[(i+1)%k]; nrm[0]+=(a[1]-b[1])*(a[2]+b[2]); nrm[1]+=(a[2]-b[2])*(a[0]+b[0]); nrm[2]+=(a[0]-b[0])*(a[1]+b[1])
            l=math.sqrt(nrm@nrm)
            if l<1e-9: return
            nrm/=l
            if u is None:
                u=np.array([-nrm[1],nrm[0],0.]); 
                if u@u<1e-3: u=np.array([1.,0,0])
            u=u-nrm*(u@nrm); u=u/math.sqrt(max(u@u,1e-12)); w=np.array([nrm[1]*u[2]-nrm[2]*u[1],nrm[2]*u[0]-nrm[0]*u[2],nrm[0]*u[1]-nrm[1]*u[0]]); z=s.size[mat]; uv=np.stack([p@u/z+off[0],p@w/z+off[1]],1)
        s.v.append(p); s.f.append(list(range(s.n,s.n+k))); s.n+=k; s.uv.append(np.asarray(uv,float)); s.m.append(s.ix[mat]); s.c.append((tint,k))
    def hexa(s,b,t,mat,tint=(1,1,1),u=None,skip='',off=None):
        """bottom ring b and top ring t of four points, counter-clockwise from above"""
        off=off or (0,0)
        if 'b' not in skip: s.face(b[::-1],mat,tint,u,off)
        if 't' not in skip: s.face(t,mat,tint,u,off)
        for i in range(4):
            if str(i) not in skip: j=(i+1)%4; s.face([b[i],b[j],t[j],t[i]],mat,tint,u,off)
    def bar(s,a,b,side,up,w,h,mat,tint=(1,1,1),skip='',off=(0,0)):
        """a beam from a to b, w wide along side, h thick along up"""
        a=np.asarray(a,float);b=np.asarray(b,float);x=side*(w/2);y=up*(h/2); A=[a-x-y,a+x-y,a+x+y,a-x+y];B=[b-x-y,b+x-y,b+x+y,b-x+y]; d=b-a
        if np.cross(side,up)@d<0: A=[A[1],A[0],A[3],A[2]];B=[B[1],B[0],B[3],B[2]]
        for i in range(4):
            if str(i) not in skip: j=(i+1)%4; s.face([A[i],A[j],B[j],B[i]],mat,tint,d,off)
        if 'e' not in skip: s.face(A[::-1],mat,tint,None,off); s.face(B,mat,tint,None,off)
    def box(s,c,sx,sy,sz,mat,tint=(1,1,1),ang=0.,skip='b',taper=1.,off=None):
        """stands on c"""
        ca,sa=math.cos(ang),math.sin(ang); R=lambda x,y,z:V(c[0]+x*ca-y*sa,c[1]+x*sa+y*ca,c[2]+z); x,y=sx/2,sy/2; b=[R(-x,-y,0),R(x,-y,0),R(x,y,0),R(-x,y,0)]; x*=taper;y*=taper; t=[R(-x,-y,sz),R(x,-y,sz),R(x,y,sz),R(-x,y,sz)]; s.hexa(b,t,mat,tint,None,skip,off)
    def tube(s,rings,mat,tint=(1,1,1),cap='',closed_u=1.):
        """rings of points, one above the other"""
        k=len(rings[0]); z=s.size[mat]; L=0.; 
        for a,b in zip(rings[:-1],rings[1:]):
            a=np.asarray(a);b=np.asarray(b); d=np.linalg.norm(b-a,axis=1).mean(); per=np.r_[0,np.cumsum(np.linalg.norm(np.roll(a,-1,0)-a,axis=1))]; pe=max(1,round(per[-1]/z))/max(per[-1],1e-6) if per[-1]>z*.5 else 1/z
            for i in range(k): j=(i+1)%k; s.face([a[i],a[j],b[j],b[i]],mat,tint,uv=[[per[i]*pe,L/z],[per[i+1]*pe,L/z],[per[i+1]*pe,(L+d)/z],[per[i]*pe,(L+d)/z]])
            L+=d
        if 't' in cap: s.face(rings[-1],mat,tint)
        if 'b' in cap: s.face(np.asarray(rings[0])[::-1],mat,tint)
    def mesh(s,name,smooth=False,weld=False):
        me=bpy.data.meshes.new(name); v=np.concatenate(s.v); lens=np.array([len(f) for f in s.f],np.int32); nl=len(v); q=np.round(v*2000).astype(np.int64); key=(q[:,0]+(1<<20))*(1<<42)+(q[:,1]+(1<<20))*(1<<21)+(q[:,2]+(1<<20)); _,fi,vi=np.unique(key,return_index=True,return_inverse=True); v=v[fi]; vi=vi.ravel()
        me.vertices.add(len(v)); me.vertices.foreach_set('co',v.astype(np.float32).ravel()); me.loops.add(nl); me.loops.foreach_set('vertex_index',vi.astype(np.int32)); me.polygons.add(len(lens)); me.polygons.foreach_set('loop_start',np.r_[0,np.cumsum(lens)[:-1]].astype(np.int32)); me.polygons.foreach_set('material_index',np.array(s.m,np.int32))
        l=me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv',np.concatenate(s.uv).astype(np.float32).ravel()); c=np.concatenate([np.tile(np.r_[np.array(t,float),1.] if np.ndim(t)==1 else 0,(k,1)) if np.ndim(t)==1 else np.c_[np.array(t,float),np.ones(k)] for t,k in s.c]); a=me.color_attributes.new('Tint','BYTE_COLOR','CORNER'); a.data.foreach_set('color',np.clip(c,0,1).astype(np.float32).ravel())
        for m in s.mats: me.materials.append(material(m))
        me.update(calc_edges=True); me.validate()
        me.polygons.foreach_set('use_smooth',[smooth]*len(me.polygons)); return me
def collection(name,parent=None):
    c=bpy.data.collections.get(name)
    if not c: c=bpy.data.collections.new(name); (parent or bpy.context.scene.collection).children.link(c)
    return c
def put(name,me,col,loc=(0,0,0),rot=0.,scale=1.):
    o=bpy.data.objects.new(name,me); o.location=loc; o.rotation_euler=(0,0,rot) if np.isscalar(rot) else rot; o.scale=(scale,)*3 if np.isscalar(scale) else scale; col.objects.link(o); return o
def picture(f,data=False):
    im=bpy.data.images.load(os.path.join(TEX,f),check_existing=True)
    if data: im.colorspace_settings.name='Non-Color'
    return im
MADE={}
SPECIAL={}
def material(n):
    if n in MADE: return MADE[n]
    if n in SPECIAL: m=MADE[n]=SPECIAL[n](n); return m
    m=MADE[n]=pbr(n,n); return m
def pbr(name,tex,tint=True,strength=1.,rough=1.,vary=.0):
    m=bpy.data.materials.new(name); m.use_nodes=True; t=m.node_tree; N=t.nodes; L=t.links.new; P=N['Principled BSDF']; P.location=(300,0); N['Material Output'].location=(620,0)
    def img(f,d,y): i=N.new('ShaderNodeTexImage'); i.image=picture(tex+f,d); i.location=(-900,y); return i
    c=img('_color.jpg',0,300); out=c.outputs[0]
    if tint: a=N.new('ShaderNodeVertexColor'); a.layer_name='Tint'; a.location=(-900,520); x=N.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.location=(-420,300); L(out,x.inputs[6]); L(a.outputs[0],x.inputs[7]); out=x.outputs[2]
    if vary:                                              # big soft patches of light and dark, so it does not repeat
        g=N.new('ShaderNodeNewGeometry'); g.location=(-1300,700); z=N.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value=.045; z.inputs['Detail'].default_value=5; z.location=(-1100,760); L(g.outputs['Position'],z.inputs['Vector']); r=N.new('ShaderNodeMapRange'); r.inputs[1].default_value=.3; r.inputs[2].default_value=.7; r.inputs[3].default_value=1-vary; r.inputs[4].default_value=1+vary*.6; r.location=(-900,760); L(z.outputs[0],r.inputs[0]); y=N.new('ShaderNodeVectorMath'); y.operation='SCALE'; y.location=(-150,300); L(out,y.inputs[0]); L(r.outputs[0],y.inputs['Scale']); out=y.outputs[0]
    L(out,P.inputs['Base Color']); r=img('_rough.jpg',1,0); L(r.outputs[0],P.inputs['Roughness']); n=img('_normal.jpg',1,-300); k=N.new('ShaderNodeNormalMap'); k.inputs[0].default_value=strength; k.location=(-420,-300); L(n.outputs[0],k.inputs['Color']); L(k.outputs[0],P.inputs['Normal'])
    P.inputs['Specular IOR Level'].default_value=.35; return m

def cutout(m,alpha):
    """holes in a surface that the air in front of it does not fill"""
    t=m.node_tree; o=[n for n in t.nodes if n.type=='OUTPUT_MATERIAL'][0]; P=t.nodes['Principled BSDF']; x=t.nodes.new('ShaderNodeMixShader'); x.name='cut'; tr=t.nodes.new('ShaderNodeBsdfTransparent'); x.location=(500,-200); tr.location=(320,-300)
    if hasattr(alpha,'links'): t.links.new(alpha,x.inputs[0])
    else: x.inputs[0].default_value=alpha
    t.links.new(tr.outputs[0],x.inputs[1]); t.links.new(P.outputs[0],x.inputs[2]); t.links.new(x.outputs[0],o.inputs[0])
def haze(col,far,most=.9,start=30.,power=1.,strength=1.):
    """air: the further away, the more of the colour of the air. Works in every view and without noise"""
    for m in bpy.data.materials:
        if not m.node_tree or m.get('air'): continue
        t=m.node_tree; o=[n for n in t.nodes if n.type=='OUTPUT_MATERIAL']
        if not o or not o[0].inputs[0].links: continue
        o=o[0]; cutn=t.nodes.get('cut'); dest=cutn.inputs[2] if cutn else o.inputs[0]; src=dest.links[0].from_socket; c=t.nodes.new('ShaderNodeCameraData'); c.location=(300,420); a=t.nodes.new('ShaderNodeMath'); a.operation='SUBTRACT'; a.inputs[1].default_value=start; a.use_clamp=False; b=t.nodes.new('ShaderNodeMath'); b.operation='DIVIDE'; b.inputs[1].default_value=-far; d=t.nodes.new('ShaderNodeMath'); d.operation='EXPONENT'; e=t.nodes.new('ShaderNodeMath'); e.operation='SUBTRACT'; e.inputs[0].default_value=1; e.use_clamp=True; f=t.nodes.new('ShaderNodeMath'); f.operation='MULTIPLY'; f.inputs[1].default_value=most
        lp=t.nodes.new('ShaderNodeLightPath'); g=t.nodes.new('ShaderNodeMath'); g.operation='MULTIPLY'; em=t.nodes.new('ShaderNodeEmission'); em.inputs[0].default_value=(*col,1); em.inputs[1].default_value=strength; mx=t.nodes.new('ShaderNodeMixShader'); L=t.links.new
        L(c.outputs['View Distance'],a.inputs[0]); L(a.outputs[0],b.inputs[0]); L(b.outputs[0],d.inputs[0]); L(d.outputs[0],e.inputs[1]); L(e.outputs[0],f.inputs[0]); L(f.outputs[0],g.inputs[0]); L(lp.outputs['Is Camera Ray'],g.inputs[1]); L(g.outputs[0],mx.inputs[0]); L(src,mx.inputs[1]); L(em.outputs[0],mx.inputs[2]); L(mx.outputs[0],dest); m['air']=1; m.surface_render_method='DITHERED'
        for i,n in enumerate((a,b,d,e,f,g,lp,em,mx)): n.location=(320+i*30,700+i*45)
