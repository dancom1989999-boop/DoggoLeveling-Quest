from wearable import *
pi=math.pi
def neck(w,c=(.86,.70,.58)): pass
def soldier():
    w=W(); cream=(.84,.80,.70); tan=(.58,.40,.24); br=(.27,.15,.08); mt=(.66,.60,.48); w.full(0,12,-.002,cream,.2); w.collar(.20,2*pi-.20,11.0,.022,.004,cream,fold=.026,foldout=.016,point=.010)
    for y in(9.7,8.6,7.4,6.2,5.0,3.8): w.button(0,y,.0052,(.93,.91,.84),.0)
    op=lambda x:np.interp(x,[3.2,5,8,10.6],[.62,.48,.40,.30]); w.shell(3.3,10.9,op,lambda x:2*pi-op(x),.004,tan,.006,.25,nu=44,nv=20)
    for sd in(1,-1): w.shell(6.6,10.9,lambda x:sd*op(x),lambda x:sd*(op(x)+np.interp(x,[6.6,9.4,10.9],[.02,.42,.22])),.010,(.52,.35,.20),.003,.25,nu=6,nv=10); w.shell(5.3,6.4,sd*.80,sd*1.20,.011,(.54,.37,.22),.003,.25,nu=6,nv=4); w.button(sd*1.0,6.25,.005,mt,.015)
    w.collar(.34,2*pi-.34,10.7,.020,.012,tan,fold=.030,foldout=.020,off=.010,point=.006,weave=.25)
    for sd in(1,-1): w.strap([(sd*.52,1.2),(sd*.55,4),(sd*.62,7),(sd*1.0,9.3),(sd*1.6,9.75),(pi-(1-sd)*pi+(-sd)*.55 if 0 else sd*2.5,8.6),(sd*2.75,6),(sd*2.75,1.2)],.019,.0125,br,.004,40); w.box(*[x[0] for x in surf(np.array([sd*.60]),np.array([6.0]),np.array([.0165]))][:1],[1,0,0],[0,1,0],[0,0,1],.0125,.0085,.002,mt)
    w.strap([(-.60,4.9),(0,4.95),(.60,4.9)],.017,.0125,br,.004); w.strap([(2.2,7.6),(pi,7.7),(2*pi-2.2,7.6)],.019,.014,br,.004)
    T=np.linspace(0,2*pi,49)[:-1]; p,n=surf(T,np.full(48,1.35),np.full(48,.007)); w.band(p,n,.030,br,.005,closed=True); w.box(surf(np.array([0.]),np.array([1.35]),np.array([.013]))[0][0],[1,0,0],[0,1,0],[0,0,1],.019,.016,.003,mt); return w
def coat():
    w=W(); g=(.17,.24,.19); d=(.12,.17,.14); gold=(.76,.60,.30); w.full(0,12,-.002,(.80,.78,.72),.2); w.collar(.15,2*pi-.15,11.0,.026,.003,(.82,.80,.74)); w.strap([(0,11.2),(0,10.2),(0,8.6),(0,6.5)],.022,.004,(.40,.10,.10),.004)
    ov=lambda x:np.interp(x,[0,7.2,9,10.6],[-.34,-.34,.18,.30]); w.shell(0.05,10.9,ov,lambda x:2*pi-np.interp(x,[0,7.2,9,10.6],[-.32,-.32,.18,.30]),.005,g,.007,.3,nu=48,nv=26,wave=.0022)
    for sd in(1,-1): w.shell(7.0,10.9,lambda x:sd*np.interp(x,[7,7.2,9,10.6],[-.02,-.05,.17,.29]),lambda x:sd*np.interp(x,[7.0,9.5,9.6,10.9],[.05,.98,.72,.50]),.0125,d,.0035,.3,nu=8,nv=14)
    for sd in(1,-1):
        for y in(6.4,5.0,3.6,2.2): w.button(sd*.34,y,.0075,gold,.0125)
        w.shell(2.2,2.9,sd*.85,sd*1.35,.013,d,.003,.3,nu=6,nv=3); w.strap([(sd*1.45,8.3),(sd*1.50,9.0),(sd*1.45,9.75),(sd*1.3,10.4)],.030,.014,d,.004); w.button(sd*1.32,10.2,.0055,gold,.018)
    w.collar(.33,2*pi-.33,10.7,.026,.014,g,fold=.040,foldout=.028,off=.012,point=.012,weave=.3); T=np.linspace(0,2*pi,49)[:-1]; p,n=surf(T,np.full(48,2.95),np.full(48,.013)); w.band(p,n,.024,(.20,.12,.08),.005,closed=True); w.box(surf(np.array([0.]),np.array([2.95]),np.array([.019]))[0][0],[1,0,0],[0,1,0],[0,0,1],.016,.014,.003,gold); return w
