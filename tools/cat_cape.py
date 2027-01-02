# needs quest/art/cape_shape.npz, cloaks.bin and cloaks.txt next to it, like capes.py
import sys,io,numpy as np,cv2
sys.path.insert(0,'/root/x/quest/tools'); import pak
from PIL import Image
A='/root/x/DoggoMods-1.0.0/source/mods/DoggoLeveling/art/'
im=cv2.imread('/mnt/user-data/uploads/e4dea6ea-image.png').astype(np.float32)/255; h,w=im.shape[:2]; k=1848/w if w>1848 else 1
S=w/1932.; c=(1060*S,870*S)                                   # the middle of the face
def face(n,zoom=1.0,turn=36):
    R=cv2.getRotationMatrix2D(c,-turn,n/(1500*S)*zoom); R[:,2]+=np.array([n/2-c[0],n*.47-c[1]]); q=cv2.warpAffine(im,R,(n,n),flags=cv2.INTER_AREA,borderMode=cv2.BORDER_REFLECT)
    q=cv2.fastNlMeansDenoisingColored(np.uint8(np.clip(q,0,1)*255),None,4,6,5,15).astype(np.float32)/255
    q=np.clip(q,0,1)**.62*1.12; g=cv2.GaussianBlur(q,(0,0),n/300); q=np.clip(q+.6*(q-g),0,1)      # dark photo: lighter, and crisp
    return q
F=face(1400)
def hexc(h): return np.array([int(h[i:i+2],16) for i in(4,2,0)],np.float32)/255
def medal(n,ring='FFFFFF',gold='E9B84A'):
    f=cv2.resize(F,(n,n),interpolation=cv2.INTER_AREA); y,x=np.mgrid[0:n,0:n]+.5; r=np.hypot(x-n/2,y-n/2)/(n/2); s=lambda a:np.clip((a-r)*n/2+.5,0,1)[...,None]
    o=np.zeros((n,n,3),np.float32); o[:]=hexc(gold); o=o*(1-s(.975))+hexc('7A4A08')*s(.975); o=o*(1-s(.965))+hexc(ring)*s(.965); o=o*(1-s(.925))+hexc('5A0A10')*s(.925); o=o*(1-s(.91))+f*s(.91); return o,s(.995)
# the cape: the cloth of the ABB cape (its folds and its collar), red, and the cat where the letters are
abb=cv2.imdecode(np.frombuffer(pak.read(A+'wear.pak')['c_abb'],np.uint8),1).astype(np.float32)/255
pawc=cv2.imdecode(np.frombuffer(pak.read(A+'wear.pak')['c_scout'],np.uint8),1).astype(np.float32)/255
L=pawc.min(2); G=(pawc[...,1]-pawc[...,2]>.25).astype(np.float32); G=cv2.GaussianBlur(cv2.dilate(G,np.ones((5,5))),(0,0),1.2)
L=cv2.inpaint(np.uint8(L*255),np.uint8(G>.05),7,cv2.INPAINT_TELEA).astype(np.float32)/255; 
L=cv2.GaussianBlur(L,(0,0),5)*.8+L*.2
t=np.clip((L-.55)/.45,0,1)[...,None]; cloth=hexc('5A0710')*(1-t)+hexc('C4182A')*t
rng=np.random.default_rng(4); snow=np.zeros((1024,1024),np.float32)
for _ in range(170):
    x,y=rng.integers(0,1024),rng.integers(260,1024); r=rng.choice([2,3,4,6])
    if abs(x-512)<190 and y>800: continue      # the long cloaks pull the cloth there: a flake would be a streak
    cv2.circle(snow,(int(x),int(y)),int(r),1,-1,cv2.LINE_AA)
snow=cv2.GaussianBlur(snow,(0,0),1)[...,None]*.5; cloth=cloth*(1-snow)+snow
import cape_paint as CP
cloth=CP.trim(cloth[...,::-1].astype(float),'F6F2EA',w=.030,line='F6F2EA',gap=.012,lw=.008)[...,::-1]      # white fur along the whole real edge, like his hat, and a thin line next to it
m,a=medal(516); x0,y0=511-258,518-258; sh=np.zeros((1024,1024),np.float32); cv2.circle(sh,(511,526),262,.55,-1); sh=cv2.GaussianBlur(sh,(0,0),14)[...,None]; cloth=cloth*(1-sh)
cloth[y0:y0+516,x0:x0+516]=cloth[y0:y0+516,x0:x0+516]*(1-a)+m*a
cape=np.uint8(np.clip(cloth,0,1)*255+.5); cv2.imwrite('c_cat_new.png',cape)
