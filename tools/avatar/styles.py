from hair import *
def down(az,side=0): a=math.radians(az); return np.array([math.sin(a)*.5+side*math.cos(a),-1.,math.cos(a)*.5-side*math.sin(a)])
def rows(h,spec):
    """spec: (el, az from, az to, how many, length, width, lift, grav, side flow, more)."""
    for el,a0,a1,n,L,w,lift,g,side,kw in spec:
        for i in range(n):
            az=a0+(a1-a0)*(i+.5)/n+J(2.5); k=dict(kw); th=k.pop('th',.42); roll=k.pop('roll',0); wob=k.pop('wob',.12); sd=side(az) if callable(side) else side
            P,N=h.path(dr(az,el+J(2)),down(az,sd+J(wob)),L*(1+J(.10)),lift=lift*(1+J(.25)),grav=g,**k); h.lock(P,N,w*(1+J(.15)),th=th,roll=roll+J(.12))
def spiky():
    h=Hair(); h.cap(line(.128,.055,-.025),.007)
    for el,n,L,w,r in((82,5,.085,.021,1.1),(66,11,.088,.023,.95),(48,15,.083,.023,.75),(30,17,.073,.021,.55)):
        for i in range(n):
            az=360*(i+.5*(n%2))/n+J(6); front=abs((az+180)%360-180)
            if el<40 and front<62: continue
            if el<55 and front<30: continue
            d=dr(az,el); f=nrm(np.array([d[0]*.8,.55 if el>40 else .05,d[2]*.8-.55])+[J(.2),J(.15),J(.1)]); P,N=h.path(d,f,L*(1+J(.18)),lift=.03,rise=r,hug=0,grav=.25,steps=5); h.lock(P,N,w,th=.55,root=.9,belly=.25)
    rows(h,[(58,-62,62,8,.085,.019,.016,.5,lambda a:.35,dict(rise=.25,steps=6)),(14,62,112,4,.055,.016,.008,.4,-.3,{}),(14,-112,-62,4,.055,.016,.008,.4,.3,{}),(6,118,242,9,.075,.019,.010,.5,0,{}),(22,105,255,10,.08,.021,.016,.5,0,{})]); return h.done()
def swept():      # combed back from the forehead
    h=Hair(); h.cap(line(.130,.055,-.025),.006)
    for x in np.linspace(-.070,.070,10):
        d=nrm(np.array([x,.050,.118-abs(x)*.25])); P,N=h.path(d,[x*1.5,.8,-.3],.245*(1-abs(x)*1.6)*(1+J(.05)),lift=.030-.16*abs(x),rise=.55,hug=.38,grav=.10,steps=9,aim=(x*1.1+J(.006),.085,-.19)); h.lock(P,N,.0195,th=.5,root=.6,belly=.4)
    for x in np.linspace(-.05,.05,6):
        d=nrm(np.array([x,.1,.02])); P,N=h.path(d,[x*1.5,.3,-1],.17*(1+J(.08)),lift=.026,rise=.3,hug=.4,grav=.28,steps=7); h.lock(P,N,.019,th=.5,root=.5,belly=.4)
    for s in(-1,1):
        for i,(az,el) in enumerate(((52,38),(66,33),(66,19),(78,24),(84,10),(95,16))): P,N=h.path(dr(s*az,el),[s*.25,.10-.05*i,-1],.15-.008*i,lift=.011,grav=.10,steps=7); h.lock(P,N,.019,th=.42)
    rows(h,[(50,112,248,9,.125,.022,.016,.18,0,{}),(26,108,252,10,.10,.021,.012,.3,0,{}),(6,122,238,8,.065,.018,.008,.4,0,{})])
    for az,L in((14,.11),(23,.075)): P,N=h.path(dr(az,40),[.75,-.25,.6],L,lift=.02,rise=.35,hug=0,grav=.55,steps=7); h.lock(P,N,.0065,th=.5)
    return h.done()
def pulled(h,tie,n=22,lines=(.128,.045,-.045),lift=.009,w=.021):
    """Everything combed to one point at the back."""
    h.cap(line(*lines),.005); tie=np.asarray(tie); hl=line(*lines)
    for i in range(n):
        az=360*(i+.5)/n; best=None
        for el in np.linspace(-25,60,60):
            if hl(onhead(dr(az,el)))>.002: best=el; break
        best+=3.5; p=onhead(dr(az,best+2)); L=np.linalg.norm(p-tie)*1.16
        P,N=h.path(dr(az,best+2),tie-p,L,lift=lift,aim=tie,steps=8,hug=.5,body=False); h.lock(P,N,w*(1.05 if L>.12 else .8),th=.34,tip=.35,root=.5,belly=.3)
