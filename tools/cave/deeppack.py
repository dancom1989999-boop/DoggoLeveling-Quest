# Last step of deep.py: what is seen from where, and the files that both versions of the mod read.   python3 deeppack.py <the same four as deep.py> <old cave.pak> <folder> ...
# deep.pak: the halls of the game in their new look and all of Deep Caverns ('CAV2'). cave.pak: only the new look of the map, letter for letter as it was ('CAV1');
# a mod from before 2.0 that finds it and has Deep Caverns on gets closed halls out of it, never a hole.
import os,sys,ast; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
BASE,OLDPAK=sys.argv[4:6]; TO=sys.argv[6:]; sys.argv=sys.argv[:4]
import caves; from caves import *
import struct,zlib
from scipy import ndimage as nd
MAP=2                                                      # the number of this layout: players with different ones do not share the caves. Raise it with every change of the rock (Cave.Layout, CV_LAYOUT)
FREE=np.load(OUT+'/FREE.npy').astype(np.float32); D=pickle.load(open(OUT+'/caves.pkl','rb')); WY=pickle.load(open(OUT+'/ways.pkl','rb')); P=D['pieces']; rg=np.random.default_rng(3); OLDG=np.load(BASE+'/G.npy')
ADD=FREE.shape[1]-N[1]; LO=LO-V(0,ADD*STEP,0); N=np.array(FREE.shape)
MATS=['rock','floor','gem','water','brick','planks','air']; SIZE=dict(rock=14.,floor=11.,brick=5.,planks=5.); C=32.; OX=V(-640,-512,-384); DIM=(40,24,42)
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cavepack.py')).read()
exec(compile(ast.Module([n for n in ast.parse(src).body if isinstance(n,ast.FunctionDef) and n.name in('crystals','look')],[]),'cavepack.py','exec'))
for p in P: p.setdefault('tag','')
P=[dict(p,hard=1) if p['mat']=='floor' and p['which']==0 else p for p in P]      # the game's own ground is switched off down here, so ours carries
P[:]=[q for p in P for q in (crystals(p) if p['mat']=='gem' and not p['hard'] else [p])]
P.sort(key=lambda p:(p['which'],MATS.index(p['mat']),p['hard']))
cells=lambda q: np.floor((q-OX)/C).astype(int)
ii=np.argwhere(FREE<-.6); w=LO+ii*STEP; ci=cells(w); idx=(ci[:,0]*DIM[1]+ci[:,1])*DIM[2]+ci[:,2]; o=np.argsort(idx,kind='stable'); u,s=np.unique(idx[o],return_index=True); s=np.r_[s,len(o)]; spots=[];rows=[0]
for a,b in zip(s[:-1],s[1:]): q=w[o[rg.choice(np.arange(a,b),min(26,b-a),replace=False)]]; spots.append(q+rg.uniform(-1,1,q.shape)*.8); rows.append(rows[-1]+len(q))
g=np.arange(700)+.5; ph=np.arccos(1-2*g/700); th=math.pi*(1+5**.5)*g; dirs=np.stack([np.cos(th)*np.sin(ph),np.cos(ph),np.sin(th)*np.sin(ph)],1); see=np.zeros((len(u),DIM[0]*DIM[1]*DIM[2]),np.uint8); look(np.concatenate(spots),np.array(rows),dirs,FREE,LO,STEP,OX,C,*DIM,see); log('rooms',len(u))
del ii,w,ci,idx,o,spots      # (the memory: no step of this may need more than 1.5 GB)
num=np.full(DIM[0]*DIM[1]*DIM[2],-1); num[u]=np.arange(len(u)); xyz=np.stack(np.unravel_index(u,DIM),1); both=see.copy()
for d in((1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1)):
    q=xyz+d; ok=((q>=0)&(q<DIM)).all(1); j=np.where(ok,num[np.ravel_multi_index(np.clip(q,0,np.array(DIM)-1).T,DIM)],-1); m=j>=0; both[m]|=see[j[m]]
W_=(len(P)+31)//32; bits=np.zeros((len(u),W_*32),np.uint8); mid=OX+xyz*C+C/2
for i,p in enumerate(P):
    q=np.unique(cells(np.concatenate([p['v'],p['v'][p['t']].mean(1)])),axis=0); q=q[((q>=0)&(q<DIM)).all(1)]; k=np.ravel_multi_index(q.T,DIM); own_=see[:,k].max(1); bits[:,i]=both[:,k].max(1); d=np.linalg.norm(np.maximum(0,np.maximum(p['v'].min(0)-(OX+xyz*C+C),OX+xyz*C-p['v'].max(0))),axis=1); bits[d<6,i]=1
    far=1e9 if p['which']!=2 else 300 if p['tag']=='glow' else 170 if p['tag'] in('station','camp','lamp') else 150 if not p['hard'] and p['mat']!='water' else 1e9      # small things far away: nobody misses them
    if p['mat'] in('rock','gem'): j=d>(100 if p['which']==2 else 250); bits[j,i]=own_[j]      # far away: only what is really in sight from this room, not what its neighbours see
    bits[d>far,i]=0