def hoodie():
    w=W(); c=(.34,.37,.42); d=(.26,.29,.33); w.full(0,12,lambda x:.003+.0025*math.sin(x*2.1)*(x<8),c,.3,nu=48,nv=30)
    T=np.linspace(0,2*pi,49)[:-1]; p,n=surf(T,np.full(48,.35),np.full(48,.005)); w.band(p,n,.034,d,.004,.3,closed=True)
    w.shell(1.3,3.9,lambda x:-np.interp(x,[1.3,2.7,3.9],[.95,.95,.62]),lambda x:np.interp(x,[1.3,2.7,3.9],[.95,.95,.62]),.007,d,.005,.3,nu=18,nv=8)
    # the hood lies on the back: a thick roll around the neck that hangs down behind
    n=36; A=np.linspace(.42,2*pi-.42,n); G=[]
    for k in range(9):
        b=2*pi*k/8; R=[]
        for a in A: back=.5-.5*math.cos(a); o=np.array([math.sin(a),0,math.cos(a)]); r=.016+.018*back; c0=surf(np.array([a]),np.array([10.6-.9*back]),np.array([.012+.016*back]))[0][0]+[0,.006,0]; R.append(c0+o*math.cos(b)*r+np.array([0,1,0])*math.sin(b)*r*1.15)
        G.append(R)
    G=np.array(G); w.sheet(G,c,.3,mid=G[:-1].mean(0)[None]); w.ball(G[:-1,0].mean(0),.0165,c); w.ball(G[:-1,-1].mean(0),.0165,c)
    Q=np.array([[surf(np.array([pi+u*.62*(1-.55*v**1.6)]),np.array([9.9-3.7*v]),np.array([.013+.028*math.sin(pi*min(1,v*1.02)**.7)*(1-.5*u*u)+.002]))[0][0] for u in np.linspace(-1,1,13)] for v in np.linspace(0,1,10)]); w.sheet(Q,c,.3,flip=False)
    for sd in(1,-1): P=np.array([(sd*.16,9.9),(sd*.15,9.0),(sd*.17,8.0),(sd*.16,7.3)]); w.strap(P,.006,.010,(.86,.84,.78),.005,14); w.ball(surf(np.array([sd*.16]),np.array([7.2]),np.array([.014]))[0][0],.006,(.70,.66,.58),(1,1.5,1))
    return w
def vest():
    w=W(); wh=(.90,.89,.86); v=(.20,.20,.25); d=(.14,.14,.18); w.full(0,12,lambda x:-.001+.002*math.sin(x*3),wh,.1,nv=26); w.collar(.10,2*pi-.10,11.0,.020,.002,wh,fold=.030,foldout=.020,point=.014)
    w.strap([(0,10.7),(0,9.6),(0,8),(0,6.0)],.026,.006,(.50,.12,.13),.005); w.box(surf(np.array([0.]),np.array([10.75]),np.array([.010]))[0][0],[1,0,0],[0,1,0],[0,0,1],.012,.011,.007,(.52,.13,.14))
    op=lambda x:np.interp(x,[0,.5,1.2,5.6,8.6,10.2],[.30,.16,.0,.0,.44,.50]); arm=lambda x:np.interp(x,[0,5.4,6.4,8.0,9.2,10.4],[pi-.001,pi-.001,pi-.001,pi-.001,pi-.001,pi-.001]); w.shell(.2,10.3,op,lambda x:2*pi-op(x),.006,v,.005,.25,nu=48,nv=24)
    for sd in(1,-1): w.shell(5.6,10.3,lambda x:sd*op(x),lambda x:sd*(op(x)+np.interp(x,[5.6,8.2,10.3],[.03,.30,.20])),.011,d,.003,.25,nu=5,nv=12); w.shell(3.2,3.6,sd*.55,sd*.98,.0115,d,.003,.25,nu=5,nv=3)
    for y in(5.2,4.1,3.0,1.9): w.button(0,y,.0055,(.72,.64,.46),.011)
    P=[(.05,4.1),(.30,3.7),(.55,3.5),(.72,3.45)]; w.strap(P,.0035,.0145,(.78,.66,.36),.003,14); w.strap([(1.75,3.0),(2.5,2.8),(pi,2.75),(2*pi-2.5,2.8),(2*pi-1.75,3.0)],.018,.011,d,.003); return w
