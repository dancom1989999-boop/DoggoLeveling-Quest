import sys; sys.argv=[sys.argv[0]]+sys.argv[1:]; sys.path.insert(0,'/root/tt'); from make import *
q=pickle.load(open('/root/tt/round.pkl','rb')); q['ao']=np.nan_to_num(q['ao'],nan=.9); NM=[x.split(':')[-1] for x in P0['names']]
J={n:np.linalg.inv(b)[:3,3] for n,b in zip(NM,P0['B'])}
def child(n):
    for a,b in(('Hand','HandMiddle1'),('Arm','ForeArm'),('ForeArm','Hand'),('UpLeg','Leg'),('Leg','Foot'),('Foot','ToeBase')):
        for s in('Left','Right'):
            if n==s+a: return s+b
    return None
D=np.zeros((63,3))
for i,n in enumerate(NM):
    c=child(n); D[i]=J[c]-J[n] if c else (J[n]-J[n[:-1]+str(int(n[-1])-1)] if n[-1] in'234' and 'Hand' in n else [0,1,0] if 'Hand' not in n else [1 if J[n][0]>0 else -1,0,0]); D[i]/=max(1e-9,np.linalg.norm(D[i]))
p=dict(s=SC,dirs=D); import make; make.picture=lambda name: np.full((16,16,3),200,np.uint8)
def cavity(H,s): return np.clip((H-G(H,s))/(np.abs(H-G(H,s)).mean()*3+1e-9),-1,1)
def mirrored(S): X=S.p/SC; X=X.copy(); N=S.n.copy(); g=np.where(X[...,0]<0,-1.,1.); X[...,0]*=g; N[...,0]*=g; return X,N
def seg(X,N,a,b):
    """How far along the line a-b, how far beside it on the skin, and how deep under it."""
    a,b=np.array(a,np.float32),np.array(b,np.float32); ab=b-a; u=np.clip(((X-a)@ab)/(ab@ab),0,1); r=X-a-u[...,None]*ab; dp=(r*N).sum(2); rt=r-dp[...,None]*N; return u,np.sqrt((rt*rt).sum(2)),dp
def side(N,h,lo=-.05,hi=.75): h=np.array(h,np.float32); return sm(lo,hi,N@(h/np.linalg.norm(h)))
M=[ # from, to, half width there and there, how high, where it looks
 ((.10,5.70,.3),(.60,5.98,.2),.27,.17,1.,(0,0,1)),((.12,6.0,.3),(.62,6.08,.15),.17,.12,.9,(0,.2,1)),
 *[((.07,y,.3),(.15,y,.3),.115,.115,.55,(0,0,1)) for y in(5.40,5.17,4.94)],((.06,4.72,.3),(.12,4.55,.3),.13,.11,.45,(0,0,1)),
 ((.40,5.20,.2),(.34,4.66,.25),.16,.13,.5,(.8,0,.7)),*[((.44-i*.01,5.60-i*.15,.15),(.34-i*.01,5.53-i*.15,.3),.07,.055,.45,(.8,0,.7)) for i in range(4)],
 ((.14,6.25,.2),(.60,6.34,.05),.05,.05,.40,(0,.3,1)),((.68,6.27,.03),(1.18,6.09,0),.22,.10,1.05,(0,.5,1)),((.68,6.27,-.03),(1.18,6.09,0),.22,.10,1.05,(0,.5,-1)),((.66,6.32,0),(1.2,6.12,0),.17,.09,1.1,(0,1,0)),
 ((1.02,6.10,.1),(1.70,6.04,.05),.13,.09,1.,(0,.1,1)),((1.02,6.08,-.05),(1.66,6.02,-.05),.16,.10,.95,(0,-.1,-1)),((1.1,6.0,0),(1.6,5.95,0),.13,.09,.8,(0,-1,-.1)),
 ((1.66,6.05,.05),(2.42,5.94,.10),.13,.06,.95,(0,.55,1)),((1.76,6.04,-.1),(2.5,5.93,.0),.12,.05,.85,(0,.7,-.9)),((1.76,5.96,0),(2.5,5.86,.05),.15,.06,.85,(0,-1,.1)),
 ((.06,6.56,-.1),(.66,6.36,-.08),.18,.11,.6,(0,.7,-.8)),((.10,6.25,-.2),(.10,5.75,-.2),.15,.09,.6,(0,0,-1)),((.28,5.86,-.2),(.62,6.08,-.15),.17,.13,.85,(0,0,-1)),((.34,6.16,-.2),(.66,6.2,-.15),.085,.07,.7,(0,.2,-1)),((.52,5.66,-.1),(.20,4.98,-.1),.24,.13,.8,(.5,0,-1)),
 ((.10,5.75,-.1),(.11,4.66,-.1),.085,.10,.7,(0,0,-1)),((.26,4.42,-.1),(.30,4.12,-.1),.27,.25,1.,(0,0,-1)),
 ((.42,4.20,.3),(.49,2.72,.3),.16,.10,.9,(0,0,1)),((.60,4.05,.2),(.62,2.80,.25),.16,.11,.85,(1,0,.5)),((.33,3.45,.2),(.40,2.62,.25),.12,.13,.95,(-.8,0,.8)),((.24,4.1,.1),(.34,3.3,.1),.14,.10,.5,(-1,0,.1)),((.52,2.42,.3),(.52,2.34,.3),.105,.10,.8,(0,0,1)),
 ((.42,3.95,0),(.43,2.50,0),.14,.07,.85,(-.2,0,-1)),((.57,3.95,0),(.60,2.50,0),.14,.07,.85,(.3,0,-1)),((.44,2.18,0),(.48,1.35,0),.14,.08,1.05,(-.3,0,-1)),((.60,2.20,0),(.59,1.50,0),.13,.08,1.,(.4,0,-1)),((.55,1.5,-.1),(.55,.45,-.1),.06,.045,.7,(0,0,-1)),((.50,2.1,.25),(.54,.55,.15),.05,.04,.5,(-.2,0,1)),((.62,2.1,.2),(.58,.75,.15),.10,.05,.7,(.7,0,.8)),
 ((.07,6.36,.2),(.17,6.86,.05),.05,.055,.5,(.6,0,.8)),*[((.50+i*.035,.33,.15),(.43+i*.075,.10,.72),.022,.02,.35,(0,1,.35)) for i in range(4)],((.44,.42,.03),(.44,.38,.03),.06,.06,.6,(-1,0,0)),((.66,.40,.02),(.66,.36,.02),.06,.06,.6,(1,0,0)),
 *[((2.86,5.93,.12+(z-.15)*.5),(3.2,5.88,z),.02,.022,.35,(0,1,0)) for z in(.28,.19,.115,.035)],*[((3.2,5.87,z),(3.22,5.87,z),.045,.045,.6,(0,1,0)) for z in(.28,.19,.115,.035)]]
