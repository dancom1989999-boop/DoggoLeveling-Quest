# boss.pak (bodies) and the pictures, for PC and Quest
src=open('/tmp/bb/better.py').read(); exec(src.split("parts={}\nfor o in env")[0].replace("env=UnityPy.load('/root/qd/data.unity3d')","")); exec("def rounder"+src.split("def rounder",1)[1])
import pickle,struct,etcpak
from scipy.spatial import cKDTree
from PIL import Image
P0,Q0=pickle.load(open('/tmp/bb/round.pkl','rb')); PP,QH=pickle.load(open('/tmp/bb/done.pkl','rb'))
X='/root/x/'; ART=X+'DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'; QS=X+'quest/src/'
N=pickle.load(open('/root/beast.pkl','rb')); N=N['nodes'] if 'nodes' in N else N['N']; nm=[n['name'] for n in N if n['name'].startswith('mixamorig')]
MATS=['ArmouredBodyDark','ArmouredHeadDark','HairBlonde','Annie_Body','Annie_Face','WarhammerTitan','Skin2','Skin1','Skin3','Hair','WarWeapon','WarCore']
ORDER=['Body','Head','Hair','Body:Mesh','HeadnHands:Mesh','WarhammerTitan','Beast','Left Leg','Right Leg','Left Arm','Right Arm']
MOST={'pc':{'Body':20000,'Head':6000,'Hair':4500,'Body:Mesh':20000,'HeadnHands:Mesh':8300,'WarhammerTitan':30000,'Beast':24000,'Left Leg':2800,'Right Leg':2800,'Left Arm':3600,'Right Arm':3600},
      'quest':{'Body':8000,'Head':2400,'Hair':2000,'Body:Mesh':7000,'HeadnHands:Mesh':4500,'WarhammerTitan':12500,'Beast':7600,'Left Leg':900,'Right Leg':900,'Left Arm':1300,'Right Arm':1300}}
def fewer(n,most):
    """The same shape with fewer triangles: they go where it is flat. The light still falls on it as on the full one."""
    q=QH[n]; T=len(q['tri']); full=normals(q)
    if T>most:
        me=bpy.data.meshes.new('x'); me.from_pydata(q['v'].tolist(),[],q['tri'].tolist()); me.polygons.foreach_set('material_index',q['m'].astype(np.int32)); [me.materials.append(bpy.data.materials.new('m')) for _ in range(q['m'].max()+1)]
        l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',q['uv'].reshape(-1).astype(np.float32)); ob=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(ob); md=ob.modifiers.new('d','DECIMATE'); md.ratio=most/T; md.use_collapse_triangulate=True
        bpy.context.view_layer.update(); d=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).data; d.calc_loop_triangles(); k=len(d.loop_triangles); t=np.empty(k*3,np.int32); d.loop_triangles.foreach_get('vertices',t); tl=np.empty(k*3,np.int32); d.loop_triangles.foreach_get('loops',tl); tm=np.empty(k,np.int32); d.loop_triangles.foreach_get('material_index',tm)
        c=np.empty(len(d.vertices)*3,np.float32); d.vertices.foreach_get('co',c); uv=np.empty(len(d.loops)*2,np.float32); d.uv_layers[0].data.foreach_get('uv',uv); c=c.reshape(-1,3).astype(float)
        dd,ii=cKDTree(q['v']).query(c,3); ww=1/np.maximum(dd,1e-6); ww/=ww.sum(1,keepdims=True); near=lambda a:np.einsum('vk,vk...->v...',ww,a[ii])
        out=dict(v=c,tri=t.reshape(-1,3),uv=uv.reshape(-1,2)[tl].reshape(-1,3,2).astype(float),m=tm,w=near(q['w']),shape=None if q['shape'] is None else near(q['shape'])); nn=near(full); out['n']=nn/np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9); bpy.data.objects.remove(ob); return out
    return dict(q,n=full)
W=pickle.load(open('/tmp/bb/weapons.out','rb'))
def extra(name,orig,p,n,u,tri,shapes,kind=0,sub=None,paint=(10,)):
    m=len(p); T=np.zeros((m,3)); a,b,c=p[tri[:,0]],p[tri[:,1]],p[tri[:,2]]; d1,d2=u[tri[:,1]]-u[tri[:,0]],u[tri[:,2]]-u[tri[:,0]]; D=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; g=np.where(np.abs(D)<1e-12,0,1/np.where(np.abs(D)<1e-12,1,D))[:,None]; tt=((b-a)*d2[:,1:]-(c-a)*d1[:,1:])*g; bb=((c-a)*d1[:,:1]-(b-a)*d2[:,:1])*g; B=np.zeros((m,3))
    for i in range(3): np.add.at(T,tri[:,i],tt); np.add.at(B,tri[:,i],bb)
    T-=n*(n*T).sum(1,keepdims=True); l=np.linalg.norm(T,axis=1,keepdims=True); T=np.where(l>1e-6,T/np.maximum(l,1e-9),[1,0,0]); h=np.where((np.cross(n,T)*B).sum(1)<0,-1.,1.)
    o=[name.encode().ljust(24,b'\0')+struct.pack('<6i4i',orig,0,kind,len(paint),m,len(shapes),*(list(paint)+[-1]*4)[:4])]; rec=np.zeros(m,dtype=[('f','<f4',12),('b','u1',4),('w','u1',4)]); rec['f']=np.c_[p,n,u,T,h]; rec['w'][:,0]=255; o.append(rec.tobytes()); 
    for q in range(len(paint)): s=(tri if sub is None else tri[sub==q]).astype('<u2').ravel(); o.append(struct.pack('<i',len(s))+s.tobytes()+(b'\0\0' if len(s)%2 else b''))
    for k,d in shapes.items():
        i=np.where(np.abs(d).sum(1)>1e-4)[0]; o.append(k.encode().ljust(16,b'\0')+struct.pack('<i',len(i))+b''.join(struct.pack('<i3f',int(x),*d[x]) for x in i))
    print(name,m,'points',len(tri),'triangles',list(shapes)); return b''.join(o)
