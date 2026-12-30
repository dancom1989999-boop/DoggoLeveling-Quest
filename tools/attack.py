# The Attack Titan out of the menu of Attack on Quest 0.3.1, with the moves the game's own titans had there. From the makers of Attack on Quest, used with permission
# ("Mini, Attack on Quest", 29 December 2026) and with credit to them. Makes eren.pak (bones, touch shapes, moves, skin), erentex.bin (pictures for the headset),
# eren_*.jpg (for PC) and his voice in sounds.pak.
#   python3 attack.py <quest src> <pc art>      needs ebake.pkl, eskin.pkl (clips and skin taken out of the game's data.unity3d) in /tmp/m
import sys,struct,pickle,ctypes,subprocess,os,numpy as np
Q,PC=sys.argv[1:3]; N,OUT=pickle.load(open('/tmp/m/ebake.pkl','rb')); SK=pickle.load(open('/tmp/m/eskin.pkl','rb'))
nm=[n['name'].split(':')[1] for n in N]; KEY=('Hips','Head','LeftArm','RightArm','LeftForeArm','RightForeArm','LeftHand','RightHand','LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot','Spine2','Neck')
held={nm.index(k) for k in KEY}|{int(b) for s in SK for b in np.unique(s['bi'][s['bw']>.002])}
for i in list(held):                                      # and what they hang on
    while i>=0: held.add(i); i=N[i]['parent']
bones=sorted(held); BI={b:k for k,b in enumerate(bones)}; ix=lambda n:BI[nm.index(n)]; print('bones',len(bones),'of',len(N))
o=[b'ERN1',struct.pack('<i',len(bones))]
for b in bones: o.append(struct.pack('<i7f',BI.get(N[b]['parent'],-1),*N[b]['pos'],*N[b]['rot']))
o.append(struct.pack('<16i',*[ix(k) for k in KEY]))
def qm(a,b):
    x,y,z,w=np.moveaxis(a,-1,0); X,Y,Z,W=np.moveaxis(b,-1,0); return np.stack([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z],-1)
def rot(q,v): u=q[...,:3]; t=2*np.cross(u,v); return v+q[...,3:]*t+np.cross(u,t)
def world(R,H):
    P=[None]*len(N);W=[None]*len(N)
    for i,n in enumerate(N):
        if n['parent']<0: P[i]=H;W[i]=R[:,i]
        else: p=n['parent']; P[i]=P[p]+rot(W[p],np.array(n['pos'])); W[i]=qm(W[p],R[:,i])
    return np.array(P),np.array(W)
con=lambda q:np.array([-q[0],-q[1],-q[2],q[3]])
P0,W0=world(*OUT['FemaleTitan_Idle'][:2]); P0=P0[:,0]; W0=W0[:,0]
def skinned(s):
    v=np.c_[s['v'],np.ones(len(s['v']))]; acc=np.zeros((len(v),3))
    for k in range(s['bw'].shape[1]):
        bb=s['bi'][:,k]; bd=np.stack([s['bind'].get(b,np.eye(4)) for b in range(len(N))]); acc+=s['bw'][:,k:k+1]*(P0[bb]+rot(W0[bb],np.einsum('vij,vj->vi',bd[bb],v)[:,:3]))
    return acc
# where the skin is around each bone: how thick he is there
allv=np.concatenate([skinned(s) for s in SK]); lead=np.concatenate([s['bi'][np.arange(len(s['v'])),s['bw'].argmax(1)] for s in SK]); body=np.concatenate([np.full(len(s['v']),s['mat']=='Hair') for s in SK])
def cap(a,b,limb,ends=(0,0),bones_=None,q=62):            # from bone a to bone b, in the bone a
    i,j=nm.index(a),nm.index(b); A,B=P0[i],P0[j]; d=B-A; l=np.linalg.norm(d); d=d/l; A,B=A+d*ends[0],B+d*ends[1]; use=np.isin(lead,[nm.index(x) for x in (bones_ or [a])])&~body; v=allv[use]; t=np.clip(((v-A)@d),0,np.linalg.norm(B-A)); r=np.percentile(np.linalg.norm(v-A-t[:,None]*d,axis=1),q)
    la,lb=rot(con(W0[i]),A-P0[i]),rot(con(W0[i]),B-P0[i]); print('  %-14s r %.2f long %.2f'%(a,r,np.linalg.norm(B-A))); return (BI[i],la,lb,float(r),limb)
