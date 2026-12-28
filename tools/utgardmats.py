# run by utgardtex.py: the 16 building materials (same places as in forest_atlas), the moor grass and the door
from scipy.ndimage import gaussian_filter, map_coordinates
T,B=448,32
def smooth(x): x=np.clip(x,0,1); return x*x*(3-2*x)
def noise(n,fx,fy,oct=5,seed=0,fall=.55):                       # soft noise that repeats at the edges
    r=np.random.default_rng(seed); out=np.zeros((n,n)); amp=1
    for o in range(oct):
        a,b=int(fy*2**o),int(fx*2**o)
        if a>n//2 or b>n//2: break
        g=r.normal(size=(a,b)); y=np.arange(n)*a/n; x=np.arange(n)*b/n
        out+=amp*map_coordinates(g,np.meshgrid(y,x,indexing='ij'),order=3,mode='grid-wrap'); amp*=fall
    return (out-out.mean())/out.std()
def col(h): return np.array([h>>16&255,h>>8&255,h&255],float)
def mix(a,b,k): return a*(1-k[...,None])+b*k[...,None]
def light(h,k,turn=(-.42,-.62,.66)):                            # soft light from above and a little from the left
    gy=(np.roll(h,-1,0)-np.roll(h,1,0))*k; gx=(np.roll(h,-1,1)-np.roll(h,1,1))*k; l=np.array(turn)/np.linalg.norm(turn); return np.clip((-gx*l[0]-gy*l[1]+l[2])/np.sqrt(gx*gx+gy*gy+1),0,1)/l[2]
def ao(h,r,k): return np.exp(-np.clip(gaussian_filter(h,r,mode='wrap')-h,0,None)*k)
def tex(S=2): n=T*S; y,x=np.mgrid[0:n,0:n]/n; return n,x,y
def done(c): n=c.shape[0]//T; return cv2.resize(np.clip(c,0,255).astype(np.float32),(T,T),interpolation=cv2.INTER_AREA) if n>1 else c
def laid(heights,counts,seed,joint=.0065,jag=.0016,S=2,shift=.30):           # rows of stones that repeat: how far each dot is from the edge of its stone, and which stone it is
    n,x,y=tex(S); r=np.random.default_rng(seed); x=x+jag*noise(n,14,14,4,seed+1); y=y+jag*noise(n,14,14,4,seed+2); Y=np.concatenate([[0],np.cumsum(heights)])/sum(heights); yy=y%1; d=np.full((n,n),9.); ids=np.zeros((n,n),int); m=0
    for k,c in enumerate(counts):
        w=(yy>=Y[k])&(yy<Y[k+1]); e=np.sort((np.arange(c)+r.uniform(-shift,shift,c)+r.random())/c%1); X=(x[w]-e[0])%1; e=np.append(e-e[0],1.); i=np.searchsorted(e,X,side='right')-1; i=np.clip(i,0,c-1); dx=np.minimum(X-e[i],e[i+1]-X); dy=np.minimum(yy[w]-Y[k],Y[k+1]-yy[w]); q=r.uniform(.006,.026,c)[i]; dd=np.minimum(dx,dy); cor=(dx<q)&(dy<q); dd[cor]=(q-np.hypot(q-dx,q-dy))[cor]; d[w]=dd; ids[w]=m+i; m+=c
    return n,d-joint,ids,m
