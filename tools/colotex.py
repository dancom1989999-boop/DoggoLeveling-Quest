# The Colossal Titan's pictures for the headset: body, head, hands and feet, and the bumps of body and head.
#   python3 colotex.py <folder with bert_*.jpg> <colotex.bin>
import sys,struct,numpy as np,etcpak; from PIL import Image
o=[]
for w in('bert',):
    for n,most in(('body',2048),('head',1024),('limbs',1024),('body_n',1024),('head_n',512)):
        m=Image.open('%s/%s_%s.jpg'%(sys.argv[1],w,n)).convert('RGBA'); a,b=m.size
        while max(a,b)>most: a//=2; b//=2
        W,H=a,b; m=m.resize((a,b),Image.LANCZOS).transpose(Image.FLIP_TOP_BOTTOM); chain=b''
        while 1:
            g=m.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
            if a==1 and b==1: break
            a=max(1,a//2); b=max(1,b//2)
        o.append(struct.pack('<4i',W,H,45,len(chain))+chain)
open(sys.argv[2],'wb').write(b''.join(o)); print('colotex',sum(map(len,o))//1024,'KB')
