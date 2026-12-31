# Makes bosspets.pak: the small bosses that follow you as pets, for PC and Quest. One shape with few triangles each, with its own steps (8 pictures) and how it stands (4 pictures).
#   python3 bosspets.py <art folder of the PC mod> <out file> [folder for pictures to look at]
# The titans come from their own packs (Blender takes corners away), the bosses made of parts from their part lists.
import sys,os,math,struct,re
import numpy as np
from PIL import Image
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from apepak import Pak,rot,qm
from erenpak import ErenPak
ART,OUT=sys.argv[1],sys.argv[2]; SHOW=sys.argv[3] if len(sys.argv)>3 else None
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'assets.py')).read(); exec(src[src.index('def parse'):src.index('pets=parse(')])
WALK,IDLE=8,4; MOST=2500                                       # triangles
def euler(x,y,z):                                              # as Unity: z, then x, then y
    a,b,c=[math.radians(v) for v in(x,y,z)]; cx,sx,cy,sy,cz,sz=math.cos(a),math.sin(a),math.cos(b),math.sin(b),math.cos(c),math.sin(c)
    return np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])@np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
# ---- simple shapes with few corners ----
def ball(n,r):
    V=[(0,-1,0)]; T=[]
    for i in range(1,r): a=math.pi*i/r; V+=[(math.sin(a)*math.cos(2*math.pi*j/n),-math.cos(a),math.sin(a)*math.sin(2*math.pi*j/n)) for j in range(n)]
    V.append((0,1,0)); R=lambda i,j:1+(i-1)*n+j%n; e=len(V)-1
    for j in range(n): T+=[(0,R(1,j),R(1,j+1)),(e,R(r-1,j+1),R(r-1,j))]
    for i in range(1,r-1):
        for j in range(n): T+=[(R(i,j),R(i+1,j),R(i+1,j+1)),(R(i,j),R(i+1,j+1),R(i,j+1))]
    return np.array(V,float),np.array(V,float),np.array(T)
def cone(n):
    V=[(math.cos(2*math.pi*j/n),-1,math.sin(2*math.pi*j/n)) for j in range(n)]; N=[(v[0]*.9,.1,v[2]*.9) for v in V]; V.append((0,1,0)); N.append((0,1,0))
    return np.array(V,float),np.array(N,float),np.array([(j,n,(j+1)%n) for j in range(n)]+[(0,j,j+1) for j in range(1,n-1)])
def tube(n):
    V=[(math.cos(2*math.pi*j/n),y,math.sin(2*math.pi*j/n)) for y in(-1,1) for j in range(n)]
    T=[t for j in range(n) for t in((j,j+n,(j+1)%n),((j+1)%n,j+n,(j+1)%n+n))]+[(0,j,j+1) for j in range(1,n-1)]+[(n,n+j+1,n+j) for j in range(1,n-1)]
    return np.array(V,float),np.array(V,float)*[1,.4,1],np.array(T)
def box():
    V=np.array([(x,y,z) for x in(-1,1) for y in(-1,1) for z in(-1,1)],float); T=[]
    for ax in range(3):
        for s in(0,1):
            q=[i for i in range(8) if (i>>(2-ax)&1)==s]; T+=[(q[0],q[1],q[2]),(q[1],q[3],q[2])]
    return V,V.copy(),np.array(T)
def level(kind,big):                                           # big: its size against the whole one
    if kind=='b': return box()
    if kind=='c': return cone(7 if big>.12 else 5 if big>.05 else 4)
    if kind=='y': return tube(8 if big>.12 else 6 if big>.05 else 4)
    return ball(10,7) if big>.22 else ball(8,5) if big>.12 else ball(6,4) if big>.055 else ball(5,3) if big>.03 else ball(4,2)