def stone(heights,counts,seed,c0,c1,c2,moss,depth=11,chisel=1.,floor=0):
    n,d,ids,m=laid(heights,counts,seed); r=np.random.default_rng(seed+9); f=noise(n,9,9,6,seed+3); fine=noise(n,70,70,3,seed+4); pits=smooth((noise(n,46,46,2,seed+5)-1.5)/.7)
    h=smooth(d/.016)*(1+.07*chisel*f+.022*chisel*fine-.16*pits)+(r.uniform(-.10,.10,m)[ids])*smooth(d/.01); tilt=(noise(n,5,5,2,seed+6))*.05; h=h+tilt
    t=r.random((3,m)); c=np.broadcast_to(col(c0),(n,n,3)); c=mix(c,col(c1),smooth(t[0]*1.7-.5)[ids]*.85); c=mix(c,col(c2),smooth(t[1]*2-1.05)[ids]*.75); c=c*(r.uniform(.76,1.18,m)[ids]*(1+.10*f+.06*fine))[...,None]
    j=1-smooth(d/.008); c=mix(c,col(0x4A463C),j*.9); big=noise(n,3,3,6,seed+7); g=smooth((big*.55+.35*f+.9*j-1.05+moss)/.55); mc=mix(np.broadcast_to(col(0x33401C),(n,n,3)),col(0x6E7A38),smooth(.5+.45*fine+.2*f)); stain=smooth((noise(n,4,3,5,seed+8)-.5)/1.4); c=mix(c,col(0x4A4740),stain*.45)
    if not floor: s=smooth((noise(n,34,2,3,seed+10)-.7)/1.2); c=mix(c,col(0x3A3831),s*.35)
    li=smooth((noise(n,24,24,4,seed+11)-1.7)/.45)*(1-j); c=mix(c,col(0xA8AB94),li*.5); c=mix(c,mc,np.clip(g,0,1)*.78)
    return done(c*np.clip(light(h+.05*g*fine,depth),.25,1.7)[...,None]*(.25+.75*ao(h,9,2.6)*ao(h,3,1.6))[...,None])
def grain(n,seed,c0,c1,k=1.):
    y,x=np.mgrid[0:n,0:n]/n; bend=.010*noise(n,2,3,3,seed+1); r=np.random.default_rng(seed); kn=np.zeros((n,n)); ring=np.zeros((n,n))
    for _ in range(3): cx,cy=r.random(2); dx=(x-cx+.5)%1-.5; dy=(y-cy+.5)%1-.5; q=np.sqrt((dx*2.6)**2+(dy*9)**2); w=np.exp(-(q/.14)**2); kn=np.maximum(kn,w); ring+=w*np.sin(q*150)*.5
    g=warp(noise(n,2,46,4,seed+2),bend*n)+ring; fine=noise(n,5,170,2,seed+3); t=smooth(.5+.24*g+.12*fine-.5*kn**3); return mix(np.broadcast_to(col(c0),(n,n,3)),col(c1),t),.5*g*k+.35*fine*k,kn
def warp(a,dy): n=a.shape[0]; y,x=np.mgrid[0:n,0:n].astype(float); return map_coordinates(a,[y+dy,x],order=1,mode='grid-wrap')
def boards(seed,rows,c0,c1,nails=1,grey=0.,gap=.004):
    n,x,y=tex(); r=np.random.default_rng(seed); c,h,_=grain(n,seed,c0,c1); c2,h2,_=grain(n,seed+40,c0,c1); e=np.cumsum(r.uniform(.8,1.2,rows)); e=np.concatenate([[0],e/e[-1]]); i=np.clip(np.searchsorted(e,y,side='right')-1,0,rows-1); odd=(i%2==1); c=np.where(odd[...,None],c2,c); h=np.where(odd,h2,h); d=np.minimum(y-e[i],e[i+1]-y); off=r.random(rows)[i]; dx=np.abs((x-off+.5)%1-.5); q=np.minimum(d,dx); round_=smooth(q/.010); mid=(y-e[i])/(e[i+1]-e[i])-.5
    c=c*r.uniform(.74,1.16,rows)[i][...,None]; c=mix(c,col(0x8B8578),np.clip(grey*(.6+.3*noise(n,4,6,4,seed+5)),0,.8)); H=.06*h+round_*(1-.5*mid*mid)
    out=c*np.clip(light(H,7),.3,1.6)[...,None]*(.12+.88*smooth(q/gap/1.6))[...,None]
    if nails: a=np.hypot(dx-.022,(np.abs(mid)-.28)*(e[i+1]-e[i])); out=mix(out,col(0x5A3A24),smooth(1-a/.016)*.4); out=mix(out,col(0x24201D),smooth((.0052-a)/.0022))
    return done(out)