del see,both
which=np.array([p['which'] for p in P]); tn=np.array([len(p['t']) for p in P]); B=bits[:,:len(P)]; T=B@tn; Q=B.sum(1,dtype=np.int64)
for nm,m in(('above',mid[:,1]>0),('-100..0',(mid[:,1]<=0)&(mid[:,1]>-100)),('-200',(mid[:,1]<=-100)&(mid[:,1]>-200)),('-300',(mid[:,1]<=-200)&(mid[:,1]>-300)),('-400',(mid[:,1]<=-300)&(mid[:,1]>-400)),('below',mid[:,1]<=-400)): i=np.where(m)[0]; j=i[np.argmax(T[i])]; log('  %-8s rooms %4d  sides seen all around: middle %6d most %6d at %s | pieces middle %3d most %3d'%(nm,len(i),np.median(T[i]),T[j],mid[j].tolist(),np.median(Q[i]),Q[i].max()))
table=np.full(DIM[0]*DIM[1]*DIM[2],0xffff,np.uint16); table[u]=np.arange(len(u)); FILL=D['fill']; LINK=[]
for t,q in zip(TUN,WAYS):
    for e in(q,q[::-1]):
        k=inside(e)
        if k[0]>0 and t[4]: a,b=e[np.argmin(abs(k-6))],e[np.argmin(abs(k+9))]; LINK.append((a[0],0.,a[2],b[0],b[1],b[2],11.))
pickle.dump(dict(T=T,Q=Q,B=bits[:,:len(P)],mid=mid,box=[(p['v'].min(0),p['v'].max(0)) for p in P],info=[(p['which'],p['mat'],p['hard'],p['tag'],len(p['t'])) for p in P]),open(OUT+'/see.pkl','wb'))
# ---- where titans do not go: the mouths of everything that is new. They walk in the old caves and nowhere else, as before ----
SHUT=[]; old=nd.distance_transform_edt(OLDG>=0)*STEP
def deepin(q): g=(q-caves.LO)/STEP; return nd.map_coordinates(old,np.maximum(g,0).T,order=1,mode='nearest')+np.maximum(0,caves.LO[1]-q[:,1])
for w in WY['way']:
    if w['kind']!='down': continue
    q=w['p']; e=deepin(q+V(0,4,0)); i=int(np.argmax(e>2.)); d=q[min(i+6,len(q)-1)]-q[max(i-2,0)]; d[1]=0; d/=np.linalg.norm(d); c=q[i]+d*17.; SHUT.append((*c,w['r']+17,16.,18.,math.degrees(math.atan2(d[0],d[2]))%360))
    i=int(np.argmax(e>.2)); d=q[min(i+6,len(q)-1)]-q[max(i-2,0)]; d[1]=0; d/=np.linalg.norm(d); SHUT.append((*(q[i]+d*6.5),w['r']+4,12.,9.,math.degrees(math.atan2(d[0],d[2]))%360))      # and its first metres, from just inside the old wall on
for s in WY['station']:
    if s['old']: d=-s['look']; c=s['at']+d*8.; SHUT.append((*c,21.,12.,12.5,math.degrees(math.atan2(d[0],d[2]))%360))
