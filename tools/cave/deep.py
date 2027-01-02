# Deep Caverns from 2.0 on: the caves of caves.py are the top of it, and below them lie five more levels, down to 450 metres: halls, a second shaft, wells, and a maze of tunnels.
#   python3 deep.py <cave.pkl> <folder of Columns1.npy, Columns2.npy> <work folder> <work folder of caves.py>     then deepmesh.py and deeppack.py with the same four
# What is laid out here is made by throwing dice until it fits (always the same dice): no tunnel comes near another one except where they meet. The old caves are not touched,
# but for the places where a way down begins. y goes below zero: the game's own ground there is switched off (Cave.cs, cave.inc).
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
BASE=sys.argv[4]; sys.argv=sys.argv[:4]
import caves; from caves import *
from scipy import ndimage as nd
ADD=196; LO2=LO-V(0,ADD*STEP,0); N2=N+np.array([0,ADD,0])      # the same squares as the old ones, and more of them below
rd=np.random.default_rng(20)
# ---- halls: name, x, z, floor, how wide in x and z, how high, colour, what it is ----
DEEPH=[('Long Gallery',-150,120,-95.,150,31,46,'ice','long'),('The Drum',262,70,-102.,50,50,78,'green','round'),('Column Forest',110,610,-90.,96,78,38,'violet','columns'),
('Twin Halls',-330,520,-180.,62,56,58,'rose','twin'),('The Canyon',345,385,-198.,31,165,96,'ice','long'),('Low Lake',-60,-190,-178.,112,68,36,'teal','lake'),
('Cathedral',-425,110,-272.,66,58,92,'violet','round'),('The Hive',140,180,-264.,86,86,58,'amber','columns'),('The Ring',70,700,-262.,96,96,46,'green','ring'),
('Great Void',-120,360,-364.,135,100,104,'blue','round'),('The Steps',405,-50,-352.,64,82,70,'rose','steps'),('Little Dome',445,655,-348.,42,42,42,'ice','round'),
('The Bottom',150,500,-450.,150,112,82,'teal','lake'),('Blind Hall',-345,150,-446.,82,66,52,'blue','columns'),('Lost Hall',-40,-150,-442.,58,48,60,'violet','round')]
LOWEST=-452.                                              # no way lies lower than this. The sixth level, at the end, goes further down
LEVEL=[-90.,-178.,-264.,-352.,-440.]; lev=lambda f: int(np.argmin([abs(f-l) for l in LEVEL]))
SHAFT2=(-478.,-196.,28.,-96.,-446.)                       # x, z, how wide, from the top to the floor
DPONDS=[(-85,-200,52,34,-176.2),(185,520,62,44,-448.2),(-100,345,34,26,-362.4)]
def hallbox(h): return V(h[1],h[3]+h[6]*.45,h[2]),V(h[4]+(70 if h[8]=='twin' else 0),h[6]*.62,h[5]+(20 if h[8]=='twin' else 0))
def far_hall(q,h):                                         # about how far from the rock of a hall, for finding ways
    c,r=hallbox(h); d=q-c; k=np.sqrt(((d/r)**2).sum(1)); return (k-1)*np.linalg.norm(d,axis=1)/np.maximum(k,1e-6)*.8
OLDG=np.load(BASE+'/G.npy').astype(np.float32); old_air=nd.distance_transform_edt(OLDG>=0)*STEP      # how far to the next old cave
def far_old(q):
    g=(q-LO)/STEP; o=nd.map_coordinates(old_air,np.maximum(g,0).T,order=1,mode='nearest'); return o+np.maximum(0,LO[1]-q[:,1])
WAY=[]                                                     # every new way: dict(p: places each 2 m, r: how wide, ends: which places it may come close to others, fl, tall, kind)
def near_ends(q,ends,far=66.): 
    k=np.zeros(len(q),bool)
    for e in ends: k|=np.linalg.norm(q-e,axis=1)<far
    return k
def clear(q,r,ends,own,fl,gap=15.):
    k=~near_ends(q,ends,r+34.)
    if (abs(q[:,0])>570-r).any() or (q[:,2]<-338+r).any() or (q[:,2]>882-r).any() or (q[:,1]<LOWEST).any(): return False
    far=~near_ends(q,ends,40.)
    for h in DEEPH:
        d=far_hall(q,h); 
        if h[0] in own: 
            continue
        if (d[k|True]<r+13).any(): return False
    x,z,R,a,b=SHAFT2
    if 'shaft' not in own and ((np.hypot(q[:,0]-x,q[:,2]-z)<R+r+14)&(q[:,1]<a+20)).any(): return False
    top=far_old(q+V(0,5,0)); m=k if 'old' in own else np.ones(len(q),bool)
    if (top[m]<r+11).any(): return False
    for w in WAY:
        lim=r+w['r']+gap; 
        if (w['lo']-lim>q.max(0)).any() or (w['hi']+lim<q.min(0)).any(): continue
        d,_=w['tree'].query(q); sh=[e for e in ends if any(np.linalg.norm(e-f)<3 for f in w['ends'])]; m=np.ones(len(q),bool)
        if sh: m=~near_ends(q,sh,(r+w['r'])*1.9+18)
        if (d[m]<lim).any(): return False
    # not through itself
    s=np.arange(len(q))*2.; i=np.arange(0,len(q),4); D=np.linalg.norm(q[i][:,None]-q[i][None],axis=2); S=abs(s[i][:,None]-s[i][None])
    if ((D<2*r+gap)&(S>6*r)&(S<s[-1]-(0 if len(ends)>1 else 120))).any(): return False
    return True
def add(p,r,ends,fl=1,tall=1.,kind='way',name=''):
    w=dict(p=p,r=r,ends=[np.array(e,float) for e in ends],fl=fl,tall=tall,kind=kind,name=name,tree=cKDTree(p),lo=p.min(0),hi=p.max(0),seed=int(rd.integers(1000)),len=np.linalg.norm(np.diff(p,axis=0),axis=1).sum()); WAY.append(w); return w
def bend(a,b,wild,da=None,db=None,lift=7.):
    L=np.linalg.norm((b-a)[[0,2]]); n=max(1,int(L/rd.uniform(60,95))); t=np.linspace(0,1,n+2); d=(b-a)/max(np.linalg.norm(b-a),1e-6); s=V(-d[2],0,d[0]); s/=max(np.linalg.norm(s),1e-6); c=a+(b-a)*t[:,None]; sg=rd.choice([-1,1])
    for i in range(1,n+1): sg=-sg if rd.random()<.7 else sg; c[i]+=s*sg*rd.uniform(.25,1)*wild*L/(n+1)+V(0,rd.uniform(-lift,lift),0)
    if da is not None: c=np.insert(c,1,a+da*34,0)
    if db is not None: c=np.insert(c,len(c)-1,b+db*34,0)
    k=np.r_[0,np.cumsum(np.maximum(np.linalg.norm(np.diff(c,axis=0),axis=1),1e-3))]; f=CubicSpline(k,c); u=np.linspace(0,k[-1],int(k[-1]*.9)+4); q=f(u); q[:,1]=np.interp(u,k,c[:,1]); q[:,1]=nd.gaussian_filter1d(q[:,1],14,mode='nearest')+0; w=np.clip(np.minimum(u,u[-1]-u)/30,0,1); q[:,1]=q[:,1]*w+np.where(u<u[-1]/2,a[1],b[1])*(1-w)
    l=np.r_[0,np.cumsum(np.linalg.norm(np.diff(q,axis=0),axis=1))]; m=np.linspace(0,l[-1],max(int(l[-1]/2),4)+1); return np.stack([np.interp(m,l,q[:,i]) for i in range(3)],1)
