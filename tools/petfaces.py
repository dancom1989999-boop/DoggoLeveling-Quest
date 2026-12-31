import struct,io,sys
from PIL import Image
p=sys.argv[1]; b=open(p,'rb').read(); n=struct.unpack_from('<i',b,0)[0]; o=4; R=[]
for i in range(n):
    s0=o; l=s=0
    while 1:
        c=b[o]; o+=1; l|=(c&127)<<s; s+=7
        if c<128: break
    name=b[o:o+l].decode(); o+=l; k=struct.unpack_from('<i',b,o)[0]; o+=4; R.append((name,b[o:o+k])); o+=k
assert o==len(b); D=dict(R); a=Image.open(io.BytesIO(D['pet_boss_colossal'])); print(a.size,a.mode,a.format,a.getbbox())
if len(sys.argv)>2:
    for m in('rod','ymir','founder'):
        im=Image.open('/root/x/quest/tools/board/%s.png'%m).convert('RGBA').resize(a.size,Image.LANCZOS); f=io.BytesIO(); im.save(f,'PNG',optimize=True); R=[r for r in R if r[0]!='pet_boss_'+m]+[('pet_boss_'+m,f.getvalue())]
    out=struct.pack('<i',len(R))
    for name,d in R: e=name.encode(); assert len(e)<128; out+=bytes([len(e)])+e+struct.pack('<i',len(d))+d
    open(p,'wb').write(out)
    s=sum(Image.open(io.BytesIO(d)).size[0]>0 for _,d in R); print(len(R),s)
