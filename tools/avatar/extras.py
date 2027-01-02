from wearable import *
from hair import B
from mathutils import Vector
pi=math.pi
def hp(x,y,off=.0,front=True):
    """The point of the face at x, y as seen from the front (or the back)."""
    h=B.ray_cast(Vector((x,y,.5 if front else -.5)),Vector((0,0,-1 if front else 1))); q,n,_=near(np.array(h[0]) if h[0] is not None else np.array([x,y,0])); return q+n*off,n
def loop(y,off,n=64,tilt=0.,soft=3):
    """Around the head at this height."""
    P=[];N=[]
    for i in range(n):
        a=2*pi*i/n; d=np.array([math.sin(a),0,math.cos(a)]); c=np.array([0,y+tilt*d[2],C[2]]); h=B.ray_cast(Vector(c+d*.3),Vector(-d)); q=np.array(h[0]); P.append(q); N.append(d)
    P=np.array(P); N=np.array(N); R=np.linalg.norm((P-np.array([0,0,C[2]]))[:,[0,2]],axis=1)
    for _ in range(soft): R=np.maximum(R,(np.roll(R,1)+np.roll(R,-1)+R)/3)
    P[:,0]=N[:,0]*(R+off); P[:,2]=C[2]+N[:,2]*(R+off); return P,N
def tube(w,P,r,c,seg=7,closed=False,taper=None,weave=0.):
    P=np.asarray(P,float); T=nrm(np.roll(P,-1,0)-np.roll(P,1,0) if closed else np.gradient(P,axis=0)); up=np.array([.13,.97,.2]); U=nrm(np.cross(T,up)); V=np.cross(T,U); R=np.broadcast_to(np.asarray(r if taper is None else r*taper,float),(len(P),)); A=2*pi*np.arange(seg)/seg
    G=np.array([P+(U*math.cos(a)+V*math.sin(a))*R[:,None] for a in A]+[P+U*R[:,None]]); 
    if closed: G=np.concatenate([G,G[:,:1]],1)
    w.sheet(G,c,weave,mid=(np.concatenate([P,P[:1]]) if closed else P)[None])
    if not closed:
        for e in(0,-1): w.ball(P[e],R[e]*.98,c,seg=7,rings=4)
def glasses():
    w=W(); f=(.16,.14,.13); z=.0
    for s in(-1,1):
        c0=np.array([s*.0475,.021]); L=[]
        for i in range(28): a=2*pi*i/28; x,y=c0+np.array([math.cos(a)*.0325,math.sin(a)*.0285]); L.append([x,y,0.])
        L=np.array(L); pts=np.array([hp(x,y)[0][2] for x,y,_ in L]); A=np.c_[L[:,:2],np.ones(28)]; k,_,_,_=np.linalg.lstsq(A,pts,rcond=None); k[0]=k[0]*.7; L[:,2]=A@k; L[:,2]+=max(0,(pts-L[:,2]).max())+.0035; tube(w,L,.0019,f,8,True); e=L[int(np.argmax(s*L[:,0]))]
        sd=[e+[s*.0015,.004,-.001]]
        for zz in np.linspace(e[2]-.02,-.075,7): h=B.ray_cast(Vector((s*.3,.030,zz)),Vector((-s,0,0))); sd.append(np.array([np.array(h[0])[0]+s*.0035,.0275,zz]))
        sd[-1][1]=.0245; sd.append(sd[-1]+np.array([-s*.004,-.014,-.012])); tube(w,sd,.0016,f,6); w.ball(sd[0],.0026,(.75,.70,.60)); i=int(np.argmin(s*L[:,0])); w.br=getattr(w,'br',[])+[L[i]]
    a,b=w.br; m=(a+b)/2+[0,.004,.004]; tube(w,[a,(a+m)/2+[0,.002,.001],m,(b+m)/2+[0,.002,.001],b],.0017,f,7); return w
def headband():
    w=W(); c=(.62,.14,.13); P,N=loop(.094,.0045,72,-.012); w.band(P,nrm(N+[0,.25,0]),.026,c,.0032,.3,closed=True)
    k=P[36]+[0,0,-.005]; w.ball(k,.011,(.56,.12,.11),(1.2,1,.8))
    for s,l,dx in((-1,.15,.030),(1,.125,.022)):
        u=np.linspace(0,1,14)[:,None]; p=k+np.c_[s*(.004+dx*u[:,0]),-.004-l*u[:,0]**1.15,-.010-.030*np.sin(u[:,0]*2.2)+.006*np.sin(u[:,0]*9+s)]; n=np.tile([s*.25,.1,-1.],(14,1)); w.band(p,nrm(n),np.interp(u[:,0],[0,.15,1],[.010,.022,.030]),c,.0026,.3)
    return w
