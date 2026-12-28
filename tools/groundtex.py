# The floor of the better Titan Forest (one picture that repeats), and the sheet with soft clouds, flames, sparks, leaves.. for dust and trails.
#   python3 groundtex.py <out folder>
import numpy as np,cv2,math,sys
O=sys.argv[1]; N=2048; r=np.random.default_rng(77)
def noise(n,cells,seed,oct=5,gain=.5):                         # repeats at the edges
    q=np.random.default_rng(seed); out=np.zeros((n,n),np.float32); a=1.;t=0
    for o in range(oct):
        c=cells*2**o
        if c>n//2: break
        g=q.random((c,c)).astype(np.float32); g=np.pad(g,((2,2),(2,2)),'wrap'); s=n/c; m=np.float32([[s,0,-2*s+s/2-.5],[0,s,-2*s+s/2-.5]]); out+=a*cv2.warpAffine(g,m,(n,n),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE); t+=a; a*=gain
    out/=t; return (out-out.min())/(out.max()-out.min())
def mix(a,b,t): t=np.clip(t,0,1)[...,None]; return a*(1-t)+b*t
n1,n2,n3,n4=noise(N,4,1),noise(N,16,2),noise(N,96,3,4),noise(N,7,5)
im=mix(np.float32([52,38,26]),np.float32([88,66,44]),n2*.7+n3*.5-.1); H=n2*.5+n3*.5
im=mix(im,np.float32([38,30,24]),(n1-.55)*3)                    # damp places
pebble=np.zeros((N,N),np.float32)
def stamp(im,H,poly,col,lift,edge=.55,vein=None):               # one leaf, twig or stone, also over the edge of the picture; H = how high it lies
    x0,y0=np.floor(poly.min(0)).astype(int)-3; x1,y1=np.ceil(poly.max(0)).astype(int)+3; w,h=x1-x0,y1-y0; m=np.zeros((h,w),np.uint8); cv2.fillPoly(m,[np.round((poly-[x0,y0])*16).astype(np.int32)],255,cv2.LINE_AA,4); a=m.astype(np.float32)/255
    d=cv2.distanceTransform((m>127).astype(np.uint8),cv2.DIST_L2,3); d=np.minimum(d/max(1,d.max()),1); sh=edge+(1-edge)*np.sqrt(d)
    ys=(np.arange(y0,y1)%N)[:,None]; xs=(np.arange(x0,x1)%N)[None]
    s=np.roll(np.roll(cv2.GaussianBlur(a,(0,0),2.2),3,0),2,1)*.55; b=im[ys,xs]*(1-s[...,None]*(1-a[...,None])); g=np.linspace(-.12,.12,w)[None]-np.linspace(-.12,.12,h)[:,None]; c=np.float32(col)*(sh+g)[...,None]
    if vein is not None: v=np.zeros((h,w),np.uint8); [cv2.line(v,tuple(np.round((p-[x0,y0])*16).astype(int)),tuple(np.round((q-[x0,y0])*16).astype(int)),255,1,cv2.LINE_AA,4) for p,q in vein]; c=c*(1-.35*(v.astype(np.float32)/255)[...,None])
    im[ys,xs]=b*(1-a[...,None])+c*a[...,None]
def leaf(cx,cy,L,ang,kind):
    if kind==0: P=[(0,-1),(.32,-.45),(.36,.05),(.2,.55),(0,1),(-.2,.55),(-.36,.05),(-.32,-.45)]
    elif kind==1: P=[(0,-1),(.18,-.62),(.5,-.6),(.36,-.25),(.72,-.02),(.36,.12),(.4,.5),(.12,.38),(0,1),(-.12,.38),(-.4,.5),(-.36,.12),(-.72,-.02),(-.36,-.25),(-.5,-.6),(-.18,-.62)]
    else: P=[(0,-1),(.2,-.7),(.15,-.5),(.33,-.35),(.22,-.15),(.36,.05),(.22,.25),(.28,.45),(.06,.6),(0,1),(-.06,.6),(-.28,.45),(-.22,.25),(-.36,.05),(-.22,-.15),(-.33,-.35),(-.15,-.5),(-.2,-.7)]
    P=np.float32(P)*L; c,s=math.cos(ang),math.sin(ang); R=np.float32([[c,-s],[s,c]]); f=lambda p:np.float32(p)@R.T+[cx,cy]
    return f(P*[1+.25*math.sin(cx),1]),[(f([0,-L*.85]),f([0,L*1.]))]+[(f([0,y*L]),f([sg*.25*L,(y-.2)*L])) for y in(-.3,.1,.45) for sg in(1,-1)]
