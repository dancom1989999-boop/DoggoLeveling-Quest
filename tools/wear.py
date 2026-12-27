# Paints the blades and capes of the shop. Writes b_<id>.jpg and c_<id>.jpg into a folder, and wear.txt (names, prices, effects).
#   python3 wear.py <folder> <cape_shape.npz: corners P, picture places U and triangles I of the game's cape>
import numpy as np, sys, math
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates
OUT=sys.argv[1]; N=256
Y,X=np.mgrid[0:N,0:N]; x=(X+.5)/N; v=1-(Y+.5)/N                   # v: 1 at the top
def rgb(h): return np.array([int(h[i:i+2],16)/255 for i in(0,2,4)])
def noise(f,seed,oct=4,wrap='wrap'):
    r=np.random.default_rng(seed); s=np.zeros((N,N)); a=1
    for o in range(oct):
        k=max(2,int(f*2**o)); g=r.random((k,k)); c=map_coordinates(g,[Y/N*k,X/N*k],order=3,mode='grid-wrap'); s+=(c-.5)*a; a*=.5
    return np.clip(s/1.15+.5,0,1)
def ramp(t,*stops):
    t=np.clip(t,0,1)[...,None]; o=np.zeros((N,N,3)); p=[s[0] for s in stops]; c=[rgb(s[1]) for s in stops]
    for i in range(3): o[...,i]=np.interp(t[...,0],p,[k[i] for k in c])
    return o
def smooth(a,b,t): t=np.clip((t-a)/(b-a),0,1); return t*t*(3-2*t)
def mix(a,b,k): k=np.clip(k,0,1)[...,None]; return a*(1-k)+b*k
def flat(h): return np.ones((N,N,3))*rgb(h)
def vein(f,seed,w=.03): n=noise(f,seed,3); return np.clip(1-np.abs(n-.5)/w,0,1)
def cells(k,seed):                                            # far from the middle of the nearest stone, and its number
    r=np.random.default_rng(seed); p=r.random((k,2)); d=np.full((N,N),9.); e=d.copy(); w=np.zeros((N,N),int)
    for i,(a,b) in enumerate(p):
        dx=np.abs(x-a); dx=np.minimum(dx,1-dx); dy=np.abs(v-b); dy=np.minimum(dy,1-dy); q=np.hypot(dx,dy); m=q<d; e=np.where(m,d,np.minimum(e,q)); d=np.where(m,q,d); w=np.where(m,i,w)
    return d,e-d,r.random(k)[w]