def armour():
    w=W(); st=(.56,.58,.61); dk=(.38,.40,.43); le=(.26,.16,.10); go=(.70,.56,.30); w.full(0,12,-.003,(.22,.20,.20),.3); 
    bulge=lambda x:.006+.010*math.exp(-((x-6.3)/2.2)**2); w.full(3.0,9.7,bulge,st,0,nu=56,nv=18,close=False)
    for y,o in((2.9,.011),(2.1,.0095),(1.3,.008)): w.shell(y-.95,y+.15,0,2*pi,o-.002,dk if y in(2.1,) else st,.005,0,nu=56,nv=4)
    T=np.linspace(0,2*pi,57)[:-1]
    for y,o,wd in((9.55,.007,.010),(3.05,.0155,.009)): p,n=surf(T,np.full(56,y),np.full(56,o)); w.band(p,n,wd,go,.004,closed=True)
    w.strap([(0,3.2),(0,5),(0,7),(0,9.4)],.012,.0155,dk,.006)
    for sd in(1,-1):
        w.strap([(sd*.10,7.2),(sd*.5,7.9),(sd*1.0,8.3)],.007,.016,dk,.0035); w.strap([(sd*.10,5.4),(sd*.5,5.9),(sd*1.05,6.1)],.007,.0165,dk,.0035)
        for k,(y0,y1,o,wd) in enumerate(((5.2,7.3,.014,.80),(6.4,8.5,.020,.95),(7.5,9.75,.027,1.08))):      # shoulder plates, one over the other
            f=lambda x,y0=y0,y1=y1,wd=wd:wd*math.sqrt(max(.05,1-(.72*(y1-x)/(y1-y0))**2)); m=pi/2; lo=(lambda x:m-f(x)) if sd>0 else (lambda x:2*pi-m-f(x)); hi=(lambda x:m+f(x)) if sd>0 else (lambda x:2*pi-m+f(x)); cc=[st,dk,st][k]; w.shell(y0,y1,lo,hi,o,cc,.004,0,nu=18,nv=8)
            T=np.linspace(lo(y0),hi(y0),20); p,n=surf(T,np.full(20,y0+.12),np.full(20,o+.003)); w.band(p,n,.007,go,.004)
        w.button(sd*.62,8.95,.007,go,.012)
    w.collar(.0,2*pi,10.4,.030,.010,dk,off=.004,nu=40); T=np.linspace(0,2*pi,49)[:-1]; p,n=surf(T,np.full(48,.55),np.full(48,.011)); w.band(p,n,.026,le,.005,closed=True); w.box(surf(np.array([0.]),np.array([.55]),np.array([.016]))[0][0],[1,0,0],[0,1,0],[0,0,1],.017,.014,.003,go); return w