def skinmap(S):
    X,N=mirrored(S); H=np.zeros((S.h,S.w),np.float32); edge=np.zeros_like(H)
    jit=(np.stack([S.noise(1.1+.1*i,2) for i in range(3)],2)-.5)*.075; XX=(X+jit).astype(np.float32)
    for a,b,r0,r1,h,d in M:
        u,l,dp=seg(XX,N,a,b); r=r0+(r1-r0)*u; k=np.clip(1-(l/(r*1.12))**2,0,1); g=side(N,d)*(1-sm(.5,1.0,np.abs(dp))); x=h*k**.9*g; k_=.20; m=np.clip(.5+.5*(x-H)/k_,0,1); H=x*m+H*(1-m)+k_*m*(1-m)*.5
    return X,N,H
import scipy.sparse as sp
class Points:
    def __init__(S): S.p=np.ascontiguousarray((q['v']*SC).astype(np.float32)[:,None,:]); S.n=normals(q).astype(np.float32)[:,None,:]; S.h,S.w=len(q['v']),1
    def noise(S,f,o=1):
        r=np.zeros(S.h,np.float32); a=np.empty_like(r); k=0
        for i in range(o): L.noise3(ctypes.c_long(S.h),P(S.p),ctypes.c_float(f*2**i),P(a)); r+=a*.5**i; k+=.5**i
        return (r/k).reshape(S.h,1)
def soften(h,n):
    """On the body itself: no sheet has an edge there."""
    t=q['tri']; e=np.r_[t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]; e=np.r_[e,e[:,::-1]]; A=sp.coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(len(h),len(h))).tocsr(); A.data[:]=1/np.maximum(np.linalg.norm(q['v'][np.repeat(np.arange(len(h)),np.diff(A.indptr))]-q['v'][A.indices],axis=1),1e-4); A=sp.diags(1/np.asarray(A.sum(1)).ravel())@A
    for i in range(n): h=.4*h+.6*(A@h)
    return h