caps=[]
for s,L in(('Left',0),('Right',1)): caps+=[cap(s+'Foot',s+'ToeBase',L,(0,.6),[s+'Foot',s+'ToeBase']),cap(s+'Leg',s+'Foot',L),cap(s+'UpLeg',s+'Leg',L)]
for s in('Left','Right'): caps+=[cap(s+'Arm',s+'ForeArm',-1),cap(s+'ForeArm',s+'Hand',-1),cap(s+'Hand',s+'HandMiddle1',-1,(0,.5),[s+'Hand']+[n for n in nm if n.startswith(s+'Hand')])]
caps+=[cap('Head','HeadTop_End',-1,(.7,-.8)),cap('Spine2','Neck',-1,(-.6,-1.0)),cap('Spine','Spine2',-1,(0,0),['Spine','Spine1']),cap('Hips','Spine',-1)]
o.append(struct.pack('<i',len(caps)))
for b,a,c,r,l in caps: o.append(struct.pack('<i7fi',b,*a,*c,r,l))
back=allv[(abs(allv[:,0]-P0[nm.index('Neck')][0])<.35)&(allv[:,1]>18.7)&(allv[:,1]<19.5)&~body]; nape=back[back[:,2].argmin()]*[0,1,1]; i=nm.index('Neck'); o.append(struct.pack('<3f',*rot(con(W0[i]),nape-P0[i]))); print('nape',nape.round(2),'neck',P0[i].round(2))
# ---- the moves. goes: how far a blow carries him forward, from when to when ----
S=lambda t,a,b:(lambda k:k*k*(3-2*k))(np.clip((t-a)/(b-a),0,1))
moves=[('FemaleTitan_Idle',1,0,0,0),('FemaleTitan_UpClose',1,0,0,0),('FemaleTitan_Walking',1,0,0,0),('FemaleTitan_Running',1,0,0,0),('FemaleTitan_InjuredWalkProtect',1,0,0,0),('FemaleTitan_LeftHook',0,5,.3,.7),('FemaleTitan_HeelKick',0,6,.4,1),('FemaleTitan_SpinKick',0,5,.3,.8),
    ('FemaleTitan_JumpKick',0,17,1.2,2),('FemaleTitan_Stomp',0,4,.5,1),('FemaleTitan_FloorSpin',0,0,0,1),('Flex_Armoured',0,0,0,1),('FemaleTitan_StandingKnockDown2',0,0,0,1),('FemaleTitan_Death',0,0,0,1)]
FPS=30; o.append(struct.pack('<2i',len(moves),FPS))
for name,loop,far,a,b in moves:
    R,H,T,_=OUT[name]; n=min(len(R),FPS*5+1) if name.endswith('Death') else len(R); R=R[:n][:,bones].copy(); H=H[:n].copy()
    for i in range(1,n): s=(R[i]*R[i-1]).sum(-1)<0; R[i][s]*=-1
    o.append(struct.pack('<ifi',n,(n-1)/FPS,loop))
    for i in range(n): o.append(struct.pack('<5f',*H[i],0,far*S(i/FPS,a,b) if far else 0)+np.clip(np.round(R[i]*32767),-32767,32767).astype('<i2').tobytes())