log('stations',len(FILL),'steps',len(LINK),'shut for titans',len(SHUT))
E_=FREE.copy(); g3=[LO[i]+np.arange(N[i])*STEP for i in range(3)]; Xg,Yg,Zg=np.meshgrid(*g3,indexing='ij',sparse=True); E_[((Xg>-45)&(Xg<65)&(Zg>830)|(abs(Xg)<48)&(Zg<-250)&(Yg<60)|(abs(Xg)<48)&(Zg>190)&(Zg<370)&(Yg<60))&(Yg>-10)]=-1.
del FREE,old
E_=nd.minimum_filter(E_,3); n2=[(a+1)//2 for a in E_.shape]; Qm=np.full([2*a for a in n2],9.,np.float32); Qm[:E_.shape[0],:E_.shape[1],:E_.shape[2]]=E_; can=(Qm.reshape(n2[0],2,n2[1],2,n2[2],2).min((1,3,5))<.6)
low=lambda a: np.ascontiguousarray(a).astype('<i2').tobytes()
def rowsof(a): b=low(a); return b[0::2]+b[1::2]
step_=lambda a,ty: np.diff(a.astype(np.int64),axis=1,prepend=0).astype(ty)
head=b'';body=b'';tris=0;box=[]
for p in P:
    v,t=p['v'],p['t']; f=np.full(len(v),-1); r=t.ravel(); _,first=np.unique(r,return_index=True); order=r[np.sort(first)]; f[order]=np.arange(len(order)); v=v[order]; t=f[t]; c=np.uint8(np.clip(p['c'][order]*127.5,0,255)+.5); md=np.round((v.min(0)+v.max(0))/2); ext=abs(v-md).max(); fine=np.floor(min(512.,32000/ext)); assert len(v)<65000,len(v)
    top=np.maximum.accumulate(np.r_[-1,t.ravel()])[:-1]+1; back=top-t.ravel(); assert (back>=0).all()
    b=rowsof(step_(np.round((v-md)*fine).T,'<i2')); ax=p['axis'] is not None
    b+=p['axis'][order].astype(np.uint8).tobytes() if ax else rowsof(step_(np.round((p['uv'][order]-np.floor(p['uv'].min(0)))*(1024 if p['mat']!='air' else 16384)).T,'<i2'))
    b+=step_(c.T,np.uint8).tobytes()+rowsof(back.astype(np.int64)[None]); body+=b; tris+=len(t); head+=struct.pack('<4B5f2i',p['which'],MATS.index(p['mat']),p['hard'],int(ax),*md,fine,SIZE.get(p['mat'],1.),len(v),len(t)); box.append((*(v.min(0)-.1),*(v.max(0)+.1)))
raw=struct.pack('<4s7i4f',b'CAV2',len(P),len(u),W_,len(FILL),len(LINK),len(body),len(SHUT),*OX,C)+struct.pack('<4i',*DIM,0)+struct.pack('<4f4i',*(LO-STEP/2),STEP*2,*n2,MAP)+head+np.array(FILL,'<f4').tobytes()+np.array(LINK,'<f4').tobytes()+np.array(SHUT,'<f4').tobytes()+np.array(box,'<f4').tobytes()+np.packbits(bits,axis=1,bitorder='little').tobytes()+table.astype('<u2').tobytes()+np.packbits(can.ravel(),bitorder='little').tobytes()+body
def save(name,raw):
    z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(raw))+z.compress(raw)+z.flush(); k+=b'\0'*(-len(k)%4)
    for f in TO: open(f+'/'+name,'wb').write(k)
    return len(k)
n=save('deep.pak',raw); log('deep.pak',n//1024,'KB, unpacked',len(raw)//1024,'KB,',len(P),'pieces',tris,'sides')
# ---- cave.pak without the old Deep Caverns ----
d=open(OLDPAK,'rb').read(); r=zlib.decompress(d[4:],-15); H='<4s7i4f4i4f4i'; h=list(struct.unpack_from(H,r)); n,rooms,words,fills,steps=h[1:6]; at=struct.calcsize(H); R=[r[at+32*i:at+32*i+32] for i in range(n)]; at+=32*n+fills*16+steps*28
SE=np.unpackbits(np.frombuffer(r,np.uint8,rooms*words*4,at).reshape(rooms,words*4),axis=1,bitorder='little')[:,:n]; at+=rooms*words*4; rest=r[at:at+h[12]*h[13]*h[14]*2+(h[20]*h[21]*h[22]+7)//8]; at+=len(rest); B_=[]
for q in R: vn,tn_=struct.unpack_from('<2i',q,24); z=vn*(10 if q[3] else 13)+tn_*6; B_.append(r[at:at+z]); at+=z
assert at==len(r); keep=[i for i in range(n) if R[i][0]<2]; twice=[i for i in keep if R[i][0]==1]; L=keep+twice; hd=b''.join(R[i] for i in keep)+b''.join(b'\2'+R[i][1:] for i in twice); bd=b''.join(B_[i] for i in L); w_=(len(L)+31)//32; s2=np.zeros((rooms,w_*32),np.uint8); s2[:,:len(L)]=SE[:,L]
h[1]=len(L);h[3]=w_;h[4]=0;h[5]=0;h[6]=len(bd); n=save('cave.pak',struct.pack(H,*h)+hd+np.packbits(s2,axis=1,bitorder='little').tobytes()+rest+bd); log('cave.pak',n//1024,'KB',len(L),'pieces')
