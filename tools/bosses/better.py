# Better looking bosses of Attack on Quest 0.5.0h (used with the makers' permission): rounder and denser bodies, real relief, and pictures with fibres, cracks and shaded creases.
import sys,os,ctypes,math,time
import numpy as np,cv2
from scipy import ndimage as nd
import UnityPy
from UnityPy.helpers.MeshHelper import MeshHandler
import bpy,bmesh
from mathutils.bvhtree import BVHTree
from mathutils import Vector
L=ctypes.CDLL('/tmp/bb/r.so'); P=lambda a:a.ctypes.data_as(ctypes.c_void_p)
OUT='/tmp/bb/out/'; os.makedirs(OUT,exist_ok=True)
env=UnityPy.load('/root/qd/data.unity3d')
WANT={'NetworkArmouredTitan':['Body','Head','Hair'],'FemaleMulti':['Body:Mesh','HeadnHands:Mesh'],'WarhammerMulti':['WarhammerTitan'],'BeastTitan':['Beast','Left Arm','Left Leg','Right Arm','Right Leg']}
def mat(t):
    p,q,s=t.m_LocalPosition,t.m_LocalRotation,t.m_LocalScale; x,y,z,w=q.x,q.y,q.z,q.w
    R=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
    m=np.eye(4); m[:3,:3]=R*[s.x,s.y,s.z]; m[:3,3]=[p.x,p.y,p.z]; return m
def world(t):
    m=mat(t)
    while t.m_Father.m_PathID: t=t.m_Father.read(); m=mat(t)@m
    return m
def top(t):
    while t.m_Father.m_PathID: t=t.m_Father.read()
    return t.m_GameObject.read().m_Name
parts={}
for o in env.objects:
    if o.type.name!='SkinnedMeshRenderer': continue
    r=o.read(); g=r.m_GameObject.read()
    if not any(g.m_Name in l for l in WANT.values()): continue
    tp=top(g.m_Components[0].deref().read())
    if g.m_Name not in WANT.get(tp,[]): continue
    m=r.m_Mesh.read(); h=MeshHandler(m); h.process(); n=len(h.m_Vertices)
    bw=[b.read() for b in r.m_Bones]; W=[world(b) for b in bw]
    B=[np.array([[getattr(bp,'e%d%d'%(i,j)) for j in range(4)] for i in range(4)]) for bp in m.m_BindPose]
    bi=np.array(h.m_BoneIndices).reshape(n,-1); we=np.array(h.m_BoneWeights,float).reshape(n,-1)
    k=int(np.bincount(bi[:,0]).argmax()); s=abs(np.linalg.det((W[k]@B[k])[:3,:3]))**(1/3)
    # which way each bone runs, in the space of the mesh
    ids=[b.object_reader.path_id for b in bw]; dirs=np.zeros((len(bw),3))
    for i,b in enumerate(bw):
        inv=np.linalg.inv(W[i]@B[i]); at=np.linalg.inv(B[i])[:3,3]
        ch=[c.read() for c in b.m_Children]; ch=[c for c in ch if 'mixamorig' in c.m_GameObject.read().m_Name]
        d=(inv@world(ch[0]))[:3,3]-at if ch else at-(inv@world(b.m_Father.read()))[:3,3]
        dirs[i]=d/max(1e-9,np.linalg.norm(d))
    sh=None
    if m.m_Shapes and m.m_Shapes.vertices:
        sh=np.zeros((n,3))
        for x in m.m_Shapes.vertices: sh[x.index]=[x.vertex.x,x.vertex.y,x.vertex.z]
    parts[g.m_Name]=dict(boss=tp,v=np.array(h.m_Vertices,float)[:,:3],uv=np.array(h.m_UV0,float).reshape(n,-1)[:,:2],tris=[np.array(l) for l in h.get_triangles()],mats=[x.read().m_Name for x in r.m_Materials],bi=bi,bw=we,s=s,dirs=dirs,shape=sh,nb=len(bw),names=[b.m_GameObject.read().m_Name for b in bw],bind=np.array(B))
    print(tp,g.m_Name,n,'scale %.4f'%s,parts[g.m_Name]['mats'],flush=True)