# ---- the skin ----
mats=['Body','Face','Hair']; V={k:[] for k in 'v n uv bi bw'.split()}; T=[[] for _ in mats]; at=0; bind={}
for s in SK:
    n=len(s['v']); bi=np.zeros((n,4),int); bw=np.zeros((n,4)); c=s['bw'].shape[1]; od=np.argsort(-s['bw'],1); bi[:,:c]=np.take_along_axis(s['bi'],od,1); bw[:,:c]=np.take_along_axis(s['bw'],od,1)
    V['v'].append(s['v']);V['n'].append(s['n']);V['uv'].append(s['uv']);V['bi'].append(bi);V['bw'].append(bw); T[mats.index(s['mat'])].append(s['tri']+at); at+=n; bind.update(s['bind'])
V={k:np.concatenate(x).astype(float if k!='bi' else int) for k,x in V.items()}; T=[np.concatenate(x) for x in T]; V['uv']-=np.floor(V['uv'].min(0)+1e-4); print('uv',V['uv'].min(0),V['uv'].max(0))
import meshoptimizer as mo,meshoptimizer._loader
f_=ctypes.CDLL(mo._loader.lib._name).meshopt_simplifyWithAttributes; f_.argtypes=None; f_.restype=ctypes.c_size_t; P_=lambda a:a.ctypes.data_as(ctypes.c_void_p); z=ctypes.c_size_t
def fewer(t,want):
    t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
    I=np.array(t.reshape(-1),np.uint32,order='C'); D=np.zeros_like(I); W=np.array(V['v'],np.float32,order='C'); A=np.array(np.c_[V['uv']*6,V['n']*.12],np.float32,order='C'); w=np.ones(5,np.float32)
    n=f_(P_(D),P_(I),z(len(I)),P_(W),z(len(W)),z(W.strides[0]),P_(A),z(20),P_(w),z(5),None,z(int(want)*3),ctypes.c_float(.4),ctypes.c_uint(mo.SIMPLIFY_ERROR_ABSOLUTE),None); return D[:n].reshape(-1,3).astype(int)
def skin_of(T):
    use=np.unique(np.concatenate([t.reshape(-1) for t in T])); new=np.full(len(V['v']),-1); new[use]=np.arange(len(use)); T=[new[t] for t in T]; v,nn,u,bi,bw=[V[k][use] for k in('v','n','uv','bi','bw')]; n=len(v); o=[]
    nn=nn/np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9); tan=np.zeros((n,3)); bit=np.zeros((n,3))
    for t in T:
        e1=v[t[:,1]]-v[t[:,0]]; e2=v[t[:,2]]-v[t[:,0]]; d1=u[t[:,1]]-u[t[:,0]]; d2=u[t[:,2]]-u[t[:,0]]; r=d1[:,0]*d2[:,1]-d2[:,0]*d1[:,1]; r=np.where(abs(r)<1e-12,0,1/np.where(abs(r)<1e-12,1,r))[:,None]
        for k in range(3): np.add.at(tan,t[:,k],(e1*d2[:,1:2]-e2*d1[:,1:2])*r); np.add.at(bit,t[:,k],(e2*d1[:,0:1]-e1*d2[:,0:1])*r)
    tan-=nn*(nn*tan).sum(1,keepdims=True); l=np.linalg.norm(tan,axis=1,keepdims=True); tan=np.where(l>1e-9,tan/np.maximum(l,1e-9),[1,0,0]); hand=np.where((np.cross(nn,tan)*bit).sum(1)<0,-1.,1.)
    ww=np.round(bw/bw.sum(1,keepdims=True)*255).astype(int); ww[:,0]+=255-ww.sum(1)
    for i in range(n): o.append(struct.pack('<12f4B4B',*v[i],*nn[i],*u[i],*tan[i],hand[i],*[BI[b] if w else 0 for b,w in zip(bi[i],ww[i])],*ww[i]))
    o=[struct.pack('<i',n)]+o
    for b in bones: o.append(struct.pack('<12f',*np.array(bind.get(b,np.eye(4)))[:3].ravel()))
    for t in T: o.append(struct.pack('<i',t.size)+t.astype('<u2').tobytes()+(b'\0\0' if t.size%2 else b''))
    print('corners',n,'triangles',[len(t) for t in T]); return b''.join(o)