class Shape:                                                   # corners with their group, colour and the triangles
    def __init__(s): s.v=[];s.n=[];s.c=[];s.g=[];s.t=[];s.k=0
    def put(s,part,g,M=np.eye(3),at=(0,0,0),mul=1,whole=1.,tall=1.):
        kind,_,q,colour=part; R=M@euler(*q[6:9]); size=np.array(q[3:6]); big=np.sort(np.abs(size))[1]*mul/whole*2; V,N,T=level(kind,big)
        v=(V*size)@R.T; v=v*mul+(M@np.array(q[:3]))*mul+np.array(at); n=(N/np.maximum(np.abs(size),1e-6))@R.T; n/=np.linalg.norm(n,axis=1)[:,None]+1e-9
        f=np.cross(v[T[:,1]]-v[T[:,0]],v[T[:,2]]-v[T[:,0]]); bad=(f*n[T].sum(1)).sum(1)<0; T=T.copy(); T[bad]=T[bad][:,[0,2,1]]
        s.v.append(v);s.n.append(n);s.c+=[colour]*len(v);s.g+=[g]*len(v);s.t.append(T+s.k);s.k+=len(v)
        return len(T)
def small(parts,whole,mul=1,most=MOST):                                  # the smallest parts go until it is light enough
    size=lambda p:np.prod(np.sort(np.abs(p[2][3:6]))[1:])*(8 if p[1]=='h' else 1); L=sorted(parts,key=size,reverse=True); n=0; keep=[]
    for p in L:
        t=len(level(p[0],np.sort(np.abs(p[2][3:6]))[1]*mul/whole*2)[2])
        if n+t<=most: n+=t; keep.append(p)
    return keep
def rig(shape,piv,parent,turns):                               # turns(phase,walks) -> {group: (x,y,z degrees)}, and '' -> how far up; each group turns around its own pivot, with those that hang on it
    v,n,g=np.concatenate(shape.v),np.concatenate(shape.n),np.array(shape.g); F=[]
    for walks in(1,0):
        for f in range(WALK if walks else IDLE):
            d=turns(f/(WALK if walks else IDLE),walks); lift=np.array(d.pop('',(0,0,0)),float); X=v.copy();Y=n.copy()
            for k in set(shape.g):
                chain=[k]
                while chain[-1] in parent: chain.append(parent[chain[-1]])
                s=g==k; a,b=X[s],Y[s]
                for j in chain:
                    if j in d: M=euler(*d[j]); p=np.array(piv.get(j,(0,0,0)),float); a=(a-p)@M.T+p; b=b@M.T
                X[s]=a+lift;Y[s]=b
            F.append((X,Y))
    return F
def finish(name,moves,F,uv,T,tex,high,wide=.95):
    """Feet on the floor, the middle over the place, this high, but never wider than that."""
    v=F[WALK][0]; lo=min(f[0][:,1].min() for f in F[WALK:]); h=v[:,1].max()-lo; w=max(np.ptp(v[:,0]),np.ptp(v[:,2])); k=min(high/h,wide/w); mid=np.array([(v[:,0].min()+v[:,0].max())/2 if np.ptp(v[:,0])>h*1.5 else 0,lo,0])
    F=[((a-mid)*k,b/(np.linalg.norm(b,axis=1)[:,None]+1e-9)) for a,b in F]; big=max(np.abs(a).max() for a,_ in F)
    f=np.cross(F[WALK][0][T[:,1]]-F[WALK][0][T[:,0]],F[WALK][0][T[:,2]]-F[WALK][0][T[:,0]]); print('%-10s %5d triangles %5d corners, %.2f high %.2f wide, faces out %.2f'%(name,len(T),len(uv),h*k,w*k,((f*F[WALK][1][T].sum(1)).sum(1)>0).mean()))
    im=tex.convert('RGB').quantize(256,method=Image.MEDIANCUT,dither=Image.NONE); p=(im.getpalette()+[0]*768)[:768]; W,H=im.size
    o=struct.pack('<16sc3xiiiif',name.encode(),moves.encode(),len(uv),len(T)*3,W,H,big)+(np.clip(uv,0,1)*65535).round().astype('<u2').tobytes()+T.astype('<u2').tobytes()
    for a,b in F: o+=(a/big*32767).round().astype('<i2').tobytes()+(b*127).round().astype('i1').tobytes()
    o+=bytes(p)+np.flipud(np.array(im)).astype('u1').tobytes()
    return o+b'\0'*(-len(o)%4)
