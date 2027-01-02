# Seven more outfits.
from bodies import *
def ringband(w,y,o,wd,c,th=.004,we=.3,n=48):
    T=np.linspace(0,2*pi,n+1)[:-1]; p,N=surf(T,np.full(n,y),np.full(n,o)); w.band(p,N,wd,c,th,we,closed=True)
def tshirt():
    w=W(); c=(.86,.85,.81); r=(.22,.34,.46); w.full(0,10.35,lambda x:.002+.0026*math.sin(x*2.3)*(x<7),c,.3,nu=48,nv=28,close=False); w.full(9.6,12,-.004,(.84,.68,.56),0,nu=40,nv=8)
    ringband(w,10.3,.003,.014,r); ringband(w,.15,.004,.018,c)
    for sd in(1,-1): w.shell(7.6,9.9,(pi/2-.62) if sd>0 else (3*pi/2-.62),(pi/2+.62) if sd>0 else (3*pi/2+.62),.008,r,.004,.3,nu=14,nv=8)
    for y in(6.9,6.35): ringband(w,y,.0045,.019,r,.0016)
    return w
def leather():
    w=W(); c=(.17,.13,.12); d=(.11,.085,.08); z=(.66,.66,.68); w.full(0,12,-.002,(.72,.70,.66),.3); op=lambda x:np.interp(x,[0,2,6.5,9,10.6],[.10,.10,.16,.40,.52]); w.shell(.6,10.9,op,lambda x:2*pi-op(x),lambda x:.005+.003*abs(math.sin(x*1.9+.5)),c,.006,0,nu=48,nv=34)
    ringband(w,.55,.008,.036,d,.005,0)
    for sd in(1,-1):
        w.shell(6.4,10.9,lambda x:sd*op(x),lambda x:sd*(op(x)+np.interp(x,[6.4,9.3,9.4,10.9],[.05,.66,.52,.30])),.014,d,.004,0,nu=8,nv=14); w.strap([(sd*.11,.8),(sd*.11,2.5),(sd*.17,6.3),(sd*.38,8.9)],.0055,.0125,z,.003,24); w.strap([(sd*.62,2.1),(sd*.95,3.9)],.0045,.0125,z,.003,10)
        for y in(9.2,8.9,9.5): w.button(sd*(1.32),y,.0042,z,.014)
        w.strap([(sd*.75,9.55),(sd*1.1,9.75),(sd*1.5,9.5)],.020,.0115,d,.004)
    w.strap([(-.30,5.9),(-.62,6.35)],.0045,.0125,z,.003,8); w.collar(.44,2*pi-.44,10.7,.028,.012,d,fold=.040,foldout=.028,off=.010,point=.014)
    w.box(surf(np.array([.0]),np.array([.55]),np.array([.013]))[0][0],[1,0,0],[0,1,0],[0,0,1],.014,.013,.003,z); return w
def sweater():
    w=W(); c=(.30,.44,.36); k=(.88,.84,.74); n=96; S=np.linspace(0,10.9,46); T=np.linspace(0,2*pi,n,endpoint=False); G=np.array([surf(T,x,.006+.0026*(np.arange(n)%2)*1.+.0018*math.sin(x*2.2)*np.ones(n))[0] for x in S]); w.sheet(G,c,.3,wrap=True)
    for e,y in((0,0),(-1,1)): ctr=G[e].mean(0); w.add(np.vstack([G[e],ctr]),[[(j+1)%n,j,n] if e==0 else [j,(j+1)%n,n] for j in range(n)],c)
    for y0 in(7.6,5.9): 
        for d_,a in((.50,.014),(0,.020),(-.50,.014)):
            t=np.linspace(0,2*pi,145)[:-1]; zz=y0+d_+(.22*np.sign(np.sin(t*12)) if d_==0 else 0); p,N=surf(t,np.full(144,y0+d_) if d_ else zz,np.full(144,.0085)); w.band(p,N,a,k,.0022,.3,closed=True)
    ringband(w,.35,.008,.040,(.25,.37,.30),.006)
    for q,o,h in((10.7,.010,.030),): w.collar(0,2*pi,q,.034,.004,(.25,.37,.30),fold=.030,foldout=.014,off=.006,nu=48,weave=.3)
    return w
