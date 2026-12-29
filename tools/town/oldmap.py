# The Shiganshina of AoQ 0.3 (with the permission of the maker of the game, for this free mod): its own shapes and pictures, packed for the mod.
#   python3 oldmap.py <shig3.pkl of d3.py, with its pictures next to it> <out folder>     -> old_map.pak, old_sheet.png, old_dirt.png, old_grass.png
import pickle,numpy as np,cv2,os,sys,struct,zlib,math
IN,OUT=sys.argv[1:3]; D=os.path.dirname(IN); R,MS,MT,TX=pickle.load(open(IN,'rb')); S=4096; F=512; PAD=8
R=[d for d in R if d['a'] and not d['p'].startswith('/OVR')]
WHERE=dict(zip(('Castle-Bake','House-1-Bake-Detail','House-2-Bake-Detail','House-3-Bake-Detail','House-4-Bake-Detail','House-5-Bake-Detail','OuterWallPillars-Bake','OuterWall-Bake','Gate-Bake','ODM-Side-Bake','Tower2','Chimney-1-Bake','Chimney-2-Bake','RiverArch','TowerBridge','GateDoor','AoT-Blade-Bake','Window-Red-Bake-Detail','Window-Blue-Bake-Detail','Tower1'),
 ((0,0,4),(4,0,2),(6,0,2),(4,2,2),(6,2,2),(0,4,2),(2,4,2),(4,4,2),(6,4,2),(0,6,2),(2,6,1),(3,6,1),(4,6,1),(5,6,1),(6,6,1),(7,6,1),(2,7,1),(3,7,1),(4,7,1),(7,7,1))))
sheet=np.zeros((S,S,3),np.uint8); FLAT={'GreyWaterway':((5,7),(.36,.34,.30)),'bush':((6,7),(.20,.32,.42))}
for k,(n,w,h) in TX.items():
    if n not in WHERE: continue
    x,y,q=WHERE[n]; m=q*F-2*PAD; im=cv2.imread('%s/t_%s_%d.png'%(D,*k))[...,:3]; im=cv2.resize(im,(m,m),interpolation=cv2.INTER_AREA); sheet[y*F:(y+q)*F,x*F:(x+q)*F]=np.pad(im,((PAD,PAD),(PAD,PAD),(0,0)),mode='edge')
for (x,y),c in FLAT.values(): sheet[y*F:(y+1)*F,x*F:(x+1)*F]=np.uint8(np.array(c)[::-1]*255)
CUBE=[]
for ax in range(3):
    for s in(-1,1):
        q=[]
        for a,b in((-1,-1),(1,-1),(1,1),(-1,1)): p=[0,0,0]; p[ax]=s; p[(ax+1)%3]=a; p[(ax+2)%3]=b; q.append(np.array(p)*.5)
        q=q if s>0 else q[::-1]; CUBE+=[q[0],q[1],q[2],q[0],q[2],q[3]]
CUBE=np.array(CUBE)[:, :]
def tris(d):
    """corners in the world and their places in the picture"""
    m=MS.get(d.get('m')); w=d['w']
    if m is None: v=CUBE; u=np.zeros((len(v),2)); w_=w                     # the game's own cube
    elif d.get('sb',(0,0))[1]: t=np.concatenate(m['t'][d['sb'][0]:sum(d['sb'])]); v,u,w_=m['v'][t],m['uv'][t],np.eye(4)
    else: t=np.concatenate(m['t']); v=m['v'][t]; u=m['uv'][t] if m['uv'] is not None else np.zeros((len(t),2)); w_=w
    p=(np.c_[v,np.ones(len(v))]@w_.T)[:,:3]
    if np.linalg.det(w_[:3,:3])<0: p=p.reshape(-1,3,3)[:,::-1].reshape(-1,3); u=u.reshape(-1,3,2)[:,::-1].reshape(-1,2)
    return p,u