def beam(seed,c0,c1,adze=1.):
    n,x,y=tex(); c,h,kn=grain(n,seed,c0,c1); cr=warp(noise(n,2,13,2,seed+6),.012*n*noise(n,2,2,2,seed+7)); split=smooth((.07-np.abs(cr))/.07)*smooth((noise(n,3,5,3,seed+8)-.35)/.7); ad=noise(n,9,4,2,seed+9)*adze; H=.10*h+.32*ad*.25-1.1*split; return done(c*(1-.10*np.clip(ad,-1,1)[...,None])*np.clip(light(H,5),.3,1.6)[...,None]*(1-.72*split)[...,None])
def slate():
    n,x,y=tex(); r=np.random.default_rng(7); rows,cols=8,7; Y=y*rows; i=Y.astype(int); f=Y%1; e=r.uniform(-.13,.13,(rows,cols)); xx=x*cols+(i%2)*.5; k=np.floor(xx).astype(int); g=xx-k; k%=cols
    cut=1-.055*r.random((rows,cols))[i,k]-.05*np.abs(noise(n,26,26,3,71)); lay=noise(n,14,30,5,72); fine=noise(n,60,60,3,73); H=(1-f)*-.10+.05*lay+.02*fine+.12*r.random((rows,cols))[i,k]; dx=np.minimum(g,1-g)/cols; t=r.random((2,rows,cols))
    c=mix(np.broadcast_to(col(0x4A5057),(n,n,3)),col(0x6C7078),smooth(.5+.3*lay)); c=mix(c,col(0x5D5450),smooth(t[0]*2-1.1)[i,k]*.6); c=c*(r.uniform(.70,1.22,(rows,cols))[i,k]*(1+.08*fine))[...,None]; ms=smooth((noise(n,4,4,6,74)*.7+.8*smooth((f-.72)/.28)-1.0)/.6); c=mix(c,mix(np.broadcast_to(col(0x3A4720),(n,n,3)),col(0x74803E),smooth(.5+.5*fine)),ms*.7); li=smooth((noise(n,28,28,3,75)-1.8)/.4); c=mix(c,col(0xA9AD9A),li*.5)
    s=(.16+.84*smooth(dx/.0045))*(.50+.50*smooth(f/.24))*np.where(f>cut,.24,1)*(1+.22*smooth((f-cut+.10)/.08)*(f<cut)); return done(c*np.clip(light(H,9),.4,1.5)[...,None]*s[...,None])
def plaster():
    n,x,y=tex(); a=noise(n,3,3,6,81); b=noise(n,14,14,5,82); fine=noise(n,90,90,2,83); c=mix(np.broadcast_to(col(0xA89E86),(n,n,3)),col(0xCDC4AC),smooth(.5+.32*a)); c=c*(1+.03*b+.025*fine)[...,None]; cr=noise(n,4,4,3,84)+.18*noise(n,30,30,2,85); crack=smooth((.020-np.abs(cr))/.018)*smooth((a+.2)/.5); H=.10*b+.05*fine-.5*crack; off=smooth((noise(n,3,3,5,86)-1.35)/.10)
    br=noise(n,20,20,4,87); under=mix(np.broadcast_to(col(0x6E655A),(n,n,3)),col(0x8E8272),smooth(.5+.4*br)); H=H*(1-off)+off*(-.8+.12*br); c=mix(c,under,off); c=mix(c,col(0x7D7358),smooth((noise(n,30,2,3,88)-.6)/1.4)*.35); return done(c*np.clip(light(H,6),.4,1.4)[...,None]*(1-.35*crack)[...,None]*(.55+.45*ao(H,8,2.2))[...,None])