def steep(q): d=np.diff(q,axis=0); return (abs(d[:,1])/np.maximum(np.linalg.norm(d[:,[0,2]],axis=1),1e-6)).max()
def curl(q):                                               # the sharpest bend, metres of radius
    i=q[::5]; a,b,c=i[:-2],i[1:-1],i[2:]; u=b-a; v=c-b; w=np.arccos(np.clip((u*v).sum(1)/np.maximum(np.linalg.norm(u,axis=1)*np.linalg.norm(v,axis=1),1e-9),-1,1)); return 10/max(w.max(),1e-6) if len(w) else 99
# ---- the places where ways meet ----
class Node:
    def __init__(s,p,l,hall=None,most=3): s.p=V(*p); s.l=l; s.hall=hall; s.most=most; s.deg=0; s.out=[]
NODES=[]
for h in DEEPH: NODES.append(Node((h[1],h[3],h[2]),lev(h[3]),h,4))
for l,y in enumerate(LEVEL):
    got=0
    for _ in range(4000):
        p=V(rd.uniform(-540,540),y+rd.uniform(-22,24) if l<4 else y+rd.uniform(-6,26),rd.uniform(-305,850)); q=p[None]+V(0,5,0)
        if min([far_hall(q,h)[0] for h in DEEPH])<44 or far_old(q)[0]<30 or np.hypot(p[0]-SHAFT2[0],p[2]-SHAFT2[1])<90 or any(np.linalg.norm((n.p-p)*V(1,1.6,1))<(165 if n.hall is None else 70) for n in NODES): continue
        NODES.append(Node(p,l)); got+=1
        if got==(2,2,2,2,1)[l]: break
for y in (-112.,-186.,-270.,-356.,-444.): NODES.append(Node((SHAFT2[0],y,SHAFT2[1]),lev(y),'shaft',3))
def start(n,to,high=False):                                # where a way leaves this place, and which direction
    if n.hall is None: return n.p.copy(),None,[]
    if n.hall=='shaft': d=(to-n.p)*V(1,0,1); d/=np.linalg.norm(d); return n.p+d*(SHAFT2[2]-6),d,['shaft']
    h=n.hall; w=math.atan2(to[2]-h[2],to[0]-h[1])+rd.uniform(-.55,.55); 
    d=V(math.cos(w),0,math.sin(w)); k=1/math.hypot(d[0]/h[4],d[2]/h[5]); y=h[3]+(rd.uniform(.22,.42)*h[6] if high else 0.); return V(h[1],y,h[2])+d*k*(.80 if h[8]!='ring' else .86),d,[h[0]]
def join(a,b,tries=70,wild=(.15,.7),most=.60):
    for i in range(tries):
        ha=a.hall not in(None,'shaft') and a.hall[6]>50 and rd.random()<.3; hb=b.hall not in(None,'shaft') and b.hall[6]>50 and rd.random()<.3
        p,da,oa=start(a,b.p,ha); q,db,ob=start(b,a.p,hb); r=float(rd.choice([9.5,10.5,11.5,12.5,14.5],p=[.22,.28,.26,.16,.08])); w=bend(p,q,rd.uniform(*wild),da,db)
        if steep(w)>most or curl(w)<16: continue
        for o,n in((oa,a),(ob,b)):                        # out of a hall, and not along its wall for long
            if o and o[0]!='shaft': 
                e=far_hall(w,n.hall); k=np.minimum(np.arange(len(w)),np.arange(len(w))[::-1])*2.
                if (e[k>55]<r+10).any(): break
        else:
            if not clear(w,r,[p,q],oa+ob,1): continue
            a.deg+=1;b.deg+=1; return add(w,r,[p,q],1,float(rd.choice([1,1,1,1.3])),'way','%d-%d'%(a.l,b.l))
    return None
S_=lambda: sum(w['len'] for w in WAY)
# ways down from the old caves: where they begin (a place on the floor of an old cave, and which way they leave), to the next place of the first new level
DOWN=[((425,.1,-30),V(-.55,0,.84),58,'Amethyst'),((428,3,585),V(-.35,0,.93),62,'Lake'),((-432,.1,40),V(.93,0,-.36),60,'Emerald'),((-428,.1,640),V(.35,0,.93),56,'Ember'),((-404,3,-150),V(.9,0,.43),8,'South way'),((462,4,455),V(.95,0,.3),8,'Lake way'),((-402,.1,330),V(.95,0,-.3),8,'Rift')]
for a,d,k,nm in DOWN:
    d=d/np.linalg.norm(d); s=V(*a)+d*k; done=False
    for n in sorted([n for n in NODES if n.l==0 and n.hall!='shaft'],key=lambda n: np.linalg.norm(n.p-s)):
        if np.linalg.norm((n.p-s)[[0,2]])<100: continue
        for i in range(120):
            q,db,ob=start(n,s); r=float(rd.choice([10.5,11.5,12.5])); w=bend(s,q,rd.uniform(.3,1.2),d,db)
            if steep(w)>.66 or curl(w)<15: continue
            e=far_old(w+V(0,5,0)); 
            far=np.arange(len(w))*2.>78
            if (e[far]<r+11).any() or not clear(w[far],r,[w[far][0],q],ob,1): continue
            n.deg+=1; add(w,r,[s,q],1,1.,'down',nm); done=True; break
        if done: break
    if not done: print('   no way down from',nm)
log('ways down',len(WAY),int(S_()),'m')
def reach():                                               # which places hang together
    k=list(range(len(NODES)))
    def f(i):
        while k[i]!=i: i=k[i]
        return i
    for i,j in LINKS: k[f(i)]=f(j)
    return [f(i) for i in range(len(NODES))]
LINKS=[]; CAP=(0,0,0,0,0)
for i,n in enumerate(NODES):
    if n.hall=='shaft':
        for j,m in enumerate(NODES):
            if j<i and m.hall=='shaft': LINKS.append((i,j))