def place(u,name):
    if name in FLAT: x,y=FLAT[name][0]; return np.tile([(x+.5)*F/S,1-(y+.5)*F/S],(len(u),1))
    x,y,q=WHERE[name]; m=q*F-2*PAD; u=np.clip(u,0,1); return np.c_[(x*F+PAD+u[:,0]*m)/S,1-(y*F+PAD+(1-u[:,1])*m)/S]
G={}                                                     # pieces: name -> corners, uv, solid, far
def group(k,far): return G.setdefault(k,[[],[],[],far])
count={}
for d in R:
    p=d['p']
    if not p.startswith('/LevelPrefabs') or not d['on']: continue
    at=d['w'][:3,3]; big=any(s in p for s in('/Shiganshina/','RiverArch','GateDoor')); cell=(int(at[0]//90),int(at[2]//90))
    small='Refill' in p; key='wall' if '/Shiganshina/' in p and 'River' not in p else 'river' if big else 'castle' if '/Castle' in p and 'Refill' not in p else ('fill%d_%d'%cell if small else 'town%d_%d'%cell)
    g=group(key,140 if small else 2500)
    if d['k']=='MeshRenderer':
        mt=MT.get(d['mt'][0]) if d['mt'] else None
        if mt is None: continue
        n=mt['name'] if mt['name'] in FLAT else TX[mt['tex']['_MainTex'][:2]][0] if '_MainTex' in mt['tex'] else None
        if n is None: continue
        v,u=tris(d); g[0].append(v); g[1].append(place(u,n)); count[mt['name']]=count.get(mt['name'],0)+len(v)//3
    elif d['k']=='MeshCollider' and not any(s in p for s in('Window','River (')): g[2].append(tris(d)[0])
    elif d['k']=='BoxCollider' and not d.get('trig'): w=d['w'].copy(); c,s=d['b']; q=np.eye(4); q[:3,:3]=np.diag(s); q[:3,3]=c; g[2].append(tris(dict(w=w@q))[0])
print(count)
def planes(d): r=d.T.astype('<i2').tobytes(); return r[0::2]+r[1::2]
shapes,body,pieces,insts=[],[],[],[]; pre=[]
for n,(a,b,c,far) in sorted(G.items()):
    p=np.concatenate(a) if a else np.zeros((0,3)); u=np.concatenate(b) if b else np.zeros((0,2)); s=np.concatenate(c) if c else np.zeros((0,3))
    for i in range(0,max(len(p),1),60000):
        P,U,C=p[i:i+60000],u[i:i+60000],s if i==0 else s[:0]; ce=np.round((P.min(0)+P.max(0))/2); r=max(np.abs(P-ce).max(),np.abs(C-ce).max() if len(C) else 0,1); sc=min(2.**math.floor(math.log2(32000/r)),1024.); assert len(C)<65000
        shapes.append(struct.pack('<4f2i',*ce,sc,len(P),len(C))); body.append(planes(np.c_[np.round((P-ce)*sc),np.round(U*32767)])+bytes([212])*len(P)+(planes(np.round((C-ce)*sc)) if len(C) else b'')); pieces.append((*ce,far,1,len(insts),1)); insts.append((len(shapes)-1,0,0,0,0,1)); pre.append((n,P,U,C)); print(n,len(P)//3,len(C)//3,'%.0f'%sc,end='; ')
# the ground: earth in the streets, grass elsewhere
al=cv2.imread(D+'/alpha_0.png',cv2.IMREAD_UNCHANGED)[...,2].astype(np.float32)/255; al=al[::-1]; al=cv2.GaussianBlur(al,(0,0),.8); n=256; al=cv2.resize(al,(n+1,n+1),interpolation=cv2.INTER_AREA); st=1000./n; T=[]
X=lambda i,j:np.array([-500+j*st,-500+i*st])
for i in range(n):
    row=None
    for j in range(n+1):
        full=j<n and min(al[i,j],al[i,j+1],al[i+1,j],al[i+1,j+1])>=.5
        if full: row=(row[0] if row else j,j+1); continue
        if row: a,b=row; row=None; T.append([X(i,a),X(i,b),X(i+1,b),X(i+1,a)])
        if j==n: break
        c=[(X(i,j),al[i,j]),(X(i,j+1),al[i,j+1]),(X(i+1,j+1),al[i+1,j+1]),(X(i+1,j),al[i+1,j])]; q=[]
        for (p0,v0),(p1,v1) in zip(c,c[1:]+c[:1]):
            if v0>=.5: q.append(p0)
            if (v0-.5)*(v1-.5)<0: q.append(p0+(p1-p0)*(.5-v0)/(v1-v0))
        if len(q)>2: T.append(q)
dirt=[]
for q in T:
    for i in range(1,len(q)-1): dirt+=[q[0],q[i+1],q[i]]
dirt=np.array(dirt); print('\nearth',len(dirt)//3)
FILL=[(1.1,135.2,284.2,0.)]
FILL=[]
for d in R:
    if d['k']=='BoxCollider' and 'Box-Refill' in d['p']: q=d['w'][:3,3]; FILL.append((q[0],q[1]-.6,q[2],0.))
# what titans cannot walk through: the ground plan of every house, the castle and the wall
BL=[]
for d in R:
    if d['k']!='MeshCollider' or not d['p'].startswith('/LevelPrefabs') or any(s in d['p'] for s in('Window','River','Chimney','OuterWall','/Bridge','GateDoor')): continue
    m=MS[d['m']]; w=d['w']; v=(np.c_[m['v'],np.ones(len(m['v']))]@w.T)[:,:3]; v=v[v[:,1]<v[:,1].min()+6]
    if 'Castle' in d['p']:                               # by its own walls, in squares of 4 m
        continue
    best=None
    for a in np.arange(0,math.pi/2,math.pi/180):
        ca,sa=math.cos(a),math.sin(a); x=v[:,0]*ca+v[:,2]*sa; z=-v[:,0]*sa+v[:,2]*ca; A=np.ptp(x)*np.ptp(z)
        if best is None or A<best[0]-1e-3: cx,cz=(x.min()+x.max())/2,(z.min()+z.max())/2; best=(A,cx*ca-cz*sa,cx*sa+cz*ca,np.ptp(x),np.ptp(z),a)
    BL.append(best[1:])
c=[d for d in R if d['k']=='MeshCollider' and d['p'].endswith('/Castle')][0]; p=tris(c)[0].reshape(-1,3,3); g=np.zeros((60,40),np.uint8); lo=np.array([-62.,-198.])
for t in p:
    if t[:,1].min()>6: continue
    q=((t[:,[0,2]]-lo)/2.); cv2.fillPoly(g,[np.int32(np.round(q[:,::1]*16))],1,shift=4) if 0 else cv2.polylines(g,[np.int32(np.round(q*1)).reshape(-1,1,2)],True,1)
pad=cv2.copyMakeBorder(g,1,1,1,1,cv2.BORDER_CONSTANT,value=0); cv2.floodFill(pad,None,(0,0),2); g=(pad[1:-1,1:-1]!=2).astype(np.uint8)      # inside of the castle nobody walks either
for i in range(60):
    j=0
    while j<40:
        if g[i,j]:
            e=j
            while e<40 and g[i,e]: e+=1
            BL.append((lo[0]+(j+e-1)*1.,lo[1]+i*2.,(e-j)*2.,2.,0.)); j=e
        else: j+=1
w=[d for d in R if d['k']=='MeshCollider' and d['p'].endswith('/OuterWall')][0]; p=tris(w)[0].reshape(-1,3,3); m=p[(p[:,:,1].min(1)<3)&(np.ptp(p[:,:,1],1)>20)]; seg=set()
for t in m:
    q=t[t[:,1]<3][:,[0,2]]
    if len(q)<2: continue
    a,b=q[0],q[1]; L=np.hypot(*(b-a))
    if L>1: seg.add((round((a[0]+b[0])/2,1),round((a[1]+b[1])/2,1),round(L+2,1),5.,round(math.atan2(b[1]-a[1],b[0]-a[0]),3)))
BL+=list(seg); print('blocks',len(BL),'of the wall',len(seg),'refills',FILL)
SPAWN=(0.,135.8,285.3); TIT=[(-13.1,100.2),(122.5,140.3),(159.9,63.6),(70.8,-97.7),(-15.5,-224.),(43.7,-7.3),(-107.8,177.9),(-176.1,144.8),(-204.1,-102.),(11.6,226.8),(-57.6,176.),(101.3,59.)]
# places where a titan can begin: free here, and free on the paths of today's map too (a Quest cannot work out new ones)
import cv2 as _c; I_,M_=pickle.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ghouse.pkl'),'rb')); g=np.ones((700,660),np.uint8)
for b in BL: ca,sa=math.cos(b[4]),math.sin(b[4]); _c.fillPoly(g,[np.int32([(b[0]+x*b[2]/2*ca-z*b[3]/2*sa+330,b[1]+x*b[2]/2*sa+z*b[3]/2*ca+367) for x,z in((-1,-1),(1,-1),(1,1),(-1,1))])],0)
for p_,w,k,*_ in I_:
    if '/Houses/' not in p_ and 'Castle' not in p_: continue
    v=M_[k]['v']; a_,b_=v.min(0),v.max(0); _c.fillPoly(g,[np.int32([((w@[x,0,z,1])[0]+330,(w@[x,0,z,1])[2]+367) for x,z in((a_[0],a_[2]),(b_[0],a_[2]),(b_[0],b_[2]),(a_[0],b_[2]))])],0)
g[:,int(330-320):int(330-250)]=0; far_=_c.distanceTransform(g,_c.DIST_L2,5); Y,X_=np.nonzero(far_>4.5); P_=np.c_[X_-330,Y-367]; P_=P_[(abs(P_[:,0])<270)&(P_[:,1]<200)&(P_[:,1]>-320)]; T2=[]
for t in TIT:
    q=P_[np.argsort(np.hypot(*(P_-t).T))]; q=[c_ for c_ in q if all(np.hypot(*(c_-u))>35 for u in T2)]; T2.append(tuple(float(c_) for c_ in q[0]))
print('titans begin',list(zip(TIT,T2))); TIT=T2
r=struct.pack('<4i',0,len(shapes),len(pieces),len(insts))+b''.join(shapes)+b''.join(struct.pack('<4f3i',*p) for p in pieces)+b''.join(struct.pack('<i5f',*i) for i in insts)+b''.join(body)
r+=struct.pack('<i',len(FILL))+b''.join(struct.pack('<4f',*f) for f in FILL)
r+=struct.pack('<4f',*SPAWN,180.)+struct.pack('<i',len(TIT))+b''.join(struct.pack('<2f',*t) for t in TIT)+struct.pack('<i',len(BL))+b''.join(struct.pack('<5f',*b) for b in BL)+struct.pack('<i',len(dirt))+dirt.astype('<f4').tobytes()
z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+z.compress(r)+z.flush(); open(OUT+'/old_map.pak','wb').write(k+b'\0'*(-len(k)%4)); cv2.imwrite(OUT+'/old_sheet.png',sheet)
for a,b in((0,'dirt'),(1,'grass')): cv2.imwrite(OUT+'/old_%s.png'%b,cv2.resize(cv2.imread(D+'/terr_%d.png'%a),(512,512),interpolation=cv2.INTER_AREA))
print('pieces',len(pieces),'triangles',sum(len(p[1])//3 for p in pre),'KB',len(k)//1024,'raw',len(r)//1024); pickle.dump((pre,dirt,FILL,BL,SPAWN,TIT),open(OUT+'/old_map.pkl','wb'))
