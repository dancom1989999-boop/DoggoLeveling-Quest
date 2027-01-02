# Twelve more accessories.
from extras import *
def dome(w,c,base,rise,offs,tilt=-.02,weave=.3,n=48,cap=True,inner=True):
    """A hat: rings around the head, [(height above the base, how much wider than the head)], closed on top."""
    P0,N=loop(base,0,n,tilt,6); G=[]; cen=P0.mean(0)
    for h,o in offs: R=P0+N*o; R=R+np.array([0,1,0])*h; G.append(R)
    G=np.array(G); w.sheet(G,c,weave,wrap=True,mid=np.repeat(G.mean(1,keepdims=True),n,1))
    if inner: I=np.array([P0+N*(o-.003)+np.array([0,1,0])*h for h,o in offs[:3]]); w.sheet(I[::-1],[x*.6 for x in c],weave,wrap=True,flip=False)
    if cap: ctr=G[-1].mean(0)+[0,rise,0]; w.add(np.vstack([G[-1],ctr]),[[j,(j+1)%n,n] for j in range(n)],c,weave); w.add(np.vstack([G[-1],ctr]),[[(j+1)%n,j,n] for j in range(n)],c,weave)
    return G,N
def brim(w,c,ring0,N,r,th=.004,lift=lambda a:0.,weave=.3,n=48):
    a=np.arange(n)*2*pi/n; out=[]
    for k in(0,.35,.7,1): out.append(ring0+N*(r*k)+np.array([0,1,0])*np.array([lift(x)*k**1.6 for x in a])[:,None])
    U=np.array(out); D_=U-np.array([0,th,0]); w.sheet(U,c,weave,wrap=True,mid=D_); w.sheet(D_,c,weave,wrap=True,mid=U); w.sheet(np.array([U[-1],U[-1]+N*.0015-np.array([0,th/2,0]),D_[-1]]),c,weave,wrap=True,mid=np.repeat(((U[-1]+D_[-1])/2-N*.01)[None],3,0))
def crown():
    w=W(); g=(.86,.66,.26); d=(.66,.47,.16); n=80; P,N=loop(.155,.026,n,-.02,8); a=np.arange(n)/n; spike=np.abs(((a*8)%1)-.5)*2; top=.030+.040*spike**1.15
    rows_=[(0,0),(.010,.003),(.022,.002)]; G=[P+N*o+np.array([0,1,0])*h for h,o in rows_]+[P+N*(.002+.010*q)+np.array([0,1,0])*(.022+(top-.022)*q)[:,None] for q in(.35,.7,1)]; G=np.array(G); I=G-N[None]*.0042; w.sheet(G,g,0,I,wrap=True)
    for y,o,r in((.003,.002,.0030),(.021,.0035,.0022)): tube(w,P+N*o+np.array([0,y,0]),r,d,6,True)
    gem=[(.70,.10,.12),(.14,.30,.62),(.16,.50,.28),(.70,.10,.12)]
    for i in range(8):
        k=int(n*(i/8))%n; w.ball(P[k]+N[k]*.0135+np.array([0,top[k]+.003,0]),.0062,g); j=int(n*(i+.5)/8)%n; w.ball(P[j]+N[j]*.0045+np.array([0,.012,0]),.0068,gem[i%4],(1,1.15,1))
    return w
def tophat():
    w=W(); c=(.13,.12,.14); b=(.46,.12,.14); G,N=dome(w,c,.140,.002,[(0,.024),(.03,.022),(.075,.024),(.125,.030),(.150,.033),(.156,.030)],-.015); brim(w,c,G[0],N,.042,.005,lambda a:.014*abs(math.sin(a))**2); p=G[0]*.55+G[1]*.45; w.band(p+N*.001,N,.026,b,.003,.3,closed=True); return w