for l in range(5):                                         # on one level: near ones first, a few far ones
    I=[i for i,n in enumerate(NODES) if n.l==l]; C=sorted([(np.linalg.norm(NODES[i].p-NODES[j].p)*rd.uniform(.85,1.15),i,j) for i in I for j in I if i<j and not(NODES[i].hall=='shaft' and NODES[j].hall=='shaft')])
    was=S_()
    for turn in range(3):                                  # first so that all hang together, then three ways out of every hall, then loops until it is long enough
        for d,i,j in C:
            a,b=NODES[i],NODES[j]; k=reach(); poor=lambda n: n.hall not in(None,'shaft') and n.deg<3
            if (i,j) in LINKS or a.deg>=a.most or b.deg>=b.most or (turn==0 and k[i]==k[j]) or (turn==1 and not(poor(a) or poor(b))) or (turn==2 and (S_()-was>CAP[l] or d>330)): continue
            if join(a,b): LINKS.append((i,j))
    log('level',l+1,'ways',len(WAY),int(S_()),'m')
for l in range(4):                                         # slanting ways from one level to the next
    I=[i for i,n in enumerate(NODES) if n.l==l and n.hall!='shaft']; J=[j for j,n in enumerate(NODES) if n.l==l+1 and n.hall!='shaft']; got=0
    for d,i,j in sorted([(np.linalg.norm(NODES[i].p-NODES[j].p)*rd.uniform(.8,1.3),i,j) for i in I for j in J]):
        if np.linalg.norm((NODES[i].p-NODES[j].p)[[0,2]])<150 or d>480 or NODES[i].deg>=NODES[i].most+1 or NODES[j].deg>=NODES[j].most+1: continue
        if join(NODES[i],NODES[j],40,(.3,1.1),.66): LINKS.append((i,j)); got+=1
        if got>=2: break
    log('down to level',l+2,got,int(S_()),'m')
for w_ in range(3):                                        # whoever is not joined yet
    k=reach(); big=max(set(k),key=k.count)
    for i,n in enumerate(NODES):
        if k[i]==big: continue
        for d,j in sorted([(np.linalg.norm(n.p-NODES[j].p),j) for j in range(len(NODES)) if k[j]==big])[:9]:
            if join(n,NODES[j],160,(.3,1.9),.68): LINKS.append((i,j)); k=reach(); big=max(set(k),key=k.count); break
k=reach(); big=max(set(k),key=k.count); out=[(n.hall[0] if n.hall not in(None,'shaft') else n.hall,n.p.round()) for i,n in enumerate(NODES) if k[i]!=big]; log('places not joined',out); NODES=[n for i,n in enumerate(NODES) if k[i]==big or n.hall]; 
# wells: straight down from a way or through the ceiling of a hall. Flying up through them is possible, finding them from below is another thing
WELL=[]
for h in DEEPH:
    if len([w for w in WELL if w[2]=='hall'])>=6: break
    if h[3]>-150: continue
    for _ in range(300):
        x,z=h[1]+rd.uniform(-.45,.45)*h[4],h[2]+rd.uniform(-.45,.45)*h[5]; top=h[3]+h[6]*.72; c=[(w,i) for w in WAY for i in [int(np.argmin(np.hypot(w['p'][:,0]-x,w['p'][:,2]-z)))] if w['kind']=='way' and np.hypot(w['p'][i,0]-x,w['p'][i,2]-z)<26 and 30<w['p'][i,1]-top<85]
        if not c: continue
        w,i=c[0]; a=w['p'][i]+V(0,2,0); b=V(x,top,z); t=np.linspace(0,1,int((a[1]-b[1])/2)+2)[:,None]; q=a+(b-a)*t+np.sin(t*math.pi)*V(rd.uniform(-9,9),0,rd.uniform(-9,9)); far=np.linalg.norm(q-a,axis=1)>34
        if far.sum()<3 or any((v['tree'].query(q[far])[0]<v['r']+22).any() for v in WAY) or any((far_hall(q,g)<20).any() for g in DEEPH if g is not h): continue
        WELL.append((q,8.5,'hall')); add(q,8.5,[a,b],0,1.,'well',h[0]); break
for _ in range(6000):
    if len(WELL)>=13: break
    u,v=rd.choice(len(WAY),2,replace=False); u,v=WAY[u],WAY[v]
    if u['kind']!='way' or v['kind']!='way' or u['p'][:,1].mean()<v['p'][:,1].mean()+35: continue
    i=int(rd.integers(20,max(21,len(u['p'])-20)))%len(u['p']); a=u['p'][i]; d,j=cKDTree(v['p'][:,[0,2]]).query(a[[0,2]]); b=v['p'][j]
    if d>34 or not 38<a[1]-b[1]<120 or any(np.linalg.norm(a-w[0][0])<150 for w in WELL): continue
    a=a+V(0,2,0); b=b+V(0,6,0); t=np.linspace(0,1,int((a[1]-b[1])/2)+2)[:,None]; q=a+(b-a)*t+np.sin(t*math.pi)*V(rd.uniform(-7,7),0,rd.uniform(-7,7)); k=(np.linalg.norm(q-a,axis=1)>34)&(np.linalg.norm(q-b,axis=1)>34)
    if any((w['tree'].query(q)[0][k]<w['r']+21).any() for w in WAY) or any((far_hall(q,g)<20).any() for g in DEEPH) or any((w['tree'].query(q)[0]<w['r']+18).any() for w in WAY if w is not u and w is not v): continue
    WELL.append((q,9.,'way')); add(q,9.,[a,b],0,1.,'well','')
log('wells',len(WELL),'of them into halls',sum(w[2]=='hall' for w in WELL))
# dead ends, each with something small to see
SEEN=('crystal','mushrooms','camp','pool','geode','cairn'); DEAD=[]
for _ in range(9000):
    if len(DEAD)>=14: break
    w=WAY[int(rd.integers(len(WAY)))]
    if w['kind'] not in('way',) or len(w['p'])<70: continue
    i=int(rd.integers(25,len(w['p'])-25)); a=w['p'][i]; d=w['p'][i+2]-w['p'][i-2]; d=V(-d[2],0,d[0])*rd.choice([-1,1]); d/=np.linalg.norm(d); b=a+d*rd.uniform(70,125)+V(rd.uniform(-30,30),rd.uniform(-16,16),rd.uniform(-30,30)); q=bend(a,b,rd.uniform(.4,1.4),d,None,4.); r=float(rd.choice([8.5,9.5,10.5])); far=np.linalg.norm(q-a,axis=1)>w['r']+r+18
    if steep(q)>.6 or curl(q)<14 or far.sum()<12 or min(np.linalg.norm(a-e) for v in WAY for e in v['ends'])<56 or any(np.linalg.norm(a-e['at'])<90 for e in DEAD): continue
    if not clear(q[far],r+(4 if 1 else 0),[q[far][0]],[],1): continue
    if (w['tree'].query(q[far])[0]<w['r']+r+9).any(): continue
    add(q,r,[a,b],1,1.,'dead',SEEN[len(DEAD)%6]); DEAD.append(dict(at=a,end=b,what=SEEN[len(DEAD)%6],r=r+4.5))
