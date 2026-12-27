# The pictures of the better Titan Forest, all made with maths: bark, the leaves and an atlas of 16 building materials.
#   python3 foresttex.py <folder>      writes bark.png, leaves.png, atlas.png
import numpy as np, sys, math, cv2
from scipy.ndimage import gaussian_filter, map_coordinates
OUT=sys.argv[1]; rng=np.random.default_rng(11)
def smooth(x): x=np.clip(x,0,1); return x*x*(3-2*x)
def noise(n,fx,fy,oct=5,seed=0,fall=.55):                       # soft noise that repeats at the edges
    r=np.random.default_rng(seed); out=np.zeros((n,n)); amp=1
    for o in range(oct):
        a,b=int(fy*2**o),int(fx*2**o)
        if a>n//2 or b>n//2: break
        g=r.normal(size=(a,b)); y=np.arange(n)*a/n; x=np.arange(n)*b/n
        out+=amp*map_coordinates(g,np.meshgrid(y,x,indexing='ij'),order=3,mode='grid-wrap'); amp*=fall
    return (out-out.mean())/out.std()
def warp(a,dx,dy):
    n=a.shape[0]; y,x=np.mgrid[0:n,0:n].astype(float); return map_coordinates(a,[y+dy,x+dx],order=1,mode='grid-wrap')
def light(h,k,turn=(-.55,-.6,.6)):                              # how a height looks when light falls on it from the side
    gy=(np.roll(h,-1,0)-np.roll(h,1,0))*k; gx=(np.roll(h,-1,1)-np.roll(h,1,1))*k
    l=np.array(turn)/np.linalg.norm(turn); return np.clip((-gx*l[0]-gy*l[1]+l[2])/np.sqrt(gx*gx+gy*gy+1),0,1)
def hole(h,r): return np.clip((gaussian_filter(h,r,mode='wrap')-h),0,None)
def mix(a,b,k): return a*(1-k[...,None])+b*k[...,None]
def col(h): return np.array([h>>16&255,h>>8&255,h&255],float)
def save(name,rgb,a=None):
    im=np.clip(rgb,0,255).astype('u1')[...,::-1]
    if a is not None: im=np.dstack([im,np.clip(a,0,255).astype('u1')])
    cv2.imwrite(OUT+'/'+name,im)

def bark(n=2048):
    wx=noise(n,3,2,5,1)*n*.018+noise(n,18,6,3,2)*n*.0022
    y,x=np.mgrid[0:n,0:n]/n
    ridge=np.zeros((n,n))
    for f,s,g in((9,3,1.),(17,4,.55)):                           # long plates: distance to the nearest furrow
        r=np.random.default_rng(s); c=np.sort((np.arange(f)+r.uniform(-.28,.28,f))/f)
        xx=(x+wx/n*(1 if f==9 else 1.5)+.012*np.sin(2*np.pi*(2*y+r.random()))+.02*noise(n,f,3,3,s+20)/3)%1
        d=np.min(np.abs((xx[...,None]-c+.5)%1-.5),-1)*f; ridge+=g*smooth(d*2.6)
    ridge/=1.55
    cr=np.abs(noise(n,22,9,4,5)); cracks=smooth(cr/.32)          # short cracks across the plates
    cr2=np.abs(noise(n,46,30,3,6)); fine=smooth(cr2/.35)
    h=ridge*(.72+.2*cracks+.08*fine)+.07*noise(n,60,18,4,7)*ridge+.02*noise(n,220,120,2,8)
    sh=light(h,34); ao=np.exp(-hole(h,14)*3.2)*np.exp(-hole(h,4)*3)
    c=mix(np.broadcast_to(col(0x2B211A),(n,n,3)),np.broadcast_to(col(0x7E6A55),(n,n,3)),smooth(ridge*1.05))
    c=mix(c,np.broadcast_to(col(0x9A8468),(n,n,3)),smooth((noise(n,14,6,5,9)-.1)/1.6)*.45*smooth(ridge))
    c=mix(c,np.broadcast_to(col(0x5E6266),(n,n,3)),smooth((noise(n,9,7,5,10)-.5)/1.2)*.4)
    moss=smooth((noise(n,5,3,6,12)+.5*noise(n,60,60,3,13)-.55)/1.1)*(.35+.65*smooth(1.2-ridge))
    mc=mix(np.broadcast_to(col(0x35501E),(n,n,3)),np.broadcast_to(col(0x7C9438),(n,n,3)),smooth(noise(n,120,120,2,14)*.4+.5))
    c=mix(c,mc,moss*.8)
    lichen=smooth((noise(n,30,30,4,15)-1.75)/.4)*smooth(ridge); c=mix(c,np.broadcast_to(col(0x9FB09A),(n,n,3)),lichen*.55)
    return c*(.32+.95*sh)[...,None]*(.25+.75*ao)[...,None]*.56