def beanie():
    w=W(); c=(.60,.22,.18); d=(.44,.15,.13); n=64; P0,N=loop(.095,0,n,-.03,6); rib=1+.0*N[:,:1]; a=np.arange(n); z=np.where(a%2==0,.0018,-.0008)[:,None]; G=[]
    for h,o,s in((.018,.034,0),(.055,.040,0),(.090,.036,.06),(.122,.022,.22),(.143,.0,.46),(.153,-.024,.76)): R=P0+N*(o+z); cen=R.mean(0); R=cen+(R-cen)*np.array([1-s*.6,1,1-s*.6])+np.array([0,h,0]); G.append(R)
    G=np.array(G); w.sheet(G,c,.3,wrap=True,mid=np.repeat(G.mean(1,keepdims=True)-[0,.02,0],n,1)); ct=G[-1].mean(0)+[0,.004,0]; w.add(np.vstack([G[-1],ct]),[[j,(j+1)%n,n] for j in range(n)]+[[(j+1)%n,j,n] for j in range(n)],c,.3)
    F=[]
    for h,o in((.022,.034),(-.004,.0375),(-.004,.0425),(.030,.0435),(.034,.0390)): F.append(P0+N*(o+z*1.3)+np.array([0,h,0]))
    F=np.array(F); w.sheet(F,d,.3,wrap=True,mid=np.repeat((P0+N*.038+[0,.014,0])[None],5,0)); g=np.random.default_rng(1)
    for i in range(46): y=1-2*(i+.5)/46; q=i*2.4; dd=np.array([math.sqrt(1-y*y)*math.cos(q),y,math.sqrt(1-y*y)*math.sin(q)]); w.ball(ct+[0,.018,0]+dd*.015,.0085*(1+.3*g.random()),(.90,.86,.78),seg=6,rings=4)
    return w
def point_ears(hh,ww,lean,base_x,c,inn,bend=0.,tip=1.,fold=.0):
    w=W()
    for s in(-1,1):
        base=np.array([s*base_x,.168,-.045]); up=nrm([s*lean,1,-.03]); side=nrm(np.cross(up,[0,0,1])); fw=nrm(np.cross(side,up)); G=[];H=[]
        for v in np.linspace(0,1,13):
            wd=ww*((1-v)**tip if tip<=1 else (1-v**tip)**.7)*(1+.12*math.sin(v*pi)); bb=fw*(bend*max(0,v-.4)**1.6)+np.array([0,-abs(bend)*.35*max(0,v-.4)**2,0]); q=base+up*hh*v+bb; R=[];Q=[]
            for u in np.linspace(-1,1,13): cup=-.014*(1-u*u)*(1-v*.7)*(ww/.034); R.append(q+side*wd*u+fw*(cup-.004)); Q.append(q+side*wd*u*.72+fw*(cup+.0028)+up*.002)
            G.append(R);H.append(Q)
        G=np.array(G);H=np.array(H); F=G+fw*.0052; w.sheet(G,c,.3,mid=F); w.sheet(F,c,.3,G); w.sheet(H[:11],inn,.3,mid=H[:11]-fw)
        for u in(-1,0,1): w.ball(base-up*.006+side*u*ww*.62,ww*.44,c,(1,.8,.9))
    return w
def catears(): return point_ears(.085,.036,.34,.066,(.15,.13,.14),(.74,.46,.46),tip=.95)
def bunny(): return point_ears(.235,.030,.13,.042,(.90,.87,.83),(.86,.60,.60),bend=.055,tip=2.2)
def sunglasses():
    w=W(); f=(.07,.07,.08); L_=(.05,.055,.07); br=[]
    for s in(-1,1):
        c0=np.array([s*.0475,.022]); L=[]
        for i in range(32): a=2*pi*i/32; e=2/3.2; x,y=c0+np.array([.0375*np.sign(math.cos(a))*abs(math.cos(a))**e,.0265*np.sign(math.sin(a))*abs(math.sin(a))**e-.004*abs(math.cos(a))*(math.sin(a)<0)]); L.append([x,y,0.])
        L=np.array(L); pts=np.array([hp(x,y)[0][2] for x,y,_ in L]); A=np.c_[L[:,:2],np.ones(32)]; k,_,_,_=np.linalg.lstsq(A,pts,rcond=None); k[0]*=.7; L[:,2]=A@k; L[:,2]+=max(0,(pts-L[:,2]).max())+.004; tube(w,L,.0027,f,7,True); m=L.mean(0)
        for o,fl in((.0012,1),(-.0012,0)): V=np.vstack([L+[0,0,o],m+[0,0,o+(.003 if fl else -.001)]]); w.add(V,[[j,(j+1)%32,32] if (fl) else [(j+1)%32,j,32] for j in range(32)],L_)
        w.add(np.array([m+[-.016,.012,.0042],m+[-.006,.014,.0045],m+[-.020,-.008,.0040],m+[-.026,-.006,.0036]]),[[0,1,2,3],[3,2,1,0]],(.42,.46,.52))
        e=L[int(np.argmax(s*L[:,0]+L[:,1]*.4))]; sd=[e+[s*.0015,.002,-.001]]
        for zz in np.linspace(e[2]-.02,-.075,7): h=B.ray_cast(Vector((s*.3,.030,zz)),Vector((-s,0,0))); sd.append(np.array([np.array(h[0])[0]+s*.0040,.0285,zz]))
        sd.append(sd[-1]+np.array([-s*.004,-.014,-.012])); tube(w,sd,.0026,f,6); br.append(L[int(np.argmin(s*L[:,0]-L[:,1]*.5))])
    a,b=br; m=(a+b)/2+[0,.003,.004]; tube(w,[a,(a+m)/2+[0,.002,.001],m,(b+m)/2+[0,.002,.001],b],.0027,f,7); return w