# loops: a way that leaves and comes back to the same way
LOOP=0
for _ in range(6000):
    if LOOP>=4: break
    w=WAY[int(rd.integers(len(WAY)))]
    if w['kind']!='way' or len(w['p'])<100: continue
    i=int(rd.integers(20,len(w['p'])-62)); j=min(i+int(rd.integers(40,90)),len(w['p'])-20); a,b=w['p'][i],w['p'][j]; d=w['p'][i+2]-w['p'][i-2]; s=V(-d[2],0,d[0])*rd.choice([-1,1]); s/=np.linalg.norm(s); m=(a+b)/2+s*rd.uniform(60,110)+V(0,rd.uniform(-14,14),0); q1=bend(a,m,.3,s,None,3.); q2=bend(m,b,.3,None,s,3.); q=np.concatenate([q1,q2[1:]]); q=nd.gaussian_filter1d(q,9,axis=0,mode='nearest'); q[0]=a; q[-1]=b; r=float(rd.choice([9.5,10.5,11.5])); far=(np.linalg.norm(q-a,axis=1)>w['r']+r+18)&(np.linalg.norm(q-b,axis=1)>w['r']+r+18)
    if steep(q)>.62 or curl(q)<13 or far.sum()<20 or min(np.linalg.norm(x-e) for x in(a,b) for v in WAY for e in v['ends'])<52 or any(min(np.linalg.norm(a-e['at']),np.linalg.norm(b-e['at']))<50 for e in DEAD): continue
    if not clear(q[far],r,[q[far][0],q[far][-1]],[],1) or (w['tree'].query(q[far])[0]<w['r']+r+9).any(): continue
    add(q,r,[a,b],1,1.,'loop',''); LOOP+=1
# two of the ways down began in the line of an old tunnel and took its floor away, where titans walk: they get another mouth, at a wall where nobody passes. (All else stays as the dice fell.)
keep_rd=rd; rd=np.random.default_rng(77)
for nm,a,d,k in(('Emerald',(-432,.1,40),V(.66,0,.75),62),('Rift',(-458,.1,452),V(.97,0,.24),9)):
    i=[j for j,w in enumerate(WAY) if w['kind']=='down' and w['name']==nm][0]; gone=WAY.pop(i); d=d/np.linalg.norm(d); s=V(*a)+d*k; olds=np.concatenate([w for w in WAYS]); done=False
    for n in sorted([n for n in NODES if n.l==0 and n.hall!='shaft'],key=lambda n: np.linalg.norm(n.p-gone['ends'][1])+.3*np.linalg.norm(n.p-s)):
        for _ in range(400):
            q,db,ob=start(n,s); r=float(rd.choice([10.5,11.5])); w=bend(s,q,rd.uniform(.3,1.5),d,db)
            if np.linalg.norm((q-s)[[0,2]])<100 or steep(w)>.68 or curl(w)<15: continue
            e=far_old(w+V(0,5,0)); far=np.arange(len(w))*2.>78; o=cKDTree(olds).query(w)[0]
            if (e[far]<r+11).any() or not clear(w[far],r,[w[far][0],q],ob,1) or (o[np.arange(len(w))*2.>26]<30).any(): continue
            add(w,r,[s,q],1,1.,'down',nm); done=True; break
        if done: break
    print('   new mouth for',nm,'at',s.round(),'to',(n.hall or ['a fork'])[0],int(WAY[-1]['len']),'m' if done else 'NOT FOUND'); assert done
rd=keep_rd
OLDLEN=sum(np.linalg.norm(np.diff(w,axis=0),axis=1).sum() for w in WAYS); log('dead ends',len(DEAD),'loops',LOOP,'| new ways',len(WAY),int(S_()),'m, with the old ones',int(S_()+OLDLEN),'m'); log('kinds',{k:int(sum(w['len'] for w in WAY if w['kind']==k)) for k in('down','way','well','dead','loop')})
for h,n in zip(DEEPH,NODES): print('   %-14s exits %d'%(h[0],n.deg))
pickle.dump(dict(way=[{k:v for k,v in w.items() if k!='tree'} for w in WAY],dead=DEAD,oldlen=OLDLEN),open(OUT+'/ways.pkl','wb'))
# ---- stations: a niche in the side of a way, or in the wall of a hall, with a flat floor ----
STATION=[]                                                # where (floor of the niche), which way it looks (a flat direction, into the room), old: it is in the old caves
def clear_niche(c,own):
    if c[1]<LOWEST-2 or abs(c[0])>562 or not -328<c[2]<872: return False
    for w in WAY:
        if w is not own and w['tree'].query(c+V(0,5,0))[0]<w['r']+18: return False
    return True
def niche(a,n,hall=False,old=False,own=None,d=0.):         # a: a place on the floor of the way or at the wall, n: flat direction to the side
    c=a+n*d; 
    if not hall and not clear_niche(c,own): return False
    STATION.append(dict(at=c,look=-n,old=old,hall=hall)); return True
HN={}
for h in DEEPH:                                            # one in each hall, two in the wide ones, away from where ways begin
    mouths=[w['p'][0] for w in WAY]+[w['p'][-1] for w in WAY]; many=2 if h[4]>90 or h[5]>90 else 1; got=[]
    for tr in range(4000):
        g=rd.uniform(0,2*math.pi); d=V(math.cos(g),0,math.sin(g)); k=1/math.hypot(d[0]/h[4],d[2]/h[5]); c=V(h[1],h[3]+.6,h[2])+d*k*.985; n=V(d[0]/h[4]**2,0,d[2]/h[5]**2); n/=np.linalg.norm(n)
        if h[8]=='twin' and d@V(80,0,70)>0: continue
        if min(np.linalg.norm(c-m) for m in mouths)<27 or any(np.linalg.norm(c-g_)<max(h[4],h[5])*.9 for g_ in got) or any(w['tree'].query(c+n*6+V(0,5,0))[0]<w['r']+17 for w in WAY) or any((far_hall((c+n*9)[None],g_)<14)[0] for g_ in DEEPH if g_ is not h): continue
        niche(c,n,True); got.append(c)
        if len(got)>=many: break
    HN[h[0]]=len(got)
log('stations in the new halls',HN)
def along(p,r,tall,old,own,first):                         # every 300 metres on a way, at a place where it is nearly flat
    s=first; L=len(p)*2.
    while s<L-34:
        ok=False
        for off in (0,8,-8,16,-16,26,-26,40,-40,56,-56):
            i=int((s+off)/2)
            if not 17<=i<len(p)-17: continue
            d=(p[i+3]-p[i-3]); 
            if abs(d[1])>.30*np.hypot(d[0],d[2]): continue
            d[1]=0; d/=np.linalg.norm(d); 
            if any(np.linalg.norm(p[i]-t['at'])<150 for t in STATION): continue
            for sg in rd.permutation([-1,1]):
                n=V(-d[2],0,d[0])*sg; c=p[i]+n*(r+2.)
                if old:
                    if far_old((p[i]+n*(r+19)+V(0,5,0))[None])[0]<3 or inside((p[i])[None])[0]>-30: continue
                    if min([w['tree'].query(c)[0]-w['r'] for w in WAY])<20: continue
                elif far_old((c+V(0,5,0))[None])[0]<16 and not old: continue
                if niche(p[i]+V(0,.5,0),n,False,old,own,r+2.): ok=True; break
            if ok: break
        s+=300 if ok else 60