save('bark.png',bark())

# ---- leaves: the same places on the sheet as the game's own (its shapes ask for them there), but drawn new ----
def leaf_sheet(n=2048):
    S=n/500; rgb=np.zeros((n,n,3)); al=np.zeros((n,n)); r=np.random.default_rng(4)
    rgb[:]=col(0x1E2E14)
    def leaf(cx,cy,L,ang,shade,hue):
        w=L*.36; m=int(L*1.2)+3; x0,y0=int(cx)-m,int(cy)-m
        if x0<0 or y0<0 or x0+2*m>=n or y0+2*m>=n: return
        yy,xx=np.mgrid[0:2*m,0:2*m]-m+0.; ca,sa=math.cos(ang),math.sin(ang); u=(xx*ca+yy*sa)/L; v=(-xx*sa+yy*ca)/w
        lim=np.where((u>-.02)&(u<1),np.clip(np.sin(np.pi*np.clip(u,0,1)**.72),0,1),0); a=np.clip((lim-np.abs(v))*w*.5+.5,0,1)*(u>-.02)*(u<1)
        base=np.array(col([0x3E6B22,0x4F7F2A,0x5F8A2E,0x466F33,0x7C8F33][hue])); vein=np.exp(-(v*w/ (L*.03))**2)*.35+np.clip(np.cos((u*7-np.abs(v)*2.2)*2*np.pi),.8,1)*.4-.32
        k=shade*(.72+.3*(v<0)+.25*u+vein)[...,None]; c=base*k
        A=a[...,None]; p=rgb[y0:y0+2*m,x0:x0+2*m]; p[:]=p*(1-A)+c*A; q=al[y0:y0+2*m,x0:x0+2*m]; q[:]=np.maximum(q,a)
    def twig(pts,w0,w1):
        lay=np.zeros((n,n),np.uint8); N=len(pts)-1
        for i in range(N): cv2.line(lay,tuple(int(v) for v in pts[i]),tuple(int(v) for v in pts[i+1]),255,max(1,int(w0+(w1-w0)*i/N)),cv2.LINE_AA)
        a=lay/255.; rgb[:]=rgb*(1-a[...,None])+col(0x4A3A28)*a[...,None]; al[:]=np.maximum(al,a)
    def branch(x0,y0,x1,y1,spread,L,count,bend=.06):              # from its foot to its tip, side twigs with leaves
        P=[]
        for i in range(25):
            t=i/24; P.append(((x0+(x1-x0)*t+math.sin(t*5)*bend*abs(y1-y0))*S,(y0+(y1-y0)*t)*S))
        twig(P,5.5*S/2,1.2*S/2)
        for k in range(count):
            t=.28+.72*(k+.5)/count; i=int(t*24); px,py=P[i]; side=1 if k%2 else -1; ln=spread*S*(1.1-t*.6)*r.uniform(.6,1); an=-math.pi/2+side*r.uniform(.5,1.05)
            q=[(px+math.cos(an)*ln*j/6,py+math.sin(an)*ln*j/6+ln*.02*j*j/6) for j in range(7)]; twig(q,2.2*S/2,1)
            for j in range(2,7):
                for s2 in(1,-1): leaf(*q[j],L*S*r.uniform(.8,1.15),an+s2*r.uniform(.4,1.1),r.uniform(.6,1.1),r.integers(0,5))
            leaf(*q[-1],L*S,an,1.1,1)
        for s2 in(-.5,0,.5): leaf(*P[-1],L*S*.9,-math.pi/2+s2,1.1,2)
    def crown(cx,cy,rx,ry,L,count):                              # a heap of leaves with light from above
        items=[]
        lumps=[(cx+rx*.62*math.cos(a)*q,cy+ry*.6*math.sin(a)*q,r.uniform(.34,.5)) for a,q in((r.uniform(0,6.28),math.sqrt(r.random())) for _ in range(26))]
        for i in range(count):
            lx,ly,lr=lumps[i%len(lumps)]; a=r.uniform(0,6.28); q=math.sqrt(r.random()); x=lx+math.cos(a)*q*rx*lr; y=ly+math.sin(a)*q*ry*lr
            if ((x-cx)/rx)**2+((y-cy)/ry)**2>.93: continue
            z=r.random(); top=(ly-y)/(ry*lr); items.append((z,x,y,a+r.uniform(-.7,.7),(.34+.62*z)*(.86+.34*top)))
        for z,x,y,a,s in sorted(items): leaf(x*S,y*S,L*S*r.uniform(.75,1.2),a,s,r.integers(0,5))
    crown(309,93,117,83,12,2600); crown(213,354,203,136,14,6200)
    branch(14,203,40,8,44,11,17); branch(150,213,128,92,38,10,12,.05); branch(130,54,152,10,30,9,8,.1); branch(459,107,461,14,30,10,11,.03)
    branch(97,229,80,188,26,8,8,.1); branch(357,240,355,192,28,8,8,.05); branch(466,441,452,182,42,11,20,.05)
    # under see-through places the colour of the nearest leaf, or the edges get a dark line
    b=(al[...,None]*rgb); w=al.copy(); acc=b.copy(); ww=w.copy()
    for s in(2,6,20,60): acc+=np.dstack([gaussian_filter(b[...,i],s) for i in range(3)])*.02; ww+=gaussian_filter(w,s)*.02
    fill=acc/np.maximum(ww,1e-5)[...,None]; out=np.where(al[...,None]>.5,rgb,np.where(ww[...,None]>1e-4,fill,col(0x2A3E1A)))
    return out*.31,al*255
