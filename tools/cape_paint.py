# What the capes are painted with (see capes.py): shapes drawn on the cloth laid flat, the hem, trims, cloth, noise. Everything is drawn four times as big and then made smaller.
import subprocess,math,numpy as np,cv2
import cape_cloth as K
M,Q=1024,4; BX,BY,BW,BH=-660,-380,2350,1440                # the whole cloth laid flat, in dots of the panel
F1=K.fields(M); F4={k:v for k,v in K.fields(M*Q).items() if k in('S','D','E','X','F','panel','Y','A')}; PAN4=F4['panel']; PAN=cv2.resize(PAN4.astype(np.uint8)*255,(M,M),interpolation=cv2.INTER_AREA).astype(np.float32)/255
S,D,E,A,Y,X,F=[F1[k] for k in('S','D','E','A','Y','X','F')]
def rgb(h): return np.array([int(h[i:i+2],16)/255 for i in(0,2,4)],np.float32) if isinstance(h,str) else np.asarray(h,np.float32)
def sm(a,b,x): x=np.clip((x-a)/(b-a),0,1); return x*x*(3-2*x)
def down(a): return cv2.resize(a.astype(np.uint8)*255 if a.dtype==bool else a,(M,M),interpolation=cv2.INTER_AREA).astype(np.float32)/(255 if a.dtype in(bool,np.uint8) else 1)
def lay(c,a,col):
    a=a[...,None]; return c*(1-a)+(rgb(col) if isinstance(col,str) else col)*a
def ramp(t,*st):
    p=[s[0] for s in st]; k=np.array([rgb(s[1]) for s in st]); return np.stack([np.interp(t,p,k[:,i]) for i in range(3)],-1).astype(np.float32)