for w in sorted(WAY,key=lambda w:-w['len']):
    if w['kind'] in('way','down'): along(w['p'],w['r'],w['tall'],False,w,float(rd.uniform(60,190)))
OWN=len(STATION)
for t,q in zip(TUN,WAYS):
    if t[4] and t[3]==1: along(q,t[1],1,True,None,float(rd.uniform(110,200)))
OLDN=[t for t in STATION if t['old']]; log('stations',len(STATION),'of them in tunnels of the old caves',len(OLDN))
for h in HALLS+[('Shaft',SHAFT[0],SHAFT[1],SHAFT[3],SHAFT[2],SHAFT[2],60,'ice')]: # and one in the wall of each old hall, in place of the table that stood in the middle of the way
    nm,cx,cz,f,rx,rz,hh,_=h; best=None; ow=np.concatenate(WAYS+[w['p'] for w in WAY if w['kind']=='down'])
    for g in np.linspace(0,2*math.pi,72,endpoint=False):
        d=V(math.cos(g),0,math.sin(g)); o=V(cx,f+5,cz); s=np.arange(0,160,.8)[:,None]; v=nd.map_coordinates(OLDG,(((o+d*s)-LO)/STEP).T,order=1); i=np.argmax(v>=0); c=o+d*s[i]-V(0,5-.6,0); q=c+d*9
        fl=nd.map_coordinates(OLDG,(((o+d*(s[i]-12)*np.ones((60,1))+V(0,-1,0)*np.linspace(0,12,60)[:,None])-LO)/STEP).T,order=1); yf=f+5-np.linspace(0,12,60)[np.argmax(fl>=0)]
        free=np.linalg.norm(ow-c,axis=1).min(); rock=far_old((c+d*19+V(0,4,0))[None])[0]; 
        if free<27 or rock<2.5 or abs(yf-f)>2.2 or any(math.hypot(c[0]-x,c[2]-z)<w*1.3+9 for x,z,w,*_ in PONDS): continue
        sc=free+rock*3-abs(yf-f)*8
        if best is None or sc>best[0]: best=(sc,c,d,yf)
    if best is None: print('   no wall for a station in',nm); continue
    c=best[1]; c[1]=max(best[3],f)+.5; STATION.append(dict(at=c,look=-best[2],old=True,hall=True))
AIRW=[];                                                   # the titans of the game walk in the old caves as before: these places are closed to them (middle, half size)
log('stations in all',len(STATION))
def noisy(P,ins): calm=1-sm(-30,-6,ins); n1=noise(P,26.,11,2)*calm; n2=noise(P,9.,21,2); return n1,n2,n1*5.+n2*1.7*(.35+.65*calm)
STEPS2=[(h[1],h[2],h) for h in DEEPH if h[8]=='steps']
def deepfield(P):                                          # how far to the next wall of the new caves, below zero in the air. 40: nothing near
    o=np.full(len(P),40.); near=np.zeros(len(P),bool); way=[]
    for w in WAY:
        r=w['r']*w['tall']; lim=r+12; k=np.where(((P>w['lo']-lim-6)&(P<w['hi']+lim+6)).all(1))[0]
        if not len(k): continue
        up=V(0,5.5 if w['fl'] else 0.,0); c=w['p']+up; d,j=w['tree'].query(P[k]-up,distance_upper_bound=lim*1.3,workers=2); m=np.isfinite(d); k,j,d=k[m],j[m],d[m]; 
        if w['tall']>1: q=P[k]-c[j]; q[:,1]=np.where(q[:,1]>0,q[:,1]/w['tall'],q[:,1]); d=np.linalg.norm(q,axis=1)
        s=np.arange(len(c))*2.; wob=1+.13*np.sin(s/23+w['seed'])+.09*np.sin(s/9.1+w['seed']*2); way.append((w,k,d-w['r']*wob[j]-1.2,c[j,1]-up[1])); near[k[d<lim]]=True
    hall=[]
    for h in DEEPH:
        nm,cx,cz,f,rx,rz,hh,_,kind=h; ex=90 if kind=='twin' else 0; k=np.where((abs(P[:,0]-cx)<rx+28+ex)&(abs(P[:,2]-cz)<rz+28+ex)&(P[:,1]>f-14)&(P[:,1]<f+hh+26))[0]
        if len(k): hall.append((h,k)); near[k]=True
    x,z,R,top,bot=SHAFT2; ks=np.where((np.hypot(P[:,0]-x,P[:,2]-z)<R+18)&(P[:,1]<top+30)&(P[:,1]>bot-14))[0]; near[ks]=True
    st=[]
    for t in STATION:
        k=np.where((abs(P-t['at'])<V(20,18,20)).all(1))[0]
        if len(k): st.append((t,k)); near[k]=True
    K=np.where(near)[0]
    if not len(K): return o
    Q=P[K]; ins=np.where(Q[:,1]>-12,inside(Q),-99.); a,b,c=noisy(Q,ins); n1=np.zeros(len(P)); n2=n1.copy(); rough=n1.copy(); n1[K]=a; n2[K]=b; rough[K]=c; fl_=np.zeros(len(P)); fl_[K]=noise(Q*V(1,0,1)+V(0,1,0)*np.round(Q[:,1:2]/60)*77,30.,31,2)*(1-sm(-30,-6,ins))
    for h,k in hall:
        nm,cx,cz,f,rx,rz,hh,_,kind=h; p=P[k]; v=np.maximum(p[:,1]-f,0)/hh; X,Z=p[:,0]-cx,p[:,2]-cz
        if kind=='ring': u=np.hypot(X,Z); q=abs(u-74)/22.; g=((q**2.6+v**2.2)**(1/2.4)-1)*20+rough[k]*.9
        elif kind=='twin':
            q=np.hypot(X/rx,Z/rz); g1=((q**3+v**2.4)**(1/2.7)-1)*min(rx,hh)*.82; q2=np.hypot((X-80)/48.,(Z-70)/50.); v2=np.maximum(p[:,1]-f,0)/(hh*.8); g2=((q2**3+v2**2.4)**(1/2.7)-1)*40*.82; q=np.minimum(q,q2); g=np.minimum(g1,g2)+rough[k]*1.1
        elif kind=='long': q=np.hypot(X/rx,Z/rz); e=(abs(X/rx)**2.2+abs(Z/rz)**2.2)**(1/2.2); wob=1+.22*np.sin((X if rx>rz else Z)/23+1); g=((e**3+v**2.6)**(1/2.8)-1)*min(rx,rz,hh)*.9+rough[k]*1.1+(1-wob)*10*np.clip(e,0,1)
        else: q=np.hypot(X/rx,Z/rz); g=((q**3.2+v**2.4)**(1/2.8)-1)*min(rx,hh)*.82+rough[k]*1.15
        if kind=='ring': q=np.hypot(X,Z)/97.
        fh=f+np.maximum(0,fl_[k])*2.6*(1-sm(.75,.95,q))
        if kind=='steps': fh=f+np.floor(np.clip((Z+rz)/(2*rz),0,.999)*6)*5.5*(1-0)+np.maximum(0,fl_[k])*1.2
        for px,pz,w,d,_ in DPONDS:
            if abs(px-cx)<rx and abs(pz-cz)<rz and abs(_-f)<9: e=np.hypot((p[:,0]-px)/w,(p[:,2]-pz)/d)+n2[k]*.12; fh=np.where(e<1.25,f-2.3*(1-sm(.55,1.15,e)),fh)
        o[k]=np.minimum(o[k],np.maximum(g,fh-p[:,1]))
    if len(ks): p=P[ks]; d=np.hypot(p[:,0]-x,p[:,2]-z); o[ks]=np.minimum(o[ks],np.maximum(np.maximum(d-R*(1+.12*np.sin(p[:,1]/31))+rough[ks]*.9,p[:,1]-top-12+rough[ks]),bot+np.maximum(0,fl_[ks])*1.5-p[:,1]))
    for w,k,g,fy in way:
        g=g+rough[k]*(.62 if w['tall']==1 else .8)
        if w['fl']: g=np.maximum(g,fy+np.maximum(0,fl_[k])*1.2-P[k][:,1]); o[k]=np.minimum(o[k],np.minimum(smin(o[k],g,3.),g))
        else: o[k]=np.minimum(o[k],g)
    solid=np.full(len(P),40.)
    for a,b,w,t in BR2:
        a,b=V(*a),V(*b); m=(a+b)/2; e=b-a; k=np.where(np.linalg.norm(P-m,axis=1)<np.linalg.norm(e)/2+25)[0]
        if not len(k): continue
        p=P[k]; u=np.clip(((p-a)@e)/(e@e),0,1); c=a+u[:,None]*e; c[:,1]+=4*u*(1-u)*3; d=p-c; big=1+1.1*(2*abs(u-.5))**3; g=(np.sqrt((np.hypot(d[:,0],d[:,2])/(w*big))**2+(d[:,1]/(t*big))**2)-1)*t*big+n2[k]*.7; solid[k]=np.minimum(solid[k],g)
    for x_,z_,a,b,r in PIL2:
        k=np.where((abs(P[:,0]-x_)<30)&(abs(P[:,2]-z_)<30)&(P[:,1]>a-9)&(P[:,1]<b+9))[0]
        if len(k): p=P[k]; h=(p[:,1]-a)/(b-a); w=r*(1+1.3*(2*abs(h-.5))**4); solid[k]=np.minimum(solid[k],np.hypot(p[:,0]-x_,p[:,2]-z_)-w+n2[k]*1.5)
    if len(ks):
        p=P[ks]; rr=np.hypot(p[:,0]-x,p[:,2]-z); w=np.arctan2(p[:,2]-z,p[:,0]-x)
        for hh,a,half in LED2: da=abs((w-a+math.pi)%(2*math.pi)-math.pi); g=np.maximum(np.maximum(R-12-rr,abs(p[:,1]-hh)-2.3),(da-half)*rr); solid[ks]=np.minimum(solid[ks],g+n2[ks]*.8)
    o=np.maximum(o,-solid)
    for t,k in st: o[k]=np.minimum(o[k],carve(t,P[k],n2[k])); o[k]=np.maximum(o[k],shelf(t,P[k]))
    return secrets(P,o)
