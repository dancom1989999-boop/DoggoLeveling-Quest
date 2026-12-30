# Puts the pictures of capes.py into art/wear.pak and art/wear.txt of the PC mod and into pictures.bin, pictures.h and wear.inc of the Quest mod.
#   python3 pack_capes.py <folder of capes.py> <the PC mod's art folder> <quest/src>
import struct,sys,numpy as np
from PIL import Image
O,A,Q=[x.rstrip('/')+'/' for x in sys.argv[1:4]]
# id, name, coins, glow. Only add at the end: the save remembers the place in this list. 0 coins = a reward
NEW=[('tm','TM cape',0,.35),('scout','SCOUT cape',0,.12),('paw','Doggo paw cape',600,.12),('toxic','Toxic cape',1000,.7),('crystal','Crystal cape',1200,.4),('rose','Rose cape',800,.15),('angel','Angel cape',2000,.2),('skull','Skull cape',1200,.2),
     ('web','Spider web cape',1000,.3),('forest','Forest cape',600,.12),('racing','Racing cape',800,.12),('heart','Heart cape',500,.2),('camo','Camouflage cape',500,.08),('night','Mountain night cape',1000,.35),('abb','ABB cape',0,.3)]
def rd(b,p):
    n=s=0
    while 1:
        c=b[p];p+=1;n|=(c&127)<<s;s+=7
        if c<128: return n,p
b=open(A+'wear.pak','rb').read(); n=struct.unpack_from('<i',b)[0]; p=4; E={}
for _ in range(n): l,p=rd(b,p); k=b[p:p+l].decode(); p+=l; z=struct.unpack_from('<i',b,p)[0]; p+=4; E[k]=b[p:p+z]; p+=z
main=lambda k:'%02X%02X%02X'%tuple(np.asarray(Image.open(O+'c_'+k+'.jpg').convert('RGB')).reshape(-1,3).mean(0).astype(int).clip(48))
L=[l for l in open(A+'wear.txt').read().strip().split('\n') if not (l.startswith('cape|') and l.split('|')[1] in {x[0] for x in NEW})]
L+=['cape|%s|%s|%d|%s|%s|0.45|none|000000|000000'%(k,nm,c,{'tm':'D9A83A','scout':'00E02A','abb':'D9A83A'}.get(k) or main(k),g) for k,nm,c,g in NEW]; open(A+'wear.txt','w').write('\n'.join(L)+'\n')
W=[l.split('|') for l in L if l[0]!='#']; C=[a[1] for a in W if a[0]=='cape']
for k in C: E['c_'+k]=open(O+'c_'+k+'.jpg','rb').read()
open(A+'wear.pak','wb').write(struct.pack('<i',len(E))+b''.join(bytes([len(k)])+k.encode()+struct.pack('<i',len(d))+d for k,d in E.items()))
T=lambda a:('B_' if a[0]=='blade' else 'C_')+a[1].upper()
open(Q+'wear.inc','w').write('// Made by tools/pack_capes.py from wear.txt\n'+''.join('    { %d, "%s", "%s", %s, 0x%s, %sf, %sf, T_%s },\n'%(a[0]=='cape',a[1],a[2],a[3],a[4],float(a[5]),float(a[6]),T(a)) for a in W))
h=open(Q+'pictures.h').read(); names=[x.strip() for x in h[h.index('{')+1:h.index('}')].split(',')][:-1]; b=open(Q+'pictures.bin','rb').read(); p=0; D={}
for k in names: w,hh,_=struct.unpack_from('<iii',b,p); z=12+768+w*hh; D[k]=b[p:p+z]; p+=z
assert p==len(b)
for k in C:
    q=Image.open(O+'c_'+k+'.jpg').convert('RGB').resize((512,512),Image.LANCZOS).quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); c=(q.getpalette()+[0]*768)[:768]; k='T_C_'+k.upper()
    if k not in D: names.append(k)
    D[k]=struct.pack('<iii',512,512,1)+bytes(c)+np.flipud(np.array(q)).astype('u1').tobytes()
# the blades: once up and once down again, so that the pattern goes on without a seam (this game cannot mirror a picture by itself)
import io
for k in [x[1] for x in W if x[0]=='blade']:
    q=Image.open(io.BytesIO(E['b_'+k])).convert('RGB').resize((128,128),Image.LANCZOS); m=Image.new('RGB',(128,256)); m.paste(q,(0,0)); m.paste(q.transpose(Image.FLIP_TOP_BOTTOM),(0,128)); q=m.quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); c=(q.getpalette()+[0]*768)[:768]
    D['T_B_'+k.upper()]=struct.pack('<iii',128,256,1)+bytes(c)+np.flipud(np.array(q)).astype('u1').tobytes()
open(Q+'pictures.bin','wb').write(b''.join(D[k] for k in names)); open(Q+'pictures.h','w').write('// Made by tools/assets.py and tools/pack_capes.py\nenum { '+', '.join(names)+', PICTURES };\n'); print(len(W),'to wear,',len(names),'pictures')
