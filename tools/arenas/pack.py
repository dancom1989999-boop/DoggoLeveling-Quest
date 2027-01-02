# Bakes all arenas and packs them: arenas.pak (the shapes with their light) and the pictures. pack.py [names]
#   arenas.pak: 'DAR1', n, then n x (kind, room, offset, bytes, bytes unpacked); each is packed with deflate: m shapes, then m x (picture, corners, numbers, corner of the box, its size, uv corner, uv size), then all numbers plane by plane
import sys,os,struct,zlib,importlib,time
sys.path.insert(0,'/root/ar'); from core import *
KINDS='gym paint flags colosseum fort dungeon zombies castle hall parkour lobby village'.split(); CELL=32.; WIDE=dict(village=52.)
def shapes(baked,CELL=CELL):
    P,U,C,M=baked; out=[]
    for m in np.unique(M):
        q=np.nonzero(M==m)[0]; groups=[q]
        if MATS[m]!='sky' and len(q)>2200:
            c=P[q].mean(1); k=(np.floor((c[:,0]+4000)/CELL).astype(int)*1000+np.floor((c[:,2]+4000)/CELL).astype(int)); groups=[q[k==x] for x in np.unique(k)]; groups.sort(key=len); G=[]
            for g in groups:                                    # small ones together
                if G and len(G[-1])<500: G[-1]=np.r_[G[-1],g]
                else: G.append(g)
            groups=G
        for g in groups:
            for part in np.array_split(g,len(g)//14000+1):
                p=P[part]; u=U[part]; same=np.abs(p[:,2]-p[:,3]).max(1)<1e-7; u=u-np.floor(u.reshape(-1,2).min(0)); lo,hi=p.reshape(-1,3).min(0),p.reshape(-1,3).max(0); sz=np.maximum(hi-lo,1e-3); ul,uh=u.reshape(-1,2).min(0),u.reshape(-1,2).max(0); us=np.maximum(uh-ul,1e-4)
                a=np.c_[np.round((p.reshape(-1,3)-lo)/sz*65535),np.round((u.reshape(-1,2)-ul)/us*65535),np.round(np.clip(C[part].reshape(-1,3)/2,0,1)*63)*4.0476].astype(np.int64); a=np.minimum(a,65535)
                ix=np.arange(len(part)*4).reshape(-1,4); T=np.concatenate([np.c_[ix[:,0],ix[:,1],ix[:,2],ix[:,0],ix[:,2],ix[:,3]].reshape(-1,3)]); keep=np.ones(len(T),bool); keep[1::2]=~same; T=T[keep]; b=a[T.reshape(-1)]; t=b[:,:3].reshape(-1,3,3); dg=(t[:,0]==t[:,1]).all(1)|(t[:,1]==t[:,2]).all(1)|(t[:,0]==t[:,2]).all(1); T=T[~dg]; fl=T.reshape(-1)
                _,first,inv=np.unique(a[fl],axis=0,return_index=True,return_inverse=True); o=np.argsort(np.argsort(first)); inv=o[inv.reshape(-1)]; K=a[fl][np.sort(first)]; assert len(K)<65000; out.append((int(m),K,inv,lo,sz,ul,us))
    return out
def pack(baked,cell=CELL):
    S=shapes(baked,cell); head=struct.pack('<i',len(S)); body=b''
    for m,K,ix,lo,sz,ul,us in S:
        head+=struct.pack('<3i10f',m,len(K),len(ix),*lo,*sz,*ul,*us); h=K[:,:5].T.reshape(-1); new=np.maximum.accumulate(np.r_[-1,ix])[:-1]+1; d=new-ix; assert d.min()>=0 and d.max()<65536; dh=np.diff(K[:,:5],axis=0,prepend=0).T.reshape(-1)&65535
        body+=dh.astype('<u2').view('u1').reshape(-1,2).T.tobytes()+K[:,5:].T.astype('u1').tobytes()+d.astype('<u2').view('u1').reshape(-1,2).T.tobytes()
    raw=head+body; z=zlib.compressobj(9,zlib.DEFLATED,-15); return z.compress(raw)+z.flush(),len(raw),len(S),sum(len(x[1]) for x in S),sum(len(x[2]) for x in S)//3
def jobs():
    for k in KINDS:
        if k=='dungeon': yield from ((k,n,lambda n=n:importlib.import_module('a_dungeon').make(n)) for n in range(1,8))
        elif k=='hall': yield from ((k,n,lambda n=n:importlib.import_module('a_hall').make(n)) for n in range(1,4))
        elif k=='zombies': yield k,0,lambda:importlib.import_module('a_zombies').make(); yield from ((k,n,None) for n in(1,2,3))
        else: yield k,0,lambda k=k:importlib.import_module('a_'+k).make()
if __name__=='__main__':
    os.makedirs('out',exist_ok=True); only=sys.argv[1:]; E=[]; L0=None
    for k,n,f in jobs():
        fn='out/%s%d.z'%(k,n)
        if only and k not in only and os.path.exists(fn): z=open(fn,'rb').read(); E.append((k,n,z[4:],struct.unpack('<i',z[:4])[0])); continue
        t=time.time()
        if f: s,L=f(); L0=L
        else: s=importlib.import_module('a_zombies').make(True)[n]; s.lamps=[(np.array((-3.5+0,3.,-8.)),np.array((1,.68,.32))*9)]; L=L0 or importlib.import_module('a_zombies').make()[1]
        b=light(s,**L); z,raw,sh,v,tr=pack(b,WIDE.get(k,CELL)); open(fn,'wb').write(struct.pack('<i',raw)+z); E.append((k,n,z,raw)); print('%-10s %d  %3d shapes %7d corners %7d triangles %5d kB  %.0f s'%(k,n,sh,v,tr,len(z)//1024,time.time()-t),flush=True)
    h=b'DAR1'+struct.pack('<i',len(E)); at=8+20*len(E); body=b''
    for k,n,z,raw in E: h+=struct.pack('<5i',KINDS.index(k)+1,n,at+len(body),len(z),raw); body+=z
    open('out/arenas.pak','wb').write(h+body); print('all',(len(h)+len(body))//1024,'kB')