def monocle():
    w=W(); g=(.84,.65,.28); s=1; c0=np.array([.0475,.018]); L=np.array([[c0[0]+math.cos(a)*.0295,c0[1]+math.sin(a)*.0295,0] for a in np.arange(32)*2*pi/32]); pts=np.array([hp(x,y)[0][2] for x,y,_ in L]); A=np.c_[L[:,:2],np.ones(32)]; k,_,_,_=np.linalg.lstsq(A,pts,rcond=None); L[:,2]=A@k; L[:,2]+=max(0,(pts-L[:,2]).max())+.003; tube(w,L,.0026,g,8,True)
    tube(w,L*[1,1,1]+[0,0,-.0022],.0016,(.60,.45,.18),6,True); p=L[int(np.argmax(L[:,0]))]; u=np.linspace(0,1,34); ch=np.array([p*(1-x)+np.array([.092,-.085,.000])*x+np.array([.012*math.sin(x*pi),-.030*math.sin(x*pi),.006*math.sin(x*pi)]) for x in u])
    for i,q in enumerate(ch): w.ball(q,.0019,g if i%2 else (.66,.50,.20),(1,1.5,1) if i%2 else (1.4,.8,1.4),seg=6,rings=4)
    return w
def earrings():
    w=W(); g=(.86,.68,.30)
    for s in(-1,1):
        h=B.ray_cast(Vector((s*.3,-.022,-.060)),Vector((-s,0,0))); q=np.array(h[0]) if h[0] is not None else np.array([s*.085,-.022,-.06]); q=q+[s*.003,0,0]; w.ball(q,.0042,g); a=np.linspace(0,2*pi,25)[:-1]; c0=q+[s*.0015,-.0165,0]; tube(w,np.c_[np.full(24,c0[0]),c0[1]+np.sin(a)*.0150,c0[2]+np.cos(a)*.0150],.0021,g,7,True); w.ball(c0+[0,-.0215,0],.0052,(.16,.42,.50),(1,1.35,1))
    return w
def headphones():
    w=W(); c=(.16,.17,.20); a_=(.72,.20,.16); u=np.linspace(-1,1,31); P=np.array([[math.sin(x*1.50)*.130,.024+math.cos(x*1.50)*.216,-.052] for x in u]); N=nrm(P-np.array([0,.06,-.052])); w.band(P,N,.026,c,.007,.3); w.band(P[7:-7]-N[7:-7]*.004,-N[7:-7],.030,(.26,.26,.30),.008,.3)
    for s in(-1,1):
        m=np.array([s*.114,.022,-.052]); ax=np.array([s,0,0]); n=28; A=np.arange(n)*2*pi/n; o=np.c_[np.zeros(n),np.sin(A)*1.15,np.cos(A)]
        prof=[(-.026,.020,(.26,.26,.30)),(-.026,.036,(.26,.26,.30)),(-.016,.041,(.26,.26,.30)),(-.005,.039,(.26,.26,.30)),(.000,.041,c),(.012,.040,c),(.019,.032,c),(.021,.028,a_),(.022,.010,a_)]
        R=np.array([m+ax*x+o*r for x,r,_ in prof]); 
        for i in range(len(prof)-1): w.sheet(R[i:i+2],prof[i+1][2],.1 if i<3 else 0,wrap=True,mid=np.repeat((m-ax*.004)[None,None],2,0).repeat(n,1))
        w.add(np.vstack([R[-1],m+ax*.022]),[[j,(j+1)%n,n] for j in range(n)]+[[(j+1)%n,j,n] for j in range(n)],a_); w.add(np.vstack([R[0],m-ax*.024]),[[j,(j+1)%n,n] for j in range(n)]+[[(j+1)%n,j,n] for j in range(n)],(.10,.10,.12))
        e=P[0] if s<0 else P[-1]; w.band(np.array([e+[0,.014,0],(e+m)/2+ax*.012,m+ax*.018+[0,.012,0]]),np.tile(ax,(3,1)),.014,(.50,.52,.56),.005)
    return w
