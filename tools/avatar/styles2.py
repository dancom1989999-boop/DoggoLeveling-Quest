# Eight more hair styles.
from styles import *
import hair
def mohawk():
    h=Hair(); h.cap(line(.118,.075,-.01),.0022)
    for i in range(15):
        u=i/14; z=.055-.235*u
        for s_ in(-1,0,1):
            p=onhead(nrm(np.array([s_*.016,.16-.34*max(0,-(z-C[2])-.05),z-C[2]]))); d=nrm(p-C); f=nrm(np.array([s_*.12+J(.06),1.,-.35-.9*u])); L=(.095+.035*math.sin(math.pi*min(1,u*1.25)))*(1 if s_==0 else .86)
            P,N=h.path(d,f,L*(1+J(.08)),lift=.02,rise=1.5,hug=0,grav=.02,steps=6,body=False); h.lock(P,N,.0165,th=.75,root=.95,belly=.3)
    rows(h,[(6,150,210,4,.055,.014,.006,.4,0,{})]); return h.done()
def bob():
    h=Hair(); h.cap(line(.128,.03,-.06),.010)
    def to(az,el,end,w,lift,side=0):      # every lock as long as it takes to end at the same height
        L=.2
        for _ in range(5): P,N=h.path(dr(az,el),down(az,side),L,lift=lift,grav=.62,steps=8); L=max(.06,L+(P[-1][1]-end))
        h.lock(P,N,w*(1+J(.08)),th=.40,root=.7,belly=.55,tip=.28,roll=J(.06))
    for i in range(20): az=72+216*(i+.5)/20; to(az,58 if i%2 else 48,-.052+J(.004),.0265,.022)
    for i in range(14): az=100+160*(i+.5)/14; to(az,20,-.056,.0255,.016)
    for i in range(12): az=60+240*(i+.5)/12; to(az,78,-.050+J(.004),.029,.030)
    for s_ in(-1,1):
        for az,el in((58,46),(66,52),(70,34),(80,30),(88,22)): to(s_*az,el,-.050,.0215,.018)
    rows(h,[(60,-52,52,9,.118,.0165,.013,.62,lambda a:0,dict(steps=8,wob=.02)),(74,-64,64,8,.112,.020,.018,.6,lambda a:0,dict(steps=7,wob=.03))]); return h.done()
def twintails():
    h=Hair(); h.cap(line(.128,.045,-.045),.006)
    for s in(-1,1):
        tie=np.array([s*.098,.120,-.085]); hl=line(.128,.045,-.045)
        for i in range(11):
            z=.045-.215*i/10; p=onhead(nrm(np.array([s*.006,.16 if z>-.13 else .16-(-.13-z)*2.6,z-C[2]]))); P,N=h.path(nrm(p-C),tie-p,np.linalg.norm(p-tie)*1.16,lift=.010,aim=tie,steps=7,body=False); h.lock(P,N,.0195,th=.34,tip=.4,root=.35,belly=.45)
        for az in np.linspace(66,170,9):
            best=None
            for el in np.linspace(-25,50,50):
                if hl(onhead(dr(s*az,el)))>.002: best=el; break
            if best is None: continue
            p=onhead(dr(s*az,best+4)); P,N=h.path(dr(s*az,best+4),tie-p,np.linalg.norm(p-tie)*1.16,lift=.009,aim=tie,steps=7,hug=.5,body=False); h.lock(P,N,.019,th=.34,tip=.35,root=.5)
        ring(h,tie+[s*.006,.004,0],(s*1.,.35,-.1),.017,.007); bundle(h,tie+[s*.010,.004,0],(s*1.,.30,-.15),9,.34,.023,.015,.30)
    fringe(h,[(-34,.115,.014,-.35),(-20,.10,.016,-.2),(-5,.092,.015,-.12),(12,.10,.016,.18),(28,.115,.015,.32),(50,.17,.010,.1),(-52,.17,.010,-.1)]); return h.done()
def lowtail():
    h=Hair(); tie=np.array([0,.005,-.185]); pulled(h,tie,24); ring(h,(0,.002,-.192),(0,-.6,-1),.014,.006); bundle(h,(0,.000,-.196),(0,-.55,-.8),8,.30,.019,.011,.30)
    for x in np.linspace(-.060,.060,9):      # from the forehead over the top
        P,N=h.path(nrm(np.array([x,.050,.112-abs(x)*.3])),[x*1.2,.75,-.5],.265*(1-abs(x)*1.2),lift=.016,hug=.5,grav=.08,steps=9,body=False); h.lock(P,N,.0185,th=.42,root=.6,belly=.5)
    for el,n in((74,9),(50,11)):
        for i in range(n): az=95+170*(i+.5)/n; p=onhead(dr(az,el)); P,N=h.path(dr(az,el),tie-p,np.linalg.norm(p-tie)*1.18,lift=.013,aim=tie,steps=8,hug=.5,body=False); h.lock(P,N,.0235,th=.36,tip=.3,root=.55)
    fringe(h,[(-46,.16,.012,-.25),(-30,.15,.013,-.4),(30,.15,.013,.4),(46,.16,.012,.25)]); return h.done()
