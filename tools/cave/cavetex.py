# The pictures of the caverns that repeat: rock with depth, floor, crystal, water, and what shines in the air.   python3 cavetex.py <folder with rock_color.jpg, rock_height.jpg, crystal_color.jpg> <out folder>
import cv2,numpy as np,sys
D,O=sys.argv[1:3]; rd=lambda n,g=0: cv2.resize(cv2.imread(D+'/'+n+'.jpg',0 if g else 1),(2048,2048),interpolation=cv2.INTER_CUBIC).astype(np.float32)/255
sm=lambda a,b,x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); wr=lambda n,a: cv2.imwrite(O+'/cave_%s.png'%n,np.uint8(np.clip(a,0,1)*255+.5))
def noise(n,seed,rounds=4,S=2048,squash=1):                 # it repeats without a seam
    r=np.random.default_rng(seed); o=np.zeros((S,S),np.float32); a=1.;w=0
    for _ in range(rounds):
        k=min(n,S//2); g=r.random((max(1,k//squash),k)).astype(np.float32); g=np.pad(g,2,mode='wrap'); h,q=g.shape; b=cv2.resize(g,(int(S*q/k),int(S*h/max(1,k//squash))),interpolation=cv2.INTER_CUBIC); y=(b.shape[0]-S)//2; x=(b.shape[1]-S)//2; o+=a*b[y:y+S,x:x+S]; w+=a; a*=.5; n*=2
    return o/w
blur=lambda a,s: cv2.GaussianBlur(np.pad(a,256,mode='wrap'),(0,0),s)[256:-256,256:-256]
def rock(turn,seed,tint):
    c=rd('rock_color'); h=rd('rock_height',1)
    if turn: c=np.rot90(c).copy(); h=np.rot90(h).copy()
    h=h+.55*(1-abs(noise(5,seed,4)*2-1)*2)+.20*noise(24,seed+1,3); h=(h-h.min())/(h.max()-h.min())
    dy=(np.roll(blur(h,1.6),-2,0)-np.roll(blur(h,1.6),2,0)); dx=(np.roll(blur(h,1.6),-2,1)-np.roll(blur(h,1.6),2,1)); sh=np.clip(1-dy*7-dx*3.2,.45,1.75)      # lit from the upper left, so cracks and edges stand out without a costly second picture
    hole=np.clip((blur(h,22)-h)*4.2,0,.72)+np.clip((blur(h,5)-h)*3.5,0,.4); g=c.mean(2,keepdims=True); c=c*.35+g*.65; c=c/c.mean()
    c=c/np.maximum(blur(c.mean(2),90),.2)[...,None]*1. ; a=.40*c*np.float32(tint)*(sh*(1-np.clip(hole,0,.85)))[...,None]*(.82+.36*noise(4,seed+3,4))[...,None]
    v=noise(5,seed+4,6); vein=np.exp(-((v-.5)/.0035)**2)*sm(.5,.72,noise(3,seed+5,4)); a+=vein[...,None]*np.float32([.30,.26,.18]); sp=noise(256,seed+6,1); a+=(sm(.90,.99,sp)*.16)[...,None]
    return a
wr('rock',rock(0,911,(1.16,1.04,.96))); f=rock(1,951,(1.10,1.04,.98)); p=sm(.60,.72,noise(48,961,2)); f=f*(1-.35*p[...,None])+np.float32([.46,.42,.38])*.35*p[...,None]; wr('floor',f*.95)
c=rd('crystal_color').mean(2); c=c/c.mean(); S=256; x=(np.arange(S)+.5)/S; d=np.minimum(x,1-x)*S; edge=np.exp(-(d/5.)**2)[None]; soft=np.exp(-d/34.)[None]; C=[]
for k in range(8):                                        # eight strips: another one for each side of a crystal. No colour in them, that comes from the corners
    q=cv2.resize(np.roll(c,k*310,1)[:,:900],(S,2048),interpolation=cv2.INTER_AREA); q=np.roll(q,k*487,0); y=(np.arange(2048)+.5)/2048; e=(sm(0,.12,y)*sm(0,.12,1-y))[:,None]; dep=cv2.resize(noise(3,940+k,4)[:700,:S],(S,2048)); dep=dep*e+.5*(1-e); C.append(np.clip(q*(.42+.36*dep)*(1+.25*soft)*(1-.6*edge)+edge*.55+np.clip(q-1.1,0,1)*.35*dep,0,1))
g=np.concatenate(C,1); wr('gem',np.stack([g,g*.985,g*.97],2))
u=noise(9,71,3); v=noise(9,72,3); w=np.maximum(0,1-abs(noise(7,73,3)*2-1)*5)**2; w2=np.maximum(0,1-abs(noise(11,74,3)*2-1)*5)**2; wr('water',(.30+.42*(u-.5)+.34*w+.22*w2)[...,None]*np.float32([1.08,1.02,.80]))
A=np.zeros((512,512),np.float32); X,Y=np.meshgrid((np.arange(256)+.5)/256,(np.arange(512)+.5)/512); n=noise(6,81,4,512); A[:,:256]=np.exp(-((X-.5)/.17)**2)*(.75+.5*np.tile(n[:1,:256],(512,1)))*sm(0,.05,X)*sm(0,.05,1-X)*sm(0,.04,Y)*sm(0,.04,1-Y); r=np.hypot(X-.5,Y-.5)*2; A[:,256:]=sm(1,.15,r)*(.35+1.1*np.clip(noise(5,82,4,512)[:,256:]-.18,0,1)); wr('air',np.repeat(A[...,None],3,2))