def build(get,what):
    o=[b'BOS2',struct.pack('<i',len(ORDER)+4)]
    for n in ORDER:
        p=PP[n]; q=get(n); nor=q['n']; v=q['v']; t=q['tri']; uv=q['uv']; a,b,c=v[t[:,0]],v[t[:,1]],v[t[:,2]]; d1,d2=uv[:,1]-uv[:,0],uv[:,2]-uv[:,0]; D=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; g=np.where(np.abs(D)<1e-12,0,1/np.where(np.abs(D)<1e-12,1,D))[:,None]; T=((b-a)*d2[:,1:]-(c-a)*d1[:,1:])*g; B=((c-a)*d1[:,:1]-(b-a)*d2[:,:1])*g
        side=(np.einsum('ij,ij->i',np.cross(nor[t[:,0]],T),B)<0).astype(int)
        key=np.c_[t.ravel(),np.round(uv.reshape(-1,2)*16384).astype(int),np.repeat(side,3)]; u,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.ravel(); m=len(u); tan=np.zeros((m,3)); np.add.at(tan,inv,np.repeat(T/np.maximum(np.linalg.norm(T,axis=1,keepdims=True),1e-12),3,0)); vi=u[:,0]; nn=nor[vi]; tan-=nn*(nn*tan).sum(1,keepdims=True); l=np.linalg.norm(tan,axis=1,keepdims=True); alt=np.cross(nn,[.3,.8,.52]); tan=np.where(l>1e-6,tan/np.maximum(l,1e-9),alt/np.linalg.norm(alt,axis=1,keepdims=True))
        assert m<65536,(n,m)
        beast=n in ORDER[6:]; bi=np.argsort(-q['w'],1)[:,:4]; w=np.take_along_axis(q['w'],bi,1); w/=w.sum(1,keepdims=True); ww=np.round(w*255).astype(int); ww[:,0]+=255-ww.sum(1)
        if beast: bi=np.array([nm.index(x) for x in p['names']])[bi]
        bi=np.where(ww>0,bi,0)
        rec=np.zeros(m,dtype=[('f','<f4',12),('b','u1',4),('w','u1',4)]); rec['f']=np.c_[v[vi],nn,u[:,1:3]/16384.,tan,np.where(u[:,3]>0,-1.,1.)]; rec['b']=bi[vi]; rec['w']=ww[vi]
        subs=[inv.reshape(-1,3)[q['m']==k] for k in range(len(p['mats']))]; sh=[]
        if q['shape'] is not None: s=q['shape'][vi]; k=np.where(np.abs(s).sum(1)>2e-3)[0]; sh=[(int(i),*s[i]) for i in k]
        o.append(n.encode().ljust(24,b'\0')+struct.pack('<6i',len(p['v']),p['nb'],int(beast),len(subs),m,int(len(sh)>0))+struct.pack('<4i',*([MATS.index(x) for x in p['mats']]+[-1]*4)[:4]))
        if not beast: o.append(p['bind'][:,:3,:].astype('<f4').tobytes())
        o.append(rec.tobytes())
        for s in subs: s=s.astype('<u2').ravel(); o.append(struct.pack('<i',len(s))+s.tobytes()+(b'\0\0' if len(s)%2 else b''))
        if sh: o.append(b'mouth'.ljust(16,b'\0')+struct.pack('<i',len(sh)))
        for s in sh: o.append(struct.pack('<i3f',*s))
        print(what,n,m,'points',len(t),'triangles, mouth',len(sh))
    o.append(extra('Hammer',1018,*W['weapon'])); v,n_,u,f,k=W['spike']; o.append(extra('Cone',6,v,n_,u,f,{},2)); v,n_,u,f,k=W['egg']; o.append(extra('WarhammerCrystal',295,v,n_,u,f,{},2,k,(10,11))); v,n_,u,f,k=W['cord']; o.append(extra('WarhammerCrystal',85,v,n_,u,f,{},2,k,(10,11)))
    return b''.join(o)
a=build(lambda n:fewer(n,MOST['pc'][n]),'pc'); open(ART+'boss.pak','wb').write(a); b=build(lambda n:fewer(n,MOST['quest'][n]),'quest'); open(QS+'boss.pak','wb').write(b); print(len(a)//1024,len(b)//1024,'KB')
import shutil
for m in MATS:
    for e in('','_n'): shutil.copy('/tmp/bb/out/%s%s.jpg'%(m,e),ART+'boss_%d%s.jpg'%(MATS.index(m),e))
out=[]
BIG={0,3,5}
for e in('','_n'):
    for i,m in enumerate(MATS):
        im=Image.open('/tmp/bb/out/%s%s.png'%(m,e)).convert('RGB'); w,h=im.size; most=512 if i in(2,9,10,11) else 2048 if i in BIG and not e else 1024
        while max(w,h)>most: w//=2; h//=2
        im=im.resize((w,h),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a,b=w,h
        while 1:
            g=im.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
            if a==1 and b==1: break
            a=max(1,a//2); b=max(1,b//2)
        out.append(struct.pack('<4i',w,h,45,len(chain))+chain)
open(QS+'bosstex.bin','wb').write(b''.join(out)); print('quest pictures',sum(map(len,out))//1024,'KB')