def bundle(h,tie,d,n,L,w,r,grav,**kw):
    for i in range(n):
        a=2*math.pi*i/n; o=np.array([math.cos(a),math.sin(a)*.6,0])*r; k=dict(kw); P=[np.asarray(tie,float)+o*.3]; dd=nrm(np.asarray(d,float)+[math.cos(a)*.35,math.sin(a)*.25,0]); p=P[0].copy(); m=8; l=L*(1+J(.12))
        for j in range(m*4):
            t=(j+1)/(m*4); dd=nrm(dd+np.array([0,-grav,0])*l/(m*4)*40); p=p+dd*l/(m*4); q,nn,hh=near(p); 
            if hh<.012: p=p+nn*(.012-hh)
            p=torso(p)
            if (j+1)%4==0: P.append(p.copy())
        P=np.array(P); N=nrm(P-np.array([0,.02,-.06])+o[None]*4); T=nrm(np.gradient(P,axis=0)); N=nrm(N-T*(N*T).sum(1,keepdims=True)); h.lock(P,N,w*(1+J(.15)),th=.6,root=.45,belly=.4)
def ring(h,c,ax,r,t,seg=14,sec=6):
    ax=nrm(ax); u=nrm(np.cross(ax,[.3,1,.2])); w=np.cross(ax,u); V=[];N=[];F=[]
    for i in range(seg):
        a=2*math.pi*i/seg; rd=u*math.cos(a)+w*math.sin(a)
        for k in range(sec): b=2*math.pi*k/sec; n=rd*math.cos(b)+ax*math.sin(b); V.append(np.asarray(c)+rd*r+n*t*np.array(1.)); N.append(n); i2,k2=(i+1)%seg,(k+1)%sec; F+=[[i*sec+k,i*sec+k2,i2*sec+k],[i2*sec+k,i*sec+k2,i2*sec+k2]]
    V=np.array(V);F=np.array(F);N=np.array(N); fn=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); F=F[:,::-1] if np.einsum('ij,ij->i',fn,N[F].mean(1)).mean()<0 else F; h.add(V,N,F)
def fringe(h,spec):
    for az,L,w,side in spec: P,N=h.path(dr(az,54),[math.sin(math.radians(az))*.5+side,-.6,.8],L,lift=.012,grav=.42,steps=8,rise=.12); h.lock(P,N,w,th=.45,root=.6,belly=.5)
def ponytail():
    h=Hair(); tie=(0,.155,-.185); pulled(h,tie,24); ring(h,(0,.158,-.190),(0,.5,-1),.016,.006); bundle(h,(0,.160,-.195),(0,.75,-1),9,.27,.021,.014,.34)
    fringe(h,[(-34,.115,.014,-.35),(-20,.10,.016,-.2),(-5,.092,.015,-.12),(12,.10,.016,.18),(28,.115,.015,.32),(50,.15,.010,.1),(-52,.15,.010,-.1)]); return h.done()
def bun():
    h=Hair(); tie=(0,.195,-.120); pulled(h,tie,22,(.132,.06,-.03)); c=np.array([0,.222,-.135])
    for i in range(7):          # wound locks
        a=2*math.pi*i/7; u=np.linspace(0,1,9); P=np.array([c+np.array([math.cos(a+x*2.6)*.030*(1-.12*x),-.016+.034*x,math.sin(a+x*2.6)*.030*(1-.12*x)])*(1 if x<.8 else 1-(x-.8)*2.2)+[0,.010*(x>.8),0] for x in u]); N=nrm(P-c); h.lock(P,N,.0165,th=.6,root=.6,belly=.5,tip=.25)
    ring(h,(0,.200,-.126),(0,1,-.45),.021,.006); fringe(h,[(-46,.135,.010,-.1),(46,.14,.010,.1),(38,.085,.007,.2)])
    for az in(150,172,196,214): P,N=h.path(dr(az,-2),down(az),.035,lift=.004,grav=.3,steps=5); h.lock(P,N,.007)
    return h.done()
def straight():   # long, with an even fringe
    h=Hair(); h.cap(line(.128,.03,-.06),.007)
    rows(h,[(60,-50,50,9,.118,.0165,.013,.62,lambda a:0,dict(steps=8,wob=.02)),(72,-60,60,7,.10,.019,.016,.6,lambda a:0,dict(steps=7,wob=.03))])
    for s in(-1,1): rows(h,[(44,s*52,s*74,2,.165,.0165,.012,.6,0,dict(steps=8,wob=.02)),(40,s*80,s*116,4,.37,.021,.016,.62,0,dict(steps=9,wob=.03))])
    rows(h,[(62,76,284,13,.43,.025,.013,.55,0,dict(steps=10,wob=.03)),(34,112,248,11,.34,.025,.014,.6,0,dict(steps=10,wob=.03)),(78,90,270,7,.28,.026,.024,.5,0,dict(steps=10,wob=.05))]); return h.done()