F_,B_,O_,U_=(0,0,1),(0,0,-1),(1,0,.35),(0,1,.1)
LINES=[ # where it goes (x, y), how thick, how dark, where it looks
 (((.015,5.60),(.18,5.49),(.40,5.52),(.56,5.68),(.66,5.90)),.022,.80,F_),(((0,5.62),(0,5.85),(0,6.06)),.009,.55,F_),(((.07,6.22),(.28,6.25),(.50,6.33),(.64,6.36)),.011,.55,(0,.3,1)),(((.04,5.40),(.17,5.27),(.30,5.06),(.36,4.90)),.013,.55,F_),(((0,5.38),(0,5.05),(0,4.62)),.014,.40,F_),
 *[(((.03,y),(.12,y-.012),(.20,y+.02)),.015,.30,F_) for y in(5.25,5.06,4.88-.10)],(((.44,4.78),(.34,4.56),(.22,4.38),(.13,4.27)),.017,.70,(.3,0,1)),*[(((.50-i*.01,5.56-i*.14),(.42-i*.01,5.47-i*.14),(.35-i*.01,5.46-i*.14)),.016,.42,(.8,0,.7)) for i in range(3)],
 (((.60,6.30),(.66,6.12),(.78,5.98),(.92,5.95)),.016,.65,(.2,.1,1)),(((1.02,6.02),(1.25,5.955),(1.55,5.965),(1.70,6.0)),.014,.65,(0,-.2,1)),(((1.02,6.13),(1.2,6.16),(1.35,6.12)),.010,.45,(0,.7,.7)),(((1.72,6.09),(1.95,6.03),(2.3,5.95)),.011,.50,(0,.4,1)),(((1.75,5.93),(1.82,5.99),(1.80,6.06)),.010,.45,F_),
 (((.46,4.22),(.40,3.85),(.31,3.45)),.014,.58,F_),(((.64,3.95),(.60,3.45),(.60,2.95)),.011,.48,(.5,0,1)),(((.36,3.02),(.37,2.74),(.45,2.60),(.52,2.66)),.014,.62,(-.1,0,1)),(((.66,2.95),(.66,2.72),(.59,2.60)),.012,.55,(.3,0,1)),(((.42,2.36),(.46,2.24),(.53,2.20),(.60,2.26),(.63,2.37)),.014,.62,F_),(((.50,2.08),(.535,1.5),(.54,.85)),.010,.45,F_),(((.66,2.1),(.67,1.7),(.62,1.25)),.011,.45,O_),
 (((.055,6.33),(.10,6.52),(.17,6.78)),.011,.50,(.4,0,1)),(((.03,6.28),(.06,6.22),(.10,6.25)),.010,.5,F_),
 (((0,6.25),(0,5.6),(0,4.72)),.014,.60,B_),(((.16,6.18),(.20,5.95),(.26,5.74),(.42,5.66),(.60,5.76)),.016,.66,B_),(((.34,6.22),(.52,6.17),(.68,6.20)),.011,.50,B_),(((.60,5.60),(.46,5.28),(.28,4.98),(.14,4.80)),.014,.58,(.3,0,-1)),(((.12,4.62),(.18,4.56)),.010,.45,B_),
 (((.09,4.02),(.25,3.955),(.42,4.00),(.55,4.13)),.017,.66,B_),(((.50,3.72),(.51,3.2),(.50,2.72)),.012,.52,B_),(((.40,2.42),(.52,2.36),(.64,2.42)),.013,.58,B_),(((.525,2.12),(.53,1.88),(.53,1.68)),.011,.50,B_),(((.37,1.66),(.44,1.47),(.53,1.50),(.60,1.56),(.67,1.74)),.015,.62,B_),(((.50,1.2),(.535,.7),(.54,.42)),.009,.45,B_),
 (((.80,6.02),(.98,5.97),(1.16,6.04)),.014,.58,B_),(((1.10,6.10),(1.35,6.06),(1.55,6.05)),.012,.50,B_),(((1.72,6.06),(1.82,6.02),(1.80,5.95)),.010,.50,B_),(((1.85,6.02),(2.15,5.96),(2.5,5.93)),.011,.45,B_)]
def curve(p,n=7):
    p=[np.array(a,float) for a in p]; p=[2*p[0]-p[1]]+p+[2*p[-1]-p[-2]]; o=[]
    for i in range(1,len(p)-2):
        for k in range(n): t=k/n; o.append(.5*((2*p[i])+(-p[i-1]+p[i+1])*t+(2*p[i-1]-5*p[i]+4*p[i+1]-p[i+2])*t*t+(-p[i-1]+3*p[i]-3*p[i+1]+p[i+2])*t**3))
    return np.array(o+[p[-2]])