np.save(OUT+'orig.npy',parts,allow_pickle=True)

def rounder(p,level):
    """The same body with rounder shapes. The first points stay where they were."""
    key=np.round(p['v']/np.abs(p['v']).max()*2e5).astype(np.int64); u,first,inv=np.unique(key,axis=0,return_index=True,return_inverse=True); inv=inv.ravel()
    v0=p['v'][first]; F=[];C=[];M=[]; seen=set()
    for k,l in enumerate(p['tris']):
        for t in l:
            f=tuple(int(inv[x]) for x in t)
            if len(set(f))<3 or tuple(sorted(f)) in seen: continue
            seen.add(tuple(sorted(f))); F.append(f); C.append(t); M.append(k)
    me=bpy.data.meshes.new('x'); me.from_pydata((v0).tolist(),[],F); 
    me.polygons.foreach_set('material_index',M); l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',p['uv'][np.array(C).ravel()].ravel().astype(np.float32))
    for i in range(max(M)+1): me.materials.append(bpy.data.materials.new('m%d'%i))
    ob=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(ob)
    vg=[ob.vertex_groups.new(name=str(i)) for i in range(p['nb'])]
    for a,o in enumerate(first):
        for b,w in zip(p['bi'][o],p['bw'][o]):
            if w>0: vg[b].add([a],float(w),'ADD')
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.join_triangles(bm,faces=bm.faces,cmp_seam=False,cmp_sharp=False,cmp_uvs=True,cmp_vcols=False,cmp_materials=True,angle_face_threshold=.7,angle_shape_threshold=.7); bm.to_mesh(me); bm.free()
    md=ob.modifiers.new('s','SUBSURF'); md.levels=level; md.render_levels=level; md.uv_smooth='PRESERVE_BOUNDARIES'; md.boundary_smooth='ALL'; md.use_limit_surface=False
    def ev():
        bpy.context.view_layer.update(); e=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); return e,e.data
    def solve(goal):
        base=goal.copy()
        for it in range(4):
            me.vertices.foreach_set('co',base.ravel().astype(np.float32)); me.update(); e,d=ev(); c=np.empty(len(d.vertices)*3,np.float32); d.vertices.foreach_get('co',c); c=c.reshape(-1,3)
            if it<3: base+=(goal-c[:len(goal)])*(.75 if it else .9)
        return c.astype(float)
    shape=None
    if p['shape'] is not None: shape=solve(v0+p['shape'][first])
    c=solve(v0); e,d=ev(); d.calc_loop_triangles(); T=len(d.loop_triangles)
    tv=np.empty(T*3,int); d.loop_triangles.foreach_get('vertices',tv); tl=np.empty(T*3,int); d.loop_triangles.foreach_get('loops',tl); tm=np.empty(T,int); d.loop_triangles.foreach_get('material_index',tm)
    uv=np.empty(len(d.loops)*2,np.float32); d.uv_layers[0].data.foreach_get('uv',uv); uv=uv.reshape(-1,2)
    w=np.zeros((len(d.vertices),p['nb']))
    for x in d.vertices:
        for g in x.groups: w[x.index,g.group]=g.weight
    bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    return dict(v=c,tri=tv.reshape(-1,3),uv=uv[tl].reshape(-1,3,2).astype(float),m=tm,w=w,shape=None if shape is None else shape-c)
def normals(q,v=None):
    v=q['v'] if v is None else v; t=q['tri']; n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); o=np.zeros_like(v)
    for i in range(3): np.add.at(o,t[:,i],n)
    return o/np.maximum(np.linalg.norm(o,axis=1,keepdims=True),1e-12)