def cloth(a,b,stripe=None,fold=1.,seed=41):
    n,x,y=tex(); w=.5+.5*np.sin(x*2*np.pi*150)*np.sin(y*2*np.pi*150); f=noise(n,4,1,3,seed); c=mix(np.broadcast_to(col(a),(n,n,3)),col(b),smooth(.5+.25*noise(n,5,5,5,seed+1)))
    if stripe is not None: s=smooth((np.abs((x*3)%1-.5)-.27)*26); c=mix(c,col(stripe),s); c=mix(c,col(0x2C3520),smooth((.018-np.abs(np.abs((x*3)%1-.5)-.27))*90)*.6)
    return done(c*(.88+.14*w)[...,None]*np.clip(light(f,3.2*fold,(-.6,-.3,.72)),.6,1.35)[...,None]*(1-.10*smooth((noise(n,4,4,5,seed+2)-.4)/1.4))[...,None])
def iron():
    n,x,y=tex(); d=noise(n,22,22,3,51); r=noise(n,5,5,6,52); c=mix(np.broadcast_to(col(0x4C5056),(n,n,3)),col(0x82888E),smooth(.5+.25*noise(n,60,60,3,53)+.2*d)); ru=smooth((r-.2)/1.8); c=mix(c,mix(np.broadcast_to(col(0x4A3426),(n,n,3)),col(0x74543A),smooth(.5+.4*noise(n,50,50,3,54))),ru*.8); return done(c*np.clip(light(.16*d+.02*noise(n,90,90,2,55),4),.55,1.5)[...,None])
def rope():
    n,x,y=tex(); s=(x*14+y*14)%1; h=np.sin(np.pi*s)**.7; f=(x*14*7-y*14*3)%1; return done(mix(np.broadcast_to(col(0x4A3A22),(n,n,3)),col(0xB49A6C),h)*(.80+.22*np.sin(np.pi*f)+.06*noise(n,80,80,2,61))[...,None])
def paper():                                                     # an old map of nowhere: coast, hills, a road
    n,x,y=tex(); a=noise(n,3,3,6,181); c=mix(np.broadcast_to(col(0xB49C6E),(n,n,3)),col(0xDAC79A),smooth(.55+.3*noise(n,5,5,5,182))); sea=smooth((-a-.75)/.05); c=mix(c,col(0x8FA6A0),sea*.6); c=mix(c,col(0x4E3C26),smooth((.045-np.abs(a+.75))/.03)*.9)
    for l in(.2,.7,1.2): c=mix(c,col(0x7A5E3A),smooth((.022-np.abs(a-l))/.02)*.5)
    rd=np.abs(y-.52-.10*np.sin(x*9)-.05*np.sin(x*21)); c=mix(c,col(0x8E3A26),smooth((.0055-rd)/.003)*((x*26)%1<.62)); e=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y)); c=mix(c,col(0x6A4E2C),smooth(1-(e+.015*a)/.10)*.6); fo=np.minimum(np.abs(x-.5),np.abs(y-.5)); return done(c*(1-.16*smooth(1-fo/.012))[...,None])
def books():
    n,x,y=tex(1); r=np.random.default_rng(191); c=np.zeros((n,n,3))+col(0x20170F)
    for q in range(2):
        X=3
        while X<n-12:
            w=int(r.integers(13,33)); h=int(r.integers(140,204)); w=min(w,n-X-2); y1=(q+1)*n//2-10; k=col([0x5E2E26,0x2E4452,0x3E4E30,0x7A6034,0x4A3A4E,0x5A4230,0x6E6A5C][r.integers(0,7)])*r.uniform(.8,1.15); s=np.sin(np.linspace(.35,2.75,w))**.8; c[y1-h:y1,X:X+w]=k*s[None,:,None]*(1+.05*r.normal(size=(h,1,1)))
            for yy in(y1-h+14,y1-h+22,y1-24): c[yy:yy+3,X+2:X+w-2]=(col(0xB8955A) if r.random()<.6 else k*.55)*s[None,2:w-2,None]
            X+=w+1
        c[y1:y1+10]=col(0x5A4129)*(1+.08*r.normal(size=(10,1,1)))
    return c
