# The pictures of the arenas for the PC (jpg) and for the headset (ETC2 with all smaller copies): arenatex.bin = n, then n x (width, offset, bytes, unpacked bytes), each packed with deflate; the first line is the lowest
import sys,struct,zlib,io,os; sys.path.insert(0,'/root/ar'); import numpy as np, etcpak; from PIL import Image; from core import MATS
BIG={'wall','cobble','field','grass','floor','parquet','atlas'}; pc=sys.argv[1]; os.makedirs(pc,exist_ok=True); H=[];B=[];tot=0
for m in MATS:
    im=Image.open('/root/ar/tex/%s.png'%m).convert('RGB'); z=8 if m=='sky' else 1024 if m in BIG else 512; p=(8 if m=='sky' else 2048 if m=='atlas' else 1024); q=im.resize((p,p),Image.LANCZOS); f=pc+'/ar_%s.jpg'%m; q.save(f,quality=86 if p>1024 else 84); tot+=os.path.getsize(f)
    g=im.resize((z,z),Image.LANCZOS).transpose(Image.FLIP_TOP_BOTTOM).convert('RGBA'); c=b''; a=z
    while a: w=max(a,4); e=g.resize((w,w),Image.BOX) if a!=z else g; c+=etcpak.compress_etc2_rgb(e.tobytes(),w,w); a//=2
    d=zlib.compressobj(9,zlib.DEFLATED,-15); d=d.compress(c)+d.flush(); H.append((z,len(d),len(c))); B.append(d)
at=4+16*len(H); h=struct.pack('<i',len(H))
for (z,n,r) in H: h+=struct.pack('<4i',z,at,n,r); at+=n
open('/root/ar/out/arenatex.bin','wb').write(h+b''.join(B)); print('PC',tot//1024,'kB, headset',at//1024,'kB')