def carve(t,p,n):                                          # the niche: a dome 9 metres deep with a flat floor
    d=p-t['at']; l=t['look']; f=d@l; s=d@V(-l[2],0,l[0]); y=d[:,1]; g=(np.sqrt((s/9.5)**2+((f-1.)/9.5)**2+(np.maximum(y,0)/9.5)**2)-1)*8+n*.8; return np.maximum(g,-y)
def shelf(t,p):                                            # and under it solid ground, also where the floor of the room is uneven
    d=p-t['at']; l=t['look']; f=d@l; s=d@V(-l[2],0,l[0]); y=d[:,1]; return -np.maximum(np.maximum(np.sqrt((s/6.5)**2+((f)/5.5)**2)-1,0)*6+np.maximum(y,0)*1.,np.maximum(y,-y-7)) if 1 else None
BR2=[];PIL2=[];LED2=[(SHAFT2[3]-18-i*23.,1.1+i*2.15,1.0) for i in range(14)]
for h in DEEPH:                                            # something that stands in the air of the halls, to hook on and to fly around
    nm,cx,cz,f,rx,rz,hh,_,kind=h; n={'columns':13 if rx>90 else 11,'long':0,'round':3,'lake':4,'twin':2,'steps':2,'ring':0}[kind]; got=[]
    mo=[(w['p'][e],w['p'][min(9,len(w['p'])-1) if e==0 else -10]) for w in WAY for e in(0,-1)]
    for _ in range(3000):
        if len(got)>=n: break
        g=rd.uniform(0,6.28); d=rd.uniform(.12,.8); x_,z_=cx+math.cos(g)*rx*d,cz+math.sin(g)*rz*d
        if any(math.hypot(x_-a,z_-b)<(30 if kind=='columns' else 40) for a,b in got) or any(np.hypot(*(np.array([x_,z_])-q[[0,2]]))<22 for m in mo for q in m) or any(np.hypot(x_-t['at'][0],z_-t['at'][2])<24 for t in STATION) or any(math.hypot(x_-a,z_-b)<w*.8 for a,b,w,*_ in DPONDS): continue
        got.append((x_,z_)); PIL2.append((x_,z_,f-2,f+hh+2,rd.uniform(3.6,6.5)))
    for i in range({'long':3,'round':2,'lake':2,'columns':1,'ring':0,'twin':1,'steps':1}[kind] if hh>44 else 0):
        g=rd.uniform(0,3.14); y=f+hh*rd.uniform(.3,.62); 
        if kind=='long': g=(0 if rz>rx else math.pi/2)+rd.uniform(-.4,.4); o_=V(cx,y,cz)+(V(0,0,1)*rz if rz>rx else V(1,0,0)*rx)*rd.uniform(-.7,.7); e=V(math.cos(g),0,math.sin(g))*(min(rx,rz)+6)
        else: o_=V(cx+rd.uniform(-.2,.2)*rx,y,cz+rd.uniform(-.2,.2)*rz); e=V(math.cos(g)*rx,0,math.sin(g)*rz)*1.02
        BR2.append((tuple(o_-e+V(0,rd.uniform(-6,6),0)),tuple(o_+e+V(0,rd.uniform(-6,6),0)),rd.uniform(4,6),rd.uniform(2.3,2.9)))
