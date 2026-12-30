# The picture of the Attack Titan's hardened skin: soft blue with white strokes that follow his muscles, after the picture the maker of the mod gave ("make the crystal more of this texture").
#   python3 erenhard.py <the PC version's eren.pak> <pc art> <picture.jpg> [erentex.bin of the Quest version]
# It lies like the picture of his body (eren_body.jpg), so his legs and his nape use the same places. On his chest, which never hardens, are the faces of the crystals.
import sys,struct,io,numpy as np,cv2; sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.')
from erenpak import *; from PIL import Image; from scipy.ndimage import gaussian_filter as G,distance_transform_edt
SRC,ART,OUT=sys.argv[1:4]; S=2048; p=ErenPak(SRC); r=np.random.RandomState(7)
LUM=[74,92,116,139,161,176,188,207,231,243,250]; COL=np.array([(58,74,118),(74,92,135),(96,118,163),(119,141,184),(141,163,203),(156,178,216),(170,191,225),(190,211,237),(218,234,249),(234,246,253),(246,252,255)],float); CDF=[0,.02,.10,.25,.40,.50,.60,.75,.90,.97,1.]      # its colours, and how much there is of each
def colour(t,mask=None):
    """these values in the colours of that picture, with as much light and shade as it has"""
    q=t if mask is None else t[mask]; s=np.sort(q.ravel()[::max(1,q.size//200000)]); rank=np.interp(t,s,np.linspace(0,1,len(s))); lum=np.interp(rank,CDF,LUM); return np.stack([np.interp(lum,LUM,COL[:,k]) for k in range(3)],-1)
def strokes(vx,vy,n,noise):
    """the noise drawn out along these directions"""
    h,w=noise.shape; y,x=np.mgrid[:h,:w].astype(np.float32); a=noise.astype(np.float32).copy(); c=np.ones_like(a)
    for sg in(1,-1):
        px,py=x.copy(),y.copy(); dx,dy=vx*sg,vy*sg; lx,ly=dx.copy(),dy.copy()
        for i in range(n):
            px+=lx*1.6; py+=ly*1.6; ex=cv2.remap(vx,px,py,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE); ey=cv2.remap(vy,px,py,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE); f=np.sign(ex*lx+ey*ly); f[f==0]=1; lx,ly=ex*f,ey*f; k=np.cos((i+1)/(n+1)*np.pi/2)**2; a+=k*cv2.remap(noise,px,py,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE); c+=k
    a/=c; return (a-a.mean())/a.std()
def noise(h,w,sig,seed): a=np.random.RandomState(seed).normal(size=(h,w)).astype(np.float32); a=G(a,sig) if sig else a; return ((a-a.mean())/a.std()).astype(np.float32)
# ---- his skin ----
mask=np.zeros((S,S),np.uint8); uv=p.V['uv']; 
for t in p.T[0]: cv2.fillConvexPoly(mask,np.round(np.stack([(uv[t,0]%1.0001)*S,(1-uv[t,1]%1.0001)*S],1)).astype(np.int32),1)
inner=cv2.erode(mask,np.ones((3,3),np.uint8),iterations=7)>0; ix=distance_transform_edt(~inner,return_distances=False,return_indices=True); fill=lambda a:a[ix[0],ix[1]]
body=fill(np.asarray(Image.open(ART+'/eren_body.jpg').convert('RGB').resize((S,S),Image.LANCZOS),float)/255); nr=fill(np.asarray(Image.open(ART+'/eren_body_n.jpg').convert('RGB').resize((S,S),Image.BICUBIC),float)/255*2-1); L=body.mean(2)
L1=G(L,5); gx,gy=np.gradient(L1,axis=1),np.gradient(L1,axis=0); m=np.hypot(gx,gy).mean()*.35; J=[G(a,26) for a in(gx*gx+m*m,gx*gy,gy*gy)]; th=.5*np.arctan2(2*J[1],J[0]-J[2])+np.pi/2; vx,vy=np.cos(th).astype(np.float32),np.sin(th).astype(np.float32)      # along the lines between his muscles
fine=strokes(vx,vy,26,noise(S,S,.8,1)); wide=strokes(vx,vy,60,noise(S,S,5,2)); slope=np.hypot(nr[...,0],nr[...,1]); crease=np.clip((G(slope,4)-G(slope,60)*.6)*3,0,1); n_=lambda a:(a-a[inner].mean())/a[inner].std()
bulge=n_(G(L,16)-G(L,110)); edge=n_(G(L,3)-G(L,22)); t=.95*bulge+.55*edge-1.1*n_(G(crease,3))*.5+wide*(.62+.20*np.clip(bulge,-1,2))+fine*(.34+.22*np.clip(bulge+.6*wide,-.8,2)); t+=.25*noise(S,S,38,4); im=colour(t,inner)
im+=np.clip(fine-1.35,0,1.4)[...,None]*[26,20,12]*np.clip(.5+.5*bulge,0,1)[...,None]
# ---- the faces of the crystals, each from its foot to its tip ----
X0,Y0,W,H,COLS=24,1080,104,700,8
y,x=np.mgrid[:H,:W].astype(np.float32); u=(x+.5)/W; v=1-(y+.5)/H
for i in range(COLS):
    a=np.full((H,W),np.pi/2+r.uniform(-.05,.05),np.float32)+.045*noise(H,W,34,40+i); q=strokes(np.cos(a).astype(np.float32),np.sin(a).astype(np.float32),46,noise(H,W,1.5,60+i)); w=strokes(np.cos(a).astype(np.float32),np.sin(a).astype(np.float32),90,noise(H,W,9,80+i)); t=2.3*(v-.42)+.60*w+.26*q
    for _ in range(3): c=r.uniform(.15,.9); k=r.uniform(-.8,.8); l=v-c-k*(u-.5)*.25; t+=r.uniform(-.7,.7)*(l>0)
    e=np.minimum(u,1-u); t+=1.1*np.exp(-(e/.05)**2)*(.5+.6*v); im[Y0:Y0+H,X0+i*W:X0+(i+1)*W]=colour(t)
Image.fromarray(np.clip(im,0,255).round().astype('u1')).save(OUT,quality=90); print(OUT)
if len(sys.argv)>4:                                          # and for the headset, as the tenth picture of his
    import etcpak; F=sys.argv[4]; b=open(F,'rb').read(); q=0; P=[]
    while q<len(b): n=struct.unpack_from('<4i',b,q)[3]; P.append(b[q:q+16+n]); q+=16+n
    m=Image.open(OUT).resize((1024,1024),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a=1024
    while a: g=m.resize((max(a,4),)*2,Image.BOX if a>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size); a//=2
    P=P[:9]+[struct.pack('<4i',1024,1024,45,len(chain))+chain]; open(F,'wb').write(b''.join(P)); print(F,len(P),'pictures',sum(map(len,P))//1024,'KB')