def strips(shape):                                             # a stripe for each colour, darker at the bottom
    c=sorted(set(shape.c)); n=np.concatenate(shape.n); w=len(c)*4; im=np.zeros((16,w,3),np.uint8)
    for i,x in enumerate(c):
        for y in range(16): im[15-y,i*4:i*4+4]=[int((x>>s&255)*(.7+.3*y/15)) for s in(16,8,0)]
    return Image.fromarray(im),np.stack([(np.array([c.index(x) for x in shape.c])+.5)/len(c),.5+.4*n[:,1]],1)
W_=lambda t,k=1,o=0:math.sin(2*math.pi*(t*k+o))
L={m['id']:m for f in('frost','beasts','rebels') for m in parse(ART+'/%s.txt'%f)}; MO=parse(ART+'/mountain.txt')[0]
def two(s): return {s[i]:s[i+1] for i in range(0,len(s),2)}   # the list of the game: which group hangs on which
LEGS='ulvr42315v6u7384'
def person(t,walks,arms=26,legs=30,rest={}):                   # a walk on two legs. l r arms, u v forearms, 1 2 thighs, 3 4 shins
    s=W_(t); d={k:tuple(v) for k,v in rest.items()}
    def add(k,x=0,y=0,z=0): a=d.get(k,(0,0,0)); d[k]=(a[0]+x,a[1]+y,a[2]+z)
    if walks:
        add('1',s*legs);add('2',-s*legs);add('3',max(0,-W_(t,1,.12))*legs*1.3);add('4',max(0,W_(t,1,.12))*legs*1.3);add('l',s*arms);add('r',-s*arms);add('u',-10-6*s);add('v',-10+6*s);add('h',3*W_(t,2),0,2*s);d['']=(0,abs(W_(t))*.03,0)
    else: add('l',0,0,-3-2*s);add('r',0,0,3+2*s);add('h',2*s,6*W_(t,1,.2),0)
    return d
out=[];look={}
def parts_pet(stat,m,high,moves,turns,parent,more=None,wide=.95,most=MOST):
    lo=np.min([np.array(p[2][:3])-np.abs(p[2][3:6]) for p in m['parts']],0); hi=np.max([np.array(p[2][:3])+np.abs(p[2][3:6]) for p in m['parts']],0); whole=float(max(hi-lo)); s=Shape()
    if more: more(s)
    for p in small(m['parts'],whole,most=most-sum(map(len,s.t))): s.put(p,p[1],whole=whole)
    tex,uv=strips(s); F=rig(s,m['piv'],parent,turns); T=np.concatenate(s.t); out.append(finish(stat,moves,F,uv,T,tex,high,wide)); look[stat]=(F,uv,T,tex)
FR={'f':'u','g':'v','A':'u','B':'v','C':'f','D':'g','E':'3','F':'4','3':'1','4':'2','K':'h','N':'h'}
def frost(t,w,up=8):                                           # u v arms with f g, 1 2 legs, 3 4 shins
    d=person(t,w); z=(0,0,0); r={'u':d.get('r',z),'v':d.get('l',z),'f':d.get('v',z),'g':d.get('u',z),'h':d.get('h',z),'':(0,d.get('',z)[1]*up,0)}
    for k in'1234':
        if k in d: r[k]=d[k]
    return r
