# Reads and writes eren.pak with the same tools as ape.pak.
import struct,numpy as np
from apepak import Pak,qm,rot,con
VT=np.dtype([('v','<3f4'),('n','<3f4'),('uv','<2f4'),('t','<4f4'),('b','u1',4),('w','u1',4)])
class ErenPak(Pak):
    def __init__(s,path):
        b=open(path,'rb').read(); s.b=b; assert b[:4]==b'ERN1'; p=4
        def I(n=1):
            nonlocal p; r=struct.unpack_from('<%di'%n,b,p); p+=4*n; return r if n>1 else r[0]
        s.nb=I(); s.nb0=s.nb; s.rest=[]
        for _ in range(s.nb): s.rest.append(struct.unpack_from('<i7f',b,p)); p+=32
        s.at_key=p; s.key=I(16); nc=I(); s.caps=[]
        for _ in range(nc): s.caps.append(struct.unpack_from('<i7fi',b,p)); p+=36
        s.nape=np.array(struct.unpack_from('<3f',b,p)); p+=12
        s.at_moves=p; nm,s.fps=I(2); s.moves=[]
        for _ in range(nm):
            n,e,l=struct.unpack_from('<ifi',b,p); p+=12; f=np.frombuffer(b,np.dtype([('h','<3f4'),('d','<2f4'),('q','<i2',(s.nb,4))]),n,p); q=f['q']/32767.; q=q/np.linalg.norm(q,axis=-1,keepdims=True); s.moves.append(dict(ends=e,loop=l,hip=f['h'].astype(float).copy(),goes=f['d'].astype(float).copy(),q=q)); p+=n*(20+s.nb*8)
        s.nv=I(); s.V=np.frombuffer(b,VT,s.nv,p).copy(); p+=s.nv*56; s.B=np.frombuffer(b,'<f4',s.nb*12,p).reshape(s.nb,3,4).copy(); p+=s.nb*48; s.at_tris=p; s.T=[]
        for _ in range(3): n=I(); s.T.append(np.frombuffer(b,'<u2',n,p).reshape(-1,3).astype(int)); p+=(n+n%2)*2
        assert p==len(b); s.range=[(0,s.nv)]
    def write(s,path):
        o=b''.join([s.b[:4],struct.pack('<i',s.nb)]+[struct.pack('<i7f',*r) for r in s.rest]+[s.b[s.at_key:s.at_moves],s.moves_bytes(s.moves),struct.pack('<i',s.nv),s.V.tobytes(),s.B.astype('<f4').tobytes(),s.b[s.at_tris:]]); open(path,'wb').write(o); return len(o)
