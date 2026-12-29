# The Beast Titan of Attack on Quest 0.5.0h, used with permission of its makers ("Mini, Attack on Quest", 29 December 2026) and with credit to them.
# Turns the game's own files into what both versions of the mod can read: ape.pak (bones, shapes, skin, moves, mouth), apetex.bin (pictures as they are
# packed for the headset), ape_*.jpg (the same for PC) and his voice in sounds.pak.
#   python3 ape.py <quest src> <pc art>      needs /root/beast.pkl, /root/beastanim.py and the game's files
import sys,struct,pickle; sys.path.insert(0,'/root'); import numpy as np
from beastanim import *; from beastview import MAP,world,skin
Q,PC=sys.argv[1:3]
bones=[i for i,n in enumerate(N) if n['name'].startswith('mixamorig')]; BI={b:k for k,b in enumerate(bones)}; nm=[N[b]['name'].split(':')[1] for b in bones]; ix=nm.index
o=[b'APE2',struct.pack('<i',len(bones))]
for b in bones: o.append(struct.pack('<i7f',BI.get(N[b]['parent'],-1),*N[b]['pos'],*N[b]['rot']))
key=[ix(x) for x in('Hips','Head','LeftArm','RightArm','LeftForeArm','RightForeArm','LeftHand','RightHand','LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot','Spine2','Neck')]; o.append(struct.pack('<16i',*key))
# where hooks, blades and spears touch him: the game's own capsules. bone, a, b, radius, which limb it goes with (0 left leg, 1 right leg, 2 left arm, 3 right arm, 4 eyes)
caps=[]
for s,L in(('Left',0),('Right',1)):
    caps+=[(s+'Foot',(0,.55,-.3),(0,2.3,.1),.5,L),(s+'Leg',(0,-1.45,0),(0,3.05,0),.75,L),(s+'UpLeg',(0,-.6,0),(0,2.6,0),1.4,-1)]
for s,L in(('Left',2),('Right',3)):
    caps+=[(s+'ForeArm',(0,.6,0),(0,6.4,0),.6,L),(s+'Arm',(0,-1.05,0),(0,3.45,0),.75,-1)]
caps+=[('Head',(0,.05,.45),(0,1.45,.45),.8,-1),('Neck',(0,-.9,0),(0,.9,0),.8,-1),('Spine2',(-1.2,0,0),(1.2,0,0),2.5,-1),('Spine',(-1.2,1.6,0),(1.2,1.6,0),2.1,-1),('Hips',(-.9,0,0),(.9,0,0),1.25,-1)]
o.append(struct.pack('<i',len(caps)))
for b,a,c,r,l in caps: o.append(struct.pack('<i7fi',ix(b),*a,*c,r,l))
# ---- the moves ----
sys.path.insert(0,__file__.rsplit('/',1)[0]); from aperoot import bake
moves=[('Idle',0),('Stand',0),('BeastWalk',0),('Injured Leg Walk',0),('Injured Leg Walk',1),('Injured Arm Walk',0),('Injured Arm Walk',1),('AttackGround',0),('AttackMelee',0),('Hard Landing',0),('Hard Landing',1),('Pitch',0),('Pitch',1),('Fall',0),('Back Stand Up',0),('EyeHit',0),('Killed',0)]
FPS=30; walkers=('BeastWalk','Injured Leg Walk','Injured Arm Walk'); o.append(struct.pack('<2i',len(moves),FPS)); info=[]
for name,mi in moves:
    P,e=bake(name,mi,FPS); n=len(P); F=[];H_=[];D_=np.array([p[3] for p in P])
    for q,h,R,D in P:
        L=[np.array(N[b]['rot']) for b in bones]
        for j,m in enumerate(MAP):
            if j and m in BI and SN[j]['m_AxesId']>=0: L[BI[m]]=q[j]
        L[key[0]]=R; F.append(L); H_.append(h)
    H_=np.array(H_); total=D_[-1].copy()
    if name in walkers:                                       # he goes at one speed; how he speeds up and slows down in each step stays in the pose, so his feet do not slide
        t=np.linspace(0,1,n)[:,None]; H_=H_+(D_-total*t)*np.array([1,0,1]); D_=D_*0
    F=np.array(F)
    for i in range(1,n):
        s=(F[i]*F[i-1]).sum(-1)<0; F[i][s]*=-1
    o.append(struct.pack('<ifi',n,e,1 if name in walkers or name=='Idle' else 0))
    for i in range(n): o.append(struct.pack('<5f',*H_[i],D_[i][0],D_[i][2])+np.clip(np.round(F[i]*32767),-32767,32767).astype('<i2').tobytes())
    info.append((name,mi,n,round(e,2),'goes %.1f %.1f, %.2f a second'%(total[0],total[2],total[2]/e)))
