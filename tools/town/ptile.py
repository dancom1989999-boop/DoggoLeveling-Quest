# The big pictures that repeat: the wall of Shiganshina (28 m across) and its ground
import cv2,numpy as np,sys
sys.argv=['x','none','nothing']; exec(open('/tmp/map/textures.py').read().split('J=dict(')[0])
def rd(n): return cv2.imread('/tmp/map/textures/'+n+'.jpg').astype(np.float32)/255
c,n,hh=rd('wall_stone_color'),rd('wall_stone_normal'),rd('wall_stone_height'); k=4; q=2048//k; f=lambda a:np.tile(cv2.resize(a,(q,q),interpolation=cv2.INTER_AREA),(k,k,1)); C,NM=f(c),f(n)
r=np.random.default_rng(3); T=np.repeat(np.repeat(r.uniform(.9,1.08,(k,k,1)),q,0),q,1); T=cv2.GaussianBlur(T.astype(np.float32),(0,0),40)
big=noise(2,901,6)[...,None]; st=noise(14,902,6,.55,1.,.08)[...,None]; dk=noise(5,903,6)[...,None]; mo=noise(7,904,7,.6)[...,None]
C=C*(T[...,None] if T.ndim==2 else T)*(.93+.14*big)*(1-.10*sm(.52,.80,st)*sm(.35,.7,dk)); g=sm(.62,.85,mo)*.14; C=C*(1-g)+C*np.float32([.72,.95,.80])*g
cv2.imwrite('paint/shig_wall.png',np.uint8(np.clip(C*.96,0,1)*255)); cv2.imwrite('paint/shig_wall_n.png',np.uint8(np.clip(NM,0,1)*255))
for a in('cobble','dirt','grass'): cv2.imwrite('paint/shig_%s.png'%a,np.uint8(np.clip(cv2.imread('/tmp/map/textures/%s_color.jpg'%a).astype(np.float32)*{'cobble':1.24,'dirt':1.28,'grass':1.2}[a],0,255)))
print('tiles')