c,a=leaf_sheet(); save('leaves.png',c,a)

# ---- 16 building materials, 4 x 4 of 512 pixels, each repeats; a border of its own pixels keeps the neighbours out of the smaller copies ----
T=448; B=32
def wood(seed,c0,c1,boards=0,along=1,nails=1):
    n=T; g=noise(n,3,40,5,seed); g2=noise(n,2,110,3,seed+1); kn=np.zeros((n,n)); y,x=np.mgrid[0:n,0:n]/n; r=np.random.default_rng(seed)
    for _ in range(4):
        cx,cy=r.random(2); dx=(x-cx+.5)%1-.5; dy=(y-cy+.5)%1-.5; q=np.sqrt((dx*2.2)**2+(dy*7)**2); kn+=np.exp(-(q/.12)**2)
    k=smooth(.5+.22*g+.12*g2+.12*np.sin(kn*22)*kn-.5*kn); h=.4*g+.25*g2; c=mix(np.broadcast_to(c0,(n,n,3)),np.broadcast_to(c1,(n,n,3)),k)
    ao=np.ones((n,n))
    if boards:
        b=(y*boards)%1; i=(y*boards).astype(int); d=np.minimum(b,1-b)/boards; ao=.25+.75*smooth(d*n/5.); tint=r.uniform(.78,1.15,boards)[i]; off=r.random(boards)[i]; e=np.abs((x-off+.5)%1-.5)*n; ao*=.3+.7*smooth(e/3); c=c*tint[...,None]
        if nails:
            q=np.hypot(np.abs(np.abs((x-off+.5)%1-.5)*n-12),(np.abs(b-.5)-.27)*n/boards); ao*=.35+.65*smooth((q-1.5)/3)
        for j in range(boards): m=i==j; c[m]=np.roll(c,int(r.integers(0,n)),1)[m] if 0 else c[m]
    return c*(.62+.5*light(h,.5))[...,None]*ao[...,None]
def shingles():
    n=T; y,x=np.mgrid[0:n,0:n]/n; rows=7; cols=9; i=(y*rows).astype(int); f=(y*rows)%1; r=np.random.default_rng(7); xx=(x*cols+(i%2)*.5); j=xx.astype(int)%cols; g=xx%1
    t=r.uniform(.62,1.2,(rows,cols))[i,j]; cut=r.uniform(.86,1,(rows,cols))[i,j]; e=np.minimum(g,1-g)*n/cols
    c=wood(31,col(0x4A3526),col(0x8A6A4A))*t[...,None]; ao=(.2+.8*smooth(e/3.5))*(.42+.58*smooth(f/.35))*np.where(f>cut,.3,1); return c*ao[...,None]
