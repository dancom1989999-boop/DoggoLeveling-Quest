# The monsters of Deep Caverns: the Pale One, which crawls after you, and the Angler, which hangs from the ceiling with a lantern that is none. Shapes are fields, cut into sides.
#   python3 creeps.py <out file creeps.bin>        "DGC1": parts one after the other, colours are numbers on a strip, the same for both versions of the mod
import numpy as np,struct,sys,math,bpy
from skimage.measure import marching_cubes
V=lambda *a:np.array(a,float); rg=np.random.default_rng(13)
def cap(P,a,b,r0,r1):                                       # a bone with flesh: thick r0 at a, r1 at b
    a,b=V(*a),V(*b); e=b-a; u=np.clip(((P-a)@e)/(e@e),0,1); return np.linalg.norm(P-a-u[:,None]*e,axis=1)-(r0+(r1-r0)*u)
def ell(P,c,r): q=(P-V(*c))/V(*r); k=np.linalg.norm(q,axis=1); return (k-1)*min(r)
def su(a,b,k): h=np.clip(.5+.5*(b-a)/k,0,1); return b+(a-b)*h-k*h*(1-h)
def sub(a,b,k): h=np.clip(.5-.5*(a+b)/k,0,1); return a+(-b-a)*h+k*h*(1-h)
def nz(P,f,s): r=np.random.default_rng(s); o=0
def wob(P,f,s):
    r=np.random.default_rng(s); o=np.zeros(len(P))
    for _ in range(5): d=r.normal(size=3); d/=np.linalg.norm(d); o+=np.sin(P@d*f*r.uniform(.7,1.4)+r.uniform(0,6))
    return o/5
# colours: 0-23 skin from the deepest fold to the lightest, 24-31 raw flesh, 32-35 teeth and claws, 36 black, 37-44 the flesh of the angler, 45 iron, 46 lamp, 47 wet black red
def mix(a,b,t): return tuple(int(round(x+(y-x)*t)) for x,y in zip(a,b))
COL=[mix((26,20,24),(196,188,176),(i/23)**1.1) for i in range(24)]+[mix((42,6,8),(138,30,28),i/7) for i in range(8)]+[mix((96,80,58),(214,200,164),i/3) for i in range(4)]+[(6,5,7)]+[mix((24,10,16),(132,78,84),i/7) for i in range(8)]+[(44,40,38),(255,196,96),(54,4,8)]
PARTS=[]
MOST=dict(body=2000,head=1700,jaw=850,arm=320,fore=950,thigh=320,shin=640,sac=3200,lip=620,lamp=420,tongue=110)
def fewer(v,t,most):                                        # the sides that matter stay
    m=bpy.data.meshes.new('m'); m.from_pydata(v.tolist(),[],t.tolist()); o=bpy.data.objects.new('o',m); bpy.context.scene.collection.objects.link(o); d=o.modifiers.new('d','DECIMATE'); d.ratio=min(1,most/len(t)); d.use_collapse_triangulate=True; e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); v=np.array([x.co for x in e.vertices]); t=np.array([x.vertices for x in e.loop_triangles]); bpy.data.objects.remove(o); return v,t
def part(name,f,lo,hi,n,paint,keep=.0):
    lo,hi=V(*lo),V(*hi); st=(hi-lo).max()/n; N=np.ceil((hi-lo)/st).astype(int)+1; g=np.stack(np.meshgrid(*[lo[i]+np.arange(N[i])*st for i in range(3)],indexing='ij'),-1).reshape(-1,3); d=f(g).reshape(N); v,t,_,_=marching_cubes(np.pad(d,1,constant_values=1.),0.); v=(v-1)*st+lo
    # fewer corners: those that lie close together become one
    q=np.round(v/(st*.62)).astype(int); u,i=np.unique(q,axis=0,return_inverse=True); i=i.ravel(); w=np.zeros((len(u),3)); np.add.at(w,i,v); v=w/np.bincount(i)[:,None]; t=i[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
    v,t=fewer(v,t,MOST[name])
    e=st*.4; n_=np.stack([f(v+e*a)-f(v-e*a) for a in np.eye(3)],1); n_/=np.maximum(np.linalg.norm(n_,axis=1),1e-9)[:,None]; fn=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]])
    if (fn*n_[t].mean(1)).sum()<0: t=t[:,::-1]
    ao=np.zeros(len(v))
    for k,D in enumerate((.03,.08,.16)): ao+=np.clip(f(v+n_*D)/D,0,1)/3
    PARTS.append((name,v,n_,paint(v,n_,ao),t)); print('%-8s corners %5d sides %5d'%(name,len(v),len(t)))