for i in range(6): g=rd.uniform(0,3.14); y=SHAFT2[3]-34-i*52.; e=V(math.cos(g),0,math.sin(g))*(SHAFT2[2]+6); m=V(SHAFT2[0],y,SHAFT2[1]); BR2.append((tuple(m-e),tuple(m+e+V(0,5,0)),4.5,2.4))
# ---- the sixth level: the Abyss, 590 metres down, and five rooms that are not meant to be found. Everything above stays as the dice fell. ----
rd=np.random.default_rng(606); LOWEST=-600.; NH6=len(DEEPH); W6=len(WAY)
DEEPH+=[('The Abyss',60,420,-590.,140,112,86,'violet','columns'),('Drowned Hall',-345,40,-586.,92,80,64,'teal','lake'),('Silent Gallery',300,20,-572.,32,128,50,'ice','long')]
DPONDS+=[(-360,20,58,44,-584.2)]
def hall_(nm): return [Node((h[1],h[3],h[2]),5,h,9) for h in DEEPH if h[0]==nm][0]
def need(a,b,most=.66,wild=(.3,1.6),tries=400):            # from a to b; a may be a list: the first of them that works
    for _ in range(3):
        for x in(a if isinstance(a,list) else [a]):
            w=join(x,b,tries,wild,most)
            if w: print('   way from',(x.hall or ['a fork'])[0],'to',b.hall[0],int(w['len']),'m'); return w
        most+=.05
    raise SystemExit('no way to '+b.hall[0])
ab,dr,si=hall_('The Abyss'),hall_('Drowned Hall'),hall_('Silent Gallery')
low_=[n for n in NODES if n.l==4 and n.hall!='shaft']; by=lambda t: sorted([n for n in low_ if np.linalg.norm((n.p-t.p)[[0,2]])>170],key=lambda n: np.linalg.norm(n.p-t.p))
need(by(dr),dr,tries=1500); need(by(si),si,tries=1500); need(dr,ab,tries=1500); need(si,ab,tries=1500)
for _ in range(4000):                                      # a hole in the floor of the Bottom, straight into the Abyss
    x,z=150+rd.uniform(-.6,.6)*150,500+rd.uniform(-.6,.6)*112; a=V(x,-447,z); b=V(x+rd.uniform(-14,14),-528,z+rd.uniform(-14,14))
    if math.hypot((b[0]-60)/140,(b[2]-420)/112)>.55 or any(math.hypot(x-p[0],z-p[1])<p[2]+26 for p in DPONDS) or any(math.hypot(x-p[0],z-p[1])<22 for p in PIL2) or any(np.linalg.norm(a-t['at'])<34 for t in STATION): continue
    t=np.linspace(0,1,42)[:,None]; q=a+(b-a)*t+np.sin(t*math.pi)*V(6,0,-5); far=np.linalg.norm(q-a,axis=1)>30
    if any((w['tree'].query(q)[0]<w['r']+20).any() for w in WAY): continue
    add(q,11.,[a,b],0,1.,'well','The Abyss'); print('   the hole at',a.round()); break
else: raise SystemExit('no place for the hole')
for h in DEEPH[NH6:]:                                       # a station in each
    mouths=[w['p'][0] for w in WAY]+[w['p'][-1] for w in WAY]
    for tr in range(6000):
        g=rd.uniform(0,2*math.pi); d=V(math.cos(g),0,math.sin(g)); k=1/math.hypot(d[0]/h[4],d[2]/h[5]); c=V(h[1],h[3]+.6,h[2])+d*k*.985; n=V(d[0]/h[4]**2,0,d[2]/h[5]**2); n/=np.linalg.norm(n)
        if min(np.linalg.norm(c-m) for m in mouths)<27 or any(w['tree'].query(c+n*6+V(0,5,0))[0]<w['r']+17 for w in WAY): continue
        niche(c,n,True); break
# secret rooms: kind, at (the middle of the floor), look (from the room to its door), how wide, deep and high. A way of its own leads there, from a place where nobody looks, and a wall that is only painted there hides it.
SECRET=[]
def secret(kind,frm,w,d,h,hide):
    R=math.hypot(w,d)/2+6
    for _ in range(9000):
        if isinstance(frm,str):                            # out of the wall of a hall
            H=[x for x in DEEPH if x[0]==frm][0]; g=rd.uniform(0,2*math.pi); u=V(math.cos(g),0,math.sin(g)); k=1/math.hypot(u[0]/H[4],u[2]/H[5]); a=V(H[1],H[3]+.4,H[2])+u*k*.93; n=V(u[0]/H[4]**2,0,u[2]/H[5]**2); n/=np.linalg.norm(n); own=[frm]
        else:                                              # out of the side of a way on this level (frm: at least, at most this high)
            W=WAY[int(rd.integers(len(WAY)))]
            if W['kind'] not in('way','dead','loop') or len(W['p'])<60: continue
            i=int(rd.integers(24,len(W['p'])-24)); a=W['p'][i].copy()
            if not frm[0]<a[1]<frm[1]: continue
            n=W['p'][i+2]-W['p'][i-2]
            if abs(n[1])>.3*math.hypot(n[0],n[2]): continue
            n=V(-n[2],0,n[0])*rd.choice([-1,1]); n/=np.linalg.norm(n); own=[]
        L=rd.uniform(46,74); q=bend(a,a+n*L+V(rd.uniform(-12,12),rd.uniform(-5,1),rd.uniform(-12,12)),rd.uniform(.2,.6),n,None,1.)
        e=q[-1]-q[-4]; e[1]=0; e/=np.linalg.norm(e); c=q[-1]+e*(d/2+1)
        if steep(q)>.4 or c[1]<-600 or abs(c[0])>560-R or not -330+R<c[2]<870-R: continue
        C=c+V(0,h/2,0); far=np.linalg.norm(q-a,axis=1)>24
        if any(w_['tree'].query(C)[0]<w_['r']+R+12 for w_ in WAY) or any((far_hall(C[None],x)<R+10)[0] for x in DEEPH) or far_old(C[None])[0]<R+14 or any(np.linalg.norm(C-s['at'])<R+50 for s in SECRET) or any(np.linalg.norm(C-t['at'])<R+26 or np.linalg.norm(a-t['at'])<34 for t in STATION): continue
        if any((w_['tree'].query(q[far]+V(0,2,0))[0]<w_['r']+17).any() for w_ in WAY) or any((far_hall(q[far],x)<14).any() for x in DEEPH) or min(np.linalg.norm(a-m) for w_ in WAY for m in w_['ends'])<40: continue
        x,z,R_,top,bot=SHAFT2
        if np.hypot(c[0]-x,c[2]-z)<R_+R+14: continue
        add(q,5.2,[a,q[-1]],1,1.,'secret',kind); SECRET.append(dict(kind=kind,at=c,look=-e,w=w,d=d,h=h,hide=hide,mouth=a,way=n,host=own)); print('   secret',kind,'at',c.round(),'from',a.round(),'of',own or 'a way'); return True
    return False