FLINES=[(((.052,7.005),(.10,6.945),(.145,6.865)),.0075,.62,F_),(((.072,7.040),(.122,7.014),(.178,7.035)),.0055,.50,F_),(((.060,7.088),(.118,7.132),(.188,7.088)),.0060,.80,F_),(((.215,7.03),(.185,6.92),(.145,6.80)),.0075,.45,(.5,0,1)),(((.020,7.115),(.024,7.15),(.018,7.185)),.0055,.55,F_),(((.01,7.262),(.07,7.270),(.14,7.255)),.0045,.38,F_),(((.01,7.305),(.06,7.315),(.12,7.300)),.0040,.32,F_),(((.0,6.800),(.03,6.806),(.06,6.826)),.0060,.50,F_)]
def ink(S,LINES=LINES,jm=1.):
    """Lines as in a drawing: thick in the middle, thin at the ends, with a shadow beside them. Seen from the front or the back, so they lie on the body like a brush would put them."""
    X,N=mirrored(S); wb=(np.stack([S.noise(1.6,2),S.noise(1.9,2)],2)-.5)*.045*jm; P2=(X[...,:2]+wb).astype(np.float32); ln=np.zeros((S.h,S.w),np.float32); sh=ln.copy(); far=sm(2.0,2.6,X[...,0]); 
    for pts,w,k,d in LINES:
        c=curve(pts); D_=np.full((S.h,S.w),9.,np.float32); T_=np.zeros_like(D_); m=len(c)-1
        for a in range(m):
            p0,p1=c[a].astype(np.float32),c[a+1].astype(np.float32); ab=p1-p0; u=np.clip(((P2-p0)@ab)/max(1e-9,float(ab@ab)),0,1); r=np.linalg.norm(P2-p0-u[...,None]*ab,axis=2); z=r<D_; D_[z]=r[z]; T_[z]=((a+u)/m)[z]
        t=np.sin(np.clip(T_*.92+.04,0,1)*math.pi)**.7; g=side(N,d,.10,.40); ww=w*(.25+.85*t); ln=np.maximum(ln,k*g*t*np.exp(-(D_/(w*2.1))**2)); sh=np.maximum(sh,k*g*t*np.exp(-(D_/(w*4.6))**2))
    return ln,sh