for _ in range(900):                                            # small stones
    x,y=r.uniform(0,N,2); R=r.uniform(3,11)*(1 if r.random()<.93 else 2.3); k=9; a=np.linspace(0,2*np.pi,k,endpoint=False); P=np.column_stack([x+np.cos(a)*R*r.uniform(.7,1.1,k),y+np.sin(a)*R*r.uniform(.6,1.,k)]).astype(np.float32); g=r.uniform(58,105); stamp(im,H,P,(g,g*.97,g*.9),0,.45)
cols=[(112,72,34),(134,88,40),(92,56,30),(148,104,48),(84,64,36),(120,60,34),(98,88,46),(70,50,30)]
for q in range(5200):
    x,y=r.uniform(0,N,2)
    if r.random()>.35+.75*n4[int(y),int(x)]: continue
    P,v=leaf(x,y,r.uniform(9,24)*(.75 if q<2600 else 1),r.uniform(0,6.28),int(r.integers(0,3))); c=np.float32(cols[int(r.integers(0,8))])*r.uniform(.6,1.1)*(.7 if q<2600 else 1); stamp(im,H,P,c,0,.6,v)
for _ in range(170):                                            # twigs
    x,y=r.uniform(0,N,2); a=r.uniform(0,6.28); L=r.uniform(30,130); w=r.uniform(1.6,4); p=[np.float32([x,y])]
    for k in range(4): a+=r.uniform(-.35,.35); p.append(p[-1]+np.float32([math.cos(a),math.sin(a)])*L/4)
    p=np.array(p); t=np.gradient(p,axis=0); nn=np.column_stack([-t[:,1],t[:,0]])/np.linalg.norm(t,axis=1)[:,None]; W=np.linspace(w,w*.4,5)[:,None]; stamp(im,H,np.concatenate([p+nn*W,(p-nn*W)[::-1]]).astype(np.float32),np.float32([74,54,38])*r.uniform(.7,1.2),0,.4)
moss=np.clip((noise(N,5,9)*.75+n3*.35-.62)*5,0,1); fine=noise(N,256,11,2); im=mix(im,mix(np.float32([28,40,15]),np.float32([62,80,30]),fine*1.2-.1+n2*.3-.15),moss*(.55+.45*fine))
blades=im.copy()                                                # tufts of grass
for _ in range(1500):
    x,y=r.uniform(0,N,2)
    if moss[int(y),int(x)]<.25 and r.random()<.75: continue
    for k in range(7):
        a=r.uniform(0,6.28); L=r.uniform(9,26); c=np.float32([46,64,24])*r.uniform(.55,1.35); q=np.float32([x+math.cos(a)*L,y+math.sin(a)*L]); nn=np.float32([-math.sin(a),math.cos(a)])*r.uniform(1,2); b=np.float32([x,y]); stamp(im,H,np.array([b+nn,q,b-nn],np.float32),c,0,.7)
