# The new look of Shiganshina: pictures for the PC (jpg) and the headset (ETC2 with all smaller copies), and the shape of the wall.
#   python3 townpack.py <folder of the painted pictures> <ghouse.pkl> <art folder of the PC mod> <src folder of the Quest version>
import sys,struct,zlib,pickle,os,etcpak,numpy as np
from PIL import Image
D,G,P,Q=sys.argv[1:5]; pc=0; out=b''; names=[]
L=[(f'House_{h}_LOD1_{k}',f'house{h}_{k}',2048,80,1024) for h in('01','02','03','05','06','07','09','10','11') for k in(0,1)]+[(f'House_{h}_LOD1_0',f'house{h}_0',2048,82,1024) for h in('04','08','13')]+[('Castle_0','castle_0',2048,82,1024),('TowerBridge_0','bridge_0',1024,84,512),('BridgeTower_0','tower_0',1024,84,512),('shig_wall','wall',2048,84,1024),('shig_cobble','cobble',2048,82,1024),('shig_dirt','dirt',1024,82,512),('shig_grass','grass',1024,84,512)]+[('cave_'+n,'cave_'+n,a,q,b) for n,a,q,b in(('rock',2048,78,1024),('rock_n',1024,84,0),('floor',1024,80,512),('crystal',2048,84,1024),('glow',1024,80,512),('brick',1024,80,512),('planks',1024,80,512))]+[('town_sheet','town_sheet',4096,84,2048),('old_sheet','old_sheet',4096,81,2048),('old_dirt','old_dirt',512,88,512),('old_grass','old_grass',512,88,512)]
def half(im,z):
    while im.width>z: im=im.resize((im.width//2,)*2,Image.BOX)
    return im
def spread(im):                                            # what is not used takes the colour next to it, so no dark lines show from far away
    a=np.asarray(im).astype(np.float32); m=(a.sum(2)>6).astype(np.float32)
    if m.mean()>.995: return im
    import cv2; o=a.copy(); lv=[(a*m[...,None],m)]
    while lv[-1][0].shape[0]>4: x,w=lv[-1]; lv.append((cv2.resize(x,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA),cv2.resize(w,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA)))
    f=lv[-1][0]/np.maximum(lv[-1][1],1e-3)[...,None]
    for x,w in lv[-2::-1]: u=cv2.resize(f,(x.shape[1],x.shape[0]),interpolation=cv2.INTER_LINEAR); f=np.where(w[...,None]>.02,x/np.maximum(w,1e-3)[...,None],u)
    return Image.fromarray(np.uint8(np.clip(f,0,255)))
for s,n,a,q,b in L:
    im=spread(Image.open(f'{D}/{s}.png').convert('RGB')); f=f'{P}/shig_{n}.jpg'.replace('shig_cave','cave').replace('shig_town_','shig_').replace('shig_old_','old_'); half(im,a).save(f,quality=q,subsampling=0 if n.endswith('_n') else 2,optimize=True); pc+=os.path.getsize(f)
    if not b: continue
    m=half(im,b).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); w=z=m.width; chain=b''
    while z: g=max(z,4); t=m.resize((g,g),Image.NEAREST) if z<4 else m; chain+=etcpak.compress_etc2_rgb(np.array(t).tobytes(),g,g); z//=2; m=m.resize((max(z,1),)*2,Image.BOX)
    c=zlib.compressobj(9,zlib.DEFLATED,-15); k=c.compress(chain)+c.flush(); out+=n.encode().ljust(12,b'\0')+struct.pack('<5i',w,w,45,len(chain),len(k))+k+b'\0'*(-len(k)%4); names.append(n)
open(f'{Q}/towntex.bin','wb').write(struct.pack('<i',len(names))+out)
i,M=pickle.load(open(G,'rb')); v=np.concatenate([m['v'][np.concatenate(m['t'])] for nm in('Walls','Brick') for m in M.values() if m['name']==nm])
def cut(f,z=40.):                                        # small enough for stains on the corners: every long edge is halved, so neighbours always fit
    o=[]; l=list(f.reshape(-1,3,3))
    while l:
        t=l.pop(); e=[np.linalg.norm(t[(i+1)%3]-t[i]) for i in range(3)]; i=int(np.argmax(np.round(e,2)))
        if e[i]<=z: o.append(t); continue
        a,b,c=t[i],t[(i+1)%3],t[(i+2)%3]; m=np.round((a+b)*32)/64; l+=[np.array([a,m,c]),np.array([m,b,c])]
    return np.concatenate(o)
v=cut(np.round(v*64)/64); r=np.round(v*64).astype('<i2').tobytes(); c=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+c.compress(r)+c.flush()
for f in(f'{P}/shig_wall.pak',f'{Q}/townwall.pak'): open(f,'wb').write(k+b'\0'*(-len(k)%4))
print('PC %.1f MB, headset %.1f MB, wall %d corners %d KB'%(pc/2**20,len(out)/2**20,len(v),len(k)//1024))
