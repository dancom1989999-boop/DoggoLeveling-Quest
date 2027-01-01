# the small Foxwood Camp, out of camp.pak (only a host on the headset can still have it, with Captain Rusk): the same file as dump.py writes, for bake.py
import struct,zlib,numpy as np; from col import load,name
b=open('/root/x/DoggoMods-1.0.0/source/mods/DoggoMaps/art/camp.pak','rb').read(); i=4
def I():
    global i; i+=4; return struct.unpack_from('<i',b,i-4)[0]
def R(q,v): u,w=q[:3],q[3]; t=2*np.cross(u,v); return v+w*t+np.cross(u,t)
n=I(); SH=[]
for _ in range(n):
    nm=b[i:i+12]; vn,tn,bn,gl,st,raw=struct.unpack_from('<4ifi',b,i+12); i+=36; s=I(); r=zlib.decompressobj(-15).decompress(b[i:i+s]); i+=s+(4-s%4)%4
    p=(5*vn+tn)*2+3*vn; SH.append(np.frombuffer(r,np.float32,bn*10,p).reshape(-1,10).astype(float))
i+=4*n; L=[]
for k in range(2):
    a=I(); S=[struct.unpack_from('<i4f',b,i+20*j) for j in range(a)]; i+=a*20; r=I(); i+=r*16; c=I(); i+=c*16; t=I(); i+=t*16; w=I()
    for _ in range(w): i+=8; v=I(); q=I(); i+=v*24+q*4
    L.append(S)
C=np.array([[(k&1)*2-1,(k>>1&1)*2-1,(k>>2&1)*2-1] for k in range(8)],float); T=np.array([0,2,1,1,2,3,4,5,6,5,7,6,0,1,4,1,5,4,2,6,3,3,6,7,0,4,2,2,4,6,1,3,5,3,7,5],np.int32)
def boxes(S):
    for w,x,y,z,yaw in S:
        h=np.radians(yaw)/2; q=np.array([0,np.sin(h),0,np.cos(h)])
        for o in SH[w]: yield R(q,R(o[6:10],C*o[3:6])+o[:3])+[x,y,z]
def pak_s(s): s=s.encode(); return bytes([len(s)])+s
whole=list(boxes(L[0])); A=load(name('camp_whole')); W=[o['V'] for o in A if o['path'].endswith('/wall')]; m=lambda l:np.array(sorted(tuple(v.mean(0).round(1)) for v in l)); print(len(whole),len(W),'boxes of the whole one; the same places:',len(set(map(tuple,m(whole)))&set(map(tuple,m(W)))))
out=b''
for o in A:
    if o['path'].endswith('/wall') : continue
    out+=pak_s(o['path'] if len(o['path'])<127 else o['path'][-120:])+pak_s(o['tag'])+struct.pack('<i?iii',o['layer'],o['rb'],o['kind'],len(o['V']),o['T'].size)+o['V'].astype(np.float32).tobytes()+o['T'].astype(np.int32).tobytes()
for v in boxes(L[1]): out+=pak_s('DoggoLeveling_House/wall')+pak_s('Untagged')+struct.pack('<i?iii',0,False,0,8,36)+v.astype(np.float32).tobytes()+T.tobytes()
open(name('camp_small'),'wb').write(out+pak_s('END'))