def skin(v,n,ao,low=0.):                                   # thin and wet: dark in every fold, with veins and bruises
    w=np.abs(wob(v,31.,41)+.6*wob(v,67.,42)); vein=np.clip(1-w/.07,0,1)*.20; bruise=np.clip(wob(v,9.,43)-.10,0,1)*.9
    k=np.clip(ao,0,1)**2.0*.95+.03+wob(v,26.,5)*.10+n[:,1]*.07-low-vein-bruise; return np.clip(k*23,0,23).round().astype(int)
def chest(v,n,ao):                                         # the skin lies between the ribs
    c=skin(v,n,ao).astype(float); on=(v[:,2]>-.10)&(v[:,2]<.66)&(v[:,1]<.17)&(v[:,1]>-.15); z=v[:,2]+(.19-v[:,1])*.30; c[on]-=5.5*(1-np.cos((z[on]-.60)/.085*2*math.pi))/2; return np.clip(c,0,23).round().astype(int)
# ---- the Pale One. It looks along z, y is up, it goes on all fours. Metres before it is made bigger in the game ----
def body(P):
    Q=P*V(1,1,1); ax=abs(P[:,0]); M=np.stack([ax,P[:,1],P[:,2]],1)
    spine=[(0,.00,-.66),(0,.10,-.38),(0,.17,-.05),(0,.16,.30),(0,.10,.62)]; d=cap(P,spine[0],spine[1],.13,.095)
    for a,b,r0,r1 in zip(spine[1:-1],spine[2:],(.095,.13,.17),(.13,.17,.16)): d=su(d,cap(P,a,b,r0,r1),.07)
    d=su(d,ell(M,(.07,.02,.36),(.17,.19,.36)),.06); d=sub(d,ell(P,(0,-.20,-.10),(.17,.17,.34)),.08)      # the chest, and a belly that is not there
    for i in range(8):                                     # ribs
        z=.60-i*.085; d=su(d,np.minimum(cap(M,(.03,.19-i*.004,z),(.215-i*.008,.05,z-.05),.016,.018),cap(M,(.215-i*.008,.05,z-.05),(.12,-.13+i*.012,z-.11),.018,.011)),.020)
    for i in range(13): z=.66-i*.105; y=np.interp(z,[-.66,-.38,-.05,.30,.62],[.0,.10,.17,.16,.10]); r=np.interp(z,[-.66,-.38,-.05,.30,.62],[.13,.095,.13,.17,.16]); d=su(d,cap(P,(0,y+r-.02,z),(0,y+r+.055+.02*math.sin(i),z-.05),.030,.008),.028)      # the spine stands out
    d=su(d,cap(M,(.06,.14,.58),(.33,.07,.62),.085,.085),.07); d=su(d,cap(M,(.04,.0,-.62),(.20,-.01,-.62),.10,.085),.06); d=su(d,cap(P,(0,.10,.62),(0,.13,.90),.085,.060),.06)
    return d+wob(P,38.,3)*.0035
part('body',body,(-.46,-.30,-.84),(.46,.42,1.0),88,chest)
def head(P):                                               # its joint is the neck. A long skull without eyes, split from the brow to the chin
    ax=abs(P[:,0]); M=np.stack([ax,P[:,1],P[:,2]],1); d=ell(P,(0,.06,.16),(.135,.155,.25)); d=su(d,cap(P,(0,0,-.05),(0,.03,.08),.07,.09),.06); d=su(d,cap(P,(0,.09,-.04),(0,.15,.18),.07,.10),.05)
    d=sub(d,ell(M,(.078,.085,.335),(.045,.036,.06)),.035)                     # where eyes should be: dents with skin over them
    d=su(d,cap(M,(.085,.0,.16),(.10,.03,.26),.03,.024),.03)                    # cheek bones
    d=sub(d,ell(P,(0,-.03,.37),(.052,.155,.20)),.02); return d+wob(P,46.,8)*.0025