_p=np.stack([F1['PX'],F1['Y'],F1['Z']],-1); NECK=np.clip(np.linalg.norm(_p-np.array([0,.27,-.03]),axis=2)-.10,0,9); LOW=NECK/(NECK+D+1e-6)                 # LOW: 0 at the neck, 1 at the hem
# ---- noise on the flat cloth
def noise(size,seed,octaves=4,hi=False):
    r=np.random.default_rng(seed); W,H=BW//2,BH//2; n=np.zeros((H,W),np.float32); a=1.
    for o in range(octaves):
        s=max(1.2,size/2/2**o); g=r.standard_normal((int(H/s)+4,int(W/s)+4)).astype(np.float32); m=np.float32([[s,0,-s*r.random()],[0,s,-s*r.random()]]); n+=a*cv2.warpAffine(g,m,(W,H),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT); a*=.5
    n=(n-n.mean())/n.std(); f=F4 if hi else F1; return cv2.remap(n,(f['X']-BX)/2,(f['F']-BY)/2,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
# ---- drawing: svg in dots of the panel. Gives the colour (times how much) and how much
def draw(body,defs='',panel=False):
    def r(x,y,w,h,k):
        s=f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="{x} {y} {w} {h}" width="{int(w*k)}" height="{int(h*k)}"><defs>{defs}</defs>{body}</svg>'
        p=subprocess.run(['rsvg-convert','--unlimited','-f','png'],input=s.encode(),capture_output=True); assert p.returncode==0,p.stderr[:300]; a=cv2.imdecode(np.frombuffer(p.stdout,np.uint8),cv2.IMREAD_UNCHANGED); a=cv2.cvtColor(a,cv2.COLOR_BGRA2RGBA); al=a[...,3:].astype(np.uint16); a[...,:3]=(a[...,:3]*al+127)//255; return a
    o=r(0,0,M,M,Q)
    if panel: o[~PAN4]=0
    else: f=r(BX,BY,BW,BH,1); m=~PAN4; o[m]=cv2.remap(f,F4['X']-BX-.5,F4['F']-BY-.5,cv2.INTER_LINEAR)[m]
    o=cv2.resize(o,(M,M),interpolation=cv2.INTER_AREA).astype(np.float32)/255; return o[...,:3],o[...,3]
def on(c,ca,much=1.): return c*(1-ca[1][...,None]*much)+ca[0]*much
def blur(a,s): return cv2.GaussianBlur(a,(0,0),s)
def soft(a,s): return np.where(PAN>.5,blur(a*PAN,s)/np.maximum(blur(PAN,s),.05),blur(a*(1-PAN),max(.6,s/8))/np.maximum(blur(1-PAN,max(.6,s/8)),.05))      # blurred on the panel and on the rest apart, each by its own size
def emblem(c,ca,shade=.45,glow=None,gs=22,gk=.5,calm=True):
    """An emblem on the back, with a soft shadow under it, or a glow round it."""
    a=ca[1]
    if calm: c=lay(c,COLLAR*PAN,BASE)
    if glow: c=c+rgb(glow)*(blur(a,gs)*gk*PAN*sm(0,.03,E))[...,None]*(1-c)
    if shade: c=c*(1-(blur(np.roll(a,7,0),7)*shade*PAN)[...,None])
    return on(c,ca)
# ---- cloth: threads, folds, darker to the hem
yy,xx=np.mgrid[0:M,0:M]; _r=np.random.default_rng(3); _t=((xx+yy)%8)/8.; WEAVE=(np.abs(_t-.5)*4-1)*.6+np.where((yy%4)<2,.35,-.35)*.5
_f=lambda a:.50*np.cos(a*9+.4*np.sin(a*2+1))+.32*np.cos(a*15+1.3)+.18*np.cos(a*23+2.1)
FOLD=np.sign(_f(A))*np.abs(_f(A))**1.15*sm(.05,.55,LOW)
SHADE=(1+.085*FOLD)*(1-.17*sm(.35,1.05,LOW))*(1-.10*(1-sm(.0,.16,NECK)))
def cloth(*st,light=None):
    """Colours from the neck (0) to the hem (1)."""
    global BASE; BASE=ramp(LOW,*st); return BASE.copy()
# the hood and the bit of cloth under it are so small in the picture that a pattern would only smear there: they stay plain
COLLAR=np.where(F1['hood'],1.,1-sm(.055,.100,NECK)).astype(np.float32)
def finish(c,weave=1.,fold=1.,plain=True):
    if plain: c=lay(c,COLLAR*(1-PAN) if plain!=2 else COLLAR,BASE)
    return np.clip(c*(1+(SHADE-1)*fold)[...,None]*(1+.021*weave*WEAVE*PAN)[...,None],0,1)
def band(f,a,b): return down((F4[f]>=a)&(F4[f]<b))
def trim(c,col,w=.022,line=None,gap=.009,lw=.007,dark=.62):
    """A ribbon along the whole real edge, always equally wide; line: a second thin one next to it."""
    col=rgb(col); k=1-np.abs(np.clip(E/w,0,1)-.45)*.26; c=c*(1-.35*(1-sm(w,w+.012,E))*(E>w*.5))[...,None]; c=lay(c,down(F4['E']<w),col*k[...,None])
    if line: c=lay(c,band('E',w,w+gap)*.42,'000000'); c=lay(c,band('E',w+gap,w+gap+lw),line)
    return c
# ---- along the hem: where s metres round and d dots up from it is, and which way is up
_P=K.FL[K.EDGE]; _L=K.LEN; _hs=np.linspace(_L[0],_L[-1],2200); _hp=np.stack([np.interp(_hs,_L,_P[:,i]) for i in(0,1)],1)
_dd=np.gradient(cv2.GaussianBlur(_hp.reshape(-1,1,2),(1,0+121),36).reshape(-1,2),axis=0); _dd/=np.linalg.norm(_dd,axis=1,keepdims=True); _n=np.stack([_dd[:,1],-_dd[:,0]],1)
if _n[1100]@[0,-1]<0: _n=-_n
END=.80
def hem(s,d=0.):
    s=np.asarray(s,float); d=np.asarray(d,float); p=np.stack([np.interp(s,_hs,_hp[:,i]) for i in(0,1)],-1); n=np.stack([np.interp(s,_hs,_n[:,i]) for i in(0,1)],-1); return p+n*d[...,None]
def at(s,d=0,turn=0.,k=1.):
    """The transform that puts a drawing (0,0 = its foot, up = -y) on the hem."""
    p=hem(s,d); n=hem(s,1.)-hem(s,0.); return f'translate({p[0]:.1f} {p[1]:.1f}) rotate({math.degrees(math.atan2(n[0],-n[1]))+turn:.2f}) scale({k:.3f})'
def strip(h,n=1600,lo=-60):
    """All of the cloth from the hem up to h(s) dots."""
    s=np.linspace(-END,END,n); return path(list(hem(s,h(s)))+list(hem(s[::-1],np.full(n,lo))))
def path(p,close=True): return 'M'+'L'.join(f'{x:.1f} {y:.1f}' for x,y in p)+('Z' if close else '')
def smooth(p,close=True):
    p=[np.array(q,float) for q in p]; n=len(p); o=f'M{p[0][0]:.1f} {p[0][1]:.1f}'
    for i in range(n if close else n-1):
        a=p[i-1] if close or i else p[0]; b=p[i]; c=p[(i+1)%n]; d=p[(i+2)%n] if close or i+2<n else p[-1]; u=b+(c-a)/6; v=c-(d-b)/6; o+=f'C{u[0]:.1f} {u[1]:.1f} {v[0]:.1f} {v[1]:.1f} {c[0]:.1f} {c[1]:.1f}'
    return o+('Z' if close else '')
def grad(i,*st,x1=0,y1=0,x2=0,y2=1,user=False): return f'<linearGradient id="{i}" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}"'+(' gradientUnits="userSpaceOnUse"' if user else '')+'>'+''.join(f'<stop offset="{o}" stop-color="#{c}"/>' for o,c in st)+'</linearGradient>'
def rad(i,*st,cx=.5,cy=.5,r=.5): return f'<radialGradient id="{i}" cx="{cx}" cy="{cy}" r="{r}">'+''.join(f'<stop offset="{o}" stop-color="#{c}" stop-opacity="{a}"/>' for o,c,a in st)+'</radialGradient>'
def p_(d,fill='none',**k): return f'<path d="{d}" fill="{fill if fill=="none" or fill.startswith("url") else "#"+fill}" '+' '.join(f'{a.replace("_","-")}="{("#"+v) if a=="stroke" and not v.startswith("url") else v}"' for a,v in k.items())+'/>'
def g_(t,*b): return f'<g transform="{t}">'+''.join(b)+'</g>'
CX,CY=511,494
def mid(*b,k=1.,dy=0): return g_(f'translate({CX} {CY+dy}) scale({k})',*b)
def ring_(x,y,r,fill): return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{fill if fill.startswith("url") else "#"+fill}"/>'
