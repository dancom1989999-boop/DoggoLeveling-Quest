# The new Shiganshina for the game: takes the landmarks, props and some houses to walk into out of the Blender map, puts all pictures on one sheet, cuts everything in pieces.
#   python3 townmap.py <Shiganshina_Remake.blend> <out folder>      -> town_map.pak, town_sheet.png
import bpy,sys,os,math,struct,zlib,pickle,numpy as np,cv2
HERE=os.path.dirname(os.path.abspath(__file__)); BL,OUT=sys.argv[1:3]; bpy.ops.wm.open_mainfile(filepath=BL); rng=np.random.default_rng(5)
# ---- the sheet: 8 x 8 fields of 256, big ones take 2 x 2 ----
S=2048; F=S//8; PAD=6; sheet=np.zeros((S,S,3),np.float32); T=lambda n:cv2.imread(os.path.join(HERE,'textures',n+'_color.jpg')).astype(np.float32)/255
def fill(x,y,k,im,mul=1.):
    n=F*k; q=cv2.resize(im,(n-2*PAD,)*2,interpolation=cv2.INTER_AREA)*mul; sheet[y*F:(y+k)*F,x*F:(x+k)*F]=np.clip(np.pad(q,((PAD,PAD),(PAD,PAD),(0,0)),mode='wrap'),0,1)
CELL={}                                                  # name: x,y,k
def cell(n,x,y,k,im,mul=1.): fill(x,y,k,im,mul); CELL[n]=(x,y,k)
leaf=cv2.imread('/root/x/quest/tools/leaves_tile.png')[...,:3].astype(np.float32)/255; leaf=leaf*(np.float32([.13,.29,.21])/leaf.mean((0,1)))*1.0
W=T('wall_stone'); cell('wall',0,0,2,W); cell('rubble',2,0,2,T('rubble')); cell('plaster',4,0,2,T('plaster')); cell('worn',6,0,2,T('plaster_worn')); cell('tiles',0,2,2,T('roof_tiles')); cell('slate',2,2,2,T('roof_slate')); cell('planks',4,2,2,T('planks')); cell('leaf',6,2,2,leaf)
cell('brick',0,4,1,T('brick')); cell('timber',1,4,1,T('timber'),1.25); cell('dark',2,4,1,T('timber'),.62); cell('iron',3,4,1,T('iron'),1.1); cell('wood',4,4,1,T('timber'),2.); cell('floor',5,4,1,T('planks'),1.25); cell('inside',6,4,1,T('plaster'),1.06); cell('shade',7,4,1,W,.62)
g=np.ones((256,256,3),np.float32)*np.float32([.30,.25,.22]); yy=np.linspace(0,1,256)[:,None,None]; g=g*(1.25-.5*yy); cell('glass',0,5,1,g)
# plain colours: 16 x 16 dots in one field of 2 x 2
PX,PY=2,6; dots={}
def dot(c):
    c=tuple(int(round(min(max(v,0),1)*9)) for v in c)
    if c not in dots:
        i=len(dots)
        if i>=256: return min(dots.items(),key=lambda q:sum((a-b)**2 for a,b in zip(q[0],c)))[1]
        dots[c]=i; x,y=i%16,i//16; d=2*F//16; r=np.float32(c)[::-1]/9; n=1+.10*(rng.random((d,d,1))-.5); sheet[PY*F+y*d:PY*F+(y+1)*d,PX*F+x*d:PX*F+(x+1)*d]=np.clip(r*n,0,1)
    return dots[c]
srgb=lambda c:[(12.92*v if v<.0031308 else 1.055*v**(1/2.4)-.055) for v in c]
def where(m,t):
    l=(t[0]+t[1]+t[2])/3
    return {'wall_stone':'wall' if l>.66 else 'shade','rubble':'rubble','brick':'brick','in_brick':'brick','burnt':'dark','plaster':'plaster','plaster_worn':'worn','in_plaster':'inside','timber':'timber' if l>.5 else 'dark','in_timber':'wood' if l>.55 else 'timber','planks':'planks','in_planks':'floor','roof_tiles':'tiles','roof_slate':'slate','iron':'iron','glass':'glass','glass_dark':'glass','glass_lit':'glass'}.get(m)