def bandage():
    w=W(); c=(.90,.87,.78); d=(.84,.80,.70)
    for y,t,o,wd,cc in((.100,-.006,.0042,.026,c),(.088,.026,.0062,.024,d),(.096,-.032,.0078,.024,c)): P,N=loop(y,o,72,t); w.band(P,nrm(N+[0,.2,0]),wd,cc,.0022,.3,closed=True)
    L=[]     # over his right eye
    for i,(y0,y1,o) in enumerate(((.075,.030,.0055),(.060,.010,.0070),(.040,-.008,.0085))):
        xs=np.linspace(.006,-.088,16); p=[];n=[]
        for j,x in enumerate(xs): t=j/15; q,m=hp(x,y0*(1-t)+y1*t,o); p.append(q); n.append(m)
        p=np.array(p); n=np.array(n); p[1:-1]=(p[:-2]+p[1:-1]*2+p[2:])/4
        for zz in(-.02,-.05,-.08): h=B.ray_cast(Vector((-.3,y1+.010*(-.02-zz)/.06,zz)),Vector((1,0,0))); q=np.array(h[0]); p=np.vstack([p,q-[.006+.001*i,0,0]]); n=np.vstack([n,[-1,0,0]])
        w.band(p,nrm(n),.027,(c,d,c)[i],.0022,.3)
    return w
def mask():
    w=W(); c=(.20,.22,.26); d=(.14,.15,.18); G=[];I=[]
    for y in np.linspace(.004,-.088,14):
        R=[];Q=[]; half=np.interp(y,[-.09,-.06,-.02,0],[.040,.066,.078,.080])
        for x in np.linspace(-half,half,25): q,n=hp(x,y); bump=.0048+.003*math.exp(-(x/.022)**2-((y+.03)/.03)**2)+.0012*math.sin(y*420)*math.exp(-(x/.05)**2); R.append(q+n*bump); Q.append(q+n*.0012)
        G.append(R);I.append(Q)
    G=np.array(G);I=np.array(I); Z=G[...,2].copy()
    for _ in range(14):      # cloth: stretched over the nose, never under the skin
        Z2=Z.copy(); Z2[:,1:-1]=(Z[:,:-2]+Z[:,2:])/2; Z2[1:-1]=(Z2[1:-1]*2+Z[:-2]+Z[2:])/4; Z=np.maximum(Z2,G[...,2])
    G[...,2]=Z
    w.sheet(G,c,.3,I); N=nrm(G[0]-I[0]); w.band(G[0]+N*.0004,N,.006,d,.002,.3)
    for s,j in((-1,0),(1,-1)):
        for a,ye in((2,.012),(8,-.022)):
            p=[G[a,j]]; 
            for zz in np.linspace(G[a,j][2]-.010,-.052,6): y=G[a,j][1]+(ye-G[a,j][1])*(G[a,j][2]-zz)/(G[a,j][2]+.052); h=B.ray_cast(Vector((s*.3,y,zz)),Vector((-s,0,0))); p.append(np.array(h[0])+[s*.0022,0,0])
            tube(w,p,.0014,(.10,.10,.12),6)
    return w
def ears():
    w=W(); br=(.44,.28,.16); pk=(.80,.56,.50); dk=(.34,.21,.12)
    for s in(-1,1):
        base=np.array([s*.070,.150,-.040]); up=nrm([s*.42,1,-.02]); side=nrm(np.cross(up,[0,0,1]))*1; fw=nrm(np.cross(side,up)); G=[];H=[]
        for v in np.linspace(0,1,12):
            wd=.040*(1-v**1.7)**.8*(1+.15*math.sin(v*pi)); bend=np.array([s*.055,-.030,.016])*max(0,v-.45)**1.5*2.2; c=base+up*.120*v+bend; R=[];Q=[]
            for u in np.linspace(-1,1,13): cup=-.016*(1-u*u)*(1-v*.6); R.append(c+side*wd*u+fw*(cup-.004)); Q.append(c+side*wd*u*.80+fw*(cup+.0025)+up*.003)
            G.append(R);H.append(Q)
        G=np.array(G);H=np.array(H); F=G+fw*.0048; w.sheet(G,br,.3,mid=F); w.sheet(F,br,.3,G); w.sheet(H[:10],pk,.3,mid=H[:10]-fw)
        for u in(-1,0,1): p=base-up*.006+side*u*.024; w.ball(p,.017,dk if u else br,(1,.8,.9))
    return w