def overalls():
    w=W(); d=(.22,.32,.48); s_=(.80,.62,.30); sh=(.84,.80,.68); w.full(0,12,lambda x:.001+.002*math.sin(x*2.4),sh,.3,nu=48,nv=26); w.collar(.20,2*pi-.20,11.0,.022,.004,sh,fold=.026,foldout=.016,point=.010)
    w.full(0,3.4,.0065,d,.3,nu=48,nv=10,close=False); ringband(w,3.35,.007,.020,(.18,.27,.41)); w.shell(3.3,7.9,lambda x:-np.interp(x,[3.3,7.9],[.95,.62]),lambda x:np.interp(x,[3.3,7.9],[.95,.62]),.0075,d,.005,.3,nu=20,nv=12); w.shell(5.0,7.0,-.34,.34,.0135,(.18,.27,.41),.003,.3,nu=10,nv=6)
    w.strap([(-.34,6.9),(0,6.85),(.34,6.9)],.003,.0175,s_,.002,10)
    for sd in(1,-1):
        w.strap([(sd*.54,7.6),(sd*.62,8.8),(sd*.95,9.7),(sd*1.9,9.7),(sd*2.55,8.2),(sd*2.82,5.5),(sd*2.9,3.4)],.024,.011,d,.004,40,.3); w.button(sd*.545,7.7,.0085,s_,.017); w.button(sd*1.05,2.9,.006,s_,.012); w.shell(.5,2.3,sd*.55,sd*1.05,.0115,(.18,.27,.41),.003,.3,nu=6,nv=4)
    return w
def track():
    w=W(); c=(.16,.20,.36); k=(.88,.87,.84); w.full(0,12,lambda x:.004+.0022*math.sin(x*2.0),c,.2,nu=48,nv=28); w.strap([(0,.2),(0,3),(0,6),(0,8.5),(0,10.9)],.006,.009,(.70,.70,.72),.003,26)
    for sd in(1,-1):
        for o in(-.11,.11): w.strap([(sd*(pi/2+o*.9),1.0),(sd*(pi/2+o),5),(sd*(pi/2+o*1.15),8.2),(sd*(pi/2+o*1.6),9.6),(sd*(pi/2+o*2.6),10.3)],.0085,.0085,k,.0018,26)
        w.strap([(sd*.55,1.4),(sd*.78,3.2)],.004,.0085,k,.002,8); w.shell(7.2,10.6,lambda x:sd*np.interp(x,[7.2,10.6],[.06,.04]),lambda x:sd*np.interp(x,[7.2,8.9,10.6],[.10,.95,1.05]),.0075,k,.0025,.2,nu=10,nv=10)
    w.collar(.06,2*pi-.06,10.7,.040,.004,c,off=.006,nu=40,weave=.2); ringband(w,.35,.007,.034,(.12,.15,.28)); p=surf(np.array([0.]),np.array([9.7]),np.array([.014]))[0][0]; w.ball(p,.0052,(.70,.70,.72),(.8,1.5,.8)); return w
