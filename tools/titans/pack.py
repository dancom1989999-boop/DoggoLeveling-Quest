# titan.pak (the bodies) and the pictures of the normal titans, for PC and Quest
import sys; sys.path.insert(0,'/root/tt'); from make import *
import struct,etcpak
from PIL import Image
q=pickle.load(open('/root/tt/done.pkl','rb')); X='/root/x/'; ART=X+'DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'; QS=X+'quest/src/'; full=normals(q); fsh={k:(lambda v:normals(q,v))(q['v']+q['sh'][k]) for k in KEYS}
def fewer(most):
    T=len(q['tri']); me=bpy.data.meshes.new('x'); me.from_pydata(q['v'].tolist(),[],q['tri'].tolist()); me.polygons.foreach_set('material_index',q['m'].astype(np.int32)); [me.materials.append(bpy.data.materials.new('m')) for _ in range(3)]
    l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',q['uv'].reshape(-1).astype(np.float32)); ob=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(ob); g=ob.vertex_groups.new(name='keep'); w=np.zeros(len(q['v'])); w[np.unique(q['tri'][q['m']==2])]=.8; w[np.unique(q['tri'][q['m']==0])]=.35; h=np.abs(q['v'][:,0])>2.7; w[h]=.45
    for lv in np.unique(w): g.add(np.where(w==lv)[0].tolist(),float(lv),'REPLACE')
    md=ob.modifiers.new('d','DECIMATE'); md.ratio=most/T; md.use_collapse_triangulate=True; md.vertex_group='keep'; md.invert_vertex_group=True; md.vertex_group_factor=.6
    bpy.context.view_layer.update(); d=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).data; d.calc_loop_triangles(); k=len(d.loop_triangles); a=lambda n,z,t:(lambda b:(d.loop_triangles.foreach_get(n,b),b)[1])(np.empty(k*z,t)); t,tl,tm=a('vertices',3,np.int32),a('loops',3,np.int32),a('material_index',1,np.int32)
    c=np.empty(len(d.vertices)*3,np.float32); d.vertices.foreach_get('co',c); uv=np.empty(len(d.loops)*2,np.float32); d.uv_layers[0].data.foreach_get('uv',uv); c=c.reshape(-1,3).astype(float); dd,ii=cKDTree(q['v']).query(c,3); ww=1/np.maximum(dd,1e-6); ww/=ww.sum(1,keepdims=True); near=lambda a:np.einsum('vk,vk...->v...',ww,a[ii]); nn=near(full); u=lambda a:a/np.maximum(np.linalg.norm(a,axis=1,keepdims=True),1e-9); N=u(nn)
    return dict(v=c,tri=t.reshape(-1,3),uv=uv.reshape(-1,2)[tl].reshape(-1,3,2).astype(float),m=tm,w=near(q['w']),n=N,sh={x:near(q['sh'][x]) for x in KEYS},dn={x:u(near(fsh[x]))-N for x in KEYS})
def lod(r):
    v,t,uv,nor=r['v'],r['tri'],r['uv'],r['n']; a,b,c=v[t[:,0]],v[t[:,1]],v[t[:,2]]; d1,d2=uv[:,1]-uv[:,0],uv[:,2]-uv[:,0]; D=d1[:,0]*d2[:,1]-d1[:,1]*d2[:,0]; g=np.where(np.abs(D)<1e-12,0,1/np.where(np.abs(D)<1e-12,1,D))[:,None]; T=((b-a)*d2[:,1:]-(c-a)*d1[:,1:])*g; B=((c-a)*d1[:,:1]-(b-a)*d2[:,:1])*g; side=(np.einsum('ij,ij->i',np.cross(nor[t[:,0]],T),B)<0).astype(int)
    key=np.c_[t.ravel(),np.round(uv.reshape(-1,2)*16384).astype(int),np.repeat(side,3),np.repeat(r['m'],3)]; u,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.ravel(); m=len(u); assert m<65536; tan=np.zeros((m,3)); np.add.at(tan,inv,np.repeat(T,3,0)); vi=u[:,0]; nn=nor[vi]; tan-=nn*(nn*tan).sum(1,keepdims=True); l=np.linalg.norm(tan,axis=1,keepdims=True); tan=np.where(l>1e-9,tan/np.maximum(l,1e-12),[1,0,0])
    bi=np.argsort(-r['w'],1)[:,:4]; w=np.take_along_axis(r['w'],bi,1); w/=w.sum(1,keepdims=True); W=np.round(w*255).astype(int); W[:,0]+=255-W.sum(1); bi=np.where(W>0,bi,0)
    rec=np.zeros(m,dtype=[('f','<f4',12),('b','u1',4),('w','u1',4)]); rec['f']=np.c_[v[vi],nn,u[:,1:3]/16384.,tan,np.where(u[:,3]>0,-1.,1.)]; rec['b']=bi[vi]; rec['w']=W[vi]; o=[struct.pack('<i',m),rec.tobytes()]
    for k in range(3): s=inv.reshape(-1,3)[r['m']==k].astype('<u2').ravel(); o.append(struct.pack('<i',len(s))+s.tobytes()+(b'\0\0' if len(s)%2 else b''))
    for k in KEYS: o.append(np.c_[r['sh'][k][vi],r['dn'][k][vi]].astype('<f4').tobytes())
    print('  ',m,'points',len(t),'triangles',np.bincount(r['m'])); return b''.join(o)
bind=np.array(P0['B'])[:,:3,:].astype('<f4').tobytes()
for f,l in((ART+'titan.pak',(15000,5200)),(QS+'titan.pak',(6200,2600))): b=b'DGT1'+struct.pack('<2i',63,len(l))+bind+b''.join(lod(fewer(x)) for x in l); open(f,'wb').write(b); print(f,len(b)//1024,'KB')
if len(sys.argv)<2:
    O='/root/tt/out/'; names=['titan_body','titan_hair','titan_face1','titan_face2','titan_face3','titan_face4','titan_face5','titan_body_n','titan_hair_n','titan_face1_n','titan_fat','titan_fat_n']; out=[]
    for i,n in enumerate(names):
        im=Image.open(O+n+'.png').convert('RGB'); im.save(ART+n.replace('face1_n','face_n')+'.jpg',quality=90,subsampling=0 if n.endswith('_n') else 2)
        s=(1024,512,512,512,512,512,512,1024,256,512,1024,1024)[i]; im=im.resize((s,s),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); ch=b''; a=s
        while 1:
            g=im.resize((max(a,4),)*2,Image.BOX if a>4 else Image.NEAREST); ch+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
            if a==1: break
            a//=2
        out.append(struct.pack('<4i',s,s,45,len(ch))+ch)
    open(QS+'titantex.bin','wb').write(b''.join(out)); print('quest pictures',sum(map(len,out))//1024,'KB')