def clip(P,U,ax,c,keep):                                  # part of a flat face on one side of a line in its picture
    p,u=[],[]; n=len(P)
    for i in range(n):
        a,b=U[i][ax]-c,U[(i+1)%n][ax]-c
        if keep*a>=0: p.append(P[i]);u.append(U[i])
        if a*b<0: t=a/(a-b); p.append(P[i]+(P[(i+1)%n]-P[i])*t); u.append(U[i]+(U[(i+1)%n]-U[i])*t)
    return p,u
class Piece:
    k=.5
    def __init__(s): s.p=[];s.u=[];s.c=[]
    def poly(s,P,uv): 
        for i in range(1,len(P)-1): s.p+=[P[0],P[i],P[i+1]]; s.u+=[uv[0],uv[i],uv[i+1]]
    def face(s,P,U,name):
        x,y,k=CELL[name]; U=np.asarray(U,float); sp=U.max(0)-U.min(0)
        if name in('dark','timber','wood','iron','glass','shade'): U=(U-U.min(0))/np.where(sp>.98,sp/.98,1.)      # beams and bars: one picture along each
        else: U=U*(s.k if name in('wall','plaster','worn','inside','tiles','slate') else 1.); U=U-np.floor(U.min(0)+1e-4)      # walls and floors go on over the edges of their faces
        lo=np.floor(np.min(U,0)+1e-4).astype(int); hi=np.maximum(np.ceil(np.max(U,0)-1e-4).astype(int),lo+1)
        if (hi-lo).max()>40: U=U*(40/(hi-lo).max()); lo=np.floor(np.min(U,0)+1e-4).astype(int); hi=np.maximum(np.ceil(np.max(U,0)-1e-4).astype(int),lo+1)
        for a in range(lo[0],hi[0]):
            p,u=(list(P),list(U)) if hi[0]-lo[0]==1 else clip(*clip(list(P),list(U),0,a,1),0,a+1,-1)
            if len(p)<3: continue
            for b in range(lo[1],hi[1]):
                q,w=(p,u) if hi[1]-lo[1]==1 else clip(*clip(p,u,1,b,1),1,b+1,-1)
                if len(q)<3: continue
                e=(np.clip(np.asarray(w)-[a,b],0,1)*(F*k-2*PAD)+PAD); s.poly(q,np.stack([(x*F+e[:,0])/S,1-((y+k)*F-e[:,1])/S],1))
    def flat(s,P,c): i=dot(c); d=2*F//16; s.poly(P,[((PX*F+(i%16+.5)*d)/S,1-(PY*F+(i//16+.5)*d)/S)]*len(P))
CACHE={}
def shape(me):
    if me.name in CACHE: return CACHE[me.name]
    v=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',v); v=v.reshape(-1,3); uv=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',uv); uv=uv.reshape(-1,2); a=me.color_attributes['Tint'].data; c=np.empty(len(a)*4); a.foreach_get('color',c); c=c.reshape(-1,4); out=[]; ms=[m.name.split('.')[0] for m in me.materials]
    for p in me.polygons: l=list(p.loop_indices); out.append((v[[me.loops[i].vertex_index for i in l]],uv[l],ms[p.material_index],c[l[0],:3]))
    CACHE[me.name]=out; return out
SMALL=.35; COUNT={}
def add(B,o,dz=0,skip=()):
    n0=len(B.p)
    M=np.array(o.matrix_basis); f=np.linalg.det(M[:3,:3])<0
    for P,U,m,t in shape(o.data):
        if m in skip: continue
        q=P@M[:3,:3].T+M[:3,3]+[0,0,dz]
        if m=='leaves': continue
        if np.linalg.norm(q.max(0)-q.min(0))<SMALL or np.linalg.norm(sum(np.cross(q[i]-q[0],q[i+1]-q[0]) for i in range(1,len(q)-1)))/2<.03: continue
        n=where(m,t)
        if n: B.face(q,U,n)
        else: B.flat(q,srgb(t) if m in('cloth','in_cloth') else srgb((.05,.12,.16)) if m=='water' else srgb(t))
    k=o.name.rstrip('0123456789_'); c=COUNT.setdefault(k,[0,0]); c[0]+=1; c[1]+=(len(B.p)-n0)//3