def kimono():
    w=W(); c=(.34,.18,.28); u=(.86,.82,.74); ob=(.20,.24,.34); g=(.76,.60,.32); w.full(0,12,-.003,(.84,.68,.56),0)
    def wrap(off,c_,sd,e,nn=46):      # one side over the other
        a=lambda x:np.interp(x,[0,3.4,9.2,11.0],[-.55,-.48,.10,.38])+e; b=lambda x:min(2*pi-np.interp(x,[0,3.4,9.2,11.0],[.0,.0,.10,.38])-e,2*pi+a(x)-.02)
        w.shell(.05,11.0,(a if sd>0 else lambda x:-b(x)),(b if sd>0 else lambda x:-a(x)),off,c_,.0045,.3,nu=nn,nv=24)
    wrap(.001,u,-1,-.03); wrap(.005,c,-1,.03); wrap(.0165,c,1,.03)
    w.strap([(.44,11.1),(.16,9.4),(-.18,6.6),(-.46,3.6)],.022,.0235,ob,.004,30,.3); w.strap([(-.44,11.1),(-.16,9.4),(.10,7.6)],.022,.0125,ob,.004,20,.3); w.strap([(.44,11.2),(1.4,10.8),(pi,10.7),(2*pi-1.4,10.8),(2*pi-.44,11.2)],.024,.0235,ob,.005,40,.3)
    w.full(1.7,4.1,.0265,ob,.3,nu=48,nv=8,close=False); ringband(w,4.05,.025,.010,ob); ringband(w,1.75,.025,.010,ob); ringband(w,2.9,.0285,.010,g,.004)
    R=np.random.default_rng(6)
    for i in range(20):
        t,y=R.uniform(.55,2*pi-.55),R.choice([R.uniform(.3,1.2),R.uniform(4.9,8.8)]); p,n=surf(np.array([t]),np.array([y]),np.array([.0220])); p,n=p[0],n[0]; a=nrm(np.cross(n,[0,1,0])); b=np.cross(n,a); r=R.uniform(.008,.013); col=[(.88,.62,.60),(.90,.84,.74)][i%2]
        for k in range(5): an=2*pi*k/5+t; d1=a*math.cos(an)+b*math.sin(an); q=np.cross(n,d1); w.add([p,p+d1*r*.55+q*r*.38,p+d1*r,p+d1*r*.55-q*r*.38],[[0,1,2,3],[3,2,1,0]],col)
        w.ball(p,r*.20,g,(1,1,1),6,4)
    b=surf(np.array([pi]),np.array([2.9]),np.array([.037]))[0][0]; w.box(b,[1,0,0],[0,1,0],[0,0,-1],.044,.030,.022,ob); w.box(b-[0,0,.020],[1,0,0],[0,1,0],[0,0,-1],.014,.033,.006,g); return w
def puffer():
    w=W(); c=(.80,.46,.16); d=(.22,.22,.25); w.full(0,12,-.002,d,.3); q=lambda x:.006+.020*abs(math.sin(x*pi/1.35))**.55; op=.035; w.shell(.05,10.75,op,2*pi-op,q,c,.006,0,nu=52,nv=64); w.strap([(0,.2),(0,3),(0,6),(0,8.5),(0,10.7)],.010,.014,(.62,.62,.64),.004,26)
    n=40; A=np.linspace(.10,2*pi-.10,n); G=[]      # the stuffed collar
    for k in range(11):
        b=2*pi*k/10; G.append([surf(np.array([a]),np.array([11.0]),np.array([.012]))[0][0]+[0,.018,0]+np.array([math.sin(a),0,math.cos(a)])*math.cos(b)*.017+np.array([0,1,0])*math.sin(b)*.028 for a in A])
    G=np.array(G); w.sheet(G,c,0,mid=G[:-1].mean(0)[None]); w.ball(G[:-1,0].mean(0),.018,c,(1,1.5,1)); w.ball(G[:-1,-1].mean(0),.018,c,(1,1.5,1))
    for sd in(1,-1): w.strap([(sd*.52,1.4),(sd*.80,3.4)],.012,.030,d,.005,10)
    w.shell(8.5,9.3,-.95,-.45,.030,d,.003,.3,nu=8,nv=4); return w
ALL3=[('T-shirt',tshirt),('Leather jacket',leather),('Sweater',sweater),('Overalls',overalls),('Tracksuit',track),('Kimono',kimono),('Puffer',puffer)]
if __name__=='__main__':
    only=sys.argv[1:]; F='/root/av/bodies.pkl'; out=pickle.load(open(F,'rb')); bpy.ops.wm.read_factory_settings(use_empty=True)
    for n,f in ALL3:
        if only and n.split()[0] not in only: continue
        try: out[n]=build(f(),'body_'+n.replace(' ','_').lower(),1024)
        except Exception: import traceback; traceback.print_exc(); print('FAILED',n)
    pickle.dump(out,open(F,'wb'))
