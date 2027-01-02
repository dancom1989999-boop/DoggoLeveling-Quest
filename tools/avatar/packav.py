# avatar.pak (shapes and eyes) and the pictures, for PC and Quest
import bpy,pickle,numpy as np,struct,lz4.block,etcpak,sys
from PIL import Image
from scipy.spatial import cKDTree
X='/root/x/'; ART=X+'DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'; QS=X+'quest/src/'; L=lambda f:pickle.load(open('/root/av/%s.pkl'%f,'rb')); MI,HA,EX,BO,SH=L('mirror'),L('hairs'),L('extras'),L('bodies'),L('shell')
nrm=lambda a:a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-12)
def fewer(m,most):
    T=m['tris'][0]
    if len(T)<=most: return m
    me=bpy.data.meshes.new('x'); w,inv=np.unique(np.round(m['v'],6),axis=0,return_inverse=True); inv=inv.ravel(); t=inv[T]; ok=(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2]); t=t[ok]; me.from_pydata(w.tolist(),[],t.tolist()); l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',m['uv'][T[ok]].reshape(-1).astype(np.float32)); ob=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(ob)
    md=ob.modifiers.new('d','DECIMATE'); md.ratio=most/len(t); md.use_collapse_triangulate=True; bpy.context.view_layer.update(); d=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).data; d.calc_loop_triangles(); k=len(d.loop_triangles); g=lambda n,z,ty:(lambda b:(d.loop_triangles.foreach_get(n,b),b)[1])(np.empty(k*z,ty)); tv,tl=g('vertices',3,np.int32),g('loops',3,np.int32); c=np.empty(len(d.vertices)*3,np.float32); d.vertices.foreach_get('co',c); c=c.reshape(-1,3); uv=np.empty(len(d.loops)*2,np.float32); d.uv_layers[0].data.foreach_get('uv',uv); uv=uv.reshape(-1,2)[tl]; p=c[tv]
    # the light of the full shape: the normal of the nearest corner that looks the same way
    F=p.reshape(-1,3,3); fn=np.repeat(nrm(np.cross(F[:,1]-F[:,0],F[:,2]-F[:,0])),3,0); dd,ii=cKDTree(m['v']).query(p,8); cand=m['n'][ii]; sc=np.einsum('ijk,ik->ij',cand,fn)-dd*60; n=cand[np.arange(len(p)),sc.argmax(1)]; n=np.where((np.einsum('ij,ij->i',n,fn)<.1)[:,None],fn,n)
    key=np.c_[np.round(p,5),np.round(uv,4),np.round(n,1)]; u,idx,iv=np.unique(key,axis=0,return_index=True,return_inverse=True); bpy.data.objects.remove(ob); return dict(v=p[idx].astype(float),n=n[idx],uv=uv[idx].astype(float),tris=[iv.ravel().reshape(-1,3)])
def mesh(m):
    v,n,uv,t=m['v'],nrm(m['n']),m['uv'],m['tris'][0]; r=np.zeros(len(v),dtype=[('v','<f4',3),('n','i1',4),('uv','<f4',2)]); r['v']=v; r['n'][:,:3]=np.round(n*127); r['uv']=uv; f=t.astype('<u2').ravel(); return struct.pack('<2i',len(v),len(f))+r.tobytes()+f.tobytes()+(b'\0\0' if len(f)%2 else b'')
def check(n,m):
    v,t=m['v'],m['tris'][0]; fn=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); return (np.einsum('ij,ij->i',fn,m['n'][t].mean(1))>0).mean()
def pic(g):
    b=g.tobytes(); c=lz4.block.compress(b,mode='high_compression',compression=12,store_size=False); return struct.pack('<i',len(c))+c+b'\0'*(-len(c)%4)
