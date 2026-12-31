# The pictures of cavetex.py for both versions: jpg for the PC, ETC2 inside towntex.bin for the headset, in the place of the old ones of the caverns.
#   python3 cavetexpack.py <folder of the pictures> <art folder of the PC mod> <quest/maps>
import sys,struct,zlib,os,etcpak,numpy as np
from PIL import Image
D,P,Q=sys.argv[1:4]; L=[('cave_rock',2048,80,1024),('cave_floor',2048,78,1024),('cave_gem',1024,82,1024),('cave_water',1024,82,512),('cave_air',512,88,256)]; GONE=['cave_crystal','cave_glow']+[l[0] for l in L]
b=open(Q+'/towntex.bin','rb').read(); n=struct.unpack('<i',b[:4])[0]; at=4; keep=[]
for _ in range(n):
    nm=b[at:at+12].rstrip(b'\0').decode(); k=struct.unpack('<5i',b[at+12:at+32])[4]; e=at+32+(k+3)//4*4
    if nm not in GONE: keep.append(b[at:e])
    at=e
def half(im,z):
    while im.width>z: im=im.resize((im.width//2,)*2,Image.BOX)
    return im
for nm,a,q,s in L:
    im=Image.open(f'{D}/{nm}.png').convert('RGB'); half(im,a).save(f'{P}/{nm}.jpg',quality=q,subsampling=2,optimize=True)
    m=half(im,s).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); w=z=m.width; chain=b''
    while z: g=max(z,4); t=m.resize((g,g),Image.NEAREST) if z<4 else m; chain+=etcpak.compress_etc2_rgb(np.array(t).tobytes(),g,g); z//=2; m=m.resize((max(z,1),)*2,Image.BOX)
    c=zlib.compressobj(9,zlib.DEFLATED,-15); k=c.compress(chain)+c.flush(); keep.append(nm.encode().ljust(12,b'\0')+struct.pack('<5i',w,w,45,len(chain),len(k))+k+b'\0'*(-len(k)%4)); print(nm,os.path.getsize(f'{P}/{nm}.jpg')//1024,'KB',len(k)//1024,'KB')
open(Q+'/towntex.bin','wb').write(struct.pack('<i',len(keep))+b''.join(keep))
raw=struct.pack('<i',0); c=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',4)+c.compress(raw)+c.flush(); open(Q+'/crystals.pak','wb').write(k+b'\0'*(-len(k)%4))      # for a mod before 1.95.0 on the headset: no crystals of ours, so the game's own stay
