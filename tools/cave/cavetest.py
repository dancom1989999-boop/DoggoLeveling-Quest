# Looks at the finished file as the game does: is every cave closed, does every line end on a wall seen from its right side, can the ways be walked.   python3 cavetest.py <the same three as caves.py> <cave.pak>
import os,sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from caves import *
import struct,zlib
d=open(sys.argv[4],'rb').read(); r=zlib.decompress(d[4:],-15); assert len(r)==struct.unpack('<i',d[:4])[0]
h=struct.unpack('<4s7i4f4i4f4i',r[:112-16+0+0+0]) if False else struct.unpack_from('<4s7i4f4i4f4i',r); n,rooms,words,fills,steps=h[1:6]; at=struct.calcsize('<4s7i4f4i4f4i'); P=[]
for i in range(n): P.append(struct.unpack_from('<4B5f2i',r,at)); at+=32
at+=fills*16+steps*28+rooms*words*4+h[12]*h[13]*h[14]*2+(h[20]*h[21]*h[22]+7)//8; T=[]
for w,m,hard,ax,x,y,z,fine,size,vn,tn in P:
    a=np.frombuffer(r,np.uint8,vn*6,at).astype(int).reshape(2,3,vn); v=np.cumsum((a[0]|a[1]<<8).astype(np.uint16).astype(np.int16),1).astype(np.int16).T/fine+V(x,y,z); k=at+vn*(10 if ax else 13); b=np.frombuffer(r,np.uint8,tn*6,k).astype(int).reshape(2,-1); b=b[0]|b[1]<<8; ids=np.empty(tn*3,int); new=0
    for i,q in enumerate(b): ids[i]=new-q; new+=q==0
    assert new==vn and ids.min()>=0; at=k+tn*6
    if hard and w!=1 and m!=2: T.append(v[ids.reshape(-1,3)])