print(info)
# ---- the skin ----
sk=[s for s in B['skins'] if s['skinned']]; order=['Beast','Left Leg','Right Leg','Left Arm','Right Arm']; sk.sort(key=lambda s:order.index(s['name'])); bind={}
mats=['Skin2','Skin1','Skin3','Hair']; V=[];tri=[[] for _ in mats];rng_=[];at=0
for s in sk:
    n=len(s['v']); w=s['w'].reshape(n,-1); bi=s['bi'].reshape(n,-1).astype(int)
    for k,b in enumerate(s['bones']):
        m=np.array(s['bind'][k]).reshape(4,4)[:3]
        if b in bind and np.abs(bind[b]-m).max()>1e-3: print('another bind',s['name'],N[b]['name'],np.abs(bind[b]-m).max())
        bind[b]=m
    ww=np.round(w*255).astype(int); ww[np.arange(n),ww.argmax(1)]+=255-ww.sum(1)
    vv,nn,uu=np.array(s['v'],float),np.array(s['n'],float),np.array(s['uv'],float); tan=np.zeros((n,3)); bit=np.zeros((n,3))      # which way the bumps lie
    for T_ in s['tris']:
        T_=np.array(T_).reshape(-1,3); e1=vv[T_[:,1]]-vv[T_[:,0]]; e2=vv[T_[:,2]]-vv[T_[:,0]]; d1=uu[T_[:,1]]-uu[T_[:,0]]; d2=uu[T_[:,2]]-uu[T_[:,0]]; r=d1[:,0]*d2[:,1]-d2[:,0]*d1[:,1]; r=np.where(np.abs(r)<1e-12,0,1/np.where(np.abs(r)<1e-12,1,r))[:,None]
        tt=(e1*d2[:,1:2]-e2*d1[:,1:2])*r; bb=(e2*d1[:,0:1]-e1*d2[:,0:1])*r
        for k_ in range(3): np.add.at(tan,T_[:,k_],tt); np.add.at(bit,T_[:,k_],bb)
    tan-=nn*(nn*tan).sum(1,keepdims=True); l=np.linalg.norm(tan,axis=1,keepdims=True); tan=np.where(l>1e-9,tan/np.maximum(l,1e-9),[1,0,0]); hand=np.where((np.cross(nn,tan)*bit).sum(1)<0,-1.,1.)
    for i in range(n): V.append(struct.pack('<12f4B4B',*s['v'][i],*s['n'][i],s['uv'][i][0],s['uv'][i][1],*tan[i],hand[i],*[BI[s['bones'][x]] if ww[i][q] else 0 for q,x in enumerate(bi[i])],*ww[i]))
    for t,m in zip(s['tris'],s['mats']): tri[mats.index(m[0])].append(t+at)
    rng_.append((at,n)); at+=n
o.append(struct.pack('<i',at)+b''.join(V)); [o.append(struct.pack('<2i',*r)) for r in rng_]
for b in bones: o.append(struct.pack('<12f',*bind.get(b,np.eye(4)[:3]).ravel()))
for t in tri: t=np.concatenate(t); o.append(struct.pack('<i',t.size)+t.astype('<u2').tobytes()+(b'\0\0' if t.size%2 else b''))
print('verts',at,'tris',[sum(len(x) for x in t) for t in tri],'uv',[ (round(float(s['uv'].min()),2),round(float(s['uv'].max()),2)) for s in sk])
# ---- the mouth, and his voice ----
import UnityPy,os; env=UnityPy.load('/root/qd/data.unity3d'); body=clip=None; tex={}; voice={}
for x in env.objects:
    if x.type.name=='Mesh' and x.peek_name()=='Beast': body=x.read()
    if x.type.name=='Texture2D' and x.peek_name() in('Skin1_BM','Skin2_BM','Skin3_BM','Hair_BM','Bark','Skin1__n','Skin2__n','Skin3__n','Hair__n'): tex[x.peek_name()]=x.read()
    if x.type.name=='AudioClip' and x.peek_name().startswith('Beast'): voice[x.peek_name()]=x.read()
