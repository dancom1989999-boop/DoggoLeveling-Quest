# After keep.py (or on a finished utgard.pak): the hills are solid deep down, so nobody falls into them; every rock on them can be stood on; and the legs of tables and posts of
# fences are always drawn: only things smaller than 40 cm go when you are far away. Same corners, so utgardshade.bin still fits.   python3 keepfix.py <utgard.pak or camp.pak> <out>
import sys,struct,zlib,numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial.transform import Rotation as Ro
DEEP=2.6; TINY=.40
def deltas(c): d=(np.diff(np.concatenate([[0],c]))&65535).astype('<u2').tobytes(); return d[0::2]+d[1::2]
def comps(v,t):
    _,w=np.unique(np.round(v*200).astype(int),axis=0,return_inverse=True); w=w.ravel(); T=w[t]; n=w.max()+1
    k,c=connected_components(coo_matrix((np.ones(len(T)*2),(np.r_[T[:,0],T[:,1]],np.r_[T[:,1],T[:,2]])),shape=(n,n)),directed=False)
    lo=np.full((k,3),1e9); hi=-lo; np.minimum.at(lo,c[w],v); np.maximum.at(hi,c[w],v); return c[T[:,0]],lo,hi
b=open(sys.argv[1],'rb').read(); n=struct.unpack_from('<i',b,4)[0]; p=8; o=b[:8]
for i in range(n):
    name,vn,tn,bn,gl,step,raw,z=struct.unpack_from('<12s4if2i',b,p); body=b[p+40:p+40+z]; end=p+40+z+(-z%4); nm=name.rstrip(b'\0').decode()
    if nm.startswith(('hill','knoll','o_')):
        r=zlib.decompress(body,-15); q=vn*10; a=np.frombuffer(r,'u1',tn*2,q).astype(int); t=(np.cumsum(a[:tn]|a[tn:]<<8)&65535); q2=q+tn*2; nn=r[q2:q2+3*vn]; box=np.frombuffer(r,'<f4',bn*10,q2+3*vn).reshape(-1,10).copy(); C=[]
        for k in range(5): x=np.frombuffer(r,'u1',vn*2,vn*2*k).astype(int); C.append(np.cumsum(x[:vn]|x[vn:]<<8)&65535)
        v=np.stack([np.where(x>32767,x-65536,x)*step for x in C[:3]],1); T=t.reshape(-1,3); glow=(gl&0xffff)//3; few=gl>>16
        if nm.startswith('knoll'):                              # those of Foxwood Camp (camp.pak): plates that lie on the slope
            up=Ro.from_quat(box[:,6:10]).as_matrix()[:,:,1]; s=np.isclose(box[:,4],.12,atol=1e-3); d=1.4-.12; box[s,:3]-=up[s]*d; box[s,4]=1.4; print(nm,s.sum(),'plates')
        elif nm.startswith('hill'):
            up=Ro.from_quat(box[:,6:10]).as_matrix()[:,:,1]; s=np.isclose(box[:,4],.25,atol=1e-3); d=DEEP-.25; box[s,:3]-=up[s]*d; box[s,4]=DEEP
            tile=(C[3][T[:,0]]/65535*4).astype(int)+4*((1-C[4][T[:,0]]/65535)*4).astype(int); c,lo,hi=comps(v,T); new=[]
            for k in np.unique(c[tile==4]):
                m=(lo[k]+hi[k])/2; h=(hi[k]-lo[k])/2
                if not (np.linalg.norm(box[~s,:3]-m,axis=1)<h.max()*.6).any(): new.append([*(m-[0,h[1]*.15,0]),*(h*[.72,.8,.72]),0,0,0,1])
            turf=v[T[tile==12]]; R0=np.hypot(turf[:,:,0],turf[:,:,2]).max(); m0=turf.mean(1)          # the crown: there the pieces did not meet, and that was the hole
            for tr in turf[np.hypot(m0[:,0],m0[:,2])<.3*R0]:
                e=[tr[1]-tr[0],tr[2]-tr[1],tr[0]-tr[2]]; j=int(np.argmax([np.linalg.norm(w) for w in e])); x=e[j]/np.linalg.norm(e[j]); y=np.cross(e[0],e[1]); y/=np.linalg.norm(y); y=y if y[1]>0 else -y; z_=np.cross(x,y); a_=np.array([[w@x,w@z_] for w in tr]); lo_,hi_=a_.min(0),a_.max(0); mid=(lo_+hi_)/2; H=min(DEEP,v[:,1].max()/2)
                new.append([*(x*mid[0]+z_*mid[1]+y*(tr[0]@y-H-.03)),(hi_[0]-lo_[0])/2,H,(hi_[1]-lo_[1])/2,*Ro.from_matrix(np.stack([x,y,z_],1)).as_quat()])
            print(nm,s.sum(),'pieces of the slope,',len(new),'more rocks and pieces of the crown'); box=np.concatenate([box,np.array(new,np.float32).reshape(-1,10)]).astype('<f4')
        elif few:
            big=len(T)-glow-few; F=T[big:big+few]; c,lo,hi=comps(v,T); tiny=((hi-lo).max(1)<TINY)[c[big:big+few]]; T=np.concatenate([T[:big],F[~tiny],F[tiny],T[big+few:]]); print(nm,len(T),'triangles, only near',few,'->',int(tiny.sum())); gl=(gl&0xffff)|int(tiny.sum())<<16
        r=r[:q]+deltas(T.ravel())+nn+box.tobytes(); k=zlib.compressobj(9,zlib.DEFLATED,-15); body=k.compress(r)+k.flush(); bn=len(box); raw=len(r); z=len(body)
    o+=struct.pack('<12s4if2i',name,vn,tn,bn,gl,step,raw,z)+body+b'\0'*(-z%4); p=end
open(sys.argv[2],'wb').write(o+b[p:])