# The fat ones: no abs, no ribs, no rim under the chest. Rolls of fat instead: a fold under the belly, soft ones at the sides and on the back
def belly(l): return 4.2<min(a[1] for a in l[0]) and max(a[1] for a in l[0])<5.70 and max(a[0] for a in l[0])<.75
def centre(l): return max(a[0] for a in l[0])<.01 and l[3] in(F_,)
FAT=[l for l in LINES if not belly(l) and not centre(l)]+[(((0,5.60),(.18,5.50),(.40,5.53),(.56,5.68)),.030,.50,F_),(((0,4.50),(.20,4.52),(.40,4.64),(.58,4.84)),.034,.85,F_),(((.34,5.14),(.48,5.11),(.62,5.17)),.026,.45,(.7,0,.7)),(((.64,5.20),(.50,5.14),(.30,5.17)),.026,.50,(.3,0,-1)),(((.62,4.93),(.46,4.86),(.24,4.88)),.028,.50,(.3,0,-1)),(((.60,6.30),(.66,6.12),(.78,5.98),(.92,5.95)),.020,.45,(.2,.1,1))]
def fat(): body(True)
def body(fat=False):
    h0=skinmap(Points())[2][:,0].astype(float); hv=soften(h0,3); ao=q['ao']; cr=hv-soften(hv,26); q['ao']=cr; CR=Sheet('x',2048,2048,[(p,q,1)]).ao.copy(); q['ao']=hv; H=Sheet('x',2048,2048,[(p,q,1)]).ao.copy(); q['ao']=soften(ao,3); S=Sheet('x',2048,2048,[(p,q,1)]); q['ao']=ao; X,N=mirrored(S); S.flow(0,8); f=S.fibre(2.2,40,3); f2=S.fibre(6,60,4); x,y,z=X[...,0],X[...,1],X[...,2]
    if fat: tz=sm(4.15,4.5,y)*(1-sm(5.75,6.05,y))*(1-sm(.72,.95,x)); H=H*(1-tz)+G(H,60)*tz; H=H*.6+G(H,14)*.4; CR=CR*(1-.9*tz)*.6
    n1=S.noise(.45,3)-.5; n2=S.noise(2.2,4)-.5; po=sm(.62,.80,S.noise(26,2)); mole=sm(.90,.915,S.noise(9.5,1)); fold=1-sm(0,.09,S.cells(7)); vein=1-sm(0,.030,np.abs(S.noise(.95,3)-.5)); vein*=sm(.46,.6,S.noise(.55,2)); v2=(1-sm(0,.022,np.abs(S.noise(2.0,2)-.5)))*sm(.5,.62,S.noise(.8,2))
    def near(c,r): c=np.array(c,np.float32); return np.exp(-(((X-c)/r)**2).sum(2))
    joint=near((.52,2.42,.35),(.2,.17,.4))+near((1.79,6.0,-.15),(.16,.25,.3))+near((.3,6.2,.1),(.5,.12,.5))*.5+sm(2.95,3.25,x)*(y>5)*.9+sm(.25,.05,y)*.7+near((.55,.3,-.25),(.2,.3,.2))*.6+near((.2,5.9,.3),(.4,.3,.5))*.35
    knee=near((.52,2.40,.35),(.16,.20,.4)); wr=np.sin((y*(1)*95)+6*n1)*knee*.5+np.sin(x*120)*near((1.79,6.0,-.2),(.07,.2,.3))*.5
    navel=np.exp(-((x/.028)**2+((y-4.86)/.036)**2))*side(N,(0,0,1)); mid=np.exp(-(x/.018)**2)*side(N,(0,0,1))*sm(4.5,4.7,y)*(1-sm(5.9,6.1,y)); spine=np.exp(-(x/.03)**2)*side(N,(0,0,-1))*sm(4.5,4.7,y)*(1-sm(6.3,6.5,y)); cleft=np.exp(-(x/.022)**2)*side(N,(0,0,-1))*sm(3.9,4.05,y)*(1-sm(4.42,4.55,y))
    # nails: the ends of fingers and toes, where they look up
    nail=np.zeros_like(H)
    for i,nm in enumerate(NM):
        if nm.startswith('Left') and 'Hand' in nm and nm.endswith('4'): e=J[nm]*[-1,1,1]; d=D[i]*[-1,1,1]; c=e+d*.01; r=X-c; al=r@d.astype(np.float32); la=np.linalg.norm(r-al[...,None]*d.astype(np.float32),axis=2); nail=np.maximum(nail,(1-sm(.030,.034,np.hypot(al*.8,la*1.15)))*side(N,(0,1,0) if 'Thumb' not in nm else (0,.7,.7),.35,.55))
    ln,sh=ink(S,FAT if fat else LINES); navel=np.clip(G(navel,2.2)*1.3,0,1) if fat else navel; mid=mid*(0 if fat else 1); hm=H*.125-.040*ln-.030*sh-.030*navel-.008*spine-.003*mid; pore=S.noise(34,2)-.5; cre=1-sm(0,.10,S.cells(13)); hd=.006*n2-.0022*pore*2-.0016*cre
    low=G(hm,5); push(p,q,1,S,low*.55); nrm=S.bumps(hm-low*.35+hd,1.0)
    G3=lambda a,b,x: sm(a,b,x); wob=S.noise(.9,3)-.5; fine=S.noise(5,3)-.5
    # every region has a colour of its own
    c=np.zeros((S.h,S.w,3),np.float32); c[:]=(.735,.600,.505); up=side(N,(0,1,0),.0,.9); front=side(N,(0,0,1),-.3,.7); arm=sm(.85,1.25,x)*(y>5); foot=1-sm(.34,.62,y+.22*wob); shin=(1-sm(.7,2.2,y+.5*wob))*(1-foot); hand=sm(2.62,2.95,x+.12*wob)*(y>5); neck=sm(6.35,6.6,y)
    c=lay(c,near((0,4.95,.3),(.34,.55,.5))*front*.55,(.79,.67,.57)); c=lay(c,sm(5.9,6.35,y)*up*.55,(.66,.47,.37)); c=lay(c,arm*.35,(.69,.52,.42)); c=lay(c,neck*.35,(.70,.50,.41)); c=lay(c,(1-front)*(y>4.4)*.22,(.66,.52,.43)); c=lay(c,sm(4.3,3.4,y)*.25,(.70,.57,.48)); c=c*(1+.15*wob+.09*fine+.05*pore-.025*cre)[...,None]; c=lay(c,sm(.50,.72,S.noise(1.0,4))*.22,(.76,.50,.41)); c=lay(c,sm(.52,.74,S.noise(.75,4)*.97)*.16,(.64,.56,.44))
    c=lay(c,np.clip(joint,0,1)*.45,(.74,.43,.35)); c=lay(c,hand*.45,(.70,.45,.36))
    # the red web under the skin: fine lines, in patches, stronger where the skin is thin
    w1=(1-sm(.0,.085,S.cells(2.3)))*sm(.34,.62,S.noise(.55,2)); w2=(1-sm(.0,.10,S.cells(4.6)))*sm(.40,.66,S.noise(.8,2)); thin=.55+.45*np.clip(near((.35,5.85,.3),(.5,.35,.5))+near((.45,3.5,.2),(.4,.9,.6))+arm*.6+neck*.5,0,1); c=lay(c,w1*thin*.30,(.70,.38,.34)); c=lay(c,w2*thin*.20,(.72,.42,.37))
    # drawn shadows, with an edge: between the muscles, under the arms, under the chin
    ao=np.clip(S.ao*1.06,0,1); c=lay(c,sh*.20,(.60,.42,.34)); c=lay(c,ln*.26,(.50,.32,.26)); dk=np.clip(-CR,0,1); c=lay(c,sm(.05,.22,dk)*.14,(.55,.40,.33)); pit=sm(.40,.30,ao+.05*fine); c=lay(c,pit*.35,(.45,.30,.25)); c=c*(.62+.38*ao)[...,None]; lit=sm(.04,.20,np.clip(CR,0,1)); c=lay(c,lit*.16,(.88,.74,.63))
    c=lay(c,np.clip(navel*.8,0,1)*.6,(.35,.24,.20)); c=lay(c,nail*.7,(.80,.70,.58))
    # stained feet: the colour has soaked into the skin, so it tints (the skin shows through), fades up the shin, and has no height of its own
    n1=S.noise(1.3,3); n2=S.noise(3.2,4); n3=S.noise(7.5,3); rise=np.clip(1-(y+1.1*(n1-.5)+.5*(n2-.5))/1.25,0,1); blot=sm(.36,.66,.62*n2+.38*n3); sole=side(N,(0,-1,0),.0,.8)*(y<.45); low_=sm(.50,.06,y+.30*(n2-.5)); ends=near((.45,.15,1.0),(.45,.35,.45))*.35+near((.40,.15,-.45),(.4,.4,.35))*.35
    stain=rise**1.3*(.16+.62*blot)+.34*low_+.40*sole+ends*sm(.05,.5,rise)*(.5+.6*n3)+.28*rise*sm(.02,.16,np.clip(-CR,0,1)); tide=np.exp(-((rise-.34-.16*(n3-.5))/.045)**2)*.13*sm(.42,.6,n1)
    hst=np.clip(hand*.20+near((.52,2.38,.35),(.24,.28,.4))*.24+near((1.79,6.0,-.15),(.2,.25,.3))*.18,0,1)*(.25+1.3*blot)
    amt=np.clip(stain+tide+hst,0,1.2)[...,None]; c=c*np.exp(amt*np.log(np.array([.47,.43,.375],np.float32))); nrm=S.bumps(hm-low*.35+hd,1.0)
    save('titan_fat' if fat else 'titan_body',c,nrm,S); return S