part('head',head,(-.22,-.20,-.16),(.22,.30,.46),64,lambda v,n,ao: np.where((abs(v[:,0])<.050)&(v[:,2]>.13)&(v[:,1]<.13),24+np.clip((ao*7),0,7).astype(int),skin(v,n,ao,.02)))
def jaw(P):                                                # one half of the mouth, it opens to the side. Joint: behind the cheek
    d=cap(P,(0,.0,0),(.018,-.045,.15),.045,.050); d=su(d,cap(P,(.018,-.045,.15),(-.045,-.06,.27),.050,.022),.04); d=su(d,cap(P,(.018,.05,.11),(-.035,.07,.25),.036,.016),.05); d=su(d,cap(P,(.02,-.14,.09),(-.045,-.15,.21),.036,.018),.05)
    for i in range(9): y=.085-i*.030; z=.245-abs(i-4)*.011; d=np.minimum(d,cap(P,(-.020,y,z),(-.092-.012*(i%2),y-.012,z+.030),.0115,.002))
    return d
def jpaint(v,n,ao): t=v[:,0]<-.034; i=(v[:,0]<-.005)&~t; return np.where(t,32+np.clip(ao*3.9,0,3).astype(int),np.where(i,24+np.clip(ao*7,0,7).astype(int),skin(v,n,ao,.04)))
part('jaw',jaw,(-.13,-.20,-.07),(.09,.14,.32),58,jpaint)
def limb(P,L,r,knob): return su(su(cap(P,(0,0,0),(.0,-L*.35,.02),r*1.15,r),cap(P,(.0,-L*.35,.02),(0,-L,0),r,r*.62),.05),ell(P,(0,-L,0),(knob,knob,knob)),.03)+wob(P,40.,int(L*100))*.003
part('arm',lambda P: su(limb(P,.95,.070,.062),cap(P,(0,.04,-.01),(0,-.14,-.02),.088,.05),.05),(-.14,-1.06,-.14),(.14,.14,.14),92,lambda v,n,ao: skin(v,n,ao,.02))
def fore(P):                                               # the lower arm and a hand with four fingers that are far too long. The palm is at -.80
    d=limb(P,.78,.050,.050); d=su(d,cap(P,(0,-.76,0),(0,-.86,.05),.050,.050),.03)
    for i,(x,l) in enumerate(((-.066,.34),(-.024,.42),(.024,.40),(.066,.32))):
        a=(x,-.86,.05); m=(x*1.9,-.845,.05+l*.45); e=(x*2.6,-1.0,.05+l*.86); f=(x*2.75,-1.045,.05+l*1.04); d=su(d,np.minimum(cap(P,a,m,.020,.019),np.minimum(cap(P,m,e,.019,.012),cap(P,e,f,.0125,.002))),.016); d=su(d,ell(P,m,(.024,.024,.024)),.01)
    return su(d,np.minimum(cap(P,(.05,-.80,.0),(.14,-.93,-.02),.022,.015),cap(P,(.14,-.93,-.02),(.15,-1.045,.05),.013,.002)),.016)
part('fore',fore,(-.24,-1.07,-.12),(.24,.08,.52),104,lambda v,n,ao: np.where(v[:,1]<-.985,32+np.clip(ao*3,0,2).astype(int),skin(v,n,ao,.03+np.clip(-v[:,1]-.6,0,.4)*.7)))
part('thigh',lambda P: su(limb(P,.80,.082,.068),cap(P,(0,.03,0),(0,-.25,-.02),.10,.07),.05),(-.15,-.92,-.15),(.15,.15,.15),80,lambda v,n,ao: skin(v,n,ao,.02))
def shin(P):
    d=limb(P,.72,.055,.045); d=su(d,cap(P,(0,-.72,0),(0,-.90,.10),.042,.036),.03)
    for x,l in((-.055,.22),(0,.27),(.055,.21)): d=su(d,np.minimum(cap(P,(x*.5,-.88,.09),(x*1.7,-.90,.10+l*.6),.026,.017),cap(P,(x*1.7,-.90,.10+l*.6),(x*2.1,-.97,.10+l),.015,.002)),.02)
    return d
