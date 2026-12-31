# The Eren Founding Titan's pictures for the headset: bone, head, hair with sinews and spine, and the bumps of bone and head.
#   python3 foundertex.py <folder with founder_*.jpg> <foundertex.bin>
import sys,struct,numpy as np,etcpak; from PIL import Image
o=[]
for w in('founder',):
    for n,most in(('bone',2048),('head',1024),('hair',1024),('bone_n',1024),('head_n',512)):
        m=Image.open('%s/%s_%s.jpg'%(sys.argv[1],w,n)).convert('RGBA'); a,b=m.size
        while max(a,b)>most: a//=2; b//=2
        W,H=a,b; m=m.resize((a,b),Image.LANCZOS).transpose(Image.FLIP_TOP_BOTTOM); chain=b''
        while 1:
            g=m.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
            if a==1 and b==1: break
            a=max(1,a//2); b=max(1,b//2)
        o.append(struct.pack('<4i',W,H,45,len(chain))+chain)
open(sys.argv[2],'wb').write(b''.join(o)); print('foundertex',sum(map(len,o))//1024,'KB')
