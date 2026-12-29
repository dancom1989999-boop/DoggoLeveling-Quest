# The new Shiganshina for the game: takes the landmarks, props and some houses to walk into out of the Blender map, puts all pictures on one sheet, cuts everything in pieces.
#   python3 townmap.py <Shiganshina map BEFORE toblend.py: /root/shiganshina_source.blend> <out folder>
import bpy,sys,os,math,struct,zlib,pickle,time,numpy as np,cv2
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from gamehouse import *
HERE=os.path.dirname(os.path.abspath(__file__)); BL,OUT=sys.argv[1:3]; bpy.ops.wm.open_mainfile(filepath=BL); rng=np.random.default_rng(5)
# ---- the sheet: 8 x 8 fields of 512, big ones take 2 x 2 ----
S=4096; F=S//8; PAD=16; sheet=np.zeros((S,S,3),np.float32); T=lambda n:cv2.imread(os.path.join(HERE,'textures',n+'_color.jpg')).astype(np.float32)/255
def fill(x,y,k,im,mul=1.):
    n=F*k; q=cv2.resize(im,(n-2*PAD,)*2,interpolation=cv2.INTER_AREA)*mul; sheet[y*F:(y+k)*F,x*F:(x+k)*F]=np.clip(np.pad(q,((PAD,PAD),(PAD,PAD),(0,0)),mode='wrap'),0,1)
CELL={}                                                  # name: x,y,k
def cell(n,x,y,k,im,mul=1.): fill(x,y,k,im,mul); CELL[n]=(x,y,k)
leaf=cv2.imread('/root/x/quest/tools/leaves_tile.png')[...,:3].astype(np.float32)/255; leaf=leaf*(np.float32([.13,.29,.21])/leaf.mean((0,1)))*1.0
W=T('wall_stone'); cell('wall',0,0,2,W); cell('rubble',2,0,2,T('rubble')); cell('plaster',4,0,2,T('plaster')); cell('worn',6,0,2,T('plaster_worn')); cell('tiles',0,2,2,T('roof_tiles')); cell('slate',2,2,2,T('roof_slate')); cell('planks',4,2,2,T('planks')); cell('leaf',6,2,2,leaf)
cell('brick',0,4,1,T('brick')); cell('timber',1,4,1,T('timber'),1.25); cell('dark',2,4,1,T('timber'),.62); cell('iron',3,4,1,T('iron'),1.1); cell('wood',4,4,1,T('timber'),2.); fl_=T('planks'); cell('floor',5,4,1,fl_*.62+fl_.mean((0,1))*.38,1.3); in_=T('plaster'); cell('inside',6,4,1,(in_*.55+in_.mean((0,1))*.45)*np.float32([1.02,1.,1.0]),1.18); cell('shade',7,4,1,W,.62)
g=np.ones((512,512,3),np.float32)*np.float32([.30,.25,.22]); yy=np.linspace(0,1,512)[:,None,None]; g=g*(1.25-.5*yy); cell('glass',0,5,1,g)
# plain colours: 16 x 16 dots in one field of 2 x 2
PX,PY=2,6; dots={}
def dot(c):
    c=tuple(int(round(min(max(v,0),1)*9)) for v in c)
    if c not in dots:
        i=len(dots)
        if i>=256: return min(dots.items(),key=lambda q:sum((a-b)**2 for a,b in zip(q[0],c)))[1]
        dots[c]=i; x,y=i%16,i//16; d=2*F//16; r=np.float32(c)[::-1]/9; n=1+.05*(cv2.resize(rng.random((d//4,d//4)),(d,d))[...,None]-.5); sheet[PY*F+y*d:PY*F+(y+1)*d,PX*F+x*d:PX*F+(x+1)*d]=np.clip(r*n,0,1)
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
        if name=='glass' or s.k and name in('iron',) or s.k and min(sp)<.35 and max(sp)<1.6: U=(U-U.min(0))/np.where(sp>.98,sp/.98,1.)
        else: U=U*(s.k if s.k and name in('wall','plaster','worn','inside','tiles','slate') else 1.); U=U-np.floor(U.min(0)+1e-4)      # walls and floors go on over the edges of their faces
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
SMALL=.2; COUNT={}
ROOF={}
def right(o,P,m):
    """None: gone. Else the corners and what it is made of"""
    n=o.name
    if not n.startswith(('Outer_Gate','Inner_Gate','Garrison_Headquarters','Church_','Watch_Tower')): return P,m
    if n not in ROOF:
        c={}; bad=0
        for Q,_,q,_ in shape(o.data):
            if q.startswith('roof_'): c[q]=c.get(q,0)+1; N=np.cross(Q[1]-Q[0],Q[2]-Q[0]); bad+=N[2]<-.05*np.linalg.norm(N)
        ROOF[n]=(max(c,key=c.get) if c else None,bad)
    N=np.cross(P[1]-P[0],P[2]-P[0]); z=N[2]/(np.linalg.norm(N)+1e-12); a=abs(P).max(0)
    if 'Gate' in n and 'Water' not in n:
        if P[:,2].min()>90.9 and a[0]<9.4 and (a[1]<7.2 or m=='timber'): return None      # the house of the winch stood where the players arrive
        if a[0]<17: P=np.where((P[:,2:3]>90.5)&(P[:,2:3]<94.5)&np.array([[0,0,1]],bool),P-[0,0,.45],P)
        return P,m
    if n.startswith('Garrison') and m=='in_planks' and a[0]<20.1 and a[1]<22.1 and P[:,2].max()<25: return None      # its floors and stairs are made new
    if ROOF[n][1]:                                       # small roofs that were made inside out
        if m.startswith('roof_') and z<-.05: return P,'in_planks'
        if m=='in_planks' and .1<z<.97: return P,ROOF[n][0]
    return P,m