def straw():
    w=W(); c=(.84,.68,.38); d=(.72,.56,.29); b=(.16,.30,.22); G,N=dome(w,c,.130,.012,[(0,.026),(.025,.026),(.055,.020),(.078,.006),(.090,-.016),(.095,-.04)],-.015,.9)
    brim(w,c,G[0],N,.090,.005,lambda a:-.012+.010*math.sin(a*3+.6)+.006*math.sin(a*5),.9)
    for k in(.25,.5,.75,.98): a=np.arange(48)*2*pi/48; L=np.array([(-.012+.010*math.sin(x*3+.6)+.006*math.sin(x*5))*k**1.6 for x in a]); tube(w,G[0]+N*(.090*k)+np.array([0,1,0])*(L+.001)[:,None],.0018,d,5,True)
    p=G[0]*.5+G[1]*.5; w.band(p+N*.001,N,.022,b,.003,.3,closed=True); return w
def antlers():
    w=W(); c=(.46,.33,.22); t=(.82,.74,.60)
    def br(P,r0,r1):
        P=np.array(P); u=np.linspace(0,1,len(P)); v=np.linspace(0,1,14); Q=np.c_[[np.interp(v,u,P[:,k]) for k in range(3)]].T
        for _ in range(4): Q[1:-1]=(Q[:-2]+2*Q[1:-1]+Q[2:])/4
        r=r0+(r1-r0)*v; k=9; tube(w,Q[:k+1],r[:k+1],c,8); tube(w,Q[k:],r[k:],t,8)
    for s in(-1,1):
        q,n,_=near(onhead(dr(s*40,58))); q=q-n*.004; f=lambda x,y,z:q+np.array([s*x,y,z]); w.ball(q+n*.008,.0135,(.34,.24,.16),(1.1,.7,1.1))
        br([f(0,0,0),f(.035,.045,-.012),f(.075,.095,-.030),f(.088,.150,-.020),f(.078,.205,.006)],.0098,.0020); br([f(.030,.040,-.010),f(.040,.062,.030),f(.036,.095,.058)],.0070,.0016); br([f(.078,.105,-.030),f(.112,.128,-.018),f(.138,.168,.000)],.0066,.0015); br([f(.087,.148,-.022),f(.070,.178,-.050),f(.056,.215,-.064)],.0058,.0014)
    return w
def moustache():
    w=W(); c=(.20,.13,.09)
    for s in(-1,1):
        for k,(dy,wd) in enumerate(((0,1),(.0035,.72),(-.0035,.70))):
            P=[];u=np.linspace(0,1,13)
            for x in u: X=s*(.0015+.046*x); Y=-.0405+dy*(1-x)-.010*math.sin(x*pi*.85)+.022*max(0,x-.62)**1.3*2.2; q,n=hp(X,Y,.0035+.004*math.sin(min(1,x*1.4)*pi)); P.append(q+np.array([0,0,.010*max(0,x-.7)*2]))
            tube(w,P,1.,c,7,taper=wd*np.interp(u,[0,.12,.45,.8,1],[.0050,.0066,.0058,.0030,.0009]))
    return w
def shortmo():
    w=W(); g=np.random.default_rng(4)
    for s in(-1,1):           # two thick halves with a small gap under the nose
        for r in range(7):
            v=r/6
            for k in range(6):
                u=(k+.5)/6; X=s*(.0012+.0195*u*(1+.10*v)); Y=-.0325-.0105*v-.0012*u; h=.0052*(1-.35*u*u)*(1-.25*abs(v-.45)); P=[]
                for x in(0,.5,1): q,n=hp(X+s*.0016*x+g.normal(0,.0003),Y-.0052*x,h*(1-.35*x*x)); P.append(q)
                j=g.uniform(.8,1.25); tube(w,P,1.,(.050*j,.040*j,.036*j),6,taper=np.array([.0030,.0030,.0011]))
    return w
ALL2=[('Crown',crown),('Top hat',tophat),('Beanie',beanie),('Cat ears',catears),('Bunny ears',bunny),('Sunglasses',sunglasses),('Monocle',monocle),('Earrings',earrings),('Headphones',headphones),('Straw hat',straw),('Antlers',antlers),('Moustache',moustache),('Short moustache',shortmo)]
if __name__=='__main__':
    only=sys.argv[1:]; F='/root/av/extras.pkl'; out=pickle.load(open(F,'rb')); bpy.ops.wm.read_factory_settings(use_empty=True)
    for n,f in ALL2:
        if only and n.split()[0] not in only: continue
        try: out[n]=build(f(),'extra_'+n.replace(' ','_').lower(),512)
        except Exception as e: import traceback; traceback.print_exc(); print('FAILED',n)
    pickle.dump(out,open(F,'wb'))