def ember():
    n,x,y=tex(); d=np.hypot(x-.5,y-.5); a=noise(n,6,6,4,201); return done(mix(np.broadcast_to(col(0xFF8A24),(n,n,3)),col(0xFFF3C4),smooth(1-d*1.7+.10*a))*1.45)
def mud():
    n,x,y=tex(); a=noise(n,6,6,6,211); b=noise(n,36,36,4,212); c=mix(np.broadcast_to(col(0x352B20),(n,n,3)),col(0x6A583F),smooth(.5+.3*a)); H=.25*a+.12*b; r=np.random.default_rng(21); d=np.full((n,n),9.); t=np.ones((n,n))
    for _ in range(90): cx,cy=r.random(2); R=r.uniform(.006,.022); q=np.hypot((x-cx+.5)%1-.5,((y-cy+.5)%1-.5)*r.uniform(1,1.5))/R+.10*b; w=q<np.minimum(d,1.15); d[w]=q[w]; t[w]=r.uniform(.8,1.3)
    s=smooth((1-d)/.25); c=mix(c,col(0x7E796D)*t[...,None],s); H=H+.5*np.sqrt(np.clip(1-d*d,0,1)); return done(c*np.clip(light(H,4),.35,1.6)[...,None])
def pane():                                                     # small panes in lead, a wooden frame
    n,x,y=tex(); a=noise(n,3,3,3,221); r=np.random.default_rng(22); f=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y)); u,v=x*6,y*8; k=(np.floor(u)*17+np.floor(v)*5).astype(int)%64; c=mix(np.broadcast_to(col(0x26333A),(n,n,3)),col(0x7C9296),smooth((x*.5+1-y)*.6+.12*a))*r.uniform(.72,1.25,64)[k][...,None]; c=mix(c,col(0x8E8A5E),smooth(r.random(64)*3-2.2)[k]*.35); l=np.minimum(np.abs((u+.5)%1-.5)/6,np.abs((v+.5)%1-.5)/8); c=mix(c,col(0x1C1C1C),smooth((.006-l)/.002)); w,_,_=grain(n,223,0x3E2C1C,0x6A4C30); fr=(f<.055)|(np.abs(x-.5)<.020)|(np.abs(y-.52)<.018); e=smooth(np.abs(f-.055)/.012)
    return done(np.where(fr[...,None],w*(.6+.4*e)[...,None],c*(.45+.55*smooth((f-.055)/.05))[...,None]))