secret('cinema','The Abyss',26.,34.,13.,1)
secret('vault','Drowned Hall',20.,20.,10.,1)
secret('den',(-460.,-250.),20.,18.,8.,0)
secret('shrine','Silent Gallery',24.,30.,16.,1)
assert any(secret('garden',f,22.,22.,11.,1) for f in('Little Dome','Great Void','The Steps','Cathedral','The Ring'))
assert len(SECRET)==5
for h in DEEPH[NH6:]:                                       # pillars and bridges in the new halls
    nm,cx,cz,f,rx,rz,hh,_,kind=h; n={'columns':12,'long':0,'lake':4}[kind]; got=[]; mo=[(w['p'][e],w['p'][min(9,len(w['p'])-1) if e==0 else -10]) for w in WAY for e in(0,-1)]+[(w['p'][-1],)*2 for w in WAY if w['kind']=='well']
    for _ in range(3000):
        if len(got)>=n: break
        g=rd.uniform(0,6.28); d=rd.uniform(.12,.8); x_,z_=cx+math.cos(g)*rx*d,cz+math.sin(g)*rz*d
        if any(math.hypot(x_-a,z_-b)<36 for a,b in got) or any(np.hypot(*(np.array([x_,z_])-q[[0,2]]))<24 for m in mo for q in m) or any(np.hypot(x_-t['at'][0],z_-t['at'][2])<26 for t in STATION) or any(math.hypot(x_-a,z_-b)<w*.8 for a,b,w,*_ in DPONDS): continue
        got.append((x_,z_)); PIL2.append((x_,z_,f-2,f+hh+2,rd.uniform(4.,7.5)))
    for i in range(3):
        g=rd.uniform(0,3.14); y=f+hh*rd.uniform(.3,.62)
        if kind=='long': o_=V(cx,y,cz)+V(0,0,1)*rz*rd.uniform(-.7,.7); e=V(math.cos(g*.25),0,math.sin(g*.25))*(rx+6)
        else: o_=V(cx+rd.uniform(-.2,.2)*rx,y,cz+rd.uniform(-.2,.2)*rz); e=V(math.cos(g)*rx,0,math.sin(g)*rz)*1.02
        BR2.append((tuple(o_-e+V(0,rd.uniform(-6,6),0)),tuple(o_+e+V(0,rd.uniform(-6,6),0)),rd.uniform(4,6),rd.uniform(2.3,2.9)))
def room_(t,p):                                            # the air of a secret room: a box, a little bigger than what is built into it
    d=p-t['at']; l=t['look']; f=d@l; s=d@V(l[2],0,-l[0]); y=d[:,1]; m=1.7; return np.maximum(np.maximum(abs(s)-t['w']/2-m,abs(f)-t['d']/2-m),np.maximum(y-t['h']-m,-y-1.2))
def secrets(P,o):
    for t in SECRET:
        k=np.where((abs(P-t['at']-V(0,t['h']/2,0))<V(1,0,1)*(math.hypot(t['w'],t['d'])/2+9)+V(0,t['h']/2+9,0)).all(1))[0]
        if len(k): o[k]=np.minimum(o[k],room_(t,P[k]))
    return o
log('pillars',len(PIL2),'bridges',len(BR2),'| sixth level: ways',len(WAY)-W6,'in all',int(S_()),'m')
if __name__=='__main__':
    G=np.full(tuple(N2),40.,np.float32); G[:,ADD:]=OLDG; ys=LO2[1]+np.arange(N2[1])*STEP; zs=LO2[2]+np.arange(N2[2])*STEP
    for i in range(0,N2[0],8):
        xs=LO2[0]+np.arange(i,min(i+8,N2[0]))*STEP; top=int((44-LO2[1])/STEP)+1; P=np.stack(np.meshgrid(xs,ys[:top],zs,indexing='ij'),-1).reshape(-1,3); g=deepfield(P).reshape(len(xs),top,N2[2]).astype(np.float32); o=G[i:i+8,:top]; G[i:i+8,:top]=np.minimum(o,g)
        if top: pass
    G[[0,-1]]=np.maximum(G[[0,-1]],1); G[:,[0,-1]]=np.maximum(G[:,[0,-1]],1); G[:,:,[0,-1]]=np.maximum(G[:,:,[0,-1]],1)
    hi=[t for t in STATION if t['at'][1]>8]                 # those that lie higher up in the old caves
    for t in hi:
        a=np.maximum(((t['at']-20-LO2)/STEP).astype(int),0); b=np.minimum(a+14,N2); P=np.stack(np.meshgrid(*[LO2[k]+np.arange(a[k],b[k])*STEP for k in range(3)],indexing='ij'),-1); s=P.reshape(-1,3); g=carve(t,s,noise(s,9.,21,2)).reshape(P.shape[:3]); q=tuple(slice(a[k],b[k]) for k in range(3)); G[q]=np.maximum(np.minimum(G[q],g),shelf(t,s).reshape(P.shape[:3]))
    for t in STATION:
        if not t['old'] or t['at'][1]>8: continue
        a=np.maximum(((t['at']-20-LO2)/STEP).astype(int),0); b=np.minimum(a+14,N2); P=np.stack(np.meshgrid(*[LO2[k]+np.arange(a[k],b[k])*STEP for k in range(3)],indexing='ij'),-1); s=P.reshape(-1,3); q=tuple(slice(a[k],b[k]) for k in range(3)); G[q]=np.maximum(G[q],shelf(t,s).reshape(P.shape[:3]))
    for t in SECRET:                                       # what the wall looks like without the way behind it
        if not t['hide']: continue
        a=np.maximum(((t['mouth']-26-LO2)/STEP).astype(int),0); b=np.minimum(a+18,N2); P=np.stack(np.meshgrid(*[LO2[k]+np.arange(a[k],b[k])*STEP for k in range(3)],indexing='ij'),-1); s=P.reshape(-1,3); keep=list(WAY); WAY[:]=[w for w in WAY if w['kind']!='secret']; t['lo']=a; t['shut']=deepfield(s).reshape(P.shape[:3]).astype(np.float32); WAY[:]=keep
    log('air',int((G<0).sum()*STEP**3),'m3, before',int((OLDG<0).sum()*STEP**3)); np.save(OUT+'/G.npy',G)
    pickle.dump(dict(way=[{k:v for k,v in w.items() if k!='tree'} for w in WAY],dead=DEAD,oldlen=OLDLEN,station=STATION,pil=PIL2,bridge=BR2,halls=DEEPH,shaft=SHAFT2,ponds=DPONDS,secret=SECRET),open(OUT+'/ways.pkl','wb'))