def face():
    S=Sheet('x',1024,1024,[(p,q,2)]); t=q['m']==2; tri=q['tri'][t]; uv=q['uv'][t]; out=np.zeros((S.h,S.w,3),np.float32); mask=np.zeros((S.h,S.w),np.uint8); val=np.concatenate([q['old'][t],np.ones((len(tri),3,1))],2).astype(np.float32); L.raster(S.w,S.h,len(tri),P(uv.reshape(len(tri),6).astype(np.float32).copy()),P(np.ascontiguousarray(val)),3,P(out),P(mask)); ou=fill(out,mask>0)
    X,N=mirrored(S); x,y,z=X[...,0],X[...,1],X[...,2]; U,V=ou[...,0],ou[...,1]; teeth=((V>.79)&(U<.70)).astype(np.float32); gum=(((V>.725)&(U>=.50))&(teeth<.5)).astype(np.float32); sk=1-np.clip(teeth+gum,0,1); eye=sk*(1-sm(.17,.34,np.hypot((U-.45)*.72,(V-.42)*1.15)))
    n=S.noise(7,4)-.5; n1=S.noise(1.6,3)-.5; po=sm(.60,.80,S.noise(60,2)); mole=sm(.90,.915,S.noise(17,1)); S.flow(0,6); f=S.fibre(1.4,24,5)
    def near(c,r): c=np.array(c,np.float32); return np.exp(-(((X-c)/r)**2).sum(2))
    def line(a,b,w): u,l,dp=seg(X,N,a,b); return np.exp(-(l/w)**2)*(1-sm(.06,.12,np.abs(dp)))*np.sin(np.clip(u*.94+.03,0,1)*math.pi)**.5
    ec=X[eye>.9].mean(0) if (eye>.9).any() else np.array([.1,7,.5]); ew=X[(eye>.9)]; print('the eye lies at',ec.round(3),ew.min(0).round(3),ew.max(0).round(3))
    ly=X[(gum>.5)]; print('mouth',ly.min(0).round(3),ly.max(0).round(3)); mc=np.array([0,ly[:,1].mean(),ly[:,2].max()]); mw=ly[:,0].max()
    d=cv2.distanceTransform((np.clip(teeth+gum,0,1)<.5).astype(np.uint8),cv2.DIST_L2,5)*S.t
    lips=np.exp(-(((x)/(mw*1.05))**4))*np.exp(-(((y-mc[1])/.052)**2))*sk*sm(.44,.50,z); nas=line((.055,ec[1]-.06,.5),(mw*1.25,mc[1]-.01,.45),.012); u1=line((.05,ec[1]-.055,.5),(ec[0]+.07,ec[1]-.06,.45),.012); fh=sum(line((0,ec[1]+.12+i*.045,.5),(.16,ec[1]+.125+i*.045,.45),.008) for i in range(3)); crow=sum(line((ec[0]+.095,ec[1]+(.004-i*.006),.42),(ec[0]+.15,ec[1]+.03-i*.03,.35),.006) for i in range(3)); frown=line((.022,ec[1]+.03,.55),(.03,ec[1]+.10,.53),.008); chin=line((0,mc[1]-.085,.5),(.07,mc[1]-.075,.48),.014)
    pore=S.noise(85,2)-.5; H=sk*(1-eye)*(.0022*n-.0009*pore-.010*nas-.005*u1-.003*fh-.005*frown-.005*chin+.006*lips)
    fl,fs=ink(S,FLINES,.15); fl=fl*(1-teeth)*(1-gum); fs=fs*(1-teeth)*(1-gum)*(1-eye); H=H-.0045*fl-.0035*fs; nrm=S.bumps(G(H,.6),1.2); flat=np.clip(eye+teeth*.6,0,1)[...,None]; nrm=nrm*(1-flat)+np.array([0,0,1.])*flat; nrm/=np.linalg.norm(nrm,axis=2,keepdims=True); base=np.array([.715,.545,.450],np.float32); W1=(1-sm(.0,.085,S.cells(4.2)))*sm(.34,.62,S.noise(1.1,2))*sk*(1-eye); FD=sm(.50,.43,np.clip(S.ao*1.1,0,1)+.05*n)*sk*(1-eye); GR=sm(.58,.78,S.noise(2.1,3))*sk*(1-eye)
    for k in range(1,6):
        t0=cv2.cvtColor(cv2.imread('/root/tt/TitanFace%d.png'%k),cv2.COLOR_BGR2RGB).astype(np.float32)/255; h,w=t0.shape[:2]; im=cv2.remap(t0,(U*w-.5).astype(np.float32),((1-V)*h-.5).astype(np.float32),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE); im=im
        plain=np.array([1.,.812,.655],np.float32); rel=np.clip(im/plain,0,1.02); rel=rel.mean(2,keepdims=True)*.8+rel*.2; rel=rel*eye[...,None]+(1-eye[...,None])
        c=base*(1+.10*n1+.08*n+.05*pore)[...,None]; c=lay(c,sm(.50,.72,S.noise(3.2,4))*.18,(.74,.47,.38)); c=lay(c,near((0,ec[1]-.09,.62),(.05,.06,.12))*.25,(.84,.50,.42)); c=lay(c,near((ec[0]+.03,ec[1]-.11,.5),(.07,.05,.2))*.22,(.85,.52,.43)); c=lay(c,near((ec[0],ec[1],.5),(.085,.055,.2))*.16,(.62,.42,.37)); c=lay(c,np.clip(lips,0,1)*.62,(.62,.30,.28)); c=lay(c,np.clip(nas*.7+u1*.35+frown*.4+chin*.3,0,1)*.32,(.58,.37,.30)); c=lay(c,W1*.30,(.70,.38,.34)); c=lay(c,GR*.14,(.45,.36,.30)); c=lay(c,FD*.30,(.45,.30,.25)); c=lay(c,sm(.55,.75,nas+.6*frown+.35*u1)*.25,(.48,.31,.26)); c=c*rel                     # the eye, its lids and lashes, as in the game
        c=lay(c,fs*.22,(.58,.39,.32))
        wht=eye*sm(.42,.62,im.min(2))*(1-sm(.13,.17,np.hypot((U-.45)*.62,(V-.42)*1.35))); c=c*(1-wht[...,None])+np.clip(im*.92,0,1)*wht[...,None]; iris=eye*(1-sm(.40,.55,im.max(2)))*(1-sm(.11,.15,np.hypot(U-.45,V-.42))); c=c*(1-iris[...,None])+np.clip(im*1.05,0,1)*iris[...,None]
        c=lay(c,fl*.34,(.44,.28,.23))
        gap=np.exp(-((((U*9.)%1-.5)/.05)**2)); tc=np.array([.86,.80,.66],np.float32)*(1+.12*n-.14*sm(.84,.79,V))[...,None]; c=c*(1-teeth[...,None])+tc*teeth[...,None]; lp=sm(.53,.57,z)*sm(.0,.5,N[...,2]); gc=(np.array([.44,.13,.13],np.float32)*(1-lp[...,None])+np.array([.60,.31,.27],np.float32)*lp[...,None])*(1+.5*n)[...,None]; c=c*(1-gum[...,None])+gc*gum[...,None]
        ao=np.clip(S.ao*1.18,0,1); cv=cavity(G(H,.8),8)*sk; lo=.40+.60*ao; lo=lo*(1-eye*.75)+eye*.75; save('titan_face%d'%k,grade(c,(1+.05*cv)*lo),nrm,S)