less=[fewer(T[0],11000),fewer(T[1],3400),fewer(T[2],3600)]
for p,t in((Q,less),(PC,T)): d=b''.join(o)+skin_of(t); open(p+'/eren.pak','wb').write(d); print(p,'eren.pak',len(d)//1024,'KB')
# ---- pictures and voice ----
import UnityPy,etcpak,fsb5; from PIL import Image
env=UnityPy.load('/tmp/v3/assets/bin/Data/data.unity3d'); tex={}; snd={}
for x in env.objects:
    if x.type.name=='Texture2D' and x.peek_name() in('Body_BM','Face_BM','Hair_BM','Body__hn','Face__hn') and x.assets_file.name=='sharedassets0.assets': tex[x.peek_name()]=x.read().image.convert('RGB')
    if x.type.name=='AudioClip' and x.peek_name() in('ArmouredRoar','LegBreak'): snd[x.peek_name()]=x.read()
out=[]
for k,most,pc in(('Body_BM',1024,2048),('Face_BM',1024,2048),('Hair_BM',512,1024),('Body__hn',512,1024),('Face__hn',512,1024)):
    m=tex[k]; print(k,m.size,np.array(m).mean((0,1)).round()); g=m.copy(); g.thumbnail((pc,pc),Image.LANCZOS); g.save(PC+'/eren_%s.jpg'%(k.split('_')[0].lower()+('_n' if '__' in k else '')),quality=88)
    w,h=m.size
    while max(w,h)>most: w//=2; h//=2
    m=m.resize((w,h),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a,b=w,h
    while 1:
        g=m.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
        if a==1 and b==1: break
        a=max(1,a//2); b=max(1,b//2)
    out.append(struct.pack('<4i',w,h,45,len(chain))+chain)
open(Q+'/erentex.bin','wb').write(b''.join(out)); print('erentex',sum(map(len,out))//1024,'KB',[(f,os.path.getsize(PC+'/'+f)//1024) for f in sorted(os.listdir(PC)) if f.startswith('eren')])
def RES(r):
    n=os.path.basename(r.m_Source)
    for f in env.files.values():
        for k,x in getattr(f,'files',{}).items():
            if os.path.basename(k)==n: x.Position=r.m_Offset; return bytes(x.read_bytes(r.m_Size))
    return open('/tmp/v3/assets/bin/Data/'+n,'rb').read()[r.m_Offset:r.m_Offset+r.m_Size]
add=[]
for a,b,most in(('ArmouredRoar','erenroar',3.3),('LegBreak','erenbreak',2.2)):
    c=snd[a]; r=c.m_Resource; raw=RES(r)
    f=fsb5.FSB5(raw); open('/tmp/m/%s.ogg'%b,'wb').write(bytes(f.rebuild_sample(f.samples[0])))
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-y','-i','/tmp/m/%s.ogg'%b,'-t',str(most),'-ac','1','-ar','22050','-f','f32le','-'],capture_output=True).stdout,'<f4').copy(); k=2205; x[-k:]*=np.linspace(1,0,k); x=x/max(1e-6,abs(x).max())*.92; print(b,len(x)/22050,'s'); assert len(x)>9000
    add.append((b,np.round((np.sign(x)*np.log1p(255*abs(x))/np.log(256)+1)*127.5).astype('u1').tobytes()))
for p in(Q,PC):
    s=open(p+'/sounds.pak','rb').read(); n=struct.unpack_from('<i',s)[0]; q=4; L=[]
    for _ in range(n): zz=struct.unpack_from('<12si',s,q); L.append((zz[0],s[q+16:q+16+zz[1]])); q+=16+zz[1]
    L=[(a,d) for a,d in L if a.rstrip(b'\0').decode() not in dict(add)]+[(b.encode(),d) for b,d in add]; open(p+'/sounds.pak','wb').write(struct.pack('<i',len(L))+b''.join(struct.pack('<12si',a,len(d))+d for a,d in L)); print('sounds',len(L))