sh=[(v.index,v.vertex) for v in body.m_Shapes.vertices]; sh=[(i,v) for i,v in sh if abs(v.x)+abs(v.y)+abs(v.z)>2e-3]
o.append(struct.pack('<i',len(sh))+b''.join(struct.pack('<i3f',i,v.x,v.y,v.z) for i,v in sh)); print('mouth',len(sh),'of',len(body.m_Shapes.vertices),max(abs(v.y) for _,v in sh))
import subprocess,wave,io
names=[('BeastIntro','beastintro'),('BeastYell','beastyell'),('BeastHurt','beasthurt'),('BeastWorried','beastworry')]+[('BeastPlayerKill%d'%i,'beastkill%d'%i) for i in(1,2,3,4)]; add=[]; o.append(struct.pack('<i',len(names)))
for a,b in names:
    r=subprocess.run(['ffmpeg','-v','error','-y','-i','/root/beastvoice/%s.ogg'%a,'-ac','1','-ar','22050','-f','f32le','-'],capture_output=True); x=np.frombuffer(r.stdout,'<f4'); x=x/max(1e-6,np.abs(x).max())*.92
    add.append((b,np.round((np.sign(x)*np.log1p(255*np.abs(x))/np.log(256)+1)*127.5).astype('u1').tobytes())); k=22050//20; m=len(x)//k+1; y=np.pad(x,(0,m*k-len(x))); e=np.convolve(np.abs(y).reshape(m,k).mean(1),[.25,.5,.25],'same'); o.append(struct.pack('<i',m)+np.clip(e/.16*255,0,255).astype('u1').tobytes()+b'\0'*(-m%4)); print(b,round(len(x)/22050,2),'s')
# the rock
r=[s for s in B['skins'] if s['name']=='ThrownRocks'][0]; o.append(struct.pack('<2i',len(r['v']),r['tris'][0].size)+b''.join(struct.pack('<8f',*r['v'][i],*r['n'][i],*r['uv'][i]) for i in range(len(r['v'])))+r['tris'][0].astype('<u2').tobytes()); print('rock',len(r['v']),r['v'].min(0),r['v'].max(0))
o=b''.join(o); [open(p+'/ape.pak','wb').write(o) for p in(Q,PC)]; print('ape.pak',len(o)//1024,'KB')
for p in(Q,PC):
    s=open(p+'/sounds.pak','rb').read(); n=struct.unpack_from('<i',s)[0]; q=4; L=[]
    for _ in range(n): z=struct.unpack_from('<12si',s,q); L.append((z[0],s[q+16:q+16+z[1]])); q+=16+z[1]
    L=[(a,d) for a,d in L if a.rstrip(b'\0').decode() not in dict(add)]+[(b.encode(),d) for b,d in add]
    open(p+'/sounds.pak','wb').write(struct.pack('<i',len(L))+b''.join(struct.pack('<12si',a,len(d))+d for a,d in L)); print('sounds',len(L))
# ---- the pictures ----
import etcpak; from PIL import Image
out=[]
for k,most in(('Skin2_BM',1024),('Skin1_BM',1024),('Skin3_BM',1024),('Hair_BM',1024),('Bark',256),('Skin2__n',512),('Skin1__n',512),('Skin3__n',512),('Hair__n',512)):
    m=tex[k].image.convert('RGB')
    m.resize((min(m.width,512 if k=='Bark' else 1024 if '__n' in k else 2048),min(m.height,512 if k=='Bark' else 1024 if '__n' in k else 2048)),Image.LANCZOS).save(PC+'/ape_%s.jpg'%(k.split('_')[0].lower()+('_n' if '__n' in k else '')),quality=90 if '__n' in k else 88,subsampling=0 if '__n' in k else 2)
    w,h=m.width,m.height
    while max(w,h)>most: w//=2; h//=2
    m=m.resize((w,h),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a,b=w,h
    while 1:
        g=m.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
        if a==1 and b==1: break
        a=max(1,a//2); b=max(1,b//2)
    out.append(struct.pack('<4i',w,h,45,len(chain))+chain); print(k,w,h,len(chain))
open(Q+'/apetex.bin','wb').write(b''.join(out)); print('apetex',sum(map(len,out))//1024,'KB',[(f,os.path.getsize(PC+'/'+f)//1024) for f in os.listdir(PC) if f.startswith('ape')])
