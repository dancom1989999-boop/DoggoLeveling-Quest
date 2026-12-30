# The pictures of the ten blades of 1.81, with the brushes of wear.py:  python3 wear_more.py <out folder>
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
n=noise(5,301); B['bone']=mix(ramp(n,(0,'9C8A66'),(.5,'DCCFAE'),(1,'FFF8E6')),flat('5A4A30'),vein(9,302,.02)*.7)
d,e,c=cells(24,303); B['emerald']=mix(ramp(c*.6+noise(4,304)*.4,(0,'023A1E'),(.5,'0C8A4A'),(1,'5CF0A0')),flat('E8FFF2'),np.clip(1-e/.012,0,1)*.9)
w=np.sin((noise(3,311)*9+v*5)*6.283); B['steel']=ramp(.5+.5*w,(0,'4A525C'),(.5,'98A4B0'),(1,'EEF4FA'))
B['neon']=mix(ramp(v,(0,'00F0FF'),(.5,'A040FF'),(1,'FF2AD0')),flat('FFFFFF'),smooth(.55,1,np.sin(v*6.283*10))*.5)
k=12; g=np.random.default_rng(5).random((k,k)); q=g[(Y*k//N),(X*k//N)]; B['pixel']=ramp(q,(0,'0E7A78'),(.4,'22B8B0'),(.75,'6CF0E4'),(1,'E8FFFD')); B['pixel']=mix(B['pixel'],flat('06403E'),((X%(N/k)<1.6)|(Y%(N/k)<1.6))*.55)
n=np.sin((x*9+noise(3,321)*2.2)*6.283); B['branch']=mix(ramp(.5+.5*n,(0,'3A2412'),(.6,'6E4A28'),(1,'A67C4C')),flat('4FA83A'),smooth(.62,.72,noise(4,322)))
n=noise(4,331); B['reaper']=mix(ramp(n,(0,'050506'),(1,'2A2A32')),flat('FF1A2E'),vein(4,332,.022))
B['chainsaw']=mix(ramp(noise(6,341)*.4+.3,(0,'D8560A'),(1,'FF9A2A')),ramp(noise(8,342),(0,'2A2C30'),(1,'8A9098')),smooth(.52,.56,np.abs((v*4)%1-.5)*2)); B['chainsaw']=mix(B['chainsaw'],flat('1A1A1C'),np.clip(1-np.abs(np.abs((v*4)%1-.5)*2-.54)/.03,0,1))
n=.5+.5*np.sin((v*26+np.abs(x-.5)*14)*6.283); B['feather']=mix(ramp(noise(3,351)*.5+n*.5,(0,'2A6AC8'),(.5,'7CB8F4'),(1,'F4FBFF')),flat('FFFFFF'),np.clip(1-np.abs(x-.5)/.03,0,1))
B['bamboo']=mix(ramp(noise(3,361)*.5+.5*np.abs(np.sin(x*6.283*3)),(0,'5E8A22'),(.6,'9CC83C'),(1,'D8F07A')),flat('3E5E14'),np.clip(1-np.abs((v*6)%1-.02)/.03,0,1))
for k,a in B.items(): Image.fromarray(np.uint8(np.clip(a,0,1)*255)).save(OUT+'/b_'+k+'.jpg',quality=88)
