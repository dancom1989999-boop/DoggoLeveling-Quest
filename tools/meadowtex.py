# The meadow of the Training map: one picture of 24 x 24 metres that repeats: short grass, clover, old leaves, bare earth and small flowers. All made with maths.
#   python3 meadowtex.py <out folder>
import os,sys
SRC=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'groundtex.py')).read(); exec(SRC[:SRC.index('n1,n2,n3,n4=')]); exec(SRC[SRC.index('def stamp('):SRC.index('def leaf(')])
a,b,c,d=noise(N,3,201),noise(N,11,202),noise(N,60,203,4),noise(N,6,204)
im=mix(np.float32([46,52,24]),np.float32([84,92,44]),b*.6+c*.6-.1)                     # what the blades stand on
bare=np.clip((noise(N,5,205)*.8+c*.3-.80)*6,0,1); im=mix(im,mix(np.float32([70,58,40]),np.float32([108,92,66]),c),bare)
cols=np.float32([[74,92,38],[92,110,46],[108,122,54],[62,82,34],[126,130,64],[86,100,50]]); F=16
for q in range(4):                                             # blades of grass, the dark ones first
    m=np.zeros((N+256,N+256,3),np.float32); w=np.zeros((N+256,N+256),np.uint8); lay=np.zeros((N+256,N+256,3),np.uint8)
    for _ in range(30000):
        x,y=r.uniform(0,N,2)
        if bare[int(y),int(x)]>r.uniform(.15,1.3): continue
        t=6.28*(d[int(y),int(x)]*1.6+r.uniform(-.28,.28)); L=r.uniform(9,30); p=[(x+128,y+128)]
        for k in range(3): t+=r.uniform(-.3,.3); p.append((p[-1][0]+math.cos(t)*L/3,p[-1][1]+math.sin(t)*L/3))
        col=np.clip(cols[int(r.integers(0,6))]*r.uniform(.62,.95)*(.62+.17*q),1,255); P=np.round(np.array(p)*16).astype(np.int32)
        for ox in((0,-N) if x>N-130 else (0,N) if x<130 else (0,)):
            for oy in((0,-N) if y>N-130 else (0,N) if y<130 else (0,)): cv2.polylines(lay,[P+np.int32([ox*16,oy*16])],False,tuple(float(v) for v in col),2 if q<2 else 1,cv2.LINE_AA,4); cv2.polylines(w,[P+np.int32([ox*16,oy*16])],False,255,2 if q<2 else 1,cv2.LINE_AA,4)
    A=w[128:128+N,128:128+N].astype(np.float32)/255; sh=np.roll(cv2.GaussianBlur(A,(0,0),2.),2,0)*.3; im*=(1-sh*(1-A))[...,None]; im=im*(1-A[...,None])+lay[128:128+N,128:128+N].astype(np.float32)*np.minimum(1,1)
def dot(x,y,R,col,k=9): t=np.linspace(0,2*np.pi,k,endpoint=False); stamp(im,None,np.column_stack([x+np.cos(t)*R,y+np.sin(t)*R*r.uniform(.75,1)]).astype(np.float32),np.float32(col),0,.7)
clover=noise(N,9,206)
for _ in range(2600):                                           # clover: three small leaves
    x,y=r.uniform(0,N,2)
    if clover[int(y),int(x)]<.6 or bare[int(y),int(x)]>.4: continue
    t=r.uniform(0,6.28); g=r.uniform(.75,1.1)
    for k in range(3): dot(x+math.cos(t+k*2.1)*4.2,y+math.sin(t+k*2.1)*4.2,3.9,np.float32([64,98,44])*g,7)
fl=noise(N,7,207)
for _ in range(620):                                            # daisies and yellow ones, in patches
    x,y=r.uniform(0,N,2)
    if fl[int(y),int(x)]<.62: continue
    if r.random()<.6:
        t=r.uniform(0,6.28)
        for k in range(6): dot(x+math.cos(t+k*1.047)*3.2,y+math.sin(t+k*1.047)*3.2,1.9,(188,188,172),6)
        dot(x,y,1.9,(190,150,50),6)
    else: dot(x,y,3.2,(184,158,48),7)
for _ in range(700): x,y=r.uniform(0,N,2); (dot(x,y,r.uniform(2,6),np.float32([112,106,94])*r.uniform(.6,1.1),8) if bare[int(y),int(x)]>.3 else None)
im*=(.94+.12*noise(N,9,208,3))[...,None]; im*=np.float32([1+.06,1,1-.05])*1.; cv2.imwrite(sys.argv[1]+'/meadow.png',cv2.cvtColor(np.clip(im,0,255).astype(np.uint8),cv2.COLOR_RGB2BGR))