def add(B,o,dz=0,skip=()):
    n0=len(B.p)
    M=np.array(o.matrix_basis); f=np.linalg.det(M[:3,:3])<0
    for P,U,m,t in shape(o.data):
        if m in skip: continue
        w_=right(o,P,m)
        if w_ is None: continue
        P,m=w_; q=P@M[:3,:3].T+M[:3,3]+[0,0,dz]
        if m=='leaves': continue
        if np.linalg.norm(q.max(0)-q.min(0))<SMALL or np.linalg.norm(sum(np.cross(q[i]-q[0],q[i+1]-q[0]) for i in range(1,len(q)-1)))/2<.012: continue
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
                w_=right(o,P,m)
                if w_ is None: continue
                P=w_[0]
                q=P@M[:3,:3].T+M[:3,3]+[0,0,dz]; 
                if np.linalg.norm(q.max(0)-q.min(0))<.9: continue
                for i in range(1,len(q)-1): C+=[q[0],q[i],q[i+1]]
    out.append([B,C,far,flags,name])
hide=[]                                                  # places of the game's houses that go
I,M=pickle.load(open(os.path.join(HERE,'ghouse.pkl'),'rb')); GH=[(w[0,3],w[2,3]) for p,w,k,*_ in I if '/Houses/' in p]; GH=np.array(GH)
for n in('Outer_Gate','Inner_Gate','Water_Gate_Outer','Water_Gate_Inner'): piece(n,2500,LAND,[OB[n]])
piece('hq',2500,LAND,[OB['Garrison_Headquarters']]); 
def made(name,far,make,at,flags=LAND):
    B=Piece(); B.k=0; C=[]; k=Kit(B,C,np.random.default_rng(11),at); make(k); LAMP.setdefault(name.replace(' up','').replace(' in',''),[]).extend(k.lamps); out.append([B,C,far,flags,name])
LAMP={}
def at(o,dz): return (*o.location[:2],o.location[2]+dz)
made('hq up in',75,hq_floors,at(OB['Garrison_Headquarters'],.33))
made('hq in',120,hq_inside,at(OB['Garrison_Headquarters'],.33))
def under(o,mx,my):
    x,y=o.location[:2]; a=o.rotation_euler[2]; d=GH-[x,y]; u=np.stack([d[:,0]*math.cos(a)+d[:,1]*math.sin(a),-d[:,0]*math.sin(a)+d[:,1]*math.cos(a)],1); return [i for i in range(len(GH)) if abs(u[i,0])<mx and abs(u[i,1])<my]
