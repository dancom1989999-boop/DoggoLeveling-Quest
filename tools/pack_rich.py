# Puts the capes of capes.py into wear.pak (PC), pictures.bin (Quest) and their small pictures into both board.bin. Nothing else in these files changes, also no names, prices or numbers.
#   python3 pack_new.py <folder of capes.py> <art folder of the PC mod> <quest/src> <out folder>       (writes <out>/pc and <out>/quest)
import sys,os,io,struct,numpy as np,cv2
from PIL import Image
import pak
C,A,QS,O=sys.argv[1:5]; [os.makedirs(f'{O}/{d}',exist_ok=True) for d in('pc','quest')]
ids=[l.split('|')[1] for l in open(A+'/wear.txt') if l.startswith('cape|') and l.split('|')[1] not in ('tm','scout','abb')]; art={k:np.load(f'{C}/c_{k}.npy') for k in ids}
def png(a): b=io.BytesIO(); Image.fromarray(a).save(b,'PNG',optimize=True); return b.getvalue()
R=pak.read(A+'/wear.pak'); n0=os.path.getsize(A+'/wear.pak')      # PC: .png inside, nothing is lost. The game reads .png and .jpg alike
for k in ids: assert 'c_'+k in R; R['c_'+k]=png(art[k])
pak.write(f'{O}/pc/wear.pak',R); print('wear.pak',n0,'->',os.path.getsize(f'{O}/pc/wear.pak'))
h=open(QS+'/pictures.h').read(); names=[x.strip() for x in h[h.index('{')+1:h.index('}')].split(',')][:-1]; b=open(QS+'/pictures.bin','rb').read(); p=0; D=[]
for k in names: w,hh,_=struct.unpack_from('<iii',b,p); z=12+768+w*hh; D.append(b[p:p+z]); p+=z
assert p==len(b)
def colours(im):                                             # the 256 colours that fit it best; the flat colour is exactly itself
    from scipy.spatial import cKDTree
    a=im.reshape(-1,3).astype(np.float32); base=a[0].copy(); u,n=np.unique(im.reshape(-1,3),axis=0,return_counts=True); u=u.astype(np.float32); w=np.sqrt(n); s=np.array((Image.fromarray(im).quantize(256,method=Image.MEDIANCUT).getpalette()+[0]*768)[:768],np.float32).reshape(-1,3)
    for _ in range(20):
        d,i=cKDTree(s).query(u); m=np.bincount(i,w,256); q=np.stack([np.bincount(i,u[:,c]*w,256) for c in range(3)],1); s=np.where(m[:,None]>0,q/np.maximum(m,1e-9)[:,None],s); e=np.where(m==0)[0]
        if len(e): s[e]=u[np.argsort(-d*w)[:len(e)]]
    s=np.uint8(np.clip(s+.5,0,255)); s[cKDTree(s.astype(np.float32)).query(base)[1]]=base; return cKDTree(s.astype(np.float32)).query(a)[1].reshape(im.shape[:2]).astype(np.uint8),s
for k in ids:
    q,c=colours(cv2.resize(art[k],(512,512),interpolation=cv2.INTER_AREA)); D[names.index('T_C_'+k.upper())]=struct.pack('<iii',512,512,1)+c.tobytes()+q[::-1].tobytes(); np.save(f'{C}/q_{k}.npy',c[q])
open(f'{O}/quest/pictures.bin','wb').write(b''.join(D)); print('pictures.bin',len(b),'->',sum(map(len,D)))
m_=lambda k:152 if k in('tm','scout','abb') else 232      # the shop shows the middle
T={k:cv2.resize(a[m_(k):1024-m_(k),m_(k):1024-m_(k)],(88,88),interpolation=cv2.INTER_AREA) for k,a in art.items()}
def table(b):                                                # the start of board.bin, as boardart.py writes it
    m,W,H,f,n=struct.unpack_from('<5i',b); p=20; assert m==0x44524231
    for _ in range(f): g=struct.unpack_from('<3fi',b,p)[3]; p+=16+g*24+95*95+3
    t={}
    for _ in range(n): t[b[p:p+24].split(b'\0')[0].decode()]=struct.unpack_from('<4H',b,p+24); p+=32
    return W,H,t,p
edge=lambda k:np.dstack([np.pad(T[k],((3,5),(3,5),(0,0)),mode='edge'),np.full((96,96),255,np.uint8)])
b=open(A+'/board.bin','rb').read(); W,H,t,p=table(b); z,n=struct.unpack_from('<2i',b,p); atlas=np.array(Image.open(io.BytesIO(b[p+8:p+8+n])).convert('RGBA')); assert atlas.shape[:2]==(H,W)
for k in ids: x,y,w,h=t['cape_'+k]; assert (w,h)==(88,88); atlas[y-3:y+93,x-3:x+93]=edge(k)
o=png(atlas); open(f'{O}/pc/board.bin','wb').write(b[:p]+struct.pack('<2i',z,len(o))+o); print('board.bin PC',len(b),'->',p+8+len(o))
from astc_encoder import ASTCConfig,ASTCContext,ASTCImage,ASTCProfile,ASTCSwizzle,ASTCType
def astc(a): h,w=a.shape[:2]; return ASTCContext(ASTCConfig(ASTCProfile.LDR,4,4,quality=60)).compress(ASTCImage(ASTCType.U8,w,h,1,a.tobytes()),ASTCSwizzle.from_str('RGBA'))
b=bytearray(open(QS+'/board.bin','rb').read()); W,H,t,p=table(b); lv,size=struct.unpack_from('<2i',b,p); p+=8; assert lv==2 and len(b)==p+size and size==W*H+W*H//4
for k in ids:                                                # only the blocks of the capes, in the full size and in half of it; the bottom row comes first there
    x,y,w,h=t['cape_'+k]; assert (w,h)==(88,88); x-=3; y2=H-(y-3)-96; c=edge(k)[::-1]; assert x%4==0 and y2%4==0
    for l in range(2):
        q=c if l==0 else cv2.resize(c,(48,48),interpolation=cv2.INTER_AREA); X,Y=x>>l,y2>>l; n=96>>l; pad=(X%4,Y%4)
        if pad!=(0,0): q=np.pad(q,((pad[1],-(n+pad[1])%4),(pad[0],-(n+pad[0])%4),(0,0)),mode='edge'); q=q[4 if pad[1] else 0:(-4 if pad[1] else None),4 if pad[0] else 0:(-4 if pad[0] else None)]; X=(X+3)//4*4; Y=(Y+3)//4*4      # blocks that are shared with a neighbour stay: they are only edge
        e=astc(np.ascontiguousarray(q)); bw=q.shape[1]//4
        for r in range(q.shape[0]//4): at=p+(W*H if l else 0)+((Y//4+r)*((W>>l)//4)+X//4)*16; b[at:at+bw*16]=e[r*bw*16:(r+1)*bw*16]
open(f'{O}/quest/board.bin','wb').write(b); print('board.bin Quest',len(b))