def bolts(n,seed,wide=1.1):
    r=np.random.default_rng(seed); g=np.zeros((N*2,N*2))
    from PIL import ImageDraw
    im=Image.new('L',(N*2,N*2)); q=ImageDraw.Draw(im)
    def go(px,py,a,l,w):
        for _ in range(l):
            qx=px+math.cos(a)*22; qy=py+math.sin(a)*22; q.line([(px,py),(qx,qy)],fill=255,width=max(1,int(w))); px,py=qx,qy; a+=r.normal(0,.55)
            if w>2 and r.random()<.25: go(px,py,a+r.choice([-1,1])*r.uniform(.5,1.1),l//2,w*.6)
    for _ in range(n): go(r.uniform(0,2*N),r.uniform(0,2*N),r.uniform(0,6.3),r.integers(12,24),4*wide)
    g=np.asarray(im.resize((N,N),Image.LANCZOS))/255.; return g
def stars(n,seed,big=.2):
    r=np.random.default_rng(seed); g=np.zeros((N,N))
    for _ in range(n): a,b=r.integers(0,N,2); g[a,b]=r.uniform(.4,1)
    h=gaussian_filter(g,.55)*3.2; k=np.zeros((N,N))
    for _ in range(int(n*big*.2)): a,b=r.integers(6,N-6,2); k[a-4:a+5,b]=np.maximum(k[a-4:a+5,b],[.1,.25,.45,.8,1,.8,.45,.25,.1]); k[a,b-4:b+5]=np.maximum(k[a,b-4:b+5],[.1,.25,.45,.8,1,.8,.45,.25,.1])
    return np.clip(h+k,0,1)
hsv=lambda h,s,b: np.stack([np.clip(np.abs((h*6+o)%6-3)-1,0,1)*s*b+b*(1-s) for o in(0,4,2)],-1)
# ---- blades ----
B={}
d,e,c=cells(34,3); B['ice']=mix(ramp(noise(4,1)*.6+c*.4,(0,'3FA6E0'),(.5,'9BDDF8'),(1,'E9FBFF')),flat('FFFFFF'),np.clip(1-e/.012,0,1)*.85+vein(9,8,.02)*.4)
n=noise(5,11); B['fire']=ramp(n*1.1+.1*noise(14,12)-.05,(0,'7A0C00'),(.32,'D92A00'),(.52,'FF7A00'),(.7,'FFC21F'),(.9,'FFF3A8'))
d,e,c=cells(26,5); B['lava']=mix(ramp(c*.5+noise(12,6)*.5,(0,'120B0B'),(1,'3A2826')),ramp(noise(5,7),(0,'FF3C00'),(.6,'FF8A12'),(1,'FFD84A')),1-smooth(.008,.034,e))
B['thunder']=mix(ramp(noise(4,21),(0,'0C1033'),(1,'2C3A8C')),flat('FFF27A'),bolts(9,3)*.95+gaussian_filter(bolts(9,3),3)*.7)
d,e,c=cells(40,9); B['toxic']=mix(ramp(noise(6,31),(0,'0B2A08'),(.5,'2E8A12'),(1,'8CF02A')),flat('E4FF8A'),np.clip(1-np.abs(d-.045)/.012,0,1)*(c>.45)*.9)
n=noise(4,41); B['shadow']=mix(ramp(n,(0,'050308'),(.6,'1B0E2C'),(1,'4A1D78')),flat('B25CFF'),vein(5,42,.02)*.8)
n=noise(3,51); B['galaxy']=mix(ramp(n*.75+noise(8,52)*.25,(0,'05041A'),(.45,'2B1466'),(.65,'8A2FB0'),(.8,'FF6FB8'),(1,'FFD9F0')),flat('FFFFFF'),stars(330,5))
B['gold']=mix(ramp(.5+.5*np.sin((v*7+x*2+noise(3,61)*1.6)*6.283),(0,'8A5406'),(.5,'E9A81C'),(1,'FFF0A6')),flat('FFFBE0'),stars(60,6,.6)*.9)
d,e,c=cells(30,13); B['crystal']=mix(hsv(.83+.1*c,.35+.3*c,.75+.25*noise(5,71)),flat('FFFFFF'),np.clip(1-e/.01,0,1)*.9)
n=noise(5,81); B['blood']=mix(ramp(n,(0,'1C0004'),(.5,'7D0010'),(1,'E01126')),flat('FF6A5E'),vein(6,82,.018)*.7)
w=np.sin((v*6+noise(3,91)*2.2)*6.283); B['ocean']=mix(ramp(.5+.5*w,(0,'03305A'),(.55,'0E86BE'),(1,'48D6E8')),flat('F2FFFF'),smooth(.86,1,w)*.9)
B['light']=mix(ramp(noise(3,101),(0,'FFD98A'),(.5,'FFF4CF'),(1,'FFFFFF')),flat('FFFFFF'),np.clip(1-np.abs(np.sin((x+v)*18.85))/.12,0,1)*.7)
B['rainbow']=hsv((v*1.5+x*.35+.05*noise(4,111))%1,.78,1.)
t=(x*3+v*5)%1; B['candy']=mix(flat('FFFFFF'),flat('FF3F68'),smooth(.0,.05,t)*(1-smooth(.5,.55,t)))*(.92+.08*noise(20,121))[...,None]
# ---- capes. First each one as a round cloth seen from above: the neck in the middle, the hem at the rim, the back at the bottom.
# Then every spot of the game's cape picture takes its colour from where it really is on the body (put_on). ----
N=768; Y,X=np.mgrid[0:N,0:N]; x=(X+.5)/N; v=1-(Y+.5)/N
r0=np.hypot(x-.5,v-.5); hem=np.clip((r0-.05)/.44,0,1); ang=np.arctan2(x-.5,.5-v); COL={}
fold=.86+.14*np.cos(ang*17+noise(3,200)*2.5)
def edge(c,h,w=.055,at=.955): return mix(c,flat(h),smooth(at-w,at-w+.008,hem)*(1-smooth(at,at+.008,hem)))
def rag(f,seed): return noise(f,seed,3)
C={}
def cape(k,c,col,sh=1): COL[k]=col; C[k]=np.clip(c*(1-(1-fold)[...,None]*sh),0,1)
q=hem+.32*(rag(6,201)-.5)+.12*(rag(16,202)-.5); cape('fire',ramp(q,(0,'1A0606'),(.45,'3A0A06'),(.6,'C92200'),(.75,'FF7A00'),(.88,'FFC52A'),(1,'FFF2A0')),'3A0A06')
d,e,c=cells(60,15); q=hem+.18*(c-.5); cape('ice',mix(ramp(q,(0,'0E2C52'),(.45,'1F5E98'),(.7,'7CCBF0'),(1,'F2FDFF')),flat('FFFFFF'),np.clip(1-e/.008,0,1)*smooth(.4,.75,q)*.9),'BFEBFF')
n=noise(3,211); cape('galaxy',mix(ramp(n*.7+noise(8,212)*.3,(0,'04031A'),(.5,'24125C'),(.68,'7C2CA8'),(.85,'F060B0'),(1,'FFD0EC')),flat('FFFFFF'),stars(420,15)),'120A34')
cape('royal',edge(edge(ramp(noise(5,221)*.4+.3,(0,'3A0B5E'),(1,'7A26B8')),'F5C542',.05,.95),'F5C542',.012,.86),'F4F0E6')
w=flat('F4F0E6')*(.93+.07*noise(30,223))[...,None]; w[(np.abs((ang*9/6.283*2)%1-.5)<.09)&(np.abs(hem-.15-.05*(np.floor(ang*9/6.283*2)%2))<.022)]=rgb('1B1420'); C['royal']=mix(C['royal'],w,1-smooth(.25,.265,hem))      # white fur with dark tail tips on the shoulders
cape('gold',edge(ramp(.5+.5*np.sin((hem*11+noise(4,231)*.7)*6.283),(0,'9A6208'),(.5,'E6A520'),(1,'FFE68C')),'FFF6C8'),'B87A12')
d,e,c=cells(44,17); cape('lava',mix(ramp(c,(0,'150C0C'),(1,'33211F')),ramp(hem,(0,'7A1200'),(.6,'FF5A00'),(1,'FFD24A')),(1-smooth(.006,.03,e))*(.35+.65*hem)),'2A1614')
cape('thunder',edge(mix(ramp(hem+.2*noise(4,241),(0,'0A0D2C'),(1,'33449E')),flat('FFF27A'),bolts(11,8)+gaussian_filter(bolts(11,8),3)*.6),'FFE94A',.03),'141A48')
cape('ocean',mix(ramp(hem,(0,'032848'),(.6,'0D7DB4'),(1,'4FD8E6')),flat('F2FFFF'),smooth(.88,1,np.sin((hem*7+.18*np.sin(ang*13)+noise(4,251)*.5)*6.283))*.85),'04365E')
q=hem+.05*np.sin(ang*3); cape('sunset',ramp(q,(0,'241046'),(.35,'7A1F6E'),(.58,'E0455A'),(.76,'FF9340'),(1,'FFE08A')),'241046')
sun=np.hypot(x-.5,v-.24); C['sunset']=mix(C['sunset'],flat('FFF1B8'),(1-smooth(.062,.065,sun))*(np.sin(v*190)>-.55)); 
c=ramp(hem,(0,'F6DCE6'),(1,'F2A9C4')); r=np.random.default_rng(7)
for _ in range(420):                                          # blossoms, more of them near the hem
    a=r.uniform(-3.14,3.14); h=.1+.4*math.sqrt(r.random()); px,py=.5+math.sin(a)*h,.5-math.cos(a)*h; z=r.uniform(.008,.016); t0=r.uniform(0,6.3); dx,dy=x-px,v-py; q=np.hypot(dx,dy); w=np.arctan2(dy,dx)+t0
    pet=z*(.62+.38*np.abs(np.cos(w*2.5))); m=q<pet; c[m]=rgb(['FFFFFF','FFE3EC','E8688F'][r.integers(3)]); c[q<z*.24]=rgb('C22F5C')
cape('blossom',c,'E8688F',.7)
d,e,c=cells(90,19); cape('dragon',edge(mix(ramp(c*.5+.5*hem,(0,'0B3B22'),(.6,'1E8A4A'),(1,'7BE07A')),flat('04180D'),1-smooth(.0,.016,e)),'D8B23A',.03),'0B3B22')
n=noise(4,261); cape('shadow',mix(ramp(1-hem+.35*(n-.5),(0,'000000'),(.4,'120A1E'),(1,'3A1B5C')),flat('B25CFF'),vein(5,262,.016)*.65*hem),'0A0612')
t=(hem*5)%1; cape('candy',mix(flat('FFFFFF'),flat('FF4A78'),smooth(0,.05,t)*(1-smooth(.5,.55,t))),'FF4A78')
cape('rainbow',hsv((ang/6.283*3+.5)%1,.75,1.),'FFFFFF',.8)
SHAPE=np.load(sys.argv[2]); M=1024
def wear_map():
    P,U,I=SHAPE['P'],SHAPE['U'],SHAPE['I']; own=np.zeros(len(P)); hang=np.full(len(P),-1.)
    for i in range(20): hang[i]=0                              # the back panel is its own piece: these are its rows, from the neck to its edge
    rows={0:[0,2,5,17,19],1:[1,3,9,16,18],2:[4,6,10,13,15],3:[7,8,11,12,14]}
    for k,l in rows.items(): hang[l]=k/3
    pos=np.zeros((M,M,3)); h=np.zeros((M,M)); got=np.zeros((M,M),bool)
    for t in sorted(I.tolist(),key=lambda t:hang[t[0]]>=0,reverse=True):
        q=U[t]*M; q[:,1]=M-q[:,1]; lo=np.maximum(np.floor(q.min(0)).astype(int)-1,0); hi=np.minimum(np.ceil(q.max(0)).astype(int)+2,M)
        gy,gx=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]; gx=gx+.5; gy=gy+.5; (ax,ay),(bx,by),(cx,cy)=q; D=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(D)<1e-9: continue
        w0=((by-cy)*(gx-cx)+(cx-bx)*(gy-cy))/D; w1=((cy-ay)*(gx-cx)+(ax-cx)*(gy-cy))/D; w2=1-w0-w1; m=(w0>-.01)&(w1>-.01)&(w2>-.01); yy,xx=np.nonzero(m); yy+=lo[1]; xx+=lo[0]
        W=np.stack([w0[m],w1[m],w2[m]],1); p=W@P[t]; pos[yy,xx]=p; got[yy,xx]=True
        h[yy,xx]=W@hang[t] if hang[t[0]]>=0 else np.clip((.215-p[:,1])/.36,-1,1)       # everything else: how far below the neck
    from scipy.ndimage import distance_transform_edt
    k=distance_transform_edt(~got,return_distances=False,return_indices=True); return pos[k[0],k[1]],h[k[0],k[1]]