CH=[]
def gables(o,ob,i):                                      # the ends under the roof: one skin outside, one inside, right up to the boards
    B,C=o[0],o[1]; q=B.k; B.k=0; k=Kit(B,C,np.random.default_rng(1),at(ob,0),ob.rotation_euler[2])
    for y,f in((-13.2,-1),(21.2,1)):
        for o_,m,g in((.03,'plaster' if i%2==0 else 'rubble',f),(-.03,'inside',-f)): P=[V(-7.2,y+f*o_,13.9),V(7.2,y+f*o_,13.9),V(7.2,y+f*o_,14.35),V(0,y+f*o_,25.9),V(-7.2,y+f*o_,14.35)]; P=P if g<0 else P[::-1]; k.quad(P,m,along=V(1,0,0)); k.solid(P)
    tower_gables(k,'tiles' if i%3 else 'slate'); doorway(k,V(0,-21.2,.31),V(1,0,0),V(0,-1,0),2.8,3.9,.3,hinge=1); [k.box(V(0,-21.55-j*.45,-.1),(4.2+j*.6,.5 if j else .8,.4-.14*j),'wall',solid=True) for j in(0,1)]; B.k=q
for i in range(6):
    piece('church%d'%i,900,LAND,[OB['Church_%d'%i]]); CH.append((i,OB['Church_%d'%i])); gables(out[-1],OB['Church_%d'%i],i); piece('tower%d'%i,900,LAND,[OB['Watch_Tower_%d'%i]]); hide+=under(OB['Church_%d'%i],10,22)+under(OB['Watch_Tower_%d'%i],8,9)
piece('pier',400,LAND,[OB['Evacuation_Pier']],1,1.4)
for i in range(3): piece('boat%d'%i,300,LAND,[OB['Evacuation_Boat_%d'%i]],1,3.05)
for o in IN['06 Canal and bridges']:
    if o.name.startswith('Stone_Bridge'): piece(o.name,900,LAND,[o])
YX,YY=124.27,275.82; near=lambda o:math.hypot(o.location[0]-YX,o.location[1]-YY)<1.5; y=[o for c in('03 Houses','04 Inside the houses','12 BEFORE the fall') for o in IN[c] if o.type=='MESH' and near(o)]; print('home:',[o.name for o in y])
HD=4.0                                                   # the game's ground has no holes, so the cellar stands on it, and the house one floor higher on a base of stone, with steps up to its door
HB,HC,IB,IC=Piece(),[],Piece(),[]; HB.k=IB.k=0; ki=Kit(IB,IC,np.random.default_rng(21),(YX,YY,0)); house(Kit(HB,HC,np.random.default_rng(20),(YX,YY,0)),ki,0,5,True); out.append([HB,HC,400,LAND,'home']); out.append([IB,IC,70,LAND,'home in']); LAMP['home']=ki.lamps
piece('garden',200,LAND,[OB[n] for n in OB if n.startswith('Yeager_') and 'Basement' not in n and 'House' not in n and 'Tree' not in n and 'Bush' not in n],0)
hide+=[i for i in range(len(GH)) if abs(GH[i,0]-YX)<15.5 and abs(GH[i,1]-YY)<17]
SQ=[]                                                    # a house stood right before the door of four churches: a small square there
for i,o in CH:
    r_=o.rotation_euler[2]; c,s_=math.cos(r_),math.sin(r_)
    for j,(x,yy) in enumerate(GH):
        lx,ly=(x-o.location[0])*c+(yy-o.location[1])*s_,-(x-o.location[0])*s_+(yy-o.location[1])*c
        if abs(lx)<7 and -33<ly<-23: hide.append(j); SQ.append((o,ly))
