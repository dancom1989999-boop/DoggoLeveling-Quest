# The picture of the ice (after erenhard.py): clear and cold, blue in its depth, white where it is cracked and on its edges.
#   python3 ericelook.py <eren_hard.jpg in> <eren_hard.jpg out> [erentex.bin]
import sys,struct,numpy as np,cv2; from PIL import Image; from scipy.ndimage import gaussian_filter as G
a=np.asarray(Image.open(sys.argv[1]).convert('RGB'),float); S=a.shape[0]; L=a.mean(2); L=(L-L.min())/np.ptp(L); r=np.random.RandomState(4); L=np.clip(.5+(L-L.mean())*1.25,0,1)
def cracks(h,w,n,seed,thick):
    q=np.random.RandomState(seed); im=np.zeros((h,w),np.uint8)
    for _ in range(n):
        p=q.uniform([0,0],[w,h]); d=q.uniform(0,2*np.pi)
        for k in range(q.randint(3,8)):
            e=p+np.array([np.cos(d),np.sin(d)])*q.uniform(.02,.09)*w; cv2.line(im,tuple(int(v) for v in p),tuple(int(v) for v in e),255,thick,cv2.LINE_AA); p=e; d+=q.normal()*.7
    return im/255.
K=[0,.28,.55,.8,1]; C=np.array([(34,84,146),(84,148,204),(146,198,234),(206,235,250),(250,254,255)],float); im=np.stack([np.interp(L,K,C[:,c]) for c in range(3)],-1)
c=cracks(S,S,900*S//2048,1,1); c=np.clip(c*.7+G(c,3)*2.2,0,1); im+=(np.array([250,254,255])-im)*(c*.75)[...,None]; b=G(r.normal(size=(S,S)),1.1); b=np.clip((b/b.std()-2.6)*1.2,0,1); im+=(255-im)*(b*.6)[...,None]      # and little bubbles
im=Image.fromarray(np.clip(im,0,255).round().astype('u1')); im.save(sys.argv[2],quality=90)
if len(sys.argv)>3:
    import etcpak; F=sys.argv[3]; b=open(F,'rb').read(); q=0; P=[]
    while q<len(b): n=struct.unpack_from('<4i',b,q)[3]; P.append(b[q:q+16+n]); q+=16+n
    m=im.resize((1024,1024),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a=1024
    while a: g=m.resize((max(a,4),)*2,Image.BOX if a>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size); a//=2
    P=P[:9]+[struct.pack('<4i',1024,1024,45,len(chain))+chain]; open(F,'wb').write(b''.join(P)); print(F,len(P),'pictures')