def braids():
    h=Hair(); h.cap(line(.128,.045,-.045),.006)
    for s in(-1,1):
        tie=np.array([s*.088,-.030,-.105]); hl=line(.128,.045,-.045)
        for i in range(11):       # from the parting in the middle to the side
            z=.045-.215*i/10; p=onhead(nrm(np.array([s*.006,.16 if z>-.13 else .16-(-.13-z)*2.6,z-C[2]]))); d=nrm(p-C); P,N=h.path(d,tie-p,np.linalg.norm(p-tie)*1.28,lift=.011,aim=tie,steps=9,body=False); h.lock(P,N,.0195,th=.34,tip=.4,root=.35,belly=.45)
        ring(h,tie+[s*.004,-.002,0],(s*.2,-1,.25),.011,.005)
        # three strands over each other
        n=46; u=np.linspace(0,1,n); way=np.array([tie+np.array([s*(.012+.018*math.sin(x*2.2)),-.205*x,.035*x+.13*x**2]) for x in u]); way=np.array([torso(p) for p in way]); T=nrm(np.gradient(way,axis=0)); S=nrm(np.cross(T,np.tile([s*.35,.1,1.],(n,1)))); N=nrm(np.cross(S,T))
        for k in range(3):
            a=u*2*math.pi*3.6+k*2*math.pi/3; r=.0105*(1-.35*u); P=way+S*(np.sin(a)*r)[:,None]+N*(np.sin(2*a)*r*.5)[:,None]; idx=np.arange(0,n,3); h.lock(P[idx],N[idx],.0092,th=.8,root=.8,belly=.3,tip=.7,ring=5)
        ring(h,way[-1],T[-1],.0075,.004,10,5); bundle(h,way[-1],T[-1]*1.5,5,.045,.007,.004,.1)
    fringe(h,[(-40,.13,.014,-.5),(-26,.115,.016,-.45),(-12,.105,.015,-.35),(10,.10,.015,.35),(24,.115,.016,.45),(39,.13,.014,.5)]); return h.done()
def sidepart():   # parted on one side, combed over the head to the other
    h=Hair(); h.cap(line(.130,.055,-.025),.006); px=.045
    for s_ in(-1,1):
        for i,(az,el) in enumerate(((56,36),(66,30),(68,16),(80,22),(86,8),(97,14))): P,N=h.path(dr(s_*az,el),[s_*.25,-.35-.05*i,-.9],.115-.006*i,lift=.010,grav=.16,steps=6); h.lock(P,N,.0185,th=.42)
    rows(h,[(46,108,252,10,.115,.021,.014,.2,0,{}),(25,108,252,10,.095,.0205,.011,.3,0,{}),(6,122,238,8,.065,.018,.008,.4,0,{})])
    for i in range(9):      # from the parting down the near side
        z=.040-.18*i/8; p=onhead(nrm(np.array([px+.004,.15-.30*max(0,-(z-C[2])-.03),z-C[2]]))); P,N=h.path(nrm(p-C),[1,-.1,-.45],.095*(1+J(.08)),lift=.013,hug=.5,grav=.3,steps=6,body=False); h.lock(P,N,.0185,th=.44,root=.5)
    for i in range(12):     # and over the top to the far side
        z=.052-.195*i/11; p=onhead(nrm(np.array([px,.15-.30*max(0,-(z-C[2])-.03),z-C[2]]))); P,N=h.path(nrm(p-C),[-1,.45,(.10 if i<4 else -.25)],(.205 if i<5 else .185)*(1+J(.06)),lift=.026 if i<6 else .020,hug=.55,grav=.16,steps=9,body=False); h.lock(P,N,.0190,th=.48,root=.5,belly=.45)
    for az,L,w in((22,.150,.0165),(10,.145,.017),(-4,.125,.016),(-18,.11,.015),(-32,.10,.013)): P,N=h.path(dr(az,55),[-.95,-.05,.35],L,lift=.017,hug=.4,grav=.34,steps=8); h.lock(P,N,w,th=.5,root=.55)
    return h.done()
def curls():
    h=Hair(); h.cap(line(.126,.05,-.03),.010)
    for el,n,L,w in((84,5,.075,.016),(68,12,.085,.0165),(50,17,.085,.0165),(33,20,.082,.016),(17,18,.075,.0155),(3,16,.07,.0150),(-9,12,.05,.0135)):
        for i in range(n):
            az=360*(i+.5*((el//10)%2))/n+J(5); fr=abs((az+180)%360-180)
            if fr<66 and el<44 or fr<100 and el<12 and fr<108: continue
            P,N=h.path(dr(az,el+J(3)),down(az,J(.5)),L*(1+J(.2)),lift=.022,rise=.35,hug=.1,grav=.35,steps=8,curl=.012,cf=1.35+J(.25),ph=J(3.1)); h.lock(P,N,w,th=.75,root=.7,belly=.4,tip=.25,ring=5)
    return h.done()
STYLES=[('Spiky',spiky),('Swept back',swept),('Ponytail',ponytail),('Bun',bun),('Long straight',straight),('Braids',braids),('Side part',sidepart),('Curls',curls)]
if __name__=='__main__':
    import sys; only=sys.argv[1:]
    out=pickle.load(open('/root/av/hairs.pkl','rb')) if only else {}
    for n,f in STYLES:
        if only and n.split()[0] not in only: continue
        import hair; hair.rng=np.random.default_rng(5); out[n]=f(); print(n,len(out[n]['v']),'corners',len(out[n]['tris'][0]),'triangles',out[n]['v'].min(0).round(3),out[n]['v'].max(0).round(3))
    pickle.dump(out,open('/root/av/hairs.pkl','wb'))
