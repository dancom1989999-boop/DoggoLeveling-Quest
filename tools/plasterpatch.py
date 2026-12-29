# Takes the big dark patches out of the plaster of the Utgard picture (row 2, column 0): they came again every two metres on every wall. The rest stays as it is.
#   python3 plasterpatch.py <PC art folder> <quest src folder>      once is enough
import sys,struct,zlib,etcpak,cv2,numpy as np
from PIL import Image
P,Q=sys.argv[1:3]; COL,ROW=0,2; at_=f'{P}/utgard_atlas.jpg'
im=Image.open(at_).convert('RGB'); T=np.asarray(im.crop((COL*512,ROW*512,COL*512+512,ROW*512+512))).astype(np.float32); B=T[32:480,32:480].copy()
wrap=lambda a,n:np.pad(a,((n,n),(n,n))+((0,0),)*(a.ndim-2),mode='wrap')
g=cv2.GaussianBlur(wrap(B.mean(2),32),(0,0),3.)[32:-32,32:-32]; bad=(g<np.median(g)-17).astype(np.uint8)
bad=cv2.dilate(wrap(bad,32),np.ones((21,21),np.uint8))[32:-32,32:-32]; soft=cv2.GaussianBlur(wrap(bad.astype(np.float32),32),(0,0),4.)[32:-32,32:-32]; print('patches cover %.0f%%'%(bad.mean()*100))
best=min(((float((bad*np.roll(bad,(y,x),(0,1))).sum()),y,x) for y in range(0,448,16) for x in range(0,448,16)),key=lambda q:q[0]); print('overlap left',best)
C=np.roll(B,best[1:],(0,1)); C=C+(cv2.GaussianBlur(wrap(np.where(bad[...,None]>0,np.median(B,(0,1)),B),64),(0,0),24.)-cv2.GaussianBlur(wrap(np.where(np.roll(bad,best[1:],(0,1))[...,None]>0,np.median(B,(0,1)),C),64),(0,0),24.))[64:-64,64:-64]
B=B+(C-B)*np.clip(soft*1.6,0,1)[...,None]; low=cv2.GaussianBlur(wrap(B,64),(0,0),30.)[64:-64,64:-64]; B=B-(low-low.mean((0,1)))*.6
G=Image.fromarray(np.clip(np.pad(B,((32,32),(32,32),(0,0)),mode='wrap'),0,255).astype(np.uint8)); im.paste(G,(COL*512,ROW*512)); im.save(at_,quality=90,subsampling=0); G.save('/tmp/blend/plaster.png')
b=open(f'{Q}/utgardtex.bin','rb').read(); w,h,fmt,n,k=struct.unpack('<5i',b[:20]); c=bytearray(zlib.decompress(b[20:20+k],-15)); assert (w,h,len(c))==(2048,2048,n); o=0; z=w
while z>=16:
    t=z//4; g=G.resize((t,t),Image.BOX).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); e=etcpak.compress_etc2_rgb(g.tobytes(),t,t); W=z//4; H=t//4
    for r in range(H): q=o+((W*(3-ROW)//4+r)*W+W*COL//4)*8; c[q:q+H*8]=e[r*H*8:(r+1)*H*8]
    o+=W*W*8; z//=2
s=zlib.compressobj(9,zlib.DEFLATED,-15); m=s.compress(bytes(c))+s.flush(); open(f'{Q}/utgardtex.bin','wb').write(struct.pack('<5i',w,h,fmt,n,len(m))+m+b'\0'*(-len(m)%4)+b[20+k+(-k%4):]); print('done')