def scarf():
    w=W(); k=(.66,.62,.54); r=(.52,.16,.15); S=np.linspace(0,12,60); T=np.linspace(0,2*pi,72,endpoint=False)
    G=np.array([surf(T,x,np.array([.004+.0022*abs(math.sin(t*18))-.0016*(abs(math.sin(t*1.5))<.10) for t in T]))[0] for x in S[::2]]); w.sheet(G,k,.2,wrap=True)
    for e in(0,-1): ctr=G[e].mean(0); w.add(np.vstack([G[e],ctr]),[[(j+1)%72,j,72] if e==0 else [j,(j+1)%72,72] for j in range(72)],k)
    p,n=surf(np.linspace(0,2*pi,49)[:-1],np.full(48,.35),np.full(48,.006)); w.band(p,n,.036,(.58,.54,.46),.004,.3,closed=True)
    for j,(y0,R,rr,ph) in enumerate(((.290,.083,.020,0),(.312,.078,.019,1.4),(.332,.071,.016,2.9))):      # the scarf goes round three times
        n=44; G=[]
        for q in range(9):
            b=2*pi*q/8; L=[]
            for i in range(n): a=2*pi*i/n; f=rr*(1+.10*math.sin(a*3+ph)+.05*math.sin(a*7+ph*2)); o=np.array([math.sin(a),0,math.cos(a)]); c0=np.array([0,y0+.006*math.sin(a*2+ph)-(.016 if j==0 else .006)*max(0,math.cos(a)),-.006])+o*(R+.006*math.cos(a*2+ph))*np.array([1.06,1,.98]); L.append(c0+o*math.cos(b)*f*.95+np.array([0,1,0])*math.sin(b)*f*(1+.08*math.sin(a*11)))
            G.append(L)
        G=np.array(G); w.sheet(G,r if j!=1 else (.47,.14,.13),.3,wrap=True,mid=G[:-1].mean(0)[None])
    for x0,l,o in((-.52,5.2,.016),(-.30,4.0,.020)):
        Q=np.array([[surf(np.array([x0+u*.17+.02*v]),np.array([9.9-l*v]),np.array([o+.004*math.cos(u*6)*(1-.3*v)+.012*(1-v)**2]))[0][0] for u in np.linspace(-1,1,9)] for v in np.linspace(0,1,12)]); w.sheet(Q,r,.3,Q-np.array([0,0,.006]),flip=True)
        for u in np.linspace(-.9,.9,8): a=surf(np.array([x0+u*.17+.02]),np.array([9.9-l]),np.array([o]))[0][0]; b=a-np.array([0,.020,.001]); w.band(np.array([a,(a+b)/2+[0,0,.002],b]),np.tile([0,0,1.],(3,1)),.0042,(.60,.22,.20),.003)
    return w
def fur():
    w=W(); c=(.26,.20,.17); d=(.20,.15,.13); f=(.82,.76,.66); w.full(0,12,-.002,(.30,.30,.34),.3); op=lambda x:np.interp(x,[0,7.5,9.2,10.6],[.06,.03,.16,.34]); w.shell(.05,10.8,op,lambda x:2*pi-op(x),lambda x:.005+.004*abs(math.sin(x*1.35)),c,.008,.25,nu=48,nv=40)
    for sd in(1,-1): w.shell(2.2,3.5,sd*.60,sd*1.10,.016,d,.004,.25,nu=6,nv=4)
    for y in(6.0,4.4,2.8,1.2):
        w.strap([(-.16,y),(0,y+.02),(.16,y)],.007,.016,(.62,.50,.34),.003,8)
        for sd in(1,-1): w.ball(surf(np.array([sd*.17]),np.array([y]),np.array([.020]))[0][0],.0062,(.50,.34,.20),(1.9,1,1))
    h=Hair(); R=np.random.default_rng(2)      # tufts of fur round the neck, and a row at the hem
    def tuft(p,n,t,L,wd):
        t=nrm(t); P=np.array([p-n*.006,p+n*.006+t*L*.35,p+n*.007+t*L*.72,p+n*.001+t*L]); N=np.tile(n,(4,1)); h.lock(P,N,wd,th=.6,root=.8,belly=.4,ring=5)
    for ring_,(y,o,cnt) in enumerate(((9.75,.012,34),(10.15,.020,36),(10.5,.026,34),(10.85,.024,30),(11.2,.014,26))):
        for i in range(cnt):
            a=.22+(2*pi-.44)*(i+.5*(ring_%2)+R.uniform(-.2,.2))/cnt; p,n=surf(np.array([a]),np.array([y]),np.array([o])); o_=nrm(np.array([math.sin(a),.25,math.cos(a)])); tuft(p[0],o_,np.array([math.sin(a)*.9+R.uniform(-.4,.4),-.9+R.uniform(-.2,.5),math.cos(a)*.9]),.044*R.uniform(.8,1.25),.0110)
    m=h.done(); w.add(m['v'],m['tris'][0][:, ::1],f,.3); return w
ALL=[('Soldier',soldier),('Long coat',coat),('Hoodie',hoodie),('Suit',vest),('Armour',armour),('Scarf',scarf),('Fur coat',fur)]
if __name__=='__main__':
    only=sys.argv[1:]; F='/root/av/bodies.pkl'; out=pickle.load(open(F,'rb')) if only and os.path.exists(F) else {}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n,f in ALL:
        if only and n.split()[0] not in only: continue
        out[n]=build(f(),'body_'+n.replace(' ','_').lower(),1024)
    pickle.dump(out,open(F,'wb'))