SPIDER=two('A1B2C3D4EuFvGfNg')
def spider(t,w):
    d={'t':(2*W_(t),0,0),'l':(0,8*W_(t,2),0),'r':(0,-8*W_(t,2),0)}
    for i,k in enumerate('1234uvfg'):
        right=i%2==0; o=(i//2+(0 if right else 1))%2*.5; g=1 if right else -1
        d[k]=(0,(18 if w else 1.5)*W_(t,1,o),g*(16*max(0,W_(t,1,o+.25)) if w else 1.5*W_(t,1,o)))
    return d
def kraken(t,w):
    d={'':(0,.06*W_(t),0)}
    for i,(a,b) in enumerate(zip('1234uvfg','ABCDEFGN')): d[a]=((9 if w else 5)*W_(t,1,i*.125),0,(9 if w else 5)*W_(t,1,i*.125+.25)); d[b]=((16 if w else 9)*W_(t,1,i*.125-.18),0,(16 if w else 9)*W_(t,1,i*.125+.07))
    return d
def flies(t,w):
    a=(38 if w else 26); s=W_(t); e=W_(t,1,-.17)
    return {'r':(0,0,a*s),'l':(0,0,-a*s),'v':(0,0,a*.6*e),'u':(0,0,-a*.6*e),'5':(0,0,a*.6*e) ,'6':(0,0,-a*.6*e),'h':(4*s,0,0),'t':(6*W_(t,1,.3),5*W_(t),0),'1':(35,0,0),'2':(35,0,0),'':(0,-.08*s,0)}
def roc(t,w): d=flies(t,w); d.pop('5'); d.pop('6'); return d
def flesh(s):                                                  # the smooth body under the ice
    d=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','frost.bin'),'rb').read(); o=4; piv=L['frost']['piv']
    for _ in range(struct.unpack_from('<i',d)[0]):
        g,v,t=struct.unpack_from('<iii',d,o); o+=12; V=np.frombuffer(d,'<i2',v*3,o).reshape(-1,3)*(16/32767); o+=v*6; N=np.frombuffer(d,'i1',v*3,o).reshape(-1,3)/127; o+=v*3+v*4; T=np.frombuffer(d,'<u2',t*3,o).reshape(-1,3).astype(int); o+=t*6
        k=np.round(V/1.0).astype(int); _,inv=np.unique(k,axis=0,return_inverse=True); inv=inv.ravel(); n=np.bincount(inv); P=np.stack([np.bincount(inv,V[:,i])/n for i in range(3)],1); M=np.stack([np.bincount(inv,N[:,i])/n for i in range(3)],1); q=inv[T]; q=q[(q[:,0]!=q[:,1])&(q[:,1]!=q[:,2])&(q[:,0]!=q[:,2])]; q=q[np.unique(np.sort(q,1),axis=0,return_index=True)[1]]
        for name,side in((chr(g),1),({'u':'v','f':'g','1':'2','3':'4'}.get(chr(g)),-1)):
            if not name: continue
            a=P*[side,1,1]+np.array(piv.get(name,(0,0,0))); b=M*[side,1,1]; b=b/(np.linalg.norm(b,axis=1)[:,None]+1e-9); u=q.copy(); f=np.cross(a[u[:,1]]-a[u[:,0]],a[u[:,2]]-a[u[:,0]]); bad=(f*b[u].sum(1)).sum(1)<0; u[bad]=u[bad][:,[0,2,1]]
            s.v.append(a);s.n.append(b);s.c+=[0x5C8FB4]*len(a);s.g+=[name]*len(a);s.t.append(u+s.k);s.k+=len(a)
    print('flesh',sum(map(len,s.t)))
def mountain():
    """The game's own titan is not in our files: a body of a titan out of balls and tubes, with the forest that grows on him."""
    S=0xC79A78; D=0xB4866A; s=Shape(); B={'Spine':(0,3.2,0),'Head':(0,4.35,.12),'RArm':(.98,4.0,0),'LArm':(-.98,4.0,0),'RFore':(1.2,2.95,.05),'LFore':(-1.2,2.95,.05),'RLeg':(.42,1.2,.03),'LLeg':(-.42,1.2,.03),'Neck':(0,4.2,-.05)}
    b=lambda k,g,*q:('sbcy'['sbcy'.index(k)],g,list(q[:6])+(list(q[6:9]) if len(q)>7 else [0,0,0]),q[-1])
    body=[b('s','b',0,3.55,0,.86,.72,.5,S),b('s','b',0,2.75,.05,.68,.62,.46,D),b('s','b',0,2.35,0,.62,.4,.42,S),b('s','h',0,4.72,.05,.46,.56,.48,S),b('s','h',0,4.62,.48,.1,.12,.12,D),b('s','h',.17,4.8,.45,.09,.06,.06,0xF4F0E4),b('s','h',-.17,4.8,.45,.09,.06,.06,0xF4F0E4),b('b','h',0,4.45,.44,.2,.04,.05,0x5A2A24),b('y','b',0,4.2,0,.24,.3,.24,S)]
    for g,l,f,t_,c in((1,'r','v','1','3'),(-1,'l','u','2','4')):
        body+=[b('s',l,g*1.05,3.5,0,.27,.68,.27,S),b('s',f,g*1.2,2.45,.08,.21,.6,.21,S),b('s',f,g*1.22,1.8,.12,.18,.24,.2,D),b('s',t_,g*.42,1.75,0,.34,.72,.34,S),b('s',c,g*.42,.7,-.02,.25,.66,.26,S),b('b',c,g*.42,.1,.16,.2,.1,.38,D)]
    whole=5.4; n=0
    for p in body: n+=s.put(p,p[1],whole=whole)
    flip=euler(0,0,180); by={}
    for p in MO['parts']: by.setdefault(p[1],[]).append(p)
    todo=[('b','b','Spine',np.eye(3)),('h','h','Head',np.eye(3)),('u','l','LArm',flip),('v','r','RArm',flip),('e','v','RFore',flip),('e','u','LFore',flip),('r','3','RLeg',flip),('r','4','LLeg',flip),('K','h','Neck',np.eye(3))]
    L_=[(p,g,B[at],M) for k,g,at,M in todo for p in by.get(k,[])]; L_.sort(key=lambda e:-np.prod(np.sort(np.abs(e[0][2][3:6]))[1:]))
    for p,g,at,M in L_:
        t=len(level(p[0],np.sort(np.abs(p[2][3:6]))[1]/whole*2)[2])
        if n+t<=MOST: n+=s.put(p,g,M,at,whole=whole)
    piv={'h':(0,4.2,0),'l':(-1,4.05,0),'r':(1,4.05,0),'u':(-1.15,2.95,.05),'v':(1.15,2.95,.05),'1':(.42,2.3,0),'2':(-.42,2.3,0),'3':(.42,1.2,0),'4':(-.42,1.2,0)}
    tex,uv=strips(s); F=rig(s,piv,two('ulvr4231'),lambda t,w:person(t,w)); T=np.concatenate(s.t); out.append(finish('mountain','w',F,uv,T,tex,.52)); look['mountain']=(F,uv,T,tex)
def wyrm():
    s=Shape(); N=7; whole=9.; chain=[L['wyrmhead']]+[L['wyrmarm'],L['wyrmseg']]*3; chain=chain[:N-1]+[L['wyrmtail']]; budget=[520]+[270]*(N-2)+[330]
    for i,(m,b) in enumerate(zip(chain,budget)):
        n=0
        for p in sorted(m['parts'],key=lambda p:-np.prod(np.sort(np.abs(p[2][3:6]))[1:])):
            t=len(level(p[0],np.sort(np.abs(p[2][3:6]))[1]/whole*2)[2])
            if n+t<=b: n+=s.put(p,(i,p[1]) if i==0 else (i,'b'),whole=whole)
    v,n,g=np.concatenate(s.v),np.concatenate(s.n),s.g; which=np.array([a[0] for a in g]); jaw=np.array([a[1] for a in g]); F=[]
    size=[1.05,1.1,1.05,.98,.9,.8,.7]
    for walks in(1,0):
        for f in range(WALK if walks else IDLE):
            t=f/(WALK if walks else IDLE); X=v.copy();Y=n.copy(); path=lambda q:np.array([(.75 if walks else .5)*W_(t*(1 if walks else 0)-q*.16)*min(1,.35+q*.3)+(0 if walks else .12*W_(t)*(1-min(1,q*.3))),1.35+max(0,1.7-q)*1.55+(.0 if walks else .1*W_(t)*max(0,1.7-q)),-q*1.75+max(0,1.7-q)*-.35])
            for i in range(N):
                k=which==i; a,b=path(i),path(i+.5); d=path(i-.5)-path(i+.5) if i else np.array([0,-.12,1.]); d=d/np.linalg.norm(d); r=np.cross([0,1,0],d); r/=np.linalg.norm(r); M=np.stack([r,np.cross(d,r),d],1); P=v[k]*size[i]; Q_=n[k]
                if i==0:
                    for c,(ax,sg) in{'r':(1,1),'l':(1,-1),'1':(0,-1),'2':(0,1)}.items():
                        z=jaw[k]==c; e=[0,0,0]; e[ax]=sg*(14+8*W_(t)); E=euler(*e); p=np.array(L['wyrmhead']['piv'].get(c,(0,0,0)))*size[0]; P[z]=(P[z]-p)@E.T+p; Q_=Q_.copy(); Q_[z]=Q_[z]@E.T
                X[k]=P@M.T+a; Y[k]=Q_@M.T
            F.append((X,Y))
    tex,uv=strips(s); T=np.concatenate(s.t); out.append(finish('wyrm','w',F,uv,T,tex,.42,1.0)); look['wyrm']=(F,uv,T,tex)
def titan(stat,pak,pics,walk,idle,high,most,cells):
    """One of the great titans: his own skin with few triangles, his own steps."""
    import bpy
    V=pak.V['v'].astype(float); U=pak.V['uv'].astype(float); all_v=[];all_u=[];all_t=[];who=[];k=0; first=[r[0] for r in pak.range]
    tot=sum(len(t) for t in pak.T); W,H=512,256; tex=Image.new('RGB',(W,H))
    for i,(f,c) in enumerate(zip(pics,cells)):                 # cells: left, bottom, width, height of the picture, 0..1
        if f is None: continue
        im=Image.open(ART+'/'+f).convert('RGB').resize((int(c[2]*W),int(c[3]*H)),Image.LANCZOS); tex.paste(im,(int(c[0]*W),int((1-c[1]-c[3])*H)))
    F_uv=[]; F_v=[]; F_t=[]; F_near=[]
    for i,t in enumerate(pak.T):
        if cells[i] is None or not len(t): continue
        ids,inv=np.unique(t,return_inverse=True); tt=inv.reshape(-1,3)
        key=np.round(V[ids]/np.ptp(V,axis=0).max()*20000).astype(int); _,fi,weld=np.unique(key,axis=0,return_index=True,return_inverse=True); weld=weld.ravel()       # corners on a seam of the picture are one corner for Blender
        P=V[ids][fi]; q=weld[tt]; ok=(q[:,0]!=q[:,1])&(q[:,1]!=q[:,2])&(q[:,0]!=q[:,2]); q=q[ok]; tuv=U[ids][tt][ok]
        me=bpy.data.meshes.new('m'); me.from_pydata(P.tolist(),[],q.tolist()); layer=me.uv_layers.new(name='u'); 
        want={tuple(sorted(a)):(a,b) for a,b in zip(map(tuple,q),tuv)}
        for poly in me.polygons:
            a,b=want[tuple(sorted(poly.vertices))]
            for li in poly.loop_indices: layer.data[li].uv=b[a.index(me.loops[li].vertex_index)]
        o=bpy.data.objects.new('o',me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active=o
        m=o.modifiers.new('d','DECIMATE'); m.ratio=max(.004,most[i]/len(q)); m.use_collapse_triangulate=True
        e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); lu=e.uv_layers[0].data; seen={}
        for poly in e.polygons:
            tri=[]
            for li in poly.loop_indices:
                vi=e.loops[li].vertex_index; uv=tuple(round(x*256)/256 for x in lu[li].uv); w=(vi,uv)
                if w not in seen: seen[w]=k; k+=1; F_v.append(tuple(e.vertices[vi].co)); F_uv.append((cells[i][0]+(uv[0]%1.0000001*.98+.01)*cells[i][2],cells[i][1]+(uv[1]%1.0000001*.98+.01)*cells[i][3])); F_near.append(i)
                tri.append(seen[w])
            F_t.append(tri)
        bpy.data.objects.remove(o)
    v=np.array(F_v); part=np.array(F_near); T=np.array(F_t)
    from scipy.spatial import cKDTree
    B=np.zeros((len(v),4),int);WT=np.zeros((len(v),4)); N0=np.zeros((len(v),3))
    for i in set(part): ids=np.unique(pak.T[i]); d,j=cKDTree(V[ids]).query(v[part==i]); s=ids[j]; B[part==i]=pak.V['b'][s]; WT[part==i]=pak.V['w'][s]/255.; N0[part==i]=pak.V['n'][s]
    def pose(q,hip):
        P,Q=pak.fk(q,hip); M=np.stack([rot(Q,e) for e in np.eye(3)],-1); A=np.concatenate([np.einsum('bij,bjk->bik',M,pak.B[:,:,:3]),(np.einsum('bij,bj->bi',M,pak.B[:,:,3])+P)[:,:,None]],2); h=np.c_[v,np.ones(len(v))]
        X=sum(WT[:,k:k+1]*np.einsum('vij,vj->vi',A[B[:,k]],h) for k in range(4)); 
        Y=sum(WT[:,k:k+1]*np.einsum('vij,vj->vi',A[B[:,k],:,:3],N0) for k in range(4)); return X,Y
    F=[]
    for m,n in((pak.moves[walk],WALK),(pak.moves[idle],IDLE)):
        for f in range(n): i=int(round(f/n*(len(m['q'])-1))); F.append(pose(m['q'][i],m['hip'][i]*np.array([1,1,1])))
    out.append(finish(stat,'w',F,np.array(F_uv),T,tex,high)); look[stat]=(F,np.array(F_uv),T,tex)
A=lambda *a:[None if x is None else x for x in a]
# in the order of the bosses (Records.Stats), they are found by their name
frost_=dict(L['frost']); parts_pet('frost',frost_,.52,'w',frost,FR,flesh,most=2950); mountain()
parts_pet('monkey',L['monkey'],.5,'w',lambda t,w:person(t,w),two(LEGS)); parts_pet('roc',L['roc'],.42,'f',roc,two('ulvr5r6l7t8h')); wyrm(); parts_pet('widow',L['spider'],.42,'w',spider,SPIDER); parts_pet('kraken',L['kraken'],.5,'f',kraken,SPIDER)
parts_pet('ember',L['wyvern'],.46,'f',flies,two('7t8h5r6l')); parts_pet('golem',L['golem'],.52,'w',lambda t,w:person(t,w,18,22),two(LEGS)); parts_pet('samurai',L['samurai'],.55,'w',lambda t,w:person(t,w,14,28),two(LEGS)); parts_pet('ripper',L['ripper'],.55,'w',lambda t,w:person(t,w,20,26),two('ulvr42315r6l7b8b'))
jk=dict(L['jack']); parts_pet('jack',jk,.52,'w',lambda t,w:person(t,w,16,26),two('ulvr42315364xvsuAbBbCb')); parts_pet('rusk',L['rusk'],.52,'w',lambda t,w:frost(t,w,.7),{'f':'u','g':'v','3':'1','4':'2','e':'f','K':'g'})
print('titans')
P_=ART+'/'
if len(sys.argv)<=4:
    titan('ape',Pak(P_+'ape.pak'),['ape_skin2.jpg','ape_skin1.jpg','ape_skin3.jpg','ape_hair.jpg'],2,0,.55,[620,220,700,660],[(0,0,.25,1),(.25,0,.25,1),(.5,0,.25,1),(.75,0,.25,1)])
    E3=[(0,0,.5,1),(.5,0,.25,1),(.75,0,.25,1)]
    titan('eren',ErenPak(P_+'eren.pak'),['eren_body.jpg','eren_face.jpg','eren_hair.jpg'],2,0,.55,[1050,650,500],E3)
    titan('jaw',ErenPak(P_+'porco.pak'),['porco_body.jpg','porco_face.jpg','porco_hair.jpg'],2,0,.45,[1000,650,550],E3)
    titan('colossal',ErenPak(P_+'bert.pak'),['bert_body.jpg','bert_head.jpg','bert_limbs.jpg'],1,0,.6,[1000,600,600],E3)
    titan('rod',ErenPak(P_+'rod.pak'),['rod_body.jpg','rod_front.jpg','rod_head.jpg'],1,0,.5,[1200,600,450],E3)
    titan('ymir',ErenPak(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','ymir.pak')),['ymir_body.jpg','ymir_bone.jpg','ymir_hair.jpg'],1,0,.6,[1000,700,500],E3)
    titan('founder',ErenPak(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','founder.pak')),['founder_bone.jpg','founder_head.jpg','founder_hair.jpg'],1,0,.5,[1500,150,100],E3)
d=b'BPT1'+struct.pack('<iii',len(out),WALK,IDLE)+b''.join(out); [open(o_,"wb").write(d) for o_ in(OUT,os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","src","bosspets.pak"))]; print(len(out),'pets',len(d)//1024,'KB')
if SHOW:
    import pickle; pickle.dump(look,open(SHOW+'/look.pkl','wb'))