def done(): pass
def boxes(C,o,dz=0,grow=1.,low=0.):                       # what stops you: one box round it
    v=np.concatenate([P for P,*_ in shape(o.data)]); a,b=v.min(0),v.max(0); c=(a+b)/2; h=(b-a)/2*[grow,grow,1]; M=np.array(o.matrix_basis); q=np.array([[x,y,z] for x in(-1,1) for y in(-1,1) for z in(-1,1)])*h+c; q=q@M[:3,:3].T+M[:3,3]+[0,0,dz]
    for f in((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(1,5,7,3)): C+=[q[f[0]],q[f[1]],q[f[2]],q[f[0]],q[f[2]],q[f[3]]]
def tree(B,C,x,y,z,s,rg,trunk=True):
    k=5; h=s*rg.uniform(2.6,3.4); r=s*.16; a=np.arange(k)*2*math.pi/k; R=[np.stack([x+np.cos(a)*r*q,y+np.sin(a)*r*q,np.full(k,z+w)],1) for q,w in((1.3,-.6),(.75,h+s*.5))]
    for i in range(k): j=(i+1)%k; B.face([R[0][i],R[0][j],R[1][j],R[1][i]],[[i/k,0],[(i+1)/k,0],[(i+1)/k,1.],[i/k,1.]],'dark')
    if C is not None:
        for i in range(k): j=(i+1)%k; C+=[R[0][i],R[0][j],R[1][j],R[0][i],R[1][j],R[1][i]]
    g=(1+5**.5)/2; I=np.array([[-1,g,0],[1,g,0],[-1,-g,0],[1,-g,0],[0,-1,g],[0,1,g],[0,-1,-g],[0,1,-g],[g,0,-1],[g,0,1],[-g,0,-1],[-g,0,1]])/math.hypot(1,g); FA=[(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)]
    for b in range(4 if s>1.3 else 3):
        w=rg.uniform(0,6.28); d=s*(0 if b==0 else rg.uniform(.7,1.1)); c=np.array([x+math.cos(w)*d,y+math.sin(w)*d,z+h+s*(1.5 if b==0 else rg.uniform(.5,1.2))]); q=I*rg.uniform(.82,1.18,(12,1))*s*(1.55 if b==0 else rg.uniform(.95,1.25))*[1,1,.82]+c
        for f in FA: p=q[list(f)]; o=rg.random(2); B.face(p,np.array([[.02,.02],[.98,.05],[.5,.97]]) if rg.random()<.5 else np.array([[.97,.96],[.03,.9],[.5,.03]]),'leaf')
OB={o.name:o for o in bpy.data.objects if o.type=='MESH'}; IN={c:list(bpy.data.collections[c].all_objects) for c in('02 Gates','05 Landmarks','06 Canal and bridges','08 Trees and gardens','09 Props','03 Houses','04 Inside the houses','12 BEFORE the fall')}
out=[]                                                   # vis Piece, col list, far, flags, name
LAND,SOLID=1,2                                           # LAND: sinks into the ground while the Wall Ripper is there
def piece(name,far,flags,obs,col=True,dz=0,skip=()):
    B=Piece(); B.k=.8 if name.startswith(('House','home')) else .5
    for o in obs: add(B,o,dz,skip)
    C=[] 
    if col:
        for o in obs:
            M=np.array(o.matrix_basis)
            for P,U,m,t in shape(o.data):
                if m in('leaves','glass_lit','glass','iron') or m in skip and 0: continue
                q=P@M[:3,:3].T+M[:3,3]+[0,0,dz]; 
                if np.linalg.norm(q.max(0)-q.min(0))<.9: continue
                for i in range(1,len(q)-1): C+=[q[0],q[i],q[i+1]]
    out.append([B,C,far,flags,name])
hide=[]                                                  # places of the game's houses that go
I,M=pickle.load(open(os.path.join(HERE,'ghouse.pkl'),'rb')); GH=[(w[0,3],w[2,3]) for p,w,k,*_ in I if '/Houses/' in p]; GH=np.array(GH)
for n in('Outer_Gate','Inner_Gate','Water_Gate_Outer','Water_Gate_Inner'): piece(n,2500,LAND,[OB[n]])
piece('hq',2500,LAND,[OB['Garrison_Headquarters']]); piece('hq in',110,LAND,[OB['Garrison_Headquarters_inside']])
def under(o,mx,my):
    x,y=o.location[:2]; a=o.rotation_euler[2]; d=GH-[x,y]; u=np.stack([d[:,0]*math.cos(a)+d[:,1]*math.sin(a),-d[:,0]*math.sin(a)+d[:,1]*math.cos(a)],1); return [i for i in range(len(GH)) if abs(u[i,0])<mx and abs(u[i,1])<my]
for i in range(6):
    piece('church%d'%i,900,LAND,[OB['Church_%d'%i]]); piece('church%d in'%i,90,LAND,[OB['Church_%d_inside'%i]],0); piece('tower%d'%i,900,LAND,[OB['Watch_Tower_%d'%i]]); hide+=under(OB['Church_%d'%i],10,22)+under(OB['Watch_Tower_%d'%i],8,9)
piece('pier',400,LAND,[OB['Evacuation_Pier']],1,1.4)
for i in range(3): piece('boat%d'%i,300,LAND,[OB['Evacuation_Boat_%d'%i]],1,3.05)
for o in IN['06 Canal and bridges']:
    if o.name.startswith('Stone_Bridge'): piece(o.name,900,LAND,[o])
YX,YY=124.27,275.82; near=lambda o:math.hypot(o.location[0]-YX,o.location[1]-YY)<1.5; y=[o for c in('03 Houses','04 Inside the houses','12 BEFORE the fall') for o in IN[c] if o.type=='MESH' and near(o)]; print('home:',[o.name for o in y])
HD=4.0                                                   # the game's ground has no holes, so the cellar stands on it, and the house one floor higher on a base of stone, with steps up to its door
hatch=[OB[n] for n in OB if n.startswith('Yeager_House_floor')]
piece('home',400,LAND,[y[0]],True,HD); B,C=out[-1][0],out[-1][1]; W=lambda x,y_,z:np.array([YX+x,YY+y_,z],float)
def quad(p,name,size=3.,solid=True):
    p=[np.asarray(t,float) for t in p]; u=p[1]-p[0]; u/=np.linalg.norm(u); n=np.cross(p[1]-p[0],p[2]-p[0]); v=np.cross(n/np.linalg.norm(n),u); B.face(p,np.array([[t@u,t@v] for t in p])/size,name)
    if solid: C.extend([p[0],p[1],p[2],p[0],p[2],p[3]])
X,Y_,top=5.32,8.02,HD-.55; ring=[(-X,-Y_),(X,-Y_),(X,Y_),(-X,Y_)]
for i in range(4): (ax,ay),(bx,by)=ring[i],ring[(i+1)%4]; quad([W(ax,ay,-.3),W(bx,by,-.3),W(bx,by,top),W(ax,ay,top)],'rubble',4.); quad([W(ax,ay,top),W(bx,by,top),W(bx*.9,by*.93,top),W(ax*.9,ay*.93,top)],'wall',4.)
DX,N,run,up=1.3,15,.38,(HD+.30)/15; y0=-Y_-1.5; w=1.25                   # the steps to the door
quad([W(DX-w,y0,HD+.30),W(DX+w,y0,HD+.30),W(DX+w,-Y_+.1,HD+.30),W(DX-w,-Y_+.1,HD+.30)],'wall',3.)
for i in range(N):
    zt=HD+.30-i*up; ya=y0-i*run; quad([W(DX-w,ya,zt-up),W(DX+w,ya,zt-up),W(DX+w,ya,zt),W(DX-w,ya,zt)],'wall',3.,False)
    if i<N-1: quad([W(DX-w,ya-run,zt-up),W(DX+w,ya-run,zt-up),W(DX+w,ya,zt-up),W(DX-w,ya,zt-up)],'wall',3.,False)
yb=y0-N*run; R=[W(DX-w,yb,.02),W(DX+w,yb,.02),W(DX+w,y0,HD+.32),W(DX-w,y0,HD+.32)]; C.extend([R[0],R[1],R[2],R[0],R[2],R[3]])      # a smooth way to walk on
for sx in(-1,1):
    e=DX+sx*(w+.18); f=DX+sx*w
    for x_,o_ in((e,sx),(f,-sx)):
        P=[W(x_,yb,-.2),W(x_,yb,.55),W(x_,y0,HD+.95),W(x_,-Y_,HD+.95),W(x_,-Y_,-.2)]; P=P if o_<0 else P[::-1]; u=np.array([0,1.,0]); B.face(P,np.array([[t[1],t[2]] for t in P])/3.,'rubble'); 
        for i in range(1,4): C.extend([P[0],P[i],P[i+1]])
    Tq=[W(min(e,f),yb,.55),W(max(e,f),yb,.55),W(max(e,f),y0,HD+.95),W(min(e,f),y0,HD+.95)]; quad(Tq,'wall',3.); quad([W(min(e,f),y0,HD+.95),W(max(e,f),y0,HD+.95),W(max(e,f),-Y_,HD+.95),W(min(e,f),-Y_,HD+.95)],'wall',3.); quad([W(min(e,f),yb,-.2),W(max(e,f),yb,-.2),W(max(e,f),yb,.55),W(min(e,f),yb,.55)],'wall',3.)
piece('home in',70,LAND,[o for o in y[1:] if 'ruin' not in o.name and o.name!='Yeager_House']+hatch[:1]+[OB['Yeager_Basement']],True,HD); C=out[-1][1]; R=[W(-3.55,3.02,HD+.12),W(.78,3.02,HD-3.93),W(.78,4.13,HD-3.93),W(-3.55,4.13,HD+.12)]; C.extend([R[0],R[1],R[2],R[0],R[2],R[3]])
piece('garden',200,LAND,[OB[n] for n in OB if n.startswith('Yeager_') and 'Basement' not in n and 'House' not in n and 'Tree' not in n and 'Bush' not in n],0)
hide+=[i for i in range(len(GH)) if abs(GH[i,0]-YX)<15.5 and abs(GH[i,1]-YY)<17]
# houses to walk into
fl={}
for o in IN['04 Inside the houses']: fl.setdefault(o.name.split('_floor')[0],[]).append(o)
hs=[(n,OB[n].location[0],OB[n].location[1]) for n in sorted(fl) if n in OB and OB[n].name in bpy.data.collections['03 Houses'].all_objects]; ch=[]
for n,x,yy in sorted(hs,key=lambda h:(min(abs(h[1])//14,3),h[2])):
    i=int(np.argmin(((GH-[x,yy])**2).sum(1)))
    if np.hypot(*(GH[i]-[x,yy]))>1.2 or i in hide or any(math.hypot(x-a,yy-b)<(52 if abs(x)<30 else 85) for _,a,b in ch): continue
    ch.append((n,x,yy)); hide.append(i)
    if len(ch)>=14: break
for n,x,yy in ch: piece(n,260,LAND,[OB[n]]); piece(n+' in',45,LAND,fl[n])
# props, bushes, trees: by fields. Each is one shape, put in many places
SH=[]; SN={}
def lib(name,make):
    if name not in SN: B=Piece(); C=[]; make(B,C); SN[name]=len(SH); SH.append((B,C))
    return SN[name]
class Still:
    def __init__(s,o): s.data=o.data; s.name=o.name; s.matrix_basis=np.eye(4)
def inst(b,name,make,x,y,z,a=0.,k=1.): b[1].append((lib(name,make),x,y,z,a,k))
CC={}
def field(o,s,far,kind): k=(kind,int(o[0]//s),int(o[1]//s)); 
def bucket(kind,x,y,s,far): 
    k=(kind,int(x//s),int(y//s))
    if k not in CC: CC[k]=[Piece(),[],far,LAND,'%s %d %d'%k]
    return CC[k]
small=('Lamp','Bench','Planter','Trough','Ladder'); cut={'Woodpile':2}
for o in IN['09 Props']:
    n=o.name.rsplit('_',1)[0]; x,yy=o.location[:2]
    if n.startswith('Washing'): continue
    if any(math.hypot(x-a,yy-b)<3 for a,b in GH): pass
    def make(B,C,o=o,n=n):
        add(B,Still(o))
        if n.startswith(('Barrels','Crates','Woodpile','Stall','Cart','Well','Boat','Fence','Trough','Bench','Planter')): boxes(C,Still(o),0,.9)
    inst(bucket('props',x,yy,56,150),n+o.data.name,make,x,yy,o.location[2]+(3.05 if n=='Boat' else 0),o.rotation_euler[2],o.scale[0])
def bush(B,C):
    q=np.array([[math.cos(a)*r,math.sin(a)*r,h] for r,h,m in((1.,-.5,6),(.8,.35,6)) for a in np.arange(m)*math.pi/3])*rng.uniform(.8,1.05,(12,1))+[0,0,.55]; top=np.array([0,0,1.4])
    for i in range(6): j=(i+1)%6; B.face([q[i],q[j],q[6+j],q[6+i]],[[0,0],[.98,0],[.98,.98],[0,.98]],'leaf'); B.face([q[6+i],q[6+j],top],[[0,0],[.98,0],[.5,.98]],'leaf')
def plant(kind,x,y,z,s,far,f): k=int(rng.integers(8)); inst(bucket(kind,x,y,f,far),'tree%d%s'%(k,'' if kind=='trees' else 'w'),lambda B,C:tree(B,C if kind=='trees' else None,0,0,0,2.,np.random.default_rng(k)),x,y,z,rng.uniform(0,6.28),s/2.)
for o in IN['08 Trees and gardens']:
    x,yy,z=o.location; s=o.scale[0]
    if o.name.startswith('Tree'): plant('trees',x,yy,z,s*1.55,420,112)
    else: inst(bucket('props',x,yy,56,150),'bush%d'%rng.integers(4),bush,x,yy,z,rng.uniform(0,6.28),s*rng.uniform(.85,1.1))
for o in(OB['Yeager_Tree_0'],OB['Yeager_Tree_1']): plant('trees',*o.location,2.2,420,112)
# outside: a wood and lone trees on the game's own hills
col,ms,(H,SZ,P0,_)=pickle.load(open(os.path.join(HERE,'shig_col.pkl'),'rb'))
def ground(x,y): a,b=(x-P0[0])/SZ['x'],(y-P0[2])/SZ['z']; i,j=int(b),int(a); return H[min(max(i,0),511),min(max(j,0),511)]+P0[1]
inside=lambda x,y:(y<=70 and abs(x)<415 and y>-475) or (y>70 and math.hypot(x,y-55)<418)
m=0
while m<620:
    x,yy=rng.uniform(-1050,1050),rng.uniform(-1150,1150)
    if inside(x,yy) or abs(x)<34 or abs(x+287)<50 or (math.sin(x*.011+3)*math.cos(yy*.013)+rng.normal()*.35<.15): continue
    plant('wood',x,yy,ground(x,yy),rng.uniform(1.8,3.4),2500,300); m+=1
# ---- light: the game's sun stands straight above and is painted on its own houses only, so ours have it on their corners ----
from mathutils.bvhtree import BVHTree
from mathutils import Vector
SUN=Vector((-.112,-.133,.985)).normalized()
r_=np.random.default_rng(3); RAY=[]
for i in range(14): u=(i+.5)/14; w=i*2.399963; RAY.append((math.sqrt(1-u)*0+math.sqrt(u)*math.cos(w),math.sqrt(u)*math.sin(w),math.sqrt(1-u)))
def light(P,tree,indoor=False,far=9.):
    P=np.asarray(P,float).reshape(-1,3,3); n=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); n/=np.linalg.norm(n,axis=1)[:,None]+1e-12; c=P.mean(1); memo={}; L=np.zeros(len(P)*3)
    for f in range(len(P)):
        N=n[f]; a=np.cross(N,(0,0,1) if abs(N[2])<.9 else (1,0,0)); a/=np.linalg.norm(a)+1e-12; b=np.cross(N,a)
        for k in range(3):
            p=P[f,k]; d=c[f]-p; l=np.linalg.norm(d); p=p+d*min(.12/max(l,1e-6),.45)+N*.03; key=(*np.round(p*8).astype(int),*np.round(N*4).astype(int))
            if key not in memo:
                o=Vector(p); see=0.
                for x,y,z in RAY:
                    w=a*x+b*y+N*z; h=tree.ray_cast(o,Vector(w),far)[3]; see+=1 if h is None else (h/far)**.7*.75
                see/=len(RAY); lit=max(0.,float(N@np.array(SUN)))
                if lit>.03 and tree.ray_cast(o,SUN,90.)[3] is not None: lit=0.
                v=.36+see*(.42+.10*N[2]+.05*N[0]+.04*N[1])+.27*lit
                memo[key]=max(v,.60+.18*see+.05*N[0]+.04*N[1]-.05*(N[2]<-.5)) if indoor else v
            L[f*3+k]=memo[key]
    return L
def bvh(ps): v=np.concatenate([np.asarray(p,float) for p in ps]); return BVHTree.FromPolygons(v.tolist(),[(i,i+1,i+2) for i in range(0,len(v),3)],epsilon=0.)
hide=sorted(set(hide))
def planes(d): r=d.T.astype('<i2').tobytes(); return r[0::2]+r[1::2]
def turn(p): return np.asarray(p,float)[:,[0,2,1]].reshape(-1,3,3)[:,::-1].reshape(-1,3) if len(p) else np.zeros((0,3))
shapes=[]; pieces=[]; insts=[]; body=[]; stat={}; pre=[]
def store(B,C,L):
    p=turn(B.p); c=turn(C); u=np.asarray(B.u).reshape(-1,3,2)[:,::-1].reshape(-1,2); ce=np.round((p.min(0)+p.max(0))/2); sc=min(2.**math.floor(math.log2(32000/max(np.abs(p-ce).max(),np.abs(c-ce).max() if len(c) else 0,1))),1024.); assert max(len(p),len(c))<65000,(len(p),len(c))
    L=L.reshape(-1,3)[:,::-1].ravel(); shapes.append(struct.pack('<4f2i',*ce,sc,len(p),len(c))); body.append(planes(np.c_[np.round((p-ce)*sc),np.round(u*32767)])+np.uint8(np.clip(L/1.2,0,1)*255).tobytes()+(planes(np.round((c-ce)*sc)) if len(c) else b'')); pre.append((p,u,c,L)); return len(shapes)-1,ce
def note(n,a,b,q=1): k=n.split(' ')[0].rstrip('0123456789_'); t=stat.setdefault(k,[0,0,0]); t[0]+=q;t[1]+=a;t[2]+=b
by={}
for B,C,far,fg,n in out: by.setdefault(n.replace(' in',''),[]).append(B.p)
TR={}
for B,C,far,fg,n in out:
    if not B.p: print('empty',n); continue
    g=n.replace(' in',''); TR.setdefault(g,bvh([p for p in by[g] if p])); LL=light(B.p,TR[g],n.endswith(' in'),14. if g=='hq' or 'Gate' in g else 6.)
    for a in range(0,len(B.p),60000): Q=Piece(); Q.p=B.p[a:a+60000]; Q.u=B.u[a:a+60000]; i,ce=store(Q,C if a==0 else [],LL[a:a+60000]); pieces.append((*ce,far,fg,len(insts),1)); insts.append((i,0,0,0,0,1))
    note(n,len(B.p)//3,len(C)//3)
lb=[store(B,C,light(B.p,bvh([B.p]),False,2.5)*1.0)[0] for B,C in SH]
for k in sorted(CC):
    b=CC[k]; q=np.array([t[1:4] for t in b[1]]); c=(q.min(0)+q.max(0))/2; vn=sum(len(SH[t[0]][0].p) for t in b[1]); assert vn<65000,(k,vn); pieces.append((c[0],c[2],c[1],b[2],b[3],len(insts),len(b[1])))
    for t in b[1]: insts.append((lb[t[0]],t[1],t[3],t[2],t[4],t[5]))
    note(b[4],vn//3,sum(len(SH[t[0]][1]) for t in b[1])//3)
r=struct.pack('<4i',len(hide),len(shapes),len(pieces),len(insts))+b''.join(struct.pack('<2f',*GH[i]) for i in hide)+b''.join(shapes)+b''.join(struct.pack('<4f3i',*p) for p in pieces)+b''.join(struct.pack('<i5f',*i) for i in insts)+b''.join(body)
z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+z.compress(r)+z.flush(); open(OUT+'/town_map.pak','wb').write(k+b'\0'*(-len(k)%4)); cv2.imwrite(OUT+'/town_sheet.png',np.uint8(np.clip(sheet,0,1)*255))
print('shapes',len(shapes),'pieces',len(pieces),'things',len(insts),'triangles',sum(t[1] for t in stat.values()),'KB',len(k)//1024,'raw',len(r)//1024,'hidden houses',len(hide),'walk in',len(ch)); print(stat); print([(n,round(x),round(y)) for n,x,y in ch])
pickle.dump((pre,pieces,insts,[tuple(GH[i]) for i in hide]),open(OUT+'/town_map.pkl','wb'))
