# Reads and writes the moves and the shape in ape.pak.
import struct,numpy as np
def qm(a,b):
    x,y,z,w=np.moveaxis(np.asarray(a,float),-1,0); X,Y,Z,W=np.moveaxis(np.asarray(b,float),-1,0); return np.stack([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z],-1)
def rot(q,v): q=np.asarray(q,float); u=q[...,:3]; t=2*np.cross(u,v); return v+q[...,3:]*t+np.cross(u,t)
con=lambda q:np.asarray(q)*[-1,-1,-1,1]
class Pak:
    def __init__(s,path):
        b=open(path,'rb').read(); s.b=b; p=4
        def I(n=1):
            nonlocal p; r=struct.unpack_from('<%di'%n,b,p); p+=4*n; return r if n>1 else r[0]
        s.nb=I(); s.nb0=s.nb; s.rest=[]
        for _ in range(s.nb): s.rest.append(struct.unpack_from('<i7f',b,p)); p+=32
        s.key=I(16); nc=I(); s.caps=[]
        for _ in range(nc): s.caps.append(struct.unpack_from('<i7fi',b,p)); p+=36
        s.at_moves=p; nm,s.fps=I(2); s.moves=[]
        for _ in range(nm):
            n,e,l=struct.unpack_from('<ifi',b,p); p+=12; f=np.frombuffer(b,np.dtype([('h','<3f4'),('d','<2f4'),('q','<i2',(s.nb,4))]),n,p); s.moves.append(dict(ends=e,loop=l,hip=f['h'].astype(float).copy(),goes=f['d'].astype(float).copy(),q=f['q']/32767.)); p+=n*(20+s.nb*8)
        s.at_verts=p; s.nv=I(); s.V=np.frombuffer(b,np.dtype([('v','<3f4'),('n','<3f4'),('uv','<2f4'),('t','<4f4'),('b','u1',4),('w','u1',4)]),s.nv,p); p+=s.nv*56; s.range=[I(2) for _ in range(5)]; s.B=np.frombuffer(b,'<f4',s.nb*12,p).reshape(s.nb,3,4); p+=s.nb*48; s.T=[]
        for _ in range(4): n=I(); s.T.append(np.frombuffer(b,'<u2',n,p).reshape(-1,3).astype(int)); p+=(n+n%2)*2
    def fk(s,q,hip):
        P=[None]*s.nb;Q=[None]*s.nb
        for i,r in enumerate(s.rest):
            if r[0]<0: P[i]=np.array(hip,float);Q[i]=np.array(q[i],float)
            else: P[i]=P[r[0]]+rot(Q[r[0]],np.array(r[1:4]));Q[i]=qm(Q[r[0]],q[i])
        return np.array(P),np.array(Q)
    def skin(s,q,hip):
        P,Q=s.fk(q,hip); M=np.stack([rot(Q,e) for e in np.eye(3)],-1); A=np.concatenate([np.einsum('bij,bjk->bik',M,s.B[:,:,:3]),(np.einsum('bij,bj->bi',M,s.B[:,:,3])+P)[:,:,None]],2); w=s.V['w']/255.; v=np.c_[s.V['v'],np.ones(s.nv)]; return sum(w[:,k:k+1]*np.einsum('vij,vj->vi',A[s.V['b'][:,k]],v) for k in range(4)),sum(w[:,k:k+1]*np.einsum('vij,vj->vi',A[s.V['b'][:,k],:,:3],s.V['n']) for k in range(4))
    def moves_bytes(s,moves):
        o=[struct.pack('<2i',len(moves),s.fps)]
        for m in moves:
            q=m['q'].copy(); n=len(q)
            for i in range(1,n): f=(q[i]*q[i-1]).sum(-1)<0; q[i][f]*=-1
            o.append(struct.pack('<ifi',n,m['ends'],m['loop']))
            for i in range(n): o.append(struct.pack('<5f',*m['hip'][i],*m['goes'][i])+np.clip(np.round(q[i]*32767),-32767,32767).astype('<i2').tobytes())
        return b''.join(o)