def shade(q,s,reach):
    """How much sky each point sees."""
    v=q['v']*s; n=normals(q); b=BVHTree.FromPolygons(v.tolist(),q['tri'].tolist()); rng=np.random.default_rng(1); d=rng.normal(size=(40,3)); d/=np.linalg.norm(d,axis=1,keepdims=True); o=np.zeros(len(v)); sg=q.get('flip',1)
    for i in range(len(v)):
        N=n[i]*sg; a=Vector(v[i]+N*.03); hit=0; W=0
        for e in d:
            c=e@N; e=e if c>0 else -e; c=abs(c); r=b.ray_cast(a,Vector(e),reach); W+=c
            if r[0] is not None: hit+=c*(1-r[3]/reach)
        o[i]=1-hit/W
    return o
G=lambda a,s:cv2.GaussianBlur(a,(0,0),s) if s>0 else a
sm=lambda a,b,x:np.clip((x-a)/(b-a),0,1)**2*(3-2*np.clip((x-a)/(b-a),0,1))
def picture(name): 
    import glob; f=glob.glob('/tmp/bossbl/%s_[0-9]*.png'%name)[0]; return cv2.cvtColor(cv2.imread(f,cv2.IMREAD_COLOR),cv2.COLOR_BGR2RGB)
def fill(a,mask):
    i=nd.distance_transform_edt(~mask,return_distances=False,return_indices=True); return a[i[0],i[1]]
class Sheet:
    def __init__(S,name,w,h,qs):
        """qs: (part, rounder part, material number)"""
        im=picture(name); S.w,S.h=w,h; S.c=cv2.resize(im,(w,h),interpolation=cv2.INTER_AREA if im.shape[1]>w else cv2.INTER_CUBIC).astype(np.float32)/255
        out=np.zeros((h,w,17),np.float32); mask=np.zeros((h,w),np.uint8)
        for p,q,m in qs:
            t=q['m']==m; tri=q['tri'][t]; uv=q['uv'][t]; v=q['v']*p['s']; n=normals(q); a,b,c=v[tri[:,0]],v[tri[:,1]],v[tri[:,2]]; e1,e2=b-a,c-a; d1,d2=uv[:,1]-uv[:,0],uv[:,2]-uv[:,0]; D=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; D=np.where(np.abs(D)<1e-12,1e-12,D)
            pu=(e1*d2[:,1:]-e2*d1[:,1:])/D[:,None]; pv=(e2*d1[:,:1]-e1*d2[:,:1])/D[:,None]; bd=(q['w']@p['dirs']); 
            val=np.concatenate([v[tri],n[tri],np.repeat(pu[:,None],3,1),np.repeat(pv[:,None],3,1),q['ao'][tri][...,None],bd[tri],np.ones((len(tri),3,1))],2).astype(np.float32); u=uv.reshape(len(tri),6).astype(np.float32)
            L.raster(w,h,len(tri),P(u.copy()),P(np.ascontiguousarray(val)),17,P(out),P(mask))
        S.mask=mask>0; out=fill(out,S.mask); S.p=np.ascontiguousarray(out[...,:3]); S.n=out[...,3:6]; S.pu=out[...,6:9]/w; S.pv=out[...,9:12]/h; S.ao=G(out[...,12],2); S.bd=out[...,13:16]
        S.tu=np.clip(np.linalg.norm(S.pu,axis=2),1e-4,.2); S.tv=np.clip(np.linalg.norm(S.pv,axis=2),1e-4,.2); S.t=float(np.median(np.sqrt(S.tu*S.tv)[S.mask])); print('  sheet',name,w,h,'covered %.2f'%S.mask.mean(),'a dot is %.1f mm'%(S.t*1000),flush=True)
        S.cpad=fill(S.c,cv2.erode(S.mask.astype(np.uint8),np.ones((3,3)))>0); S.lum=(S.cpad@np.array([.3,.55,.15],np.float32))
    def noise(S,f,o=1):
        r=np.zeros(S.w*S.h,np.float32); a=np.empty_like(r); k=0
        for i in range(o): L.noise3(ctypes.c_long(len(r)),P(S.p),ctypes.c_float(f*2**i),P(a)); r+=a*.5**i; k+=.5**i
        return (r/k).reshape(S.h,S.w)
    def cells(S,f):
        q=S.p+((np.stack([S.noise(f*1.7+j) for j in range(3)],2)-.5)*(.5/f)).astype(np.float32); r=np.empty(S.w*S.h,np.float32); L.cells(ctypes.c_long(len(r)),P(np.ascontiguousarray(q)),ctypes.c_float(f),P(r)); return r.reshape(S.h,S.w)
    def flow(S,trust=1,sig=6):
        l=G(S.lum,1.2); x=cv2.Sobel(l,cv2.CV_32F,1,0); y=cv2.Sobel(l,cv2.CV_32F,0,1); xx,yy,xy=G(x*x,sig),G(y*y,sig),G(x*y,sig); E=xx+yy; c=np.sqrt((xx-yy)**2+4*xy**2); an=.5*np.arctan2(2*xy,xx-yy)+np.pi/2; k=sm(.0002,.003,E)*(c/(E+1e-9))*trust
        a,b,g=(S.pu**2).sum(2),(S.pu*S.pv).sum(2),(S.pv**2).sum(2); r,s=(S.bd*S.pu).sum(2),(S.bd*S.pv).sum(2); D=a*g-b*b+1e-14; du,dv=(r*g-s*b)/D,(s*a-r*b)/D; bn=np.arctan2(-dv,du)
        X=k*np.cos(2*an)+(1-k)*.25*np.cos(2*bn); Y=k*np.sin(2*an)+(1-k)*.25*np.sin(2*bn); X,Y=G(X,3),G(Y,3); f=.5*np.arctan2(Y,X); S.dir=np.ascontiguousarray(np.stack([np.cos(f),np.sin(f)],2).astype(np.float32)); return S.dir
    def fibre(S,size,length,seed=1):
        """Threads that follow the flow. size: how thick, in dots."""
        n=np.random.default_rng(seed).normal(size=(S.h,S.w)).astype(np.float32); n=G(n,size) if size>.3 else n; n/=n.std(); o=np.empty_like(n); L.lic(S.w,S.h,P(S.dir),P(np.ascontiguousarray(n)),P(o),int(length)); o-=G(o,size*12+4); return o/o[S.mask].std()
    def bumps(S,H,power=1):
        H=fill(H,S.mask).astype(np.float32); x=(np.roll(H,-1,1)-np.roll(H,1,1))/2; y=(np.roll(H,-1,0)-np.roll(H,1,0))/2; nx=-x/S.tu*power; ny=y/S.tv*power; l=np.sqrt(nx*nx+ny*ny); k=np.where(l>1.6,1.6/np.maximum(l,1e-6),1); nx,ny=nx*k,ny*k; z=1/np.sqrt(1+nx*nx+ny*ny); return np.stack([nx*z,ny*z,z],2)