def hair():
    S=Sheet('x',1024,1024,[(p,q,0)]); X=S.p/SC; c=np.array([0,7.30,.10],np.float32); r=X-c; cr=np.array([0,7.46,.05],np.float32); d=X-cr; d[...,1]-=.15*np.abs(d[...,0]); d-=(d*S.n).sum(2,keepdims=True)*S.n; d+=.35*np.stack([S.noise(2.3,2)-.5,S.noise(2.9,2)-.5,S.noise(3.7,2)-.5],2)*.5; S.bd=d/np.maximum(np.linalg.norm(d,axis=2,keepdims=True),1e-6); S.lum[:]=.8; S.flow(0,3); a=S.fibre(.9,44,1); b=S.fibre(3.0,60,2); e=S.fibre(8,70,3)
    H=.005*np.clip(a,-2,2)+.016*np.clip(b,-2,2)+.030*np.clip(e,-2,2); brow=sm(.40,.44,X[...,2])*(1-sm(7.20,7.26,X[...,1])); H=H*(1-.9*brow); low=G(H,6); push(p,q,0,S,np.maximum(low,-.004)*1.1+.012*brow); nrm=S.bumps(H-low*.4,1.0); l=np.clip(.66+.15*a+.17*b+.10*e,.10,1.35); o=np.repeat(l[...,None],3,2)*np.array([1,.97,.93],np.float32); o=lay(o,.35*sm(1.1,2.6,a+.8*b),(1.,.97,.9)); o=lay(o,brow*.8,(.42,.40,.38)); aa=np.clip(S.ao*1.15,0,1)*(1-brow)+brow; save('titan_hair',grade(o,.30+.70*aa),nrm,S)