assert at==len(r); T=np.concatenate(T); g=V(-600,0,-310),V(-600,0,890),V(600,0,890),V(600,0,-310); T=np.concatenate([T,np.array([[g[0],g[1],g[2]],[g[0],g[2],g[3]]])]) ; log('hard sides',len(T))
C=8.; O=V(-640,-16,-384); D=np.array([160,36,170])
@njit
def fill(T,C,O,D,start,ids,go):
    for i in range(len(T)-2):
        a=np.empty(3,np.int64); b=np.empty(3,np.int64)
        for k in range(3): a[k]=max(0,int((T[i,:,k].min()-O[k]-.01)//C)); b[k]=min(D[k]-1,int((T[i,:,k].max()-O[k]+.01)//C))
        for x in range(a[0],b[0]+1):
            for y in range(a[1],b[1]+1):
                for z in range(a[2],b[2]+1):
                    q=(x*D[1]+y)*D[2]+z
                    if go: ids[start[q]]=i; start[q]+=1
                    else: start[q+1]+=1
@njit
def tri(T,i,p,d):
    a=T[i,0]; e1=T[i,1]-a; e2=T[i,2]-a; h=np.array([d[1]*e2[2]-d[2]*e2[1],d[2]*e2[0]-d[0]*e2[2],d[0]*e2[1]-d[1]*e2[0]]); k=(e1*h).sum()
    if abs(k)<1e-12: return 1e9,0.
    s=p-a; u=(s*h).sum()/k
    if u<-1e-7 or u>1+1e-7: return 1e9,0.
    q=np.array([s[1]*e1[2]-s[2]*e1[1],s[2]*e1[0]-s[0]*e1[2],s[0]*e1[1]-s[1]*e1[0]]); v=(d*q).sum()/k
    if v<-1e-7 or u+v>1+1e-7: return 1e9,0.
    return (e2*q).sum()/k,k
@njit(parallel=True)
def cast(P,R,T,C,O,D,start,ids,most):                     # how far, and is there anything (1) or nothing (0). A side is not there for who looks at its back, as in the game
    far=np.full(len(P),1e9); side=np.zeros(len(P))
    for i in prange(len(P)):
        p,d=P[i],R[i]; t=0.; best=1e9; s=0.
        for j in range(len(T)-2,len(T)):
            x,k=tri(T,j,p,d)
            if 1e-6<x<best and k>0: best=x; s=1. if k>0 else -1.
        while t<min(best,most)+C:
            a=[int((p[k]+d[k]*t-O[k])//C) for k in range(3)]
            if a[0]<0 or a[1]<0 or a[2]<0 or a[0]>=D[0] or a[1]>=D[1] or a[2]>=D[2]: break
            q=(a[0]*D[1]+a[1])*D[2]+a[2]
            for m in range(start[q],start[q+1]):
                x,k=tri(T,ids[m],p,d)
                if 1e-6<x<best and k>0: best=x; s=1. if k>0 else -1.
            nx=1e9
            for k in range(3):
                if d[k]>1e-9: nx=min(nx,(O[k]+(a[k]+1)*C-p[k])/d[k])
                elif d[k]<-1e-9: nx=min(nx,(O[k]+a[k]*C-p[k])/d[k])
            t=max(t+1e-4,nx+1e-4)
        if best<most: far[i]=best; side[i]=s
    return far,side
st=np.zeros(D.prod()+1,np.int64); fill(T,C,O,D,st,st,False); st=np.cumsum(st); ids=np.zeros(st[-1],np.int64); q=st.copy(); fill(T,C,O,D,q,ids,True); CAST=lambda P,R,most=900.: cast(P,R,T,C,O,D,st,ids,most)
if __name__=='__main__':
    rg=np.random.default_rng(1); F=np.load(OUT+'/FREE.npy'); ii=np.argwhere(F<-2.); p=LO+ii[rg.choice(len(ii),400000)]*STEP+rg.uniform(-.8,.8,(400000,3)); k=inside(p); p=p[(p[:,1]>.6)&((k>9)|(k<-1.5))&~((abs(p[:,0])<50)&(p[:,2]>190)&(p[:,2]<370)&(p[:,1]<60))&~(p[:,2]>835)&~((abs(p[:,0])<48)&(p[:,2]<-255)&(k>-40)&(p[:,1]<30))]; w=rg.normal(size=p.shape); w/=np.linalg.norm(w,axis=1)[:,None]; far,side=CAST(p,w)
    # beside the walls of the halls, and at the doors that are the game's, a place can lie in the rock
    hall=inside(p)>0; no=side==0; back=side<0; log('lines',len(p),'that end nowhere',no.sum(),'on the wrong side',back.sum(),'(in the new caves:',(no&~hall).sum(),(back&~hall).sum(),')')
    for q,e,f in list(zip(p[no|back],w[no|back],far[no|back]))[:12]: print('   from',q.round(1),'to',(q+e*min(f,900)).round(1),'far',round(min(f,9999),1))
    for t,way in zip(TUN,WAYS):
        if not t[4]: continue
        s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(way,axis=0),axis=1))]; a=np.linspace(0,s[-1],int(s[-1]/.5)); q=np.stack([np.interp(a,s,way[:,k]) for k in range(3)],1); f,sd=CAST(q+V(0,3.,0),np.tile(V(0,-1,0),(len(q),1))); y=q[:,1]+3-f; up,_=CAST(q+V(0,3.,0),np.tile(V(0,1,0),(len(q),1))); dy=abs(np.diff(y)); side=np.array([[-1.,0,0],[1,0,0]]); tt=np.gradient(q,axis=0); tt[:,1]=0; tt/=np.linalg.norm(tt,axis=1)[:,None]; n_=np.stack([-tt[:,2],0*a,tt[:,0]],1); L,_=CAST(q+V(0,4.,0),n_); R_,_=CAST(q+V(0,4.,0),-n_); k=inside(q)<0
        print('   %-24s floor %5.1f..%5.1f, biggest step on 0.5 m %.2f, height least %.1f, width least %.1f typical %.1f'%(t[0],y.min(),y.max(),dy.max(),(f+up)[k].min(),(L+R_)[k].min(),np.median((L+R_)[k])))