POS,HANG=wear_map()
def put_on(k):
    a=np.arctan2(POS[...,0],-(POS[...,2]+.03)); r=.05+.44*np.clip(HANG,0,1); xx=(.5+np.sin(a)*r)*N-.5; yy=(.5+np.cos(a)*r)*N-.5
    o=np.stack([map_coordinates(C[k][...,i],[yy,xx],order=1,mode='nearest') for i in range(3)],-1); c=HANG<0
    return np.where(c[...,None],rgb(COL[k])*(.9+.1*np.cos(a*17))[...,None],o)
CLOTH=C; C={k:put_on(k) for k in CLOTH}
NAMES=dict(ice='Ice',fire='Fire',lava='Lava',thunder='Thunder',toxic='Toxic',shadow='Shadow',galaxy='Galaxy',gold='Gold',crystal='Crystal',blood='Ruby',ocean='Ocean',light='Light',rainbow='Rainbow',candy='Candy',royal='Royal',sunset='Sunset',blossom='Blossom',dragon='Dragon scale')
# id: price, main colour, glow (how bright, from which brightness), effect, its two colours
BL=dict(ice=(1500,'8FDCFF',.45,.35,'mist','E8FAFF','7FD4FF'),fire=(1500,'FF7A1A',.95,.2,'flame','FFD24A','FF3A00'),lava=(1500,'FF6A1A',1,.45,'ember','FFB03A','FF3A00'),thunder=(2000,'FFF27A',1,.5,'spark','FFFBC0','8FA2FF'),
 toxic=(1200,'8CF02A',.7,.4,'drip','B8FF5A','3A9A14'),shadow=(2000,'8A3FE0',.8,.35,'smoke','5A2A8A','12081E'),galaxy=(2500,'B060FF',.85,.35,'stars','FFFFFF','C88CFF'),gold=(3000,'FFC83D',.35,.7,'stars','FFF3B0','FFC83D'),
 crystal=(1500,'F0A8FF',.55,.55,'stars','FFFFFF','F0A8FF'),blood=(1200,'E01126',.45,.4,'none','000000','000000'),ocean=(1500,'2FB4E0',.45,.5,'drip','C8F6FF','2FB4E0'),light=(2500,'FFF4CF',1,.0,'mist','FFFFFF','FFE9A8'),
 rainbow=(2500,'FF6FD0',.7,.0,'stars','FFFFFF','FF9FE0'),candy=(800,'FF3F68',.2,.0,'none','000000','000000'))