def make_atlas():
    t=[beam(131,0x4A3A2A,0x8E7452,.6),boards(141,4,0x54402C,0x94734C,1,.12),beam(151,0x2A2018,0x5C4632,1.2),slate(), stone([1.0,1.14,.94,1.1],[2,3,2,3],9,0x86827A,0xA39880,0x6F757A,.16),cloth(0x82765A,0xB0A384,None,1.1),iron(),rope(), plaster(),paper(),books(),ember(), mud(),stone([1.1,.9,1.25,1.0],[3,2,3,2],23,0x7C776C,0x958A74,0x666B6E,.10,8,.8,1),pane(),cloth(0x3E5230,0x5A6E42,0xB88A3A,1.4,241)]
    at=np.zeros((2048,2048,3))
    for i,q in enumerate(t): at[i//4*512:i//4*512+512,i%4*512:i%4*512+512]=np.pad(np.clip(q,0,255),((B,B),(B,B),(0,0)),mode='wrap' if i not in(9,14) else 'edge')
    cv2.imwrite(OUT+'/atlas.png',np.clip(at*.80,0,255).astype('u1')[...,::-1])
def make_door():                                                # two leaves of thick boards under a round head, iron bands; outside the arch it is clear
    n=1024; y,x=np.mgrid[0:n,0:n]/n; c,h,_=grain(n,301,0x33261A,0x70543A); r=np.random.default_rng(31); X=x*10; i=X.astype(int); 
    cc=cv2.rotate((c).astype(np.float32),cv2.ROTATE_90_CLOCKWISE).astype(float); hh=np.rot90(h,-1); d=np.minimum(X%1,1-X%1)/10; cc=cc*r.uniform(.75,1.15,10)[np.clip(i,0,9)][...,None]; H=.06*hh+smooth(d/.010); out=cc*np.clip(light(H,6),.3,1.5)[...,None]*(.15+.85*smooth(d/.005))[...,None]; out*=(.10+.90*smooth(np.abs(x-.5)/.006))[...,None]
    ir=mix(np.broadcast_to(col(0x33363A),(n,n,3)),col(0x6A6E72),smooth(.5+.3*noise(n,40,40,3,302))); ir=mix(ir,col(0x6E4226),smooth((noise(n,6,6,5,303)-.7)/1)*.6); fe=np.zeros((n,n)); riv=np.zeros((n,n))
    for yy in(.24,.55,.86):
        q=np.abs(y-yy); L=np.minimum(x,1-x); end=.41; b=np.where(L<end,.020*(1+.5*smooth((L-.33)/.06)),0); fe=np.maximum(fe,smooth((b-q)/.002)); out*=(1-.35*smooth(1-np.abs(y-yy-.026)/.012)*(L<end))[...,None]
        for a in np.linspace(.05,.38,6): riv=np.maximum(riv,np.maximum(1-np.hypot(x-a,y-yy)/.010,1-np.hypot(x-1+a,y-yy)/.010))
    out=mix(out,ir*np.clip(light(np.sqrt(np.clip(riv,0,1)),5),.4,1.6)[...,None],fe)
    for sx in(-.055,.055): R=np.hypot(x-.5-sx,y-.60); ring=smooth((.008-np.abs(R-.032))/.003); out=out*(1-.4*smooth(1-np.abs(np.hypot(x-.5-sx,y-.607)-.032)/.012))[...,None]; out=mix(out,ir*(1.25-1.2*(y-.57)*6)[...,None],ring)
    out*=(1-.45*smooth((y-.86)/.14)*(.6+.4*noise(n,6,6,4,304)))[...,None]                        # the leaves are done; now the stones around them: the picture fills its whole square and needs no clear parts
    X0,X1,Y0,SP=.17,.83,.13,.40; W=X1-X0; u=(x-X0)/W; vy=(y-Y0)/(1-Y0); src=np.dstack([map_coordinates(out[...,k],[np.clip(vy,0,1)*(n-1),np.clip(u,0,1)*(n-1)],order=1) for k in range(3)])
    cx=.5; rx=W/2; ry=SP-Y0; jag=.0018*noise(n,16,16,4,311); e=np.where(y<SP,np.hypot((x-cx)/rx,(y-SP)/ry)-1,np.abs(x-cx)/rx-1)*(rx+ry)/2; ring_w=.085; an=np.arctan2(y-SP,x-cx); q=np.random.default_rng(33); no=np.full((n,n),1.); ids=np.zeros((n,n),int)
    k=np.floor(-an/math.pi*13); f=(-an/math.pi*13)%1; arch=(y<SP)&(e<ring_w); no=np.where(arch,np.minimum(np.minimum(f,1-f)*.075,ring_w-e),no); ids=np.where(arch,k.astype(int)+2,ids)
    rh=.116; rr=np.floor((1.0-y)/rh); f2=((1.0-y)/rh)%1; wq=np.where(rr%2==0,.075,.125); jam=(y>=SP)&(e<wq); no=np.where(jam,np.minimum(np.minimum(f2,1-f2)*rh,wq-e),no); ids=np.where(jam,rr.astype(int)+40+20*(x>.5),ids); rest=~arch&~jam; xx=x/.21+.37*rr; f3_=xx%1; no=np.where(rest,np.minimum(np.minimum(np.minimum(f2,1-f2)*rh,np.minimum(f3_,1-f3_)*.21),np.where(y<SP,e-ring_w,e-wq)),no); ids=np.where(rest,(rr*7+np.floor(xx)).astype(int)%60+80,ids)
    d2=no+jag-.004; H=smooth(d2/.012)*(1+.05*noise(n,30,30,4,312)); t=q.random((3,160)); st=mix(np.broadcast_to(col(0x7A776E),(n,n,3)),col(0x948A76),t[0][ids]*.6); st=mix(st,col(0x6C7072),smooth(t[1]*2-1)[ids]*.5)*((.80+.34*t[2])[ids]*(1+.10*noise(n,12,12,5,313)+.05*noise(n,70,70,2,314)))[...,None]; st=mix(st,col(0x4B473D),(1-smooth(d2/.007))*.85)
    ms=smooth((noise(n,5,5,6,315)*.5+.8*smooth((y-.8)/.2)-.6+.5*(1-smooth(d2/.007)))/.5); st=mix(st,mix(np.broadcast_to(col(0x33401C),(n,n,3)),col(0x6E7A38),smooth(.5+.4*noise(n,80,80,2,316))),ms*.7); st*=np.clip(light(H,8),.3,1.6)[...,None]*(1-.45*(1-smooth(d2/.008)))[...,None]
    src*=(.22+.78*smooth(-e/.045))[...,None]*(1-.25*smooth((SP-y)/.2))[...,None]; o=np.where((e>0)[...,None],st*1.05,src*1.25); o*=(1-.5*smooth((y-.97)/.03))[...,None]; cv2.imwrite(OUT+'/door.png',np.clip(o*.78,0,255).astype('u1')[...,::-1])
def make_ground():                                              # the moor: short grass, heather, moss, flat stones, wet mud; 24 m
    src=open(HERE+'/groundtex.py').read(); g={'__name__':'x'}; sys_argv=sys.argv; sys.argv=['x',OUT]; exec(src[:src.index('n1,n2,n3,n4=')],g); exec(src[src.index('def stamp('):src.index('def leaf(')],g); sys.argv=sys_argv
    N,ns,mx,stamp=g['N'],g['noise'],g['mix'],g['stamp']; r=np.random.default_rng(505); f3=np.float32
    big,mid,fine,wind=ns(N,3,501),ns(N,12,502),ns(N,110,503,4),ns(N,5,504); wet=np.clip((ns(N,5,506)*.8+mid*.3-.66)*6,0,1); rock=np.clip((ns(N,6,507)*.75+ns(N,24,508)*.35-.62)*9,0,1)
    im=mx(f3([44,44,26]),f3([86,82,48]),mid*.6+fine*.6-.1); im=mx(im,mx(f3([40,34,26]),f3([80,68,50]),fine*.7+mid*.3),wet)
    cols=f3([[86,90,46],[104,102,54],[126,116,68],[70,78,38],[142,128,80],[92,84,48]]); fr=np.zeros((N+256,N+256,3),np.uint8); w=np.zeros((N+256,N+256),np.uint8)
    for _ in range(700):                                        # flat stones, half in the ground, in groups
        x,y=r.uniform(0,N,2)
        if rock[int(y),int(x)]<.3 and r.random()<.86: continue
        R=r.uniform(8,46)*(1 if r.random()<.8 else 1.5); k=11; a=np.linspace(0,2*np.pi,k,endpoint=False); q=r.uniform(.55,1); t=r.uniform(0,3.14); P=np.column_stack([np.cos(a)*R*r.uniform(.8,1.1,k),np.sin(a)*R*q*r.uniform(.8,1.1,k)]); ct,st=math.cos(t),math.sin(t); P=(P@np.array([[ct,-st],[st,ct]])+[x,y]).astype(np.float32); v=r.uniform(68,108); stamp(im,None,P,f3([v,v*.97,v*.88]),0,.52)
    rockm=smooth((ns(N,60,509,5)-.35)*2); im*=(.84+.28*rockm)[...,None]; keep=im.copy(); light_=np.zeros((N,N),np.float32)
    for q in range(5):
        w[:]=0; fr[:]=0; lum=im.max(2)
        for _ in range(19000):
            x,y=r.uniform(0,N,2); iy,ix=int(y),int(x)
            if wet[iy,ix]>r.uniform(.2,1.2) or (keep[iy,ix,0]>76 and r.random()<.93): continue
            t=6.28*(wind[iy,ix]*1.4+r.uniform(-.22,.22)); L=r.uniform(12,36); p=[(x+128,y+128)]
            for k in range(3): t+=r.uniform(-.28,.28); p.append((p[-1][0]+math.cos(t)*L/3,p[-1][1]+math.sin(t)*L/3))
            c=np.clip(cols[int(min(5,max(0,mid[iy,ix]*5+r.normal(0,1.4))))]*r.uniform(.62,1.0)*(.55+.14*q),1,255); P=np.round(np.array(p)*16).astype(np.int32)
            for ox in((0,-N) if x>N-130 else (0,N) if x<130 else (0,)):
                for oy in((0,-N) if y>N-130 else (0,N) if y<130 else (0,)): S=P+np.int32([ox*16,oy*16]); th=2 if q<2 else 1; cv2.polylines(fr,[S],False,tuple(float(v) for v in c),th,cv2.LINE_AA,4); cv2.polylines(w,[S],False,255,th,cv2.LINE_AA,4)
        A=w[128:128+N,128:128+N].astype(np.float32)/255; sh=np.roll(np.roll(cv2.GaussianBlur(A,(0,0),2.2),2,0),1,1)*.34; im*=(1-sh*(1-A))[...,None]; im=im*(1-A[...,None])+fr[128:128+N,128:128+N].astype(np.float32)
    def dot(x,y,R,c,k=8,e=.6): t=np.linspace(0,2*np.pi,k,endpoint=False); stamp(im,None,np.column_stack([x+np.cos(t)*R,y+np.sin(t)*R*r.uniform(.75,1)]).astype(np.float32),f3(c),0,e)
    he=ns(N,6,511)
    for _ in range(5200):                                       # heather: small dark tufts with dusky pink ends
        x,y=r.uniform(0,N,2)
        if he[int(y),int(x)]<.60 or wet[int(y),int(x)]>.4: continue
        dot(x,y,r.uniform(2.5,5),f3([62,64,40])*r.uniform(.7,1.2)); dot(x+r.normal(0,4),y+r.normal(0,4),r.uniform(1.4,2.6),f3([118,82,98])*r.uniform(.7,1.15),6)
    for _ in range(900):                                        # pebbles
        x,y=r.uniform(0,N,2)
        if wet[int(y),int(x)]<.3 and r.random()<.7: continue
        v=r.uniform(70,118); dot(x,y,r.uniform(2,7),(v,v*.96,v*.87),8,.45)
    moss=np.clip((ns(N,7,512)*.75+fine*.35-.70)*6,0,1)*(1-wet); im=mx(im,mx(f3([46,54,22]),f3([92,98,42]),fine*1.1-.05),moss*(.35+.45*fine)); im*=(.90+.20*ns(N,4,513,3))[...,None]
    cv2.imwrite(OUT+'/ground.png',np.clip(im*1.06,0,255).astype('u1')[...,::-1])
if w in('atlas','all'): make_atlas()
if w in('door','all'): make_door()
if w in('ground','all'): make_ground()