im*=(.86+.28*noise(N,3,21,3))[...,None]; im=np.clip(im*1.18,0,255); cv2.imwrite(O+'/ground.png',cv2.cvtColor(im.astype(np.uint8),cv2.COLOR_RGB2BGR))
# ---- the round path: across the picture from edge to edge, along it without an end ----
M=1024; a1,a2,a3,a4=noise(M,3,31),noise(M,12,32),noise(M,90,33,3),noise(M,6,34); N=M; U=(np.arange(M)+.5)/M*2-1; U=np.repeat(U[None],M,0)
im=mix(np.float32([66,56,44]),np.float32([112,100,82]),a2*.6+a3*.6-.1); im=mix(im,np.float32([54,46,38]),(a1-.6)*2.5); wob=(a1.mean(1)-.5)*.0
for c in(-.27,.27): im*=(1-.24*np.exp(-((U-c-(a4-.5)*.10)/.085)**2)*(.6+.7*a2))[...,None]      # two ruts of carts
im*=(1.06-.2*np.clip(abs(U)-.35,0,1))[...,None]
for _ in range(620):
    x=N/2+r.normal(0,.24)*N; y=r.uniform(0,N); R=r.uniform(2,7)*(1 if r.random()<.94 else 2.2); k=8; a=np.linspace(0,2*np.pi,k,endpoint=False); P=np.column_stack([x+np.cos(a)*R*r.uniform(.7,1.1,k),y+np.sin(a)*R*r.uniform(.6,1.,k)]).astype(np.float32); g=r.uniform(70,125); stamp(im,None,P,(g,g*.97,g*.9),0,.45)
for _ in range(230):
    x,y=(N/2+(1 if r.random()<.5 else -1)*r.uniform(.12,.42)*N),r.uniform(0,N); P,v=leaf(x,y,r.uniform(6,13),r.uniform(0,6.28),int(r.integers(0,3))); stamp(im,None,P,np.float32(cols[int(r.integers(0,8))])*r.uniform(.6,1.1),0,.6,v)
al=np.clip((.80-abs(U)+(a2-.5)*.42+(a3-.5)*.34+(a1-.5)*.25)*5,0,1)*np.clip((1-abs(U))*14,0,1); al=al*al*(3-2*al)*(.80+.2*a3)
cv2.imwrite(O+'/path.png',cv2.cvtColor(np.dstack([np.clip(im,0,255),al*255]).astype(np.uint8),cv2.COLOR_RGBA2BGRA)); N=2048
# ---- the sheet: 4 x 4 pictures of 256 ----
S=np.zeros((1024,1024,4),np.float32); yy,xx=np.mgrid[0:256,0:256].astype(np.float32); u,v=(xx-127.5)/128,(yy-127.5)/128; rad=np.hypot(u,v)
def put(i,rgb,a): y,x=i//4*256,i%4*256; edge=np.clip((1-np.maximum(abs(u),abs(v)))*12,0,1); S[y:y+256,x:x+256,:3]=rgb; S[y:y+256,x:x+256,3]=np.clip(a,0,1)*edge
for i in range(6):                                              # clouds of dust: lumps with light from above
    q=np.random.default_rng(40+i); d=np.zeros((256,256),np.float32)
    for k in range(26): t=q.uniform(0,6.28); R=q.uniform(0,.52); s=q.uniform(.14,.34); d=np.maximum(d,1-np.hypot(u-math.cos(t)*R,v-math.sin(t)*R*.85)/s) if k%2 else d+.35*np.clip(1-np.hypot(u-math.cos(t)*R,v-math.sin(t)*R)/s,0,1)
    n=noise(256,6,60+i,5,.6); d=np.clip(d*.8+(n-.5)*1.1,0,1)*np.clip((1-rad)*2.6,0,1); b=cv2.GaussianBlur(d,(0,0),5); gy=cv2.Sobel(b,cv2.CV_32F,0,1,ksize=5); gx=cv2.Sobel(b,cv2.CV_32F,1,0,ksize=5); l=np.clip(.78+gy*.06+gx*.025+(n-.5)*.35,.42,1.05); put(i,(l*225)[...,None]*np.float32([1,1,1]),cv2.GaussianBlur(d,(0,0),1.6)**.9*.92)