def messy():
    h=Hair(); h.cap(line(.128,.045,-.045),.008)
    for el,n,L,w in((84,6,.10,.021),(68,13,.11,.022),(50,17,.115,.022),(32,18,.105,.021),(14,14,.09,.020)):
        for i in range(n):
            az=360*(i+.5*((el//9)%2))/n+J(9); fr=abs((az+180)%360-180)
            if fr<66 and el<40 or fr<98 and el<22: continue
            P,N=h.path(dr(az,el+J(4)),down(az,J(1.3)),L*(1+J(.28)),lift=.022,rise=.55+J(.3),hug=.1,grav=.30,steps=7); h.lock(P,N,w*(1+J(.2)),th=.52,root=.7,belly=.35,roll=J(.35))
    rows(h,[(56,-60,60,9,.125,.0165,.017,.55,lambda a:J(.9),dict(rise=.35,steps=7,wob=.3))]); return h.done()
def buzz():
    h=Hair(); h.cap(line(.120,.060,-.028),.0042); return h.done()
def afro():
    h=Hair(); h.cap(line(.124,.045,-.035),.046); g=np.random.default_rng(3); hl=line(.124,.045,-.035); n=470
    for i in range(n):
        y=1-2*(i+.5)/n; a=i*2.399963; d=np.array([math.sqrt(1-y*y)*math.sin(a),y,math.sqrt(1-y*y)*math.cos(a)]); p=onhead(d); g_=hl(p)
        if g_<.010: continue
        q,nn,_=near(p); f=min(1,g_/.05); r=.060*f**.35*(.92+.10*g.random()); c=p+nn*r+np.array([0,.010*f,0]); R=.0185*(.55+.45*f)*(1+.2*(g.random()-.5))
        u=nrm(np.cross(nn,[.3,.5,.8])); w=np.cross(nn,u); ph=g.random()*6; k=8; P=np.array([c+(u*math.cos(ph+t*5.2)+w*math.sin(ph+t*5.2))*R*(1-.25*t)+nn*(R*.9*t-R*.3) for t in np.linspace(0,1,k)]); N=nrm(P-c+nn*R); h.lock(P,N,R*.62,th=.85,root=.7,belly=.4,tip=.35,ring=5)
    return h.done()
def topknot():
    h=Hair(); tie=np.array([0,.205,-.095]); pulled(h,tie,26,(.118,.070,-.015),.010,.0205)
    ring(h,tie+[0,.006,-.004],(0,1,-.25),.017,.006); c=tie+np.array([0,.030,-.008])
    for i in range(6):
        a=2*math.pi*i/6; u=np.linspace(0,1,9); P=np.array([c+np.array([math.cos(a+x*2.6)*.026*(1-.12*x),-.016+.034*x,math.sin(a+x*2.6)*.026*(1-.12*x)])*(1 if x<.8 else 1-(x-.8)*1.6) for x in u]); N=nrm(P-c); h.lock(P,N,.0155,th=.6,root=.6,belly=.5,tip=.3)
    for az in(-16,12): P,N=h.path(dr(az,46),[az*.02,-.3,1],.085,lift=.015,rise=.3,hug=0,grav=.5,steps=6); h.lock(P,N,.0055,th=.5)
    return h.done()
STYLES2=[('Mohawk',mohawk),('Bob',bob),('Twin tails',twintails),('Low tail',lowtail),('Messy',messy),('Buzz cut',buzz),('Afro',afro),('Topknot',topknot)]
if __name__=='__main__':
    import sys; only=sys.argv[1:]; F='/root/av/hairs.pkl'; out=pickle.load(open(F,'rb'))
    for n,f in STYLES2:
        if only and n.split()[0] not in only: continue
        hair.rng=np.random.default_rng(5); out[n]=f(); print(n,len(out[n]['v']),'corners',len(out[n]['tris'][0]),'triangles',out[n]['v'].min(0).round(3),out[n]['v'].max(0).round(3))
    pickle.dump(out,open(F,'wb'))