def save(name,rgb,nrm,S,fact=1):
    rgb=fill(np.clip(rgb,0,1),S.mask); cv2.imwrite(OUT+name+'.png',cv2.cvtColor((rgb*255+.5).astype(np.uint8),cv2.COLOR_RGB2BGR)); n=fill(nrm,S.mask); cv2.imwrite(OUT+name+'_n.png',cv2.cvtColor(((n*.5+.5)*255+.5).astype(np.uint8),cv2.COLOR_RGB2BGR))
def push(p,q,m,S,H):
    """The big shapes of a height picture (metres) become real shape."""
    t=q['m']==m; uv=q['uv'][t].reshape(-1,2); x=(uv[:,0]%1)*S.w-.5; y=((1-uv[:,1])%1)*S.h-.5; h=nd.map_coordinates(H,[y,x],order=1,mode='nearest'); i=q['tri'][t].ravel(); np.add.at(q['d'],i,h); np.add.at(q['dn'],i,1)
def finish(q,s):
    d=q['d']/np.maximum(q['dn'],1); q['v']=q['v']+normals(q)*q.get('flip',1)*(d/s)[:,None]
def lay(c,k,col): return c*(1-k[...,None])+np.array(col,np.float32)*k[...,None]
def grade(c,l): return c*l[...,None]