put(6,np.float32([255,255,255]),np.exp(-rad**2*7)*1.0)           # a soft glow
star=np.exp(-rad*13)+.75*np.exp(-abs(u)*46-abs(v)*4.2)+.75*np.exp(-abs(v)*46-abs(u)*4.2)+.22*np.exp(-abs(u-v)*34-rad*6)+.22*np.exp(-abs(u+v)*34-rad*6); put(7,np.float32([255,255,255]),star*np.clip((1-rad)*3,0,1))
for i in range(2):                                              # flames
    n=noise(256,5,80+i,4); w=.62*np.clip(1-((v+.95)/1.9-.78)**2*2.4,0,1)*np.clip((v+1.02)*1.15,0,1); f=np.clip(1-abs(u+(n-.5)*.75*(1-(v+1)/2))/np.maximum(w,.02),0,1)*np.clip((1-v)*4,0,1); f=np.clip(f*1.5+(n-.5)*.7*np.clip(f*4,0,1),0,1); hot=np.clip(f*1.4-.2,0,1); put(8+i,np.dstack([np.full_like(f,255),60+195*hot**.8,20+190*hot**2.6]),np.clip(f*2.2,0,1))
q=np.zeros((256,256),np.float32)                                # a flake of ice
for k in range(6): a=k*math.pi/3; uu=u*math.cos(a)+v*math.sin(a); vv=-u*math.sin(a)+v*math.cos(a); q+=np.exp(-abs(vv)*60)*(uu>0)*(uu<.86); [q.__iadd__(np.exp(-abs((uu-c)*.8-sg*vv)*46)*(vv*sg>0)*(vv*sg<.3*(1-c*.7))*(uu>c)) for c in(.25,.45,.62) for sg in(1,-1)]
put(10,np.float32([215,240,255]),np.clip(q,0,1)+.35*np.exp(-rad**2*9))
d=np.hypot(u,v*(1.0-.25*(v<0)))*1.45+.35*np.clip(-v,0,1)*abs(u)*3; put(11,np.dstack([120+110*np.exp(-((u+.2)**2+(v+.05)**2)*30),215+40*np.exp(-((u+.2)**2+(v+.05)**2)*30),60+150*np.exp(-((u+.2)**2+(v+.05)**2)*30)]),np.clip((1-d)*9,0,1)*.9)      # slime
def drawn(i,kind,col):
    P,vn=leaf(512,512,440,.5,kind); m=np.zeros((1024,1024),np.uint8); cv2.fillPoly(m,[P.astype(np.int32)],255,cv2.LINE_AA); c=np.zeros((1024,1024),np.float32)+1; [cv2.line(c,tuple(p.astype(int)),tuple(z.astype(int)),.6,9,cv2.LINE_AA) for p,z in vn]; dd=cv2.distanceTransform(m,cv2.DIST_L2,3); c*=.65+.4*np.sqrt(dd/dd.max()); put(i,(cv2.resize(c,(256,256),interpolation=cv2.INTER_AREA))[...,None]*np.float32(col),cv2.resize(m,(256,256),interpolation=cv2.INTER_AREA)/255.)
drawn(12,0,(150,190,70)); drawn(13,1,(214,130,48))
gem=np.maximum(abs(u)*1.3+abs(v)*.95,abs(u)*1.75); fac=.72+.28*np.sign(u)*.6+.25*np.clip(-v*2,-1,1)*(abs(u)*2<abs(v)); put(14,np.clip(fac,0.3,1.2)[...,None]*np.float32([235,235,235]),np.clip((.82-gem)*40,0,1))
wing=np.exp(-((rad-.62)/.09)**2)+.35*np.exp(-((rad-.4)/.05)**2); put(15,np.float32([255,255,255]),wing)      # a ring
# clear parts keep the colour of what is next to them
A=S[...,3:]; b=cv2.GaussianBlur(S[...,:3]*A,(0,0),6)/np.maximum(cv2.GaussianBlur(A[...,0],(0,0),6)[...,None],1e-3); S[...,:3]=np.where(A>.02,S[...,:3],b); S[...,3]*=255
cv2.imwrite(O+'/sheet.png',cv2.cvtColor(np.clip(S,0,255).astype(np.uint8),cv2.COLOR_RGBA2BGRA))