def stones(seed=9,c0=0x5C5E58,c1=0x8E8C80,moss=.35):
    n=T; r=np.random.default_rng(seed); P=[]; rows=6
    for q in range(rows):
        k=int(r.integers(4,6)); o=r.random()
        for m in range(k): P.append(((m+o+r.uniform(-.15,.15))/k%1,(q+.5+r.uniform(-.08,.08))/rows))
    P=np.array(P); y,x=np.mgrid[0:n,0:n]/n; x=x+noise(n,10,10,3,seed)*.004; y=y+noise(n,10,10,3,seed+1)*.004
    d=np.stack([np.abs((x-p[0]+.5)%1-.5)*1.1+1.9*np.abs((y-p[1]+.5)%1-.5) if 0 else np.maximum(np.abs((x-p[0]+.5)%1-.5)*1.05,np.abs((y-p[1]+.5)%1-.5)*1.5)+.25*np.hypot((x-p[0]+.5)%1-.5,(y-p[1]+.5)%1-.5) for p in P]); s=np.sort(d,0); gap=(s[1]-s[0])*n; i=d.argmin(0)
    tone=r.uniform(.75,1.18,len(P))[i]; h=smooth(gap/14)+.12*noise(n,30,30,4,seed+2); c=mix(np.broadcast_to(col(c0),(n,n,3)),np.broadcast_to(col(c1),(n,n,3)),smooth(.5+.3*noise(n,14,14,5,seed+3)))*tone[...,None]
    c=mix(c,np.broadcast_to(col(0x3B3A34),(n,n,3)),1-smooth(gap/9)); m=smooth((noise(n,6,6,5,seed+4)-.3)/1.2)*moss*2; c=mix(c,np.broadcast_to(col(0x4F6A2C),(n,n,3)),np.clip(m,0,.85)); return c*(.4+.8*light(h,7))[...,None]
def cloth(a,b,fold=1,stripe=None):
    n=T; y,x=np.mgrid[0:n,0:n]/n; w=.5+.5*np.sin(x*2*np.pi*112)*np.sin(y*2*np.pi*112); f=noise(n,4,2,4,41); c=mix(np.broadcast_to(col(a),(n,n,3)),np.broadcast_to(col(b),(n,n,3)),smooth(.5+.25*noise(n,5,5,5,42)))
    if stripe is not None: s=smooth((np.sin(y*2*np.pi*4)-.55)*6); c=mix(c,np.broadcast_to(col(stripe),(n,n,3)),s)
    return c*(.86+.12*w)[...,None]*(.6+.55*light(f,3*fold))[...,None]
def metal():
    n=T; r=noise(n,6,6,6,51); c=mix(np.broadcast_to(col(0x6E747C),(n,n,3)),np.broadcast_to(col(0xAEB6BE),(n,n,3)),smooth(.5+.3*noise(n,120,3,4,52))); c=mix(c,np.broadcast_to(col(0x7A4A2A),(n,n,3)),smooth((r-1)/.9)*.7); return c*(.75+.35*light(noise(n,40,40,3,53),.6))[...,None]
def rope():
    n=T; y,x=np.mgrid[0:n,0:n]/n; s=(x*16+y*16)%1; h=np.sin(np.pi*s); return mix(np.broadcast_to(col(0x5A4528),(n,n,3)),np.broadcast_to(col(0xB89A66),(n,n,3)),h)*(.8+.12*noise(n,90,90,2,61))[...,None]
def thatch():
    n=T; g=noise(n,90,4,4,71); y,x=np.mgrid[0:n,0:n]/n; f=(y*5)%1; return mix(np.broadcast_to(col(0x5B4A26),(n,n,3)),np.broadcast_to(col(0xB59B58),(n,n,3)),smooth(.5+.35*g))*(.45+.55*smooth(f/.4))[...,None]