def eyes(size):
    o=[]
    for i in range(20):
        a,b=('/root/av/AnimeHead_Diffuse %d.png'%i,'/root/av/AnimeHead_Emmision %d.png'%i) if i<4 else ('/root/av/eyes/%s.png'%EY[i-4],'/root/av/eyes/%s_g.png'%EY[i-4]); im=Image.open(a).convert('RGB').resize((size,size),Image.LANCZOS).quantize(255,Image.MEDIANCUT,dither=Image.NONE); p=np.array(im.getpalette()+[0]*768,'u1')[:768]; o+=[p.tobytes(),pic(np.flipud(np.array(im,'u1'))),pic(np.flipud(np.array(Image.open(b).convert('L').resize((size,size),Image.LANCZOS),'u1'))&0xfc)]
    return b''.join(o)
EY=['Round','Sharp','Sleepy','Cat','Bright','Star','Smile','Hollow','Fierce','Heart','Spiral','Teary','Small','Rings','Cross','Tired']; MK=['Scar','Scratches','Freckles','Shifter marks','War paint','Plasters','Stubble','Battle worn','Blush','Whiskers','Cracks','Eye black','Skull','Star mark','Mole','Goatee']
for where,hm,em,bm,es in((ART+'avatar.pak',9999,9999,12000,1024),(QS+'avatar.pak',2600,1500,3600,512)):
    bpy.ops.wm.read_factory_settings(use_empty=True); parts=[fewer(m,hm) for m in HA.values()]+[fewer(m,em) for m in EX.values()]+[fewer(m,bm if n!='Kimono' else max(bm,5200)) for n,m in BO.items()]+[SH]; print([len(m['tris'][0]) for m in parts],'facing out',np.round([check('',m) for m in parts],2).min()); b=b'DGA1'+struct.pack('<5i',len(HA),len(EX),len(BO),20,es)+b''.join(mesh(m) for m in parts)+SH['mouth'].astype('<f4').tobytes()+eyes(es)+mesh(MI['frame'])+mesh(MI['feet']); open(where,'wb').write(b); print(where,len(b)//1024,'KB')
low=lambda n:n.replace(' ','_').lower(); T=[('tex/extra_%s.png'%low(n),256,512) for n in EX]+[('tex/body_%s.png'%low(n),512,1024) for n in BO]+[('tex/mirror.png',512,1024)]; A=[('eyes/m_%s.png'%n,512) for n in MK]+[('tex/avatar_icons.png',1024)]; out=[]; tot=0; import io
def soak(im):      # the colour goes on under what is clear, so no dark edge
    a=np.array(im,np.float32); al=a[...,3:]/255; import cv2; c=a[...,:3]*al; 
    f=np.zeros_like(c); w=np.zeros_like(al)
    for s in(1,3,9,27,81): cc=cv2.GaussianBlur(c,(0,0),s); ww=cv2.GaussianBlur(al,(0,0),s)[...,None]; z=(w<.02)&(ww>1e-3); f=np.where(z,cc/np.maximum(ww,1e-6),f); w=np.where(z,1,w)
    a[...,:3]=np.where(al>.05,a[...,:3],f); return Image.fromarray(np.clip(a,0,255).astype('u1'),'RGBA')
def etc(im,alpha):
    global out; im=im.transpose(Image.FLIP_TOP_BOTTOM); a=s=im.size[0]; ch=b''
    while 1:
        g=im.resize((max(a,4),)*2,Image.BOX if a>4 else Image.NEAREST); ch+=(etcpak.compress_etc2_rgba if alpha else etcpak.compress_etc2_rgb)(np.array(g.convert('RGBA')).tobytes(),*g.size)
        if a==1: break
        a//=2
    out.append(struct.pack('<4i',s,s,47 if alpha else 45,len(ch))+ch)
for f,q,p in T:
    im=Image.open('/root/av/'+f).convert('RGB'); im.resize((p,p),Image.LANCZOS).save(ART+'av_'+f.split('/')[1][:-4]+'.jpg',quality=88); etc(im.resize((q,q),Image.LANCZOS),False)
for f,q in A: im=soak(Image.open('/root/av/'+f).convert('RGBA')); im.save(ART+('av_'+low(f.split('/')[1][:-4]))+'.png'); etc(im.resize((q,q),Image.LANCZOS),True)
open(QS+'avatartex.bin','wb').write(b''.join(out)); print('quest pictures',sum(map(len,out))//1024,'KB')