part('shin',shin,(-.18,-1.0,-.12),(.18,.08,.44),90,lambda v,n,ao: np.where(v[:,1]<-.935,32,skin(v,n,ao,.03+np.clip(-v[:,1]-.6,0,.4)*.6)))
# ---- the Angler. The sac sticks to the ceiling (its joint), the mouth looks down; five lips with teeth; the lantern hangs on its tongue ----
def sac(P):
    R=np.hypot(P[:,0],P[:,2]); a=np.arctan2(P[:,2],P[:,0]); d=ell(P,(0,-.42,0),(.92,.66,.92)); d=su(d,ell(P,(0,.02,0),(1.25,.20,1.25)),.25)
    for i in range(7): w=i*.8976+.2; c,s=math.cos(w),math.sin(w); d=su(d,np.minimum(cap(P,(c*.7,-.12,s*.7),(c*1.5,.02,s*1.5),.13,.07),cap(P,(c*1.5,.02,s*1.5),(c*2.15,.06,s*2.15+.1),.07,.015)),.10)      # roots that hold it
    d=sub(d,ell(P,(0,-1.06,0),(.50,.62,.50)),.08)
    for k in range(3): y=-.62-k*.14; rr=.47-k*.02+.03*(k==0); th=np.round(a/(2*math.pi/16)+k*.5)-k*.5; w=th*(2*math.pi/16); d=np.minimum(d,cap(np.stack([np.cos(-w)*P[:,0]-np.sin(-w)*P[:,2],P[:,1],np.sin(-w)*P[:,0]+np.cos(-w)*P[:,2]],1),(rr+.03,y,0),(rr-.17,y-.05,0),.035,.004))
    return d+wob(P,14.,21)*.022+wob(P,40.,22)*.006
def apaint(v,n,ao): R=np.hypot(v[:,0],v[:,2]); inn=(R<.53)&(v[:,1]<-.42); tooth=inn&(R<.42)&(v[:,1]<-.55)&(v[:,1]>-1.02); return np.where(tooth,32+np.clip(ao*3.9,0,3).astype(int),np.where(inn,24+np.clip(ao*6,0,7).astype(int),37+np.clip(ao**1.2*7.5+wob(v,11.,9),0,7).astype(int)))
part('sac',sac,(-2.3,-1.2,-2.3),(2.3,.30,2.3),118,apaint)
def lip(P):                                                # joint: at the rim of the mouth; it points down and a little inwards, z is outside
    d=cap(P,(0,.05,0),(0,-.45,.06),.17,.13); d=su(d,cap(P,(0,-.45,.06),(0,-.92,-.12),.13,.03),.08); d=np.maximum(d,-(P[:,2]+.13+.02*wob(P,9,3)))
    for i in range(5):
        for s in(-1,1): y=-.18-i*.15; x=s*(.115-.014*i); d=np.minimum(d,cap(P,(x,y,-.04),(x*.75,y-.05,-.22),.020,.003))
    return d+wob(P,20.,31)*.010
part('lip',lip,(-.28,-1.0,-.30),(.28,.26,.28),64,lambda v,n,ao: np.where(v[:,2]<-.145,32+np.clip(ao*3.9,0,3).astype(int),np.where(n[:,2]<-.35,24+np.clip(ao*7,0,7).astype(int),37+np.clip(ao**1.2*7.5,0,7).astype(int))))
def lamp(P):
    b=lambda c,h: (lambda q: np.maximum(np.maximum(q[:,0],q[:,1]),q[:,2]))(abs(P-V(*c))-V(*h)); d=np.minimum(b((0,-.30,0),(.20,.03,.20)),b((0,.30,0),(.22,.04,.22)))
    for x in(-.17,.17):
        for z in(-.17,.17): d=np.minimum(d,b((x,0,z),(.024,.31,.024)))
    return np.minimum(d,ell(P,(0,-.05,0),(.10,.21,.10)))
part('lamp',lamp,(-.26,-.38,-.26),(.26,.38,.26),46,lambda v,n,ao: np.where((np.hypot(v[:,0],v[:,2])<.125)&(abs(v[:,1])<.27),46,45))
part('tongue',lambda P: cap(P,(0,0,0),(0,-1.,0),.045,.030)+wob(P*V(1,1,1),30.,4)*.006,(-.09,-1.06,-.09),(.09,.06,.09),44,lambda v,n,ao: 24+np.clip(2+ao*3+wob(v,30.,2)*2,0,7).astype(int))
o=struct.pack('<4sii',b'DGC1',len(PARTS),len(COL))+b''.join(bytes(c) for c in COL)
for nm,v,n,c,t in PARTS:
    k=float(abs(v).max()); o+=struct.pack('<fii',k,len(v),len(t)*3)+np.round(v/k*32767).astype('<i2').tobytes()+np.round(n*127).astype('i1').tobytes()+c.astype('u1').tobytes()+t.astype('<u2').tobytes()
open(sys.argv[1],'wb').write(o); print(len(o),'bytes,',sum(len(p[4]) for p in PARTS),'sides')