def paper():
    n=T; y,x=np.mgrid[0:n,0:n]/n; c=mix(np.broadcast_to(col(0xB79E6C),(n,n,3)),np.broadcast_to(col(0xDCC796),(n,n,3)),smooth(.5+.3*noise(n,5,5,5,81))); m=noise(n,3,3,6,82); line=np.exp(-((np.abs(m*4%1-.5)-.5)/.05)**2); c=mix(c,np.broadcast_to(col(0x5B4326),(n,n,3)),np.clip(line*.8,0,1)); wood_=smooth((noise(n,4,4,4,83)-.5)/.6); c=mix(c,np.broadcast_to(col(0x58713A),(n,n,3)),wood_*.6)
    d=np.abs((x-.5)*.8+(y-.5)*.5+.06*np.sin(x*12)); return mix(c,np.broadcast_to(col(0x8E2A22),(n,n,3)),np.exp(-(d/.008)**2))
def books():
    n=T; r=np.random.default_rng(91); c=np.zeros((n,n,3))+col(0x2A1D14)
    for q in range(2):
        x=0
        while x<n-6:
            w=int(r.integers(14,34)); h=int(r.integers(150,206)); y1=(q+1)*n//2-6; k=col([0x7A2A24,0x2E4A6A,0x3E5A34,0x8A6A34,0x54385E,0x6A4A34][r.integers(0,6)]); s=np.sin(np.linspace(.35,2.8,w)); w=min(w,n-x); c[y1-h:y1,x:x+w]=k*s[None,:w,None]; 
            for yy in(y1-h+16,y1-26): c[yy:yy+4,x+2:x+w-2]=col(0xD0A850)*s[None,2:w-2,None]
            x+=w+1
    return c
def glow():
    n=T; y,x=np.mgrid[0:n,0:n]/n; d=np.hypot((x-.5),(y-.5)); return mix(np.broadcast_to(col(0xFF9A2E),(n,n,3)),np.broadcast_to(col(0xFFF6C8),(n,n,3)),smooth(1-d*1.7))*1.5
def dirt():
    n=T; c=mix(np.broadcast_to(col(0x33291C),(n,n,3)),np.broadcast_to(col(0x6A5636),(n,n,3)),smooth(.5+.3*noise(n,9,9,6,101))); return c*(.6+.6*light(noise(n,40,40,4,102),1.4))[...,None]
def rings():
    n=T; y,x=np.mgrid[0:n,0:n]/n-.5; d=np.hypot(x,y)+.006*noise(n,5,5,4,111); a=np.arctan2(y,x); k=.5+.5*np.sin(d*2*np.pi*34); c=mix(np.broadcast_to(col(0x8A6A42),(n,n,3)),np.broadcast_to(col(0xC79E68),(n,n,3)),k); cr=np.exp(-((np.abs(((a*5/6.283+.1*noise(n,4,4,2,112))%1)-.5))/.02)**2)*smooth(d*4); return mix(c,np.broadcast_to(col(0x3A2816),(n,n,3)),np.clip(cr+(d>.47)*1.,0,1))
def window():
    n=T; y,x=np.mgrid[0:n,0:n]/n; c=mix(np.broadcast_to(col(0x33475A),(n,n,3)),np.broadcast_to(col(0x9FB8C4),(n,n,3)),smooth((x+y)*.6+.12*noise(n,3,3,3,121))); f=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y)); b=(f<.05)|(np.abs(x-.5)<.025)|(np.abs(y-.5)<.025); c[b]=col(0x54402A); return c
def log(): c=wood(131,col(0x59422C),col(0x9A7850)); y=np.arange(T)/T; return c*(.75+.3*noise(T,60,5,3,132)*.2)[...,None]
tiles=[log(),wood(141,col(0x5A4027),col(0x9C7647),4),wood(151,col(0x3A2A1C),col(0x6E5236),5),shingles(), stones(),cloth(0x8A7C5A,0xB9AA82),metal(),rope(), thatch(),paper(),books(),glow(), dirt(),rings(),window(),cloth(0x5A1F1C,0x8E3A30,1,0xC9A24A)]
at=np.zeros((2048,2048,3))
for i,t in enumerate(tiles): at[(i//4)*512:(i//4)*512+512,(i%4)*512:(i%4)*512+512]=np.pad(np.clip(t,0,255),((B,B),(B,B),(0,0)),mode='wrap' if i not in(9,13,14) else 'edge')
save('atlas.png',at*.74)