# houses to walk into
fl={}
for o in IN['04 Inside the houses']: fl.setdefault(o.name.split('_floor')[0],[]).append(o)
hs=[(n,OB[n].location[0],OB[n].location[1]) for n in sorted(fl) if n in OB and OB[n].name in bpy.data.collections['03 Houses'].all_objects]; ch=[]
for n,x,yy in sorted(hs,key=lambda h:(min(abs(h[1])//14,3),h[2])):
    i=int(np.argmin(((GH-[x,yy])**2).sum(1)))
    if np.hypot(*(GH[i]-[x,yy]))>1.2 or i in hide or any(math.hypot(x-a,yy-b)<(52 if abs(x)<30 else 85) for _,a,b in ch): continue
    ch.append((n,x,yy)); hide.append(i)
    if len(ch)>=14: break
# the new ones: three plans, each one shape that stands in several places
HOME=[]; GW=[(int(M[k]['name'][6:8]),w) for p,w,k,*_ in I if '/Houses/' in p]
def room_for(x,y,dx,dy): return min([t for t in((GH-[x,y])@[dx,dy]) [np.abs((GH-[x,y])@[-dy,dx])<9] if t>4] or [60.])
use={}
for n,x,yy in ch:
    i=int(np.argmin(((GH-[x,yy])**2).sum(1))); t,w=GW[i]; d=np.array([w[0,2],w[2,2]]); d/=np.linalg.norm(d); t={4:1,13:2}.get(t,t); 
    if room_for(x,yy,*-d)<room_for(x,yy,*d): d=-d       # d: to the back of the house, the door looks to the wider side
    t=9 if t>=9 else 1 if t in(1,) else 2 if t in(2,7) else 3; v=use.get(t,0)%2; use[t]=use.get(t,0)+1; HOME.append((t,v,x,yy,math.atan2(-d[0],d[1])))
print('houses',HOME)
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
FT={2:(9.8,16.2),7:(9.8,20.4),1:(9.8,20.6),9:(9.4,12.6),10:(9.4,12.6),11:(9.4,12.6),12:(9.4,12.6),4:(12.6,36.),13:(6.4,6.4)}; LOST={}; R_=dict(Lamp=.1,Cart=.9,Stall_red=1.2,Stall_green=1.2,Stall_blue=1.2,Well=1.5,Ladder=.0,Planter=.2,Bench=.2,Fence=.1,Trough=.4,Barrels=.35,Crates=.4,Woodpile=.5)
FP=[(w[0,3],w[2,3],*(q/2 for q in FT.get(t,(9.8,16.))),*(np.array([w[0,2],w[2,2]])/np.hypot(w[0,2],w[2,2]))) for t,w in GW]
def in_house(x,y,m): return any(abs((x-a)*dy-(y-b)*dx)<hx+m and abs((x-a)*dx+(y-b)*dy)<hy+m for a,b,hx,hy,dx,dy in FP if abs(x-a)<24 and abs(y-b)<24)
small=('Lamp','Bench','Planter','Trough','Ladder'); cut={'Woodpile':2}
for o in IN['09 Props']:
    n=o.name.rsplit('_',1)[0]; x,yy=o.location[:2]
    if n.startswith('Washing') or any(abs((x-hx)*math.cos(ha)+(yy-hy)*math.sin(ha))<4 and -TYPES[ht][1]/2-4.<-(x-hx)*math.sin(ha)+(yy-hy)*math.cos(ha)<-TYPES[ht][1]/2+1 for ht,_,hx,hy,ha in HOME) or abs(x-YX+1.8)<3 and -18<yy-YY<-7: continue
    if n!='Boat' and in_house(x,yy,R_.get(n,.6)): LOST[n]=LOST.get(n,0)+1; continue
    def make(B,C,o=o,n=n):
        B.k=0; PROPS[n](Kit(B,C,np.random.default_rng(3)))
    inst(bucket('props',x,yy,56,150),n,make,x,yy,o.location[2]+(3.05 if n=='Boat' else 0),o.rotation_euler[2],1.)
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
T0=time.time(); SUN=Vector((-.112,-.133,.985)).normalized()
r_=np.random.default_rng(3); RAY=[]
for i in range(14): u=(i+.5)/14; w=i*2.399963; RAY.append((math.sqrt(1-u)*0+math.sqrt(u)*math.cos(w),math.sqrt(u)*math.sin(w),math.sqrt(1-u)))
def light(P,tree,indoor=False,far=9.,lamps=()):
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
                if indoor:
                    g=0.
                    for q,s_ in lamps:
                        w=np.asarray(q)-p; e=float(np.linalg.norm(w)); f_=float(N@w)/max(e,.05)
                        if e<9 and f_>-.2 and (e<.45 or tree.ray_cast(o,Vector(w/e),e-.4)[3] is None): g+=s_*(.3+.7*max(f_,0))/(1+e*e*.22)
                    v=max(v,.50+.22*see+.05*N[0]+.04*N[1]-.05*(N[2]<-.5)); v=min(1.15,v+.42*min(g,1.2))
                memo[key]=v
            L[f*3+k]=memo[key]
    return L
def bvh(ps): v=np.concatenate([np.asarray(p,float) for p in ps]); return BVHTree.FromPolygons(v.tolist(),[(i,i+1,i+2) for i in range(0,len(v),3)],epsilon=0.)
hide=sorted(set(hide))
def planes(d): r=d.T.astype('<i2').tobytes(); return r[0::2]+r[1::2]
def turn(p): return np.asarray(p,float)[:,[0,2,1]].reshape(-1,3,3)[:,::-1].reshape(-1,3) if len(p) else np.zeros((0,3))
NM=[]; shapes=[]; pieces=[]; insts=[]; body=[]; stat={}; pre=[]
def store(B,C,L):
    p=turn(B.p); c=turn(C); u=np.asarray(B.u).reshape(-1,3,2)[:,::-1].reshape(-1,2); ce=np.round((p.min(0)+p.max(0))/2); sc=min(2.**math.floor(math.log2(32000/max(np.abs(p-ce).max(),np.abs(c-ce).max() if len(c) else 0,1))),1024.); assert max(len(p),len(c))<65000,(len(p),len(c))
    L=L.reshape(-1,3)[:,::-1].ravel(); shapes.append(struct.pack('<4f2i',*ce,sc,len(p),len(c))); body.append(planes(np.c_[np.round((p-ce)*sc),np.round(u*32767)])+np.uint8(np.clip(L/1.2,0,1)*255).tobytes()+(planes(np.round((c-ce)*sc)) if len(c) else b'')); pre.append((p,u,c,L)); return len(shapes)-1,ce
def note(n,a,b,q=1): k=n.split(' ')[0].rstrip('0123456789_'); t=stat.setdefault(k,[0,0,0]); t[0]+=q;t[1]+=a;t[2]+=b
by={}
for B,C,far,fg,n in out: by.setdefault(n.replace(' up','').replace(' in',''),[]).append(B.p)
TR={}
for B,C,far,fg,n in out:
    if not B.p: print('empty',n); continue
    g=n.replace(' up','').replace(' in',''); TR.setdefault(g,bvh([p for p in by[g] if p])); LL=light(B.p,TR[g],n.endswith(' in'),14. if g=='hq' or 'Gate' in g else 6.,LAMP.get(g,()))
    for a in range(0,len(B.p),60000): Q=Piece(); Q.p=B.p[a:a+60000]; Q.u=B.u[a:a+60000]; i,ce=store(Q,C if a==0 else [],LL[a:a+60000]); NM.append((far,fg,len(insts),1,n)); pieces.append((*ce,far,fg,len(insts),1)); insts.append((i,0,0,0,0,1))
    note(n,len(B.p)//3,len(C)//3)
GROUP=[]                                                 # houses and churches from the inside: a shape once, placed many times
for t,v in sorted({h[:2] for h in HOME}):
    hb,hc,ib,ic=Piece(),[],Piece(),[]; hb.k=ib.k=0; ki=Kit(ib,ic,np.random.default_rng(t*10+v+50)); house(Kit(hb,hc,np.random.default_rng(t*10+v)),ki,t,t*10+v); T_=bvh([hb.p,ib.p]); GROUP.append(([(x,y,0.,a) for a_,b_,x,y,a in HOME if (a_,b_)==(t,v)],[(hb,hc,light(hb.p,T_,False,6.),260,'house'),(ib,ic,light(ib.p,T_,True,6.,ki.lamps),48,'house in')]))
B=Piece(); B.k=0; C=[]; k_=Kit(B,C,np.random.default_rng(4)); church_inside(k_); church_more(k_); GROUP.append(([(*at(o,.312),o.rotation_euler[2]) for i,o in CH],[(B,C,light(B.p,bvh([B.p]),True,6.,k_.lamps),90,'church in')]))
for places,parts in GROUP:
    for B,C,LL,far,n in parts:
        for a in range(0,len(B.p),60000):
            Q=Piece(); Q.p=B.p[a:a+60000]; Q.u=B.u[a:a+60000]; i,ce=store(Q,C if a==0 else [],LL[a:a+60000])
            for x,y,z,w in places: NM.append((far,LAND,len(insts),1,n)); pieces.append((x,z+6.,y,far,LAND,len(insts),1)); insts.append((i,x,z,y,w,1))
        note(n,len(B.p)//3*len(places),len(C)//3*len(places),len(places))
FILL=[]                                                  # gas and blades: before and in every church, in the headquarters, and where you arrive on the gate
def gas(x,y,z,a): FILL.append((x,z,y,a)); inst(bucket('fill',x,y,56,220),'refill',lambda B,C:(setattr(B,'k',0),refill(Kit(B,C,np.random.default_rng(3)))),x,y,z,a)
def local(o,x,y,z,a): r_=o.rotation_euler[2]; c,s_=math.cos(r_),math.sin(r_); gas(o.location[0]+x*c-y*s_,o.location[1]+x*s_+y*c,o.location[2]+z,r_+a)
for i,o in CH: local(o,-3.35,-22.4,.02,0.); local(o,5.35,-12.3,.312,math.pi)
local(OB['Garrison_Headquarters'],5.2,-20.9,.33,math.pi); local(OB['Garrison_Headquarters'],-6.,-24.6,.02,0.); local(OB['Outer_Gate'],-9.,3.,91.2,0.)
for o,ly in SQ:
    r_=o.rotation_euler[2]; c,s_=math.cos(r_),math.sin(r_)
    def put_(n,x,y,a): inst(bucket('props',o.location[0]+x*c-y*s_,o.location[1]+x*s_+y*c,56,150),n,lambda B,C,n=n:(setattr(B,'k',0),PROPS[n](Kit(B,C,np.random.default_rng(3)))),o.location[0]+x*c-y*s_,o.location[1]+x*s_+y*c,0.,r_+a)
    put_('Well',0.,ly-.5,.3); [put_('Bench',s1*4.2,ly,s1*math.pi/2*-1) for s1 in(-1,1)]; [put_('Planter',s1*6.6,ly+.5,math.pi/2) for s1 in(-1,1)]; [put_('Lamp',s1*4.3,ly-4.6,0.) for s1 in(-1,1)]
print('refills',[(round(f[0],1),round(f[2],1),in_house(f[0],f[2],.6) and not any(math.hypot(f[0]-GH[i][0],f[2]-GH[i][1])<16 for i in hide)) for f in FILL])
print('in houses',LOST); print('light',time.time()-T0)
lb=[store(B,C,light(B.p,bvh([B.p]),False,2.5)*1.0)[0] for B,C in SH]
for k in sorted(CC):
    b=CC[k]; q=np.array([t[1:4] for t in b[1]]); c=(q.min(0)+q.max(0))/2; vn=sum(len(SH[t[0]][0].p) for t in b[1]); assert vn<65000,(k,vn); NM.append((b[2],b[3],len(insts),len(b[1]),k[0])); pieces.append((c[0],c[2],c[1],b[2],b[3],len(insts),len(b[1])))
    for t in b[1]: insts.append((lb[t[0]],t[1],t[3],t[2],t[4],t[5]))
    note(b[4],vn//3,sum(len(SH[t[0]][1]) for t in b[1])//3)
r=struct.pack('<4i',len(hide),len(shapes),len(pieces),len(insts))+b''.join(struct.pack('<2f',*GH[i]) for i in hide)+b''.join(shapes)+b''.join(struct.pack('<4f3i',*p) for p in pieces)+b''.join(struct.pack('<i5f',*i) for i in insts)+b''.join(body)+struct.pack('<i',len(FILL))+b''.join(struct.pack('<4f',*f) for f in FILL)
z=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+z.compress(r)+z.flush(); open(OUT+'/town_map.pak','wb').write(k+b'\0'*(-len(k)%4)); cv2.imwrite(OUT+'/town_sheet.png',np.uint8(np.clip(sheet,0,1)*255))
print('shapes',len(shapes),'pieces',len(pieces),'things',len(insts),'triangles',sum(t[1] for t in stat.values()),'KB',len(k)//1024,'raw',len(r)//1024,'hidden houses',len(hide),'walk in',len(ch)); print(stat); print([(n,round(x),round(y)) for n,x,y in ch])
pickle.dump((pre,pieces,insts,[tuple(GH[i]) for i in hide]),open(OUT+'/town_map.pkl','wb'))

pickle.dump(NM,open(OUT+'/names.pkl','wb'))