for a in(sys.argv[1:] or ['body','fat','face','hair']):
    q['d'][:]=0; q['dn'][:]=0; t0=time.time(); globals()[a](); print(a,'%.0f s'%(time.time()-t0),flush=True); pickle.dump((q['d'].copy(),q['dn'].copy()),open('/root/tt/disp_'+a,'wb'))
q['d'][:]=0; q['dn'][:]=0
for a in('body','face','hair'):
    if os.path.exists('/root/tt/disp_'+a): d,n=pickle.load(open('/root/tt/disp_'+a,'rb')); q['d']+=d; q['dn']+=n
e=np.sort(np.r_[q['tri'][:,[0,1]],q['tri'][:,[1,2]],q['tri'][:,[2,0]]],1); mm=np.zeros((len(q['v']),3),bool); [mm.__setitem__((np.unique(q['tri'][q['m']==k]),k),True) for k in range(3)]; q['d'][mm.sum(1)>1]=0      # where two parts meet nothing moves
if os.path.exists('/root/tt/disp_fat'):
    import copy; d,n=pickle.load(open('/root/tt/disp_fat','rb')); b,m=pickle.load(open('/root/tt/disp_body','rb')); g=copy.deepcopy(q); z=mm.sum(1)>1; g['d']=q['d']-b+d; g['d'][z]=0; finish(g,SC); finish(q,SC); df=g['v']-q['v']; print('the fat ones differ %.3f m'%np.abs(df).max()); q['sh']['Body']=q['sh']['Body']+df
else: finish(q,SC)
pickle.dump(q,open('/root/tt/done.pkl','wb')); print('moved at most %.3f m'%np.abs(q['d']/np.maximum(q['dn'],1)).max())