def horns():
    w=W(); c=(.30,.25,.23); t=(.74,.66,.54); d=(.20,.16,.15)
    for s in(-1,1):
        q,n,_=near(onhead(dr(s*33,52))); u=np.linspace(0,1,22); d0=nrm(n*.6+np.array([s*.85,.20,.35])); P=np.array([q-n*.006+d0*.085*x+np.array([s*-.034,.040,-.040])*x**2.2 for x in u]); r=.0165*(1-u)**.75+.0012; r=r*(1+.055*np.sin(u*62)*(1-u)); k=15; tube(w,P[:k],r[:k],c,10); tube(w,P[k-1:],r[k-1:]*1.01,t,10); ringp=P[1]; tube(w,[ringp+(np.cross(d0,[0,0,1.])*math.cos(a)+np.cross(d0,np.cross(d0,[0,0,1.]))*math.sin(a))*.0175 for a in np.linspace(0,2*pi,15)[:-1]],.0042,d,6,True)
    return w
def flowers():
    w=W(); R=np.random.default_rng(4); P,N=loop(.118,.019,60,-.030,6); gr=(.28,.42,.18)
    for k in range(2): a=np.arange(60)*2*pi/60; tube(w,P+N*(np.sin(a*7+k*pi)*.004)[:,None]+np.array([0,1,0])*(np.cos(a*7+k*pi)*.004)[:,None],.0030,(.32,.24,.14) if k else gr,6,True)
    cols=[(.92,.90,.84),(.86,.52,.56),(.94,.78,.36),(.60,.52,.78)]
    for i in range(60):
        p,n=P[i],nrm(N[i]+[0,.45,0])
        if i%2: 
            for s in(-1,1): t=nrm(np.cross(n,[0,1,0])*s*.6+np.array([0,R.uniform(-.5,.9),0])+n*.35); e=p+t*.023; sd=nrm(np.cross(t,n))*.0062; m=p+t*.011+n*.002; w.add([p,m+sd,e,m-sd,m+n*.0025],[[0,1,4],[1,2,4],[2,3,4],[3,0,4],[1,0,3],[1,3,2]],gr if s>0 else (.36,.50,.22),.3,False)
        if i%4==0 or i%12==2:
            c=cols[(i//4)%4]; r=.0150 if i%4==0 else .010; u=nrm(np.cross(n,[0,1,0])); v=np.cross(u,n); ph=R.uniform(0,6); o=p+n*.008
            for ly,(m,sc,li) in enumerate(((6,1,.25),(5,.66,.75))):
                for j in range(m): a=ph+2*pi*(j+.5*ly)/m; d=u*math.cos(a)+v*math.sin(a); q=np.cross(n,d); R1=r*sc; mid=o+d*R1*.62+n*R1*li*.62; tip=o+d*R1*1.1+n*R1*li*.9; w.add([o+n*.001*ly,mid+q*R1*.40,tip+q*R1*.20,tip-q*R1*.20,mid-q*R1*.40,mid-n*R1*.10],[[0,1,5],[1,2,3,5],[5,3,4],[0,5,4],[5,1,0],[5,3,2,1],[4,3,5],[4,5,0]],c,.1)
            w.ball(o+n*.0045*(r/.015),.0042*(r/.015),(.88,.66,.22),seg=7,rings=4)
    return w
def halo():
    w=W(); g=(.96,.80,.36); a=np.linspace(0,2*pi,45)[:-1]; P=np.c_[np.cos(a)*.092,.285+.020*np.sin(a),C[2]-.010+np.sin(a)*.092]; tube(w,P,.0072,g,10,True); P2=P*[1,1,1]; tube(w,np.c_[np.cos(a)*.074,.285+.016*np.sin(a),C[2]-.010+np.sin(a)*.074],.0022,(1,.92,.62),6,True); return w
ALL=[('Glasses',glasses),('Headband',headband),('Bandage',bandage),('Mask',mask),('Dog ears',ears),('Horns',horns),('Flowers',flowers),('Halo',halo)]
if __name__=='__main__':
    only=sys.argv[1:]; F='/root/av/extras.pkl'; out=pickle.load(open(F,'rb')) if only and os.path.exists(F) else {}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n,f in ALL:
        if only and n.split()[0] not in only: continue
        out[n]=build(f(),'extra_'+n.replace(' ','_').lower(),512)
    pickle.dump(out,open(F,'wb'))
