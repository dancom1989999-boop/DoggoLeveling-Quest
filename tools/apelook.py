# The Beast Titan's better body in boss.pak gets the same softer joints and arms as his own one. Run once on a boss.pak that has just been made.
#   python3 apelook.py <boss.pak> <ape.pak that is done>
import sys,struct,numpy as np
sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.'); from apemoves import smooth_skin,soft_weights,Pak
VT=np.dtype([('v','<3f4'),('n','<3f4'),('uv','<2f4'),('t','<4f4'),('b','u1',4),('w','u1',4)])
b=bytearray(open(sys.argv[1],'rb').read()); p=8; at=[]
I=lambda q:struct.unpack_from('<i',b,q)[0]
for i in range(I(4)):
    points,bones,kind,subs,n,shapes=[I(p+24+4*k) for k in range(6)]; p+=24+24+16; p+=0 if kind==1 else bones*48; v0=p; p+=n*56; T=[]
    for _ in range(subs): t=I(p); T.append(np.frombuffer(bytes(b[p+4:p+4+t*2]),'<u2').reshape(-1,3).astype(int)); p+=4+(t+t%2)*2
    for _ in range(shapes): p+=16; p+=4+I(p)*16
    if kind==1: at.append((v0,n,T))
assert p==len(b) and len(at)==5
V=np.concatenate([np.frombuffer(bytes(b[a:a+n*56]),VT) for a,n,_ in at]); off=np.cumsum([0]+[n for _,n,_ in at]); class_=type('P',(),{})(); class_.nb=65; class_.key=Pak(sys.argv[2]).key; class_.rest=Pak(sys.argv[2]).rest; class_.T=[t+off[i] for i,(_,_,T) in enumerate(at) for t in T]
S=smooth_skin(class_,V,6); S=soft_weights(Pak(sys.argv[2]),S,65)
for i,(a,n,_) in enumerate(at): b[a:a+n*56]=S[off[i]:off[i+1]].tobytes()
open(sys.argv[1],'wb').write(b)
print('corners',len(V),'weights changed by',abs(S['w'].astype(int)-V['w']).mean().round(1))