CA=dict(ice=1000,fire=1000,galaxy=1500,royal=2000,gold=2000,lava=1200,thunder=1200,ocean=800,sunset=800,blossom=800,dragon=1500,shadow=1200,candy=500,rainbow=800)
CG=dict(ice=.35,fire=.9,galaxy=.7,royal=.12,gold=.25,lava=.9,thunder=.8,ocean=.35,sunset=.45,blossom=.15,dragon=.2,shadow=.5,candy=.12,rainbow=.35)
def save(k,a): Image.fromarray((np.clip(a,0,1)*255).astype('u1')).save(f'{OUT}/{k}.jpg',quality=88)
L=['# Blades and capes for the shop, made by tools/wear.py: kind|id|name|coins|main colour|glow|glows from this brightness|effect|its colours. Only add at the end.']
for k,a in B.items(): save('b_'+k,a); p=BL[k]; L.append('|'.join(map(str,('blade',k,NAMES[k]+' blades',*p))))
for k,a in C.items(): save('c_'+k,a); m=(a.reshape(-1,3).mean(0)*255).astype(int); L.append('|'.join(map(str,('cape',k,NAMES[k]+' cape',CA[k],'%02X%02X%02X'%tuple(m),CG[k],.45,'none','000000','000000'))))
open(OUT+'/wear.txt','w').write('\n'.join(L)+'\n')
o=Image.new('RGB',(200*7,200*4))
for i,(p,k) in enumerate([('b_',k) for k in B]+[('c_',k) for k in C]): o.paste(Image.open(f'{OUT}/{p}{k}.jpg').resize((196,196)),(i%7*200,i//7*200))
o.save(OUT+'/sheet.png')
